#include "ride_page.hpp"
#include "ride_viewport.hpp"
#include "ride_minimap.hpp"
#include "route_preview.hpp"

#include <tubecity/main_view_model.hpp>

#include <QApplication>
#include <QColor>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QStringList>
#include <QTextStream>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace tubecity::ui {
namespace {

constexpr int progressSteps = 2000;

int displayedDistance(double meters)
{
    const int step = meters < 100 ? 5 : 10;
    return static_cast<int>(std::ceil(meters / step)) * step;
}

void updateLabel(QLabel* label, const QString& value)
{
    if (label->text() != value) {
        label->setText(value);
    }
}

QString pillName(quint32 kind)
{
    const auto translation = [](const char* label) { return QCoreApplication::translate("RidePage", label); };
    switch (kind) {
    case 0: return translation("Green + acceleration");
    case 1: return translation("Blue − braking");
    case 2: return translation("Purple ↺");
    case 3: return translation("Red ×");
    default: return {};
    }
}

}

QString formatRideTime(quint64 milliseconds, bool record)
{
    const auto minutes = milliseconds / 60000;
    const auto seconds = milliseconds / 1000 % 60;
    const auto fraction = record ? milliseconds % 1000 : milliseconds / 100 % 10;
    return QStringLiteral("%1:%2.%3").arg(minutes).arg(seconds, 2, 10, QLatin1Char('0'))
        .arg(fraction, record ? 3 : 1, 10, QLatin1Char('0'));
}

RidePage::RidePage(const MainViewModel& route, RideViewModel& ride, QWidget* parent)
    : QWidget(parent)
    , route_(route)
    , ride_(ride)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);
    setFocusPolicy(Qt::StrongFocus);

    auto* hud = new QHBoxLayout;
    score_ = new QLabel(this);
    speed_ = new QLabel(this);
    time_ = new QLabel(this);
    lane_ = new QLabel(this);
    district_ = new QLabel(this);
    junction_ = new QLabel(this);
    branchChoices_ = new QLabel(this);
    branchChoices_->setTextFormat(Qt::RichText);
    branchChoices_->setWordWrap(true);
    hud->addWidget(score_, 1);
    hud->addWidget(speed_, 1);
    hud->addWidget(time_, 1);
    hud->addWidget(lane_, 1);

    display_ = new QStackedWidget(this);
    auto scene = std::make_shared<SceneRoute>();
    scene->length = static_cast<float>(route_.lengthMeters());
    scene->terminal = static_cast<float>(route_.terminalMeters());
    scene->laneBranches = route_.laneBranches();
    for (const auto& junction : route_.junctions()) {
        scene->junctions.push_back({static_cast<float>(junction.splitMeters), static_cast<float>(junction.mergeMeters)});
    }
    for (const auto& pill : route_.pills()) {
        scene->pills.push_back({static_cast<float>(pill.distanceMeters), pill.branch, pill.lane,
            static_cast<unsigned>(pill.kind)});
    }
    auto* top = new QHBoxLayout;
    auto* guidance = new QVBoxLayout;
    guidance->setContentsMargins(0, 0, 8, 0);
    guidance->addLayout(hud);
    guidance->addStretch(1);
    auto heading = district_->font();
    heading.setPointSizeF(heading.pointSizeF() * 1.35);
    heading.setWeight(QFont::DemiBold);
    district_->setFont(heading);
    guidance->addWidget(district_);
    guidance->addWidget(junction_);
    guidance->addWidget(branchChoices_);
    guidance->addStretch(1);
    top->addLayout(guidance, 1);
    minimap_ = new RideMinimap(scene, this);
    top->addWidget(minimap_, 0, Qt::AlignRight);
    layout->addLayout(top);
    // The offscreen smoke test exercises the ride controls without creating a DXGI surface.
    if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
        viewportContainer_ = new QWidget(display_);
    } else {
        viewport_ = new RideViewport(std::move(scene));
        viewportContainer_ = QWidget::createWindowContainer(viewport_, display_);
        connect(viewport_, &RideViewport::renderingFailed, this, [this](const QString& error) {
            renderError_ = error;
            ride_.pause();
            updateState();
        });
    }
    viewportContainer_->setFocusPolicy(Qt::NoFocus);
    viewportContainer_->setAccessibleName(tr("3D tube ride"));
    viewportContainer_->setMinimumHeight(220);
    display_->addWidget(viewportContainer_);

    terminal_ = new QWidget(display_);
    auto* terminalLayout = new QVBoxLayout(terminal_);
    terminalLayout->setAlignment(Qt::AlignCenter);
    auto* title = new QLabel(tr("Terminal"), terminal_);
    QFont titleFont = title->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.25);
    titleFont.setWeight(QFont::DemiBold);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);
    finalScore_ = new QLabel(terminal_);
    finalTime_ = new QLabel(terminal_);
    finalScore_->setAlignment(Qt::AlignCenter);
    finalTime_->setAlignment(Qt::AlignCenter);
    terminalLayout->addWidget(title);
    terminalLayout->addWidget(finalScore_);
    terminalLayout->addWidget(finalTime_);
    restart_ = new QPushButton(tr("Ride again"), terminal_);
    connect(restart_, &QPushButton::clicked, &ride_, &RideViewModel::start);
    terminalLayout->addWidget(restart_);
    display_->addWidget(terminal_);
    layout->addWidget(display_, 1);

    progress_ = new QProgressBar(this);
    progress_->setRange(0, progressSteps);
    progress_->setAccessibleName(tr("Ride progress"));
    progress_->setTextVisible(false);
    progress_->setFixedHeight(8);
    layout->addWidget(progress_);

    auto* footer = new QHBoxLayout;
    message_ = new QLabel(this);
    message_->setWordWrap(true);
    footer->addWidget(message_, 1);
    pause_ = new QPushButton(tr("Pause"), this);
    connect(pause_, &QPushButton::clicked, this, &RidePage::togglePause);
    auto* map = new QPushButton(tr("Route map"), this);
    connect(map, &QPushButton::clicked, this, &RidePage::mapRequested);
    footer->addWidget(pause_);
    footer->addWidget(map);
    layout->addLayout(footer);

    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, &RidePage::tick);
    connect(&ride_, &RideViewModel::frameChanged, this, &RidePage::updateFrame);
    connect(&ride_, &RideViewModel::stateChanged, this, &RidePage::updateState);
    updateFrame();
    updateState();
}

