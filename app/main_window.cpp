#include "main_window.hpp"
#include "ride_page.hpp"
#include "route_preview.hpp"

#include <tubecity/main_view_model.hpp>

#include <titania/application.hpp>
#include <titania/icons.hpp>
#include <titania/settings.hpp>
#include <titania/settings_window.hpp>

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

namespace {

const QString geometryKey = QStringLiteral("window/geometry");
const QString soundKey = QStringLiteral("ride/sound");

}

tubecity::ui::MainWindow::MainWindow(MainViewModel& viewModel, RideViewModel::Storage storage, QWidget* parent)
    : QMainWindow(parent)
    , viewModel_(viewModel)
    , ride_(storage, this)
{
    setWindowTitle(titania::identity().name);
    setMinimumSize(800, 500);

    buildMenus();
    buildPreview();
    qApp->installEventFilter(this);
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state != Qt::ApplicationActive && !renderCheck_) {
            holdingTwo_ = false;
            holdingThree_ = false;
            ride_.pause();
        }
    });
    connect(&ride_, &RideViewModel::recordWriteFailed, this, [this] {
        statusBar()->showMessage(tr("Tube City could not save the ride records."));
    });
    statusBar()->showMessage(viewModel_.status());
    connect(&viewModel_, &MainViewModel::statusChanged, this, [this] {
        statusBar()->showMessage(viewModel_.status());
    });
    restoreLayout();
}

void tubecity::ui::MainWindow::buildMenus()
{
    QMenu* file = menuBar()->addMenu(tr("&File"));
    QAction* settings = file->addAction(titania::fluentIcon(titania::glyph::settings), tr("&Settings"));
    settings->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Comma));
    connect(settings, &QAction::triggered, this, &MainWindow::showSettings);
    file->addSeparator();
    QAction* exit = file->addAction(tr("E&xit"));
    connect(exit, &QAction::triggered, this, &QWidget::close);

    QMenu* view = menuBar()->addMenu(tr("&View"));
    QAction* fullScreen = view->addAction(tr("&Full screen"));
    fullScreen->setCheckable(true);
    fullScreen->setShortcut(QKeySequence(Qt::Key_F11));
    connect(fullScreen, &QAction::toggled, this, &MainWindow::setFullScreen);
    rideSound_ = view->addAction(tr("Ride sound"));
    rideSound_->setCheckable(true);
    rideSound_->setChecked(true);
    connect(rideSound_, &QAction::toggled, this, [this](bool enabled) {
        ridePage_->setSoundEnabled(enabled);
        titania::writeSettings({{soundKey, enabled}});
    });

    QMenu* route = menuBar()->addMenu(tr("&Route"));
    startRide_ = route->addAction(tr("&Start ride"), this, &MainWindow::startRide);
    pauseRide_ = route->addAction(tr("&Pause ride"), this, [this] {
        if (ride_.state() == RideViewModel::State::Paused) {
            startRide();
        } else {
            ride_.pause();
        }
    });
    pauseRide_->setEnabled(false);
    restartRide_ = route->addAction(tr("Restart ride…"), this, &MainWindow::restartRide);
    restartRide_->setEnabled(false);
    route->addSeparator();
    rollLeft_ = route->addAction(tr("Roll left"));
    rollLeft_->setShortcut(QKeySequence(Qt::Key_Left));
    rollLeft_->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(rollLeft_, &QAction::triggered, this, [this] { roll(-1); });
    rollRight_ = route->addAction(tr("Roll right"));
    rollRight_->setShortcut(QKeySequence(Qt::Key_Right));
    rollRight_->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(rollRight_, &QAction::triggered, this, [this] { roll(1); });
    rollLeft_->setEnabled(viewModel_.laneCount() > 0);
    rollRight_->setEnabled(viewModel_.laneCount() > 0);

    QMenu* help = menuBar()->addMenu(tr("&Help"));
    QAction* about = help->addAction(tr("&About %1").arg(titania::identity().name));
    connect(about, &QAction::triggered, this, [this] { titania::showAbout(this); });
}

