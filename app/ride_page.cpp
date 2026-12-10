#include "ride_page.hpp"
#include "ride_viewport.hpp"

#include <tubecity/main_view_model.hpp>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTextStream>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace tubecity::ui {
namespace {

constexpr int progressSteps = 2000;
constexpr double maximumRideSpeed = 140.0;
constexpr double announcementLeadSeconds = 12.0;
constexpr double liftDurationMs = 1800;
constexpr int liftDwellMs = 350;

int displayedDistance(double meters)
{
    const int step = meters < 100 ? 5 : 10;
    return static_cast<int>(std::ceil(meters / step)) * step;
}

int secondsAhead(double distance, double speed)
{
    return static_cast<int>(std::ceil(distance / std::max(speed, 28.0)));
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
    , announcementFolder_(defaultAnnouncementFolder())
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);
    setFocusPolicy(Qt::StrongFocus);

    display_ = new QStackedWidget(this);
    auto scene = std::make_shared<SceneRoute>();
    scene->length = static_cast<float>(route_.lengthMeters());
    scene->terminal = static_cast<float>(route_.terminalMeters());
    scene->stop = static_cast<float>(route_.stopMeters());
    scene->laneBranches = route_.laneBranches();
    for (const auto& junction : route_.junctions()) {
        scene->junctions.push_back({static_cast<float>(junction.splitMeters), static_cast<float>(junction.mergeMeters)});
    }
    for (const auto& pill : route_.pills()) {
        scene->pills.push_back({static_cast<float>(pill.distanceMeters), pill.branch, pill.lane,
            static_cast<unsigned>(pill.kind)});
    }
    // The offscreen smoke test exercises the ride controls without creating a DXGI surface.
    if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
        viewportContainer_ = new QWidget(display_);
    } else {
        viewport_ = new RideViewport(std::move(scene));
        viewportContainer_ = QWidget::createWindowContainer(viewport_, display_);
        connect(viewport_, &RideViewport::laneRequested, this, [this](int lane) {
            ride_.selectLane(lane);
            setFocus();
        });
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
    restartButton_ = new QPushButton(tr("Restart"), this);
    connect(restartButton_, &QPushButton::clicked, this, &RidePage::restartRequested);
    practice_ = new QPushButton(tr("Practice"), this);
    practice_->setToolTip(tr("Start a practice run near a junction"));
    connect(practice_, &QPushButton::clicked, this, &RidePage::practiceRequested);
    auto* records = new QPushButton(tr("Records"), this);
    connect(records, &QPushButton::clicked, this, &RidePage::recordsRequested);
    auto* audio = new QPushButton(tr("Audio"), this);
    connect(audio, &QPushButton::clicked, this, &RidePage::audioRequested);
    footer->addWidget(pause_);
    footer->addWidget(restartButton_);
    footer->addWidget(practice_);
    footer->addWidget(records);
    footer->addWidget(audio);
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
    if (ride_.state() == RideViewModel::State::Finished) {
        const auto elapsed = static_cast<double>(liftClock_.elapsed());
        const auto fraction = static_cast<float>(std::clamp(elapsed / liftDurationMs, 0.0, 1.0));
        viewport_->setLiftDepth(terminalLiftDepth * fraction * fraction * (3 - 2 * fraction));
        if (elapsed >= liftDurationMs + liftDwellMs) {
            timer_.stop();
            display_->setCurrentWidget(terminal_);
            restart_->setFocus();
        }
        return;
    }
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

void RidePage::setAnnouncementsEnabled(bool enabled)
{
    announcementsEnabled_ = enabled;
    if (!enabled) {
        audio_.clearAnnouncement();
    }
    updateAudio();
}

QString RidePage::defaultAnnouncementFolder()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
        .filePath(QStringLiteral("announcements"));
}

void RidePage::setAnnouncementFolder(QString folder)
{
    announcementFolder_ = std::move(folder);
}

void RidePage::showMessage(const QString& message)
{
    message_->setText(message);
}

