#include "main_window.hpp"
#include "course_theme.hpp"
#include "ride_page.hpp"
#include "ride_viewport.hpp"

#include <tubecity/main_view_model.hpp>

#include <titania/application.hpp>
#include <titania/settings.hpp>

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFutureWatcher>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QScreen>
#include <QUrl>
#include <QVBoxLayout>
#include <QWindow>

#include <algorithm>

namespace {

const QString geometryKey = QStringLiteral("window/geometry");
const QString soundKey = QStringLiteral("ride/sound");
const QString announcementsKey = QStringLiteral("ride/announcements");

int keypadDigit(int key)
{
    if (key >= Qt::Key_1 && key <= Qt::Key_9) {
        return key - Qt::Key_0;
    }
    switch (key) {
    case Qt::Key_End: return 1;
    case Qt::Key_Down: return 2;
    case Qt::Key_PageDown: return 3;
    case Qt::Key_Left: return 4;
    case Qt::Key_Right: return 6;
    case Qt::Key_Home: return 7;
    case Qt::Key_Up: return 8;
    case Qt::Key_PageUp: return 9;
    default: return 0;
    }
}

}

tubecity::ui::MainWindow::MainWindow(MainViewModel& viewModel, RideViewModel::Storage storage, QWidget* parent)
    : QMainWindow(parent)
    , viewModel_(viewModel)
    , ride_(storage, this)
{
    setWindowTitle(titania::identity().name);
    setMinimumSize(800, 500);

    ridePage_ = new RidePage(viewModel_, ride_, this);
    setCentralWidget(ridePage_);
    connect(ridePage_, &RidePage::audioRequested, this, &MainWindow::showAudio);
    connect(ridePage_, &RidePage::recordsRequested, this, &MainWindow::showRecords);
    connect(ridePage_, &RidePage::restartRequested, this, &MainWindow::restartRide);
    connect(ridePage_, &RidePage::practiceRequested, this, &MainWindow::startPractice);
    connect(&ride_, &RideViewModel::recordWriteFailed, this, [this] {
        ridePage_->showMessage(tr("Tube City could not save the ride records."));
    });
    qApp->installEventFilter(this);
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive && !renderCheck_) {
            ride_.pause();
        }
    });
    restoreLayout();
    ride_.start();
}

void tubecity::ui::MainWindow::startPractice()
{
    const auto& junctions = viewModel_.junctions();
    const auto& frame = ride_.frame();
    const auto count = static_cast<quint32>(junctions.size());
    if (!ridePage_->canRender() || count == 0) {
        return;
    }

    const auto current = ride_.practiceJunction();
    auto next = current ? std::max(*current + 1, frame.junction) : frame.junction;
    if (next < count && frame.distance >= junctions[next].splitMeters) {
        ++next;
    }
    if (next >= count) {
        if (ride_.state() != RideViewModel::State::Finished) {
            return;
        }
        next = 0;
    }

    const bool live = ride_.state() == RideViewModel::State::Running;
    if (!current && frame.time > 0 && (live || ride_.state() == RideViewModel::State::Paused)) {
        ride_.pause();
        if (!confirm(tr("Start practice?"), tr("Starting practice ends the current ride."), tr("Start practice"))) {
            if (live) {
                ride_.resume();
            }
            return;
        }
    }
    ride_.startPractice(next);
}

bool tubecity::ui::MainWindow::confirm(const QString& title, const QString& message, const QString& action)
{
    QMessageBox question(QMessageBox::Question, title, message, QMessageBox::NoButton, this);
    auto* accept = question.addButton(action, QMessageBox::AcceptRole);
    question.setDefaultButton(question.addButton(QMessageBox::Cancel));
    question.exec();
    return question.clickedButton() == accept;
}

void tubecity::ui::MainWindow::restartRide()
{
    if (!ridePage_->canRender()) {
        return;
    }
    const auto state = ride_.state();
    if (ride_.practiceJunction() || state == RideViewModel::State::Finished || state == RideViewModel::State::Failed) {
        ride_.start();
        return;
    }
    const bool live = state == RideViewModel::State::Running;
    ride_.pause();
    if (confirm(tr("Restart this ride?"), tr("Restarting discards the current score and time."), tr("Restart ride"))) {
        ride_.start();
    } else if (live) {
        ride_.resume();
    }
}

