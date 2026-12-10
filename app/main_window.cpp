#include "main_window.hpp"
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
#include <QLabel>
#include <QLocale>
#include <QMenuBar>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

namespace {

const QString geometryKey = QStringLiteral("window/geometry");

}

tubecity::ui::MainWindow::MainWindow(MainViewModel& viewModel, QWidget* parent)
    : QMainWindow(parent)
    , viewModel_(viewModel)
{
    setWindowTitle(titania::identity().name);
    setMinimumSize(800, 500);

    buildMenus();
    buildPreview();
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

    QMenu* route = menuBar()->addMenu(tr("&Route"));
    rollLeft_ = route->addAction(tr("Roll left"));
    rollLeft_->setShortcut(QKeySequence(Qt::Key_Left));
    rollLeft_->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(rollLeft_, &QAction::triggered, this, [this] {
        pages_->setCurrentWidget(lanePage_);
        viewModel_.roll(-1);
    });
    rollRight_ = route->addAction(tr("Roll right"));
    rollRight_->setShortcut(QKeySequence(Qt::Key_Right));
    rollRight_->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(rollRight_, &QAction::triggered, this, [this] {
        pages_->setCurrentWidget(lanePage_);
        viewModel_.roll(1);
    });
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
    auto* mapPage = new QWidget(pages_);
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
    mapHeader->addWidget(new QLabel(tr("Highest score and fastest time"), mapPage));
    mapLayout->addLayout(mapHeader);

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
}

void tubecity::ui::MainWindow::showSettings()
{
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
        const auto geometry = watcher->result().value(geometryKey).toByteArray();
        if (!closing_ && !isFullScreen() && !geometry.isEmpty()) {
            restoreGeometry(geometry);
        }
        watcher->deleteLater();
    });
    watcher->setFuture(titania::readSettings({{geometryKey, QByteArray{}}}));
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
    if (closing_) {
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
    return settingsShown;
}