void tubecity::ui::MainWindow::buildPreview()
{
    pages_ = new QTabWidget(this);
    setCentralWidget(pages_);
    mapPage_ = new QWidget(pages_);
    auto* mapPage = mapPage_;
    auto* mapLayout = new QVBoxLayout(mapPage);
    mapLayout->setContentsMargins(12, 12, 12, 12);
    mapLayout->setSpacing(8);
    const QLocale locale;
    auto* summary = new QLabel(tr("%1 km · %2 junctions · %3 pills")
        .arg(locale.toString(viewModel_.lengthMeters() / 1000.0, 'f', 2))
        .arg(viewModel_.junctions().size()).arg(viewModel_.pills().size()), mapPage);
    auto* mapHeader = new QHBoxLayout;
    mapHeader->addWidget(summary);
    mapHeader->addStretch();
    auto* records = new QLabel(mapPage);
    mapHeader->addWidget(records);
    auto* previousRecords = new QLabel(mapPage);
    const auto showRecords = [this, records, previousRecords] {
        const auto& times = ride_.records();
        const QString missing = QStringLiteral("—");
        records->setText(tr("Highest score %1   ·   Fastest time %2")
            .arg(times.fastestMs ? QLocale().toString(times.highestScore) : missing,
                times.fastestMs ? formatRideTime(times.fastestMs, true) : missing));
        const auto& previous = ride_.previousRecords();
        const QString labels[]{tr("Earlier 32.96 km layout"), tr("Re-spaced 32.96 km layout")};
        QStringList results;
        for (std::size_t index = 0; index < previous.size(); ++index) {
            if (previous[index].fastestMs) {
                results.append(tr("%1 · Highest score %2 · Fastest time %3").arg(labels[index],
                    QLocale().toString(previous[index].highestScore), formatRideTime(previous[index].fastestMs, true)));
            }
        }
        previousRecords->setText(results.join(QLatin1Char('\n')));
        previousRecords->setVisible(!results.isEmpty());
    };
    showRecords();
    connect(&ride_, &RideViewModel::recordsChanged, this, showRecords);
    auto* start = new QPushButton(tr("Start ride"), mapPage);
    start->setEnabled(viewModel_.laneCount() > 0);
    startRide_->setEnabled(start->isEnabled());
    connect(start, &QPushButton::clicked, startRide_, &QAction::trigger);
    mapHeader->addWidget(start);
    mapLayout->addLayout(mapHeader);
    mapLayout->addWidget(previousRecords);

    auto* legend = new QLabel(tr("Green +  Speed +50%     Blue −  Speed −50%     Purple ↺  Speed to 1×     Red ×  Double points rate"), mapPage);
    legend->setWordWrap(true);
    mapLayout->addWidget(legend);
    auto* scroll = new QScrollArea(mapPage);
    scroll->setWidget(new RouteMap(viewModel_, scroll));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setAccessibleName(tr("Scrollable route map"));
    mapLayout->addWidget(scroll, 1);
    pages_->addTab(mapPage, tr("Route map"));

    lanePage_ = new QWidget(pages_);
    auto* content = lanePage_;
    pages_->addTab(content, tr("Lane preview"));
    content->setFocusPolicy(Qt::StrongFocus);
    content->addActions({rollLeft_, rollRight_});
    connect(pages_, &QTabWidget::currentChanged, this, [this] {
        if (pages_->currentWidget() != ridePage_) {
            holdingTwo_ = false;
            holdingThree_ = false;
            ride_.pause();
        } else {
            ridePage_->setFocus();
        }
        if (pages_->currentWidget() == lanePage_) {
            lanePage_->setFocus();
        }
    });
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    auto* heading = new QHBoxLayout;
    auto* title = new QLabel(tr("Tube lanes"), content);
    QFont titleFont = title->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.25);
    titleFont.setWeight(QFont::DemiBold);
    title->setFont(titleFont);
    heading->addWidget(title);
    heading->addStretch();

    laneLabel_ = new QLabel(content);
    heading->addWidget(laneLabel_);
    layout->addLayout(heading);
    const auto updateLaneLabel = [this] {
        if (viewModel_.laneCount() > 0) {
            laneLabel_->setText(tr("Lane %1 of %2").arg(viewModel_.lane() + 1).arg(viewModel_.laneCount()));
        }
    };
    updateLaneLabel();
    connect(&viewModel_, &MainViewModel::laneChanged, this, updateLaneLabel);
    layout->addWidget(new RoutePreview(viewModel_, content), 1);

    auto* controls = new QHBoxLayout;
    controls->setSpacing(8);
    controls->addStretch();
    for (auto* action : {rollLeft_, rollRight_}) {
        auto* button = new QToolButton(content);
        button->setDefaultAction(action);
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        controls->addWidget(button);
    }
    controls->addStretch();
    layout->addLayout(controls);

    auto* tally = new QLabel(content);
    const auto updateTally = [this, tally] {
        const QLocale locale;
        tally->setText(tr("Speed %1×   ·   Pill multiplier %2×   ·   %3 points per metre")
            .arg(locale.toString(viewModel_.speed(), 'f', 1))
            .arg(viewModel_.pointsMultiplier())
            .arg(locale.toString(viewModel_.pointsPerMeter(), 'f', 2)));
    };
    updateTally();
    connect(&viewModel_, &MainViewModel::tallyChanged, this, updateTally);
    layout->addWidget(tally);

    using Pill = MainViewModel::PillKind;
    const std::pair<Pill, QString> samples[]{
        {Pill::Faster, tr("Green +50%")},
        {Pill::Slower, tr("Blue −50%")},
        {Pill::Reset, tr("Purple to 1×")},
        {Pill::Points, tr("Red double points")},
    };
    auto* pillButtons = new QHBoxLayout;
    pillButtons->addWidget(new QLabel(tr("Try a pill"), content));
    for (const auto& [kind, label] : samples) {
        auto* button = new QPushButton(label, content);
        connect(button, &QPushButton::clicked, this, [this, kind] { viewModel_.tryPill(kind); });
        pillButtons->addWidget(button);
    }
    pillButtons->addStretch();
    auto* reset = new QPushButton(tr("Reset preview"), content);
    connect(reset, &QPushButton::clicked, &viewModel_, &MainViewModel::resetTally);
    pillButtons->addWidget(reset);
    layout->addLayout(pillButtons);

    ridePage_ = new RidePage(viewModel_, ride_, pages_);
    const int rideIndex = pages_->addTab(ridePage_, tr("Ride"));
    pages_->setTabEnabled(rideIndex, false);
    connect(ridePage_, &RidePage::mapRequested, this, [this] { pages_->setCurrentWidget(mapPage_); });
    connect(&ride_, &RideViewModel::stateChanged, this, [this, start] {
        using State = RideViewModel::State;
        const auto state = ride_.state();
        const bool paused = state == State::Paused;
        const QString action = paused ? tr("Resume ride") : (state == State::Running ? tr("Show ride") : tr("Start ride"));
        start->setText(action);
        startRide_->setText(action);
        pauseRide_->setEnabled(paused || state == State::Running);
        pauseRide_->setText(paused ? tr("Resume ride") : tr("Pause ride"));
        restartRide_->setEnabled(paused || state == State::Running);
    });
}