void RidePage::roll(int steps)
{
    ride_.advance(0, steps);
}

void RidePage::togglePause()
{
    if (!renderError_.isEmpty()) {
        return;
    }
    if (ride_.state() == RideViewModel::State::Running) {
        ride_.pause();
    } else {
        ride_.resume();
        setFocus();
    }
}

void RidePage::tick()
{
    const auto elapsed = std::min<qint64>(clock_.nsecsElapsed(), 250000000);
    clock_.restart();
    tickNumerator_ += elapsed * 120;
    const auto ticks = static_cast<quint32>(tickNumerator_ / 1000000000);
    tickNumerator_ %= 1000000000;
    if (ticks) {
        ride_.advance(ticks);
    }
}

void RidePage::setSoundEnabled(bool enabled)
{
    soundEnabled_ = enabled;
    updateAudio();
}

void RidePage::updateAudio()
{
    const auto& frame = ride_.frame();
    const int district = std::clamp(static_cast<int>(
        frame.distance / std::max(1.0, route_.lengthMeters() / 4.0)), 0, 3);
    audio_.update(soundEnabled_ && viewport_ && renderError_.isEmpty()
            && ride_.state() == RideViewModel::State::Running,
        static_cast<float>(frame.distance), static_cast<float>(frame.speed), district);
}

