#pragma once

#include <tubecity/ride_view_model.hpp>

#include <QMainWindow>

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
    void startPlaythrough(const QString& reportPath);

    // Exercises launch, steering and practice through the window's input handlers.
    [[nodiscard]] bool smokeTest();

protected:
    void closeEvent(QCloseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void startPractice();
    void restartRide();
    void showAudio();
    void showRecords();
    [[nodiscard]] bool confirm(const QString& title, const QString& message, const QString& action);
    void restoreLayout();
    void setFullScreen(bool enabled);

    MainViewModel& viewModel_;
    RideViewModel ride_;
    RidePage* ridePage_ = nullptr;
    bool soundEnabled_ = true;
    bool announcementsEnabled_ = true;
    bool renderCheck_ = false;
    QByteArray windowedGeometry_;
    bool closing_ = false;
    bool waitingForRecords_ = false;
    bool layoutSaved_ = false;
};

}