void RidePage::updateAudio()
{
    const auto& frame = ride_.frame();
    const auto& junctions = route_.junctions();
    const int district = std::clamp(static_cast<int>(
        frame.distance / std::max(1.0, route_.lengthMeters() / 4.0)), 0, 3);
    const bool playing = soundEnabled_ && viewport_ && renderError_.isEmpty()
        && ride_.state() == RideViewModel::State::Running;
    const auto junction = frame.junction;
    const auto count = static_cast<quint32>(junctions.size());
    double intersectionOffset = 1000;
    const auto near = [&](double point) {
        const double offset = frame.distance - point;
        if (std::abs(offset) < std::abs(intersectionOffset)) {
            intersectionOffset = offset;
        }
    };
    if (junction < count) {
        near(junctions[junction].splitMeters);
        near(junctions[junction].mergeMeters);
    }
    if (junction > 0 && junction <= count) {
        near(junctions[junction - 1].mergeMeters);
    }
    audio_.update(playing, static_cast<float>(frame.speed), district,
        static_cast<float>(intersectionOffset));
    if (frame.time == 0) {
        announcement_.reset();
        timelyAnnouncements_ = 0;
        return;
    }
    const auto marker = [&](quint32 index) {
        return index < count ? junctions[index].splitMeters : route_.terminalMeters();
    };
    const auto completions = audio_.completedAnnouncements() + audio_.completedRecordings();
    if (announcement_ && !announcement_->deadlineReached) {
        const auto cutoff = std::max(12.0, frame.speed * .4);
        if (marker(announcement_->junction) - frame.distance <= cutoff) {
            timelyAnnouncements_ += completions > announcement_->completedAtStart ? 1u : 0u;
            audio_.clearAnnouncement();
            announcement_->deadlineReached = true;
        }
    }
    const auto next = junction + (junction < count && frame.distance >= junctions[junction].splitMeters ? 1u : 0u);
    if (!playing || !announcementsEnabled_ || (announcement_ && announcement_->junction == next)) {
        return;
    }
    const double distance = marker(next) - frame.distance;
    const auto anticipatedSpeed = std::min(maximumRideSpeed, std::max(frame.speed, frame.targetSpeed * 28) + 14);
    if (distance < std::max(70.0, frame.speed * 3) || distance > anticipatedSpeed * announcementLeadSeconds) {
        return;
    }
    const auto announcement = next < count ? junctionAnnouncement(next)
        : tr("Next stop, the terminal.");
    const auto name = next < count ? QStringLiteral("junction-color-%1.wav").arg(next + 1, 2, 10, QLatin1Char('0'))
        : QStringLiteral("terminal.wav");
    const auto recording = QDir::toNativeSeparators(QDir(announcementFolder_).filePath(name));
    audio_.announce(announcement.toStdWString(), recording.toStdWString());
    announcement_ = Announcement{next, completions};
}

