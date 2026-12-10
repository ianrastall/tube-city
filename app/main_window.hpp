#pragma once

#include <tubecity/ride_view_model.hpp>

#include <QMainWindow>
#include <QPointer>

class QLabel;
class QAction;
class QTabWidget;

namespace titania {
class SettingsWindow;
}

namespace tubecity {
class MainViewModel;
}

namespace tubecity::ui {

class RidePage;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(MainViewModel& viewModel, RideViewModel::Storage storage, QWidget* parent = nullptr);
    void startRenderCheck(const QString& reportPath, int district);

    // Exercises preview commands and settings in the offscreen app.smoke test.
    [[nodiscard]] bool smokeTest();

protected:
    void closeEvent(QCloseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void buildMenus();
    void buildPreview();
    void startRide();
    void restartRide();
    void roll(int direction);
    void showSettings();
    void restoreLayout();
    void setFullScreen(bool enabled);

    MainViewModel& viewModel_;
    RideViewModel ride_;
    QTabWidget* pages_ = nullptr;
    QWidget* mapPage_ = nullptr;
    QWidget* lanePage_ = nullptr;
    RidePage* ridePage_ = nullptr;
    QLabel* laneLabel_ = nullptr;
    QAction* rollLeft_ = nullptr;
    QAction* rollRight_ = nullptr;
    QAction* startRide_ = nullptr;
    QAction* pauseRide_ = nullptr;
    QAction* restartRide_ = nullptr;
    QAction* rideSound_ = nullptr;
    bool holdingTwo_ = false;
    bool holdingThree_ = false;
    bool renderCheck_ = false;
    QByteArray windowedGeometry_;
    bool closing_ = false;
    bool waitingForRecords_ = false;
    bool layoutSaved_ = false;
    QPointer<titania::SettingsWindow> settings_;
};

}