void tubecity::ui::MainWindow::restartRide()
{
    if (!ridePage_->canRender()) {
        return;
    }
    const bool wasRunning = ride_.state() == RideViewModel::State::Running;
    ride_.pause();
    QMessageBox question(QMessageBox::Question, tr("Restart this ride?"),
        tr("The current score and time will be discarded."), QMessageBox::NoButton, this);
    auto* restart = question.addButton(tr("Restart ride"), QMessageBox::AcceptRole);
    question.setDefaultButton(question.addButton(QMessageBox::Cancel));
    question.exec();
    if (question.clickedButton() == restart) {
        pages_->setCurrentWidget(ridePage_);
        ride_.start();
    } else if (wasRunning && pages_->currentWidget() == ridePage_) {
        ride_.resume();
    }
}

void tubecity::ui::MainWindow::startRide()
{
    const int rideIndex = pages_->indexOf(ridePage_);
    pages_->setTabEnabled(rideIndex, true);
    pages_->setCurrentIndex(rideIndex);
    if (!ridePage_->canRender()) {
        return;
    }
    if (ride_.state() == RideViewModel::State::Paused) {
        ridePage_->togglePause();
    } else if (ride_.state() != RideViewModel::State::Running) {
        ride_.start();
    }
}

void tubecity::ui::MainWindow::startRenderCheck(const QString& reportPath, int district)
{
    renderCheck_ = true;
    const bool audio = qEnvironmentVariableIntValue("TUBECITY_CHECK_AUDIO") != 0;
    const QSignalBlocker mute(rideSound_);
    rideSound_->setChecked(audio);
    ridePage_->setSoundEnabled(audio);
    startRide();
    if (district > 0 || reportPath.isEmpty()) {
        const double target = district == 4 ? viewModel_.terminalMeters() + 9
            : (district == 0 ? 68.0 : (viewModel_.lengthMeters() / 4.0) * district + 177);
        while (ride_.state() == RideViewModel::State::Running && ride_.frame().distance < target) {
            ride_.advance(120);
        }
    }
    if (reportPath.isEmpty()) {
        setWindowTitle(tr("Tube City - %1").arg(district == 4 ? tr("Terminal") : districtName(district)));
        ride_.pause();
    } else {
        ridePage_->startRenderCheck(reportPath);
    }
}