void RidePage::updateFrame()
{
    const auto& frame = ride_.frame();
    updateAudio();
    const QLocale locale;
    RideHud hud;
    hud.status = tr("Throttle %1×   ·   %2 pts ×%3   ·   %4").arg(locale.toString(frame.targetSpeed, 'f', 1),
        locale.toString(static_cast<quint64>(frame.score))).arg(frame.multiplier)
        .arg(formatRideTime(static_cast<quint64>(frame.time * 1000)));
    if (ride_.practiceJunction()) {
        hud.status.prepend(tr("Practice  ·  "));
    }
    const auto district = districtName(std::clamp(static_cast<int>(
        frame.distance / std::max(1.0, route_.lengthMeters() / 4.0)), 0, 3));
    hud.subtitle = district;
    if (route_.stopMeters()) {
        progress_->setValue(std::min(progressSteps,
            static_cast<int>(frame.distance * progressSteps / route_.stopMeters())));
    }

    using State = RideViewModel::State;
    const auto state = ride_.state();
    int nextBranch = frame.branch;
    double splitAhead = 0;
    double mergeAhead = 0;
    const auto junctionCount = static_cast<quint32>(route_.junctions().size());
    if (frame.junction < junctionCount) {
        const auto& junction = route_.junctions()[frame.junction];
        if (frame.distance >= junction.splitMeters) {
            hud.title = destinationName(destinationAt(frame.junction, frame.branch));
            hud.subtitle = tr("%1 · Junction %2/%3 · Rejoin in %4 m").arg(district).arg(frame.junction + 1)
                .arg(junctionCount).arg(locale.toString(displayedDistance(junction.mergeMeters - frame.distance)));
            if (frame.junction + 1 < junctionCount) {
                const auto meters = route_.junctions()[frame.junction + 1].splitMeters - frame.distance;
                hud.detail = tr("Next junction in ~%1 s").arg(secondsAhead(meters, frame.speed));
            }
        } else {
            const auto toSplit = junction.splitMeters - frame.distance;
            nextBranch = route_.laneBranches()[frame.lane];
            splitAhead = junction.splitMeters;
            mergeAhead = junction.mergeMeters;
            hud.title = tr("Track leads to %1").arg(destinationName(destinationAt(frame.junction, nextBranch)));
            hud.subtitle = tr("%1 · Junction %2/%3 · %4 m · ~%5 s").arg(district).arg(frame.junction + 1)
                .arg(junctionCount).arg(locale.toString(displayedDistance(toSplit))).arg(secondsAhead(toSplit, frame.speed));
            if (toSplit <= laneTintApproach || state == State::Ready) {
                hud.choiceJunction = static_cast<int>(frame.junction);
            }
        }
    } else if (frame.distance >= route_.terminalMeters()) {
        hud.title = tr("Terminal");
        hud.subtitle = state == State::Finished ? tr("Lowering to the platform") : tr("Arriving at the lift");
    } else {
        hud.title = tr("Track leads to %1").arg(destinationName(Destination::Terminal));
        hud.subtitle = tr("%1 · Terminal in %2 m").arg(district,
            locale.toString(displayedDistance(route_.terminalMeters() - frame.distance)));
    }

    if (frame.collected < previousPills_ || frame.time == 0) {
        previousPills_ = 0;
        pillMessageUntil_ = 0;
    }
    if (frame.collected > previousPills_) {
        previousPills_ = frame.collected;
        pillMessageUntil_ = frame.time + 2.2;
    }
    if (state == State::Ready || state == State::Paused) {
        hud.prompt = state == State::Ready ? tr("Press Space or Up Arrow to start") : tr("Paused · Space or Up Arrow to resume");
        hud.controls = tr("Up / Down to change speed · Numbers or click to steer");
    } else if (state == State::Running) {
        if (frame.time < pillMessageUntil_) {
            hud.pickup = tr("Red ⊕ collected · Points ×%1").arg(frame.multiplier);
        } else {
            const auto& pills = route_.pills();
            const auto first = std::upper_bound(pills.begin(), pills.end(), frame.distance,
                [](double meters, const auto& pill) { return meters < pill.distanceMeters; });
            const auto next = std::find_if(first, pills.end(), [&](const auto& pill) {
                if (!frame.pillAvailable(static_cast<quint32>(pill.kind))) {
                    return false;
                }
                if (splitAhead > 0 && pill.distanceMeters >= splitAhead) {
                    return pill.distanceMeters < mergeAhead && pill.branch == nextBranch;
                }
                return pill.branch == frame.branch;
            });
            if (next != pills.end() && next->distanceMeters - frame.distance <= pillGuideLead + 15) {
                hud.pickup = tr("Red ⊕ · Lane %1 · %2 m")
                    .arg(laneKeys[next->lane]).arg(displayedDistance(next->distanceMeters - frame.distance));
            }
        }
    }
    const auto practice = ride_.practiceJunction();
    const auto next = practice ? std::max(*practice + 1, frame.junction) : frame.junction;
    practice_->setEnabled(renderError_.isEmpty() && (state == State::Finished || (next < junctionCount
        && (frame.distance < route_.junctions()[next].splitMeters || next + 1 < junctionCount))));
    if (viewport_) {
        viewport_->setFrame(frame, std::move(hud));
    }
}