void RidePage::updateFrame()
{
    const auto& frame = ride_.frame();
    if (viewport_) {
        viewport_->setFrame(frame);
    }
    minimap_->setFrame(frame);
    updateAudio();
    const QLocale locale;
    updateLabel(score_, tr("Score %1 · ×%2").arg(locale.toString(static_cast<quint64>(frame.score))).arg(frame.multiplier));
    updateLabel(speed_, tr("Speed %1×").arg(locale.toString(frame.speed / 28.0, 'f', 1)));
    updateLabel(time_, tr("Time %1").arg(formatRideTime(static_cast<quint64>(frame.time * 1000))));
    updateLabel(lane_, tr("Lane %1 of 8").arg(frame.lane + 1));
    const auto district = districtName(std::clamp(static_cast<int>(
        frame.distance / std::max(1.0, route_.lengthMeters() / 4.0)), 0, 3));
    if (route_.stopMeters()) {
        progress_->setValue(std::min(progressSteps,
            static_cast<int>(frame.distance * progressSteps / route_.stopMeters())));
    }

    QString section = district;
    QString branch = tr("Track leads to %1").arg(destinationName(Destination::Terminal));
    int nextBranch = frame.branch;
    double splitAhead = 0;
    double mergeAhead = 0;
    const bool hasJunction = frame.junction < static_cast<quint32>(route_.junctions().size());
    if (hasJunction && legendJunction_ != frame.junction) {
        legendJunction_ = frame.junction;
        QStringList options;
        for (int exit = -1; exit <= 1; ++exit) {
            QStringList lanes;
            for (int lane = 0; lane < route_.laneCount(); ++lane) {
                if (route_.laneBranches()[lane] == exit) {
                    lanes.append(QString::number(lane + 1));
                }
            }
            const auto destination = destinationAt(frame.junction, exit);
            const auto color = destinationTint(destination);
            const QString hex = QColor::fromRgbF(color[0], color[1], color[2]).lighter(125).name();
            options.append(QStringLiteral("<b style='color:%1'>%2</b> %3")
                .arg(hex, destinationName(destination).toHtmlEscaped(), lanes.join(QLatin1Char('/'))));
        }
        branchChoices_->setText(options.join(QStringLiteral(" &nbsp;·&nbsp; ")));
    }
    const bool showChoices = hasJunction && frame.distance < route_.junctions()[frame.junction].splitMeters;
    if (branchChoices_->isHidden() == showChoices) {
        branchChoices_->setVisible(showChoices);
    }
    if (hasJunction) {
        const auto& junction = route_.junctions()[frame.junction];
        const auto toSplit = displayedDistance(junction.splitMeters - frame.distance);
        if (frame.distance >= junction.splitMeters) {
            section = tr("%1 · %2").arg(district, destinationName(destinationAt(frame.junction, frame.branch)));
            branch = tr("Tracks rejoin in %1 m").arg(displayedDistance(junction.mergeMeters - frame.distance));
        } else {
            nextBranch = route_.laneBranches()[frame.lane];
            splitAhead = junction.splitMeters;
            mergeAhead = junction.mergeMeters;
            branch = tr("Track leads to %1 · Split in %2 m").arg(
                destinationName(destinationAt(frame.junction, nextBranch)), locale.toString(toSplit));
        }
    } else if (frame.distance >= route_.terminalMeters()) {
        section = tr("Terminal");
        branch = tr("Arriving at the platform");
    }
    updateLabel(district_, section);
    updateLabel(junction_, branch);

    if (frame.collected < previousPills_ || frame.time == 0) {
        previousPills_ = 0;
        pillMessageUntil_ = 0;
    }
    if (frame.collected > previousPills_) {
        previousPills_ = frame.collected;
        pillMessageUntil_ = frame.time + 2.2;
    }
    if (ride_.state() == RideViewModel::State::Running) {
        if (frame.time < pillMessageUntil_) {
            updateLabel(message_, tr("%1 collected · Target speed %2× · Points ×%3")
                .arg(pillName(frame.lastPill), locale.toString(frame.targetSpeed, 'f', 1)).arg(frame.multiplier));
        } else {
            const auto& pills = route_.pills();
            const auto next = std::ranges::find_if(pills, [&](const auto& pill) {
                if (pill.distanceMeters <= frame.distance) {
                    return false;
                }
                if (splitAhead > 0 && pill.distanceMeters >= splitAhead) {
                    return pill.distanceMeters < mergeAhead && pill.branch == nextBranch;
                }
                return pill.branch == frame.branch;
            });
            if (next != pills.end() && next->distanceMeters - frame.distance < 190) {
                updateLabel(message_, tr("%1 · Lane %2 · %3 m ahead")
                    .arg(pillName(static_cast<quint32>(next->kind))).arg(next->lane + 1)
                    .arg(static_cast<int>(next->distanceMeters - frame.distance)));
            } else {
                updateLabel(message_, tr("Left / Right to roll · Hold 2 or 3 to roll farther"));
            }
        }
    }
}