void tubecity::ui::MainWindow::showAudio()
{
    ride_.pause();
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Ride audio"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* sound = new QCheckBox(tr("Ride sound"), &dialog);
    auto* announcements = new QCheckBox(tr("Junction announcements"), &dialog);
    sound->setChecked(soundEnabled_);
    announcements->setChecked(announcementsEnabled_);
    announcements->setEnabled(soundEnabled_);
    layout->addWidget(sound);
    layout->addWidget(announcements);
    connect(sound, &QCheckBox::toggled, &dialog, [this, announcements](bool enabled) {
        soundEnabled_ = enabled;
        ridePage_->setSoundEnabled(enabled);
        announcements->setEnabled(enabled);
        titania::writeSettings({{soundKey, enabled}});
    });
    connect(announcements, &QCheckBox::toggled, &dialog, [this](bool enabled) {
        announcementsEnabled_ = enabled;
        ridePage_->setAnnouncementsEnabled(enabled);
        titania::writeSettings({{announcementsKey, enabled}});
    });
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto* open = buttons->addButton(tr("Open recordings folder"), QDialogButtonBox::ActionRole);
    connect(open, &QPushButton::clicked, &dialog, [this] {
        const auto folder = RidePage::defaultAnnouncementFolder();
        if (!QDir().mkpath(folder) || !QDesktopServices::openUrl(QUrl::fromLocalFile(folder))) {
            ridePage_->showMessage(tr("Could not open the announcement recordings folder."));
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
    ridePage_->setFocus();
}

void tubecity::ui::MainWindow::showRecords()
{
    ride_.pause();
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Ride records"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* records = new QLabel(&dialog);
    records->setTextFormat(Qt::PlainText);
    records->setWordWrap(true);
    layout->addWidget(records);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    const auto refresh = [this, records] {
        const auto line = [this](const RideRecords& entry) {
            return entry.fastestMs ? tr("Highest score %1 · Fastest time %2")
                .arg(QLocale().toString(entry.highestScore), formatRideTime(entry.fastestMs, true))
                : tr("Complete a full ride to set a score and time.");
        };
        const QString labels[]{tr("Earlier 32.96 km layout"), tr("Re-spaced 32.96 km layout"),
            tr("Earlier 49.44 km layout"), tr("49.44 km layout before the straightaway greens"),
            tr("49.44 km layout with 3× speed and 32× points caps"),
            tr("49.44 km layout with speed pills and a 4× cap")};
        QString text = line(ride_.records());
        const auto& previous = ride_.previousRecords();
        for (std::size_t index = 0; index < previous.size(); ++index) {
            if (previous[index].fastestMs) {
                text += QStringLiteral("\n\n%1\n%2").arg(labels[index], line(previous[index]));
            }
        }
        records->setText(text);
    };
    connect(&ride_, &RideViewModel::recordsChanged, &dialog, refresh);
    refresh();
    dialog.resize(370, dialog.sizeHint().height());
    dialog.exec();
    ridePage_->setFocus();
}

void tubecity::ui::MainWindow::startRenderCheck(const QString& reportPath, int district)
{
    renderCheck_ = true;
    const bool audio = qEnvironmentVariableIntValue("TUBECITY_CHECK_AUDIO") != 0;
    const bool fastJunctionSample = !reportPath.isEmpty() && district < 4
        && qEnvironmentVariableIntValue("TUBECITY_CHECK_FAST_JUNCTION") != 0;
    const bool fastDepartureSample = !reportPath.isEmpty() && district == 0
        && qEnvironmentVariableIntValue("TUBECITY_CHECK_FAST_DEPARTURE") != 0;
    const bool junctionSample = district < 4 && qEnvironmentVariableIntValue("TUBECITY_CHECK_JUNCTION") != 0;
    const bool terminalSample = district == 4 && !reportPath.isEmpty();
    if (junctionSample) {
        const auto testRecordings = qEnvironmentVariable("TUBECITY_CHECK_RECORDINGS");
        if (!testRecordings.isEmpty()) {
            ridePage_->setAnnouncementFolder(testRecordings);
        }
    }
    ridePage_->setSoundEnabled(audio && !junctionSample && !fastJunctionSample);
    if (fastJunctionSample || fastDepartureSample) {
        ride_.enableCoursePilot();
    } else if (junctionSample) {
        ride_.startPractice(static_cast<quint32>(district * 6));
    }
    ride_.resume();
    if (fastJunctionSample || junctionSample || district > 0 || reportPath.isEmpty()) {
        const double target = fastJunctionSample ? viewModel_.junctions()[std::max(5, district * 6)].splitMeters - 1690
            : junctionSample ? viewModel_.junctions()[district * 6].splitMeters - 241
            : terminalSample ? viewModel_.terminalMeters() - 140
            : district == 4 ? viewModel_.terminalMeters() + 9
            : (district == 0 ? 68.0 : (viewModel_.lengthMeters() / 4.0) * district + 177);
        while (ride_.state() == RideViewModel::State::Running && ride_.frame().distance < target) {
            ride_.advance(fastJunctionSample || junctionSample ? 6 : 120);
        }
    }
    ridePage_->setSoundEnabled(audio);
    if (reportPath.isEmpty()) {
        setWindowTitle(tr("Tube City - %1").arg(district == 4 ? tr("Terminal") : districtName(district)));
        ride_.pause();
    } else {
        ridePage_->startRenderCheck(reportPath, fastJunctionSample ? 14000 : terminalSample ? 15400 : 11500);
    }
}

void tubecity::ui::MainWindow::startPlaythrough(const QString& reportPath)
{
    renderCheck_ = true;
    ridePage_->setSoundEnabled(false);
    setWindowTitle(tr("Tube City - Full route playthrough"));
    if (!ridePage_->canRender()) {
        QCoreApplication::exit(1);
        return;
    }
    connect(&ride_, &RideViewModel::stateChanged, this, [this, reportPath] {
        if (ride_.state() == RideViewModel::State::Finished || ride_.state() == RideViewModel::State::Failed
            || !ridePage_->canRender()) {
            QFile file(reportPath);
            const auto report = ride_.playthroughReport().toUtf8();
            const bool written = file.open(QIODevice::WriteOnly | QIODevice::Text)
                && file.write(report) == report.size() && file.flush();
            QCoreApplication::exit(written && ride_.playthroughPassed() ? 0 : 1);
        }
    });
    ride_.enableCoursePilot();
    ride_.resume();
}

bool tubecity::ui::MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress
        && event->type() != QEvent::KeyRelease) {
        return QMainWindow::eventFilter(watched, event);
    }
    if (const auto* widget = qobject_cast<QWidget*>(watched)) {
        if (widget->window() != this) {
            return QMainWindow::eventFilter(watched, event);
        }
    } else {
        const auto* window = qobject_cast<QWindow*>(watched);
        if (!window || !windowHandle() || (window != windowHandle() && !windowHandle()->isAncestorOf(window, QWindow::ExcludeTransients))) {
            return QMainWindow::eventFilter(watched, event);
        }
    }
    auto* key = static_cast<QKeyEvent*>(event);
    if (key->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) {
        return QMainWindow::eventFilter(watched, event);
    }
    const bool keypad = key->modifiers().testFlag(Qt::KeypadModifier);
    if (keypad || (key->key() >= Qt::Key_1 && key->key() <= Qt::Key_9)) {
        const auto lane = std::ranges::find(laneKeys, keypadDigit(key->key()));
        if (lane == laneKeys.end()) {
            return QMainWindow::eventFilter(watched, event);
        }
        if (event->type() == QEvent::KeyPress && !key->isAutoRepeat()) {
            ride_.selectLane(static_cast<int>(lane - laneKeys.begin()));
            ridePage_->setFocus();
        }
        key->accept();
        return true;
    }
    if (key->key() == Qt::Key_Space && qobject_cast<QPushButton*>(watched)) {
        return QMainWindow::eventFilter(watched, event);
    }
    switch (key->key()) {
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Space:
    case Qt::Key_F11:
    case Qt::Key_Up:
    case Qt::Key_Down:
        break;
    default:
        return QMainWindow::eventFilter(watched, event);
    }
    const bool throttle = key->key() == Qt::Key_Up || key->key() == Qt::Key_Down;
    if (event->type() == QEvent::KeyPress && (!key->isAutoRepeat() || throttle)) {
        if (key->key() == Qt::Key_F11) {
            setFullScreen(!isFullScreen());
        } else if (key->key() == Qt::Key_Space) {
            ridePage_->togglePause();
        } else if (throttle) {
            if (ridePage_->canRender()) {
                if (ride_.state() == RideViewModel::State::Running) {
                    ride_.adjustSpeed(key->key() == Qt::Key_Up ? 1 : -1);
                } else if (key->key() == Qt::Key_Up && !key->isAutoRepeat()) {
                    ride_.resume();
                }
            }
        } else {
            ridePage_->roll(key->key() == Qt::Key_Left ? -1 : 1);
        }
    }
    key->accept();
    return true;
}

void tubecity::ui::MainWindow::restoreLayout()
{
    resize(1280, 800);
    if (const QScreen* screen = QApplication::primaryScreen()) {
        move(screen->availableGeometry().center() - rect().center());
    }

    auto* watcher = new QFutureWatcher<QVariantMap>(this);
    connect(watcher, &QFutureWatcher<QVariantMap>::finished, this, [this, watcher] {
        const auto saved = watcher->result();
        const auto geometry = saved.value(geometryKey).toByteArray();
        if (!closing_ && !isFullScreen() && !geometry.isEmpty()) {
            restoreGeometry(geometry);
        }
        if (!renderCheck_) {
            soundEnabled_ = saved.value(soundKey, true).toBool();
            announcementsEnabled_ = saved.value(announcementsKey, true).toBool();
            ridePage_->setSoundEnabled(soundEnabled_);
            ridePage_->setAnnouncementsEnabled(announcementsEnabled_);
        }
        watcher->deleteLater();
    });
    watcher->setFuture(titania::readSettings({{geometryKey, QByteArray{}}, {soundKey, true}, {announcementsKey, true}}));
}

void tubecity::ui::MainWindow::setFullScreen(bool enabled)
{
    if (enabled) {
        windowedGeometry_ = saveGeometry();
        showFullScreen();
    } else {
        showNormal();
        restoreGeometry(windowedGeometry_);
    }
}

void tubecity::ui::MainWindow::closeEvent(QCloseEvent* event)
{
    if (layoutSaved_) {
        QMainWindow::closeEvent(event);
        return;
    }
    event->ignore();
    if (closing_ || waitingForRecords_) {
        return;
    }
    ride_.pause();
    if (ride_.hasPendingRecordWrite()) {
        waitingForRecords_ = true;
        connect(&ride_, &RideViewModel::recordWritesFinished, this, [this] {
            waitingForRecords_ = false;
            close();
        }, Qt::SingleShotConnection);
        return;
    }
    closing_ = true;
    auto* watcher = new QFutureWatcher<QSettings::Status>(this);
    connect(watcher, &QFutureWatcher<QSettings::Status>::finished, this, [this, watcher] {
        watcher->deleteLater();
        layoutSaved_ = true;
        close();
    });
    watcher->setFuture(titania::writeSettings({
        {geometryKey, isFullScreen() ? windowedGeometry_ : saveGeometry()},
    }));
}

bool tubecity::ui::MainWindow::smokeTest()
{
    if (centralWidget() != ridePage_ || findChild<QMenuBar*>() || ride_.state() != RideViewModel::State::Ready
        || ride_.frame().time != 0 || ride_.frame().distance != 36) {
        return false;
    }
    const double startDistance = ride_.frame().distance;
    const auto press = [this](int key, Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
        QKeyEvent event(QEvent::KeyPress, key, modifiers);
        QApplication::sendEvent(ridePage_, &event);
    };
    press(Qt::Key_4);
    ride_.advance(30);
    if (ride_.frame().time != 0 || ride_.frame().distance != startDistance || ride_.frame().lane != 6) {
        return false;
    }
    press(Qt::Key_Home, Qt::KeypadModifier);
    if (ride_.frame().lane != 5 || ride_.state() != RideViewModel::State::Ready) {
        return false;
    }
    press(Qt::Key_2, Qt::KeypadModifier);
    if (auto* viewport = ridePage_->viewport()) {
        const auto nextFrame = [] {
            QEventLoop events;
            QTimer::singleShot(110, &events, &QEventLoop::quit);
            events.exec(QEventLoop::ExcludeUserInputEvents);
        };
        const auto click = [viewport](QPointF point) {
            QMouseEvent event(QEvent::MouseButtonPress, point, viewport->mapToGlobal(point),
                Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(viewport, &event);
        };
        nextFrame();
        const auto before = viewport->renderedLaneLabels();
        if (!before || (*before)[0].y() <= viewport->height() * .5) {
            return false;
        }
        click((*before)[4]);
        if (ride_.frame().lane != 4) {
            return false;
        }
        nextFrame();
        const auto after = viewport->renderedLaneLabels();
        if (!after || (*after)[4].y() <= viewport->height() * .5 || (*after)[0].y() >= viewport->height() * .5) {
            return false;
        }
        const auto floor = (*after)[4];
        const auto ceiling = (*after)[0];
        // Move beyond the badge's hit radius, along the visible lane toward the vanishing point.
        click(ceiling + (floor - ceiling) * .13);
        if (ride_.frame().lane != 0) {
            return false;
        }
    }
    press(Qt::Key_Up);
    if (ride_.frame().lane != 0 || ride_.state() != RideViewModel::State::Running) {
        return false;
    }
    press(Qt::Key_Up);
    if (ride_.frame().targetSpeed != 1.5) {
        return false;
    }
    press(Qt::Key_Down);
    if (ride_.frame().targetSpeed != 1.0) {
        return false;
    }
    for (int step = 0; step < 9; ++step) {
        press(Qt::Key_Up);
    }
    if (ride_.frame().targetSpeed != 5.0) {
        return false;
    }
    press(Qt::Key_Down);
    if (ride_.frame().targetSpeed != 4.5) {
        return false;
    }
    press(Qt::Key_Right);
    ride_.advance(30);
    if (ride_.frame().lane != 1) {
        return false;
    }
    press(Qt::Key_Space);
    if (ride_.state() != RideViewModel::State::Paused) {
        return false;
    }
    press(Qt::Key_Space);
    if (ride_.state() != RideViewModel::State::Running) {
        return false;
    }
    ride_.start();
    startPractice();
    return ride_.state() == RideViewModel::State::Ready
        && ride_.practiceJunction() == 0u && ride_.frame().distance == 510 && ride_.frame().time == 0;
}