void RidePage::updateState()
{
    using State = RideViewModel::State;
    const auto state = ride_.state();
    if (!renderError_.isEmpty()) {
        updateAudio();
        timer_.stop();
        viewportContainer_->hide();
        pause_->setEnabled(false);
        restartButton_->setEnabled(false);
        practice_->setEnabled(false);
        message_->setText(renderError_);
        return;
    }
    pause_->setEnabled(state == State::Running || state == State::Paused);
    pause_->setText(state == State::Paused ? tr("Resume") : tr("Pause"));
    restartButton_->setText(ride_.practiceJunction() ? tr("Full ride") : tr("Restart"));
    restartButton_->setEnabled(ride_.practiceJunction() || state == State::Running
        || state == State::Paused || state == State::Failed);
    practice_->setText(ride_.practiceJunction() && state != State::Finished ? tr("Next junction") : tr("Practice"));
    if (state == State::Running) {
        display_->setCurrentWidget(viewportContainer_);
        setFocus();
        clock_.restart();
        tickNumerator_ = 0;
        timer_.start();
    } else {
        timer_.stop();
    }
    if (state == State::Ready) {
        message_->clear();
        if (viewport_) {
            viewport_->setLiftDepth(0);
        }
        display_->setCurrentWidget(viewportContainer_);
        setFocus();
    } else if (state == State::Failed) {
        message_->setText(tr("The ride could not continue. Choose Restart to try again."));
    } else if (state == State::Finished) {
        const auto& frame = ride_.frame();
        const auto changes = ride_.newRecords();
        finalScore_->setText((ride_.practiceJunction() ? tr("Practice score %1%2") : tr("Final score %1%2"))
            .arg(QLocale().toString(static_cast<quint64>(frame.score)), changes.score ? tr(" · New highest score") : QString{}));
        finalTime_->setText(tr("Final time %1%2").arg(formatRideTime(static_cast<quint64>(std::llround(frame.time * 1000)), true),
            changes.time ? tr(" · New fastest time") : QString{}));
        if (viewport_) {
            liftClock_.start();
            timer_.start();
        } else {
            display_->setCurrentWidget(terminal_);
            restart_->setFocus();
        }
    }
    updateFrame();
}

void RidePage::startRenderCheck(const QString& reportPath, int sampleMs)
{
    if (!viewport_) {
        QCoreApplication::exit(1);
        return;
    }
    struct Samples {
        QList<double> cpu;
        int maxVertices = 0;
        int liftFrames = 0;
        float deepest = 0;
    };
    const double startTime = ride_.frame().time;
    const double startDistance = ride_.frame().distance;
    const double startSpeed = ride_.frame().speed;
    auto samples = std::make_shared<Samples>();
    connect(viewport_, &RideViewport::framePresented, this, [this, samples, startTime](double cpuMs, int vertices) {
        const auto elapsed = ride_.frame().time - startTime;
        if (viewport_->liftDepth() > 0) {
            ++samples->liftFrames;
            samples->deepest = std::max(samples->deepest, viewport_->liftDepth());
        }
        if (elapsed >= 1 && elapsed < 11 && viewport_->hasSkyTextures()) {
            samples->cpu.append(cpuMs);
            samples->maxVertices = std::max(samples->maxVertices, vertices);
        }
    });
    connect(viewport_, &RideViewport::renderingFailed, this, [](const QString&) { QCoreApplication::exit(1); });
    QTimer::singleShot(sampleMs, this, [this, reportPath, samples, startDistance, startSpeed] {
        if (samples->cpu.isEmpty() || ride_.frame().distance < startDistance + 150) {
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
        const auto pixels = viewport_->renderingSize();
        out << "Adapter: " << viewport_->rendererName() << '\n'
            << "Render buffer: " << pixels.width() << 'x' << pixels.height() << '\n'
            << "Presented frames in 10 simulation seconds: " << count << '\n'
            << "Submit median/p95 CPU ms: " << samples->cpu[count / 2] << " / "
            << samples->cpu[(count * 95 - 1) / 100] << '\n'
            << "Peak submitted vertices: " << samples->maxVertices << '\n'
            << "Distance: " << startDistance << "–" << ride_.frame().distance << " m; collected: " << ride_.frame().collected
            << "; score: " << static_cast<quint64>(ride_.frame().score) << '\n'
            << "Audio sent to WASAPI: " << (audio_.hasPlayed() ? "yes" : "no") << '\n';
        out << "Starting speed: " << startSpeed / 28.0 << "x\n"
            << "Intersection audio mixed: " << (audio_.hasPlayedIntersection() ? "yes" : "no") << '\n'
            << "Synthesized announcements completed: " << audio_.completedAnnouncements() << '\n'
            << "Recorded announcements completed: " << audio_.completedRecordings() << '\n'
            << "Announcements finished before cutoff: " << timelyAnnouncements_ << '\n'
            << "Rendered lift frames: " << samples->liftFrames << "\nLift descent: " << samples->deepest << " m\n";
        out.flush();
        QCoreApplication::exit(file.error() == QFileDevice::NoError ? 0 : 1);
    });
}

}