void RidePage::updateState()
{
    updateAudio();
    using State = RideViewModel::State;
    const auto state = ride_.state();
    if (!renderError_.isEmpty()) {
        timer_.stop();
        viewportContainer_->hide();
        pause_->setEnabled(false);
        message_->setText(renderError_);
        return;
    }
    pause_->setEnabled(state == State::Running || state == State::Paused);
    pause_->setText(state == State::Paused ? tr("Resume") : tr("Pause"));
    if (state == State::Running) {
        display_->setCurrentWidget(viewportContainer_);
        setFocus();
        clock_.restart();
        tickNumerator_ = 0;
        timer_.start();
    } else {
        timer_.stop();
    }
    if (state == State::Paused) {
        message_->setText(tr("Paused · Space to resume"));
    } else if (state == State::Failed) {
        message_->setText(tr("The ride could not continue. Return to the map to start again."));
    } else if (state == State::Finished) {
        const auto& frame = ride_.frame();
        const auto changes = ride_.newRecords();
        finalScore_->setText(tr("Final score %1%2")
            .arg(QLocale().toString(static_cast<quint64>(frame.score)), changes.score ? tr(" · New highest score") : QString{}));
        finalTime_->setText(tr("Final time %1%2").arg(formatRideTime(static_cast<quint64>(std::llround(frame.time * 1000)), true),
            changes.time ? tr(" · New fastest time") : QString{}));
        display_->setCurrentWidget(terminal_);
        restart_->setFocus();
        message_->clear();
    }
}

void RidePage::startRenderCheck(const QString& reportPath)
{
    if (!viewport_) {
        QCoreApplication::exit(1);
        return;
    }
    struct Samples {
        QList<double> cpu;
        int maxVertices = 0;
    };
    const double startTime = ride_.frame().time;
    const double startDistance = ride_.frame().distance;
    auto samples = std::make_shared<Samples>();
    connect(viewport_, &RideViewport::framePresented, this, [this, samples, startTime](double cpuMs, int vertices) {
        const auto elapsed = ride_.frame().time - startTime;
        if (elapsed >= 1 && elapsed < 11 && viewport_->hasSkyTextures()) {
            samples->cpu.append(cpuMs);
            samples->maxVertices = std::max(samples->maxVertices, vertices);
        }
    });
    connect(viewport_, &RideViewport::renderingFailed, this, [](const QString&) { QCoreApplication::exit(1); });
    QTimer::singleShot(11500, this, [this, reportPath, samples, startDistance] {
        if (samples->cpu.isEmpty() || ride_.frame().distance < startDistance + 150
            || (startDistance < 100 && ride_.frame().collected == 0)) {
            QCoreApplication::exit(1);
            return;
        }
        std::ranges::sort(samples->cpu);
        QFile file(reportPath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QCoreApplication::exit(1);
            return;
        }
        QTextStream out(&file);
        const auto count = samples->cpu.size();
        out << "Adapter: " << viewport_->rendererName() << '\n'
            << "Viewport: " << qRound(viewport_->width() * viewport_->devicePixelRatio()) << 'x'
            << qRound(viewport_->height() * viewport_->devicePixelRatio()) << '\n'
            << "Presented frames in 10 simulation seconds: " << count << '\n'
            << "Submit median/p95 CPU ms: " << samples->cpu[count / 2] << " / "
            << samples->cpu[(count * 95 - 1) / 100] << '\n'
            << "Peak submitted vertices: " << samples->maxVertices << '\n'
            << "Distance: " << startDistance << "–" << ride_.frame().distance << " m; collected: " << ride_.frame().collected
            << "; score: " << static_cast<quint64>(ride_.frame().score) << '\n'
            << "Audio sent to WASAPI: " << (audio_.hasPlayed() ? "yes" : "no") << '\n';
        out.flush();
        QCoreApplication::exit(file.error() == QFileDevice::NoError ? 0 : 1);
    });
}

}