void tubecity::ui::MainWindow::roll(int direction)
{
    if (pages_->currentWidget() == ridePage_) {
        ridePage_->roll(direction * (holdingThree_ ? 3 : holdingTwo_ ? 2 : 1));
    } else {
        pages_->setCurrentWidget(lanePage_);
        viewModel_.roll(direction);
    }
}

bool tubecity::ui::MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (pages_->currentWidget() != ridePage_ || QApplication::activeWindow() != this) {
        return QMainWindow::eventFilter(watched, event);
    }
    if (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress
        && event->type() != QEvent::KeyRelease) {
        return QMainWindow::eventFilter(watched, event);
    }
    auto* key = static_cast<QKeyEvent*>(event);
    if (key->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) {
        return QMainWindow::eventFilter(watched, event);
    }
    if (key->key() == Qt::Key_Space && QApplication::focusWidget() != ridePage_) {
        return QMainWindow::eventFilter(watched, event);
    }
    switch (key->key()) {
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_2:
    case Qt::Key_3:
    case Qt::Key_Space:
        break;
    default:
        return QMainWindow::eventFilter(watched, event);
    }
    if (event->type() != QEvent::ShortcutOverride && !key->isAutoRepeat()) {
        const bool pressed = event->type() == QEvent::KeyPress;
        if (key->key() == Qt::Key_2) {
            holdingTwo_ = pressed;
        } else if (key->key() == Qt::Key_3) {
            holdingThree_ = pressed;
        } else if (pressed) {
            if (key->key() == Qt::Key_Space) {
                ridePage_->togglePause();
            } else {
                roll(key->key() == Qt::Key_Left ? -1 : 1);
            }
        }
    }
    key->accept();
    return true;
}

void tubecity::ui::MainWindow::showSettings()
{
    ride_.pause();
    if (!settings_) {
        settings_ = new titania::SettingsWindow(this);
    }
    settings_->present();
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
            const QSignalBlocker restoring(rideSound_);
            rideSound_->setChecked(saved.value(soundKey, true).toBool());
            ridePage_->setSoundEnabled(rideSound_->isChecked());
        }
        watcher->deleteLater();
    });
    watcher->setFuture(titania::readSettings({{geometryKey, QByteArray{}}, {soundKey, true}}));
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
        if (settings_) {
            settings_->close();
        }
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
    const auto menus = menuBar()->actions();
    if (menus.size() != 4 || pages_->currentIndex() != 0 || !rollLeft_->isEnabled() || viewModel_.lane() != 0) {
        return false;
    }
    rollLeft_->trigger();
    if (viewModel_.lane() != viewModel_.laneCount() - 1) {
        return false;
    }
    rollRight_->trigger();
    if (viewModel_.lane() != 0 || pages_->currentWidget() != lanePage_ || laneLabel_->text().isEmpty()) {
        return false;
    }
    showSettings();
    const bool settingsShown = settings_ && settings_->isVisible()
        && settings_->windowTitle() == QStringLiteral("Settings - %1").arg(titania::identity().name);
    settings_->close();
    startRide_->trigger();
    if (!settingsShown || pages_->currentWidget() != ridePage_ || ride_.state() != RideViewModel::State::Running) {
        return false;
    }
    rollRight_->trigger();
    ride_.advance(30);
    if (ride_.frame().lane != 1) {
        return false;
    }
    pages_->setCurrentWidget(mapPage_);
    return ride_.state() == RideViewModel::State::Paused;
}
