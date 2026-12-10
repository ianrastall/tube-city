#pragma once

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

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(MainViewModel& viewModel, QWidget* parent = nullptr);

    // Exercises preview commands and settings in the offscreen app.smoke test.
    [[nodiscard]] bool smokeTest();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void buildMenus();
    void buildPreview();
    void showSettings();
    void restoreLayout();
    void setFullScreen(bool enabled);

    MainViewModel& viewModel_;
    QTabWidget* pages_ = nullptr;
    QWidget* lanePage_ = nullptr;
    QLabel* laneLabel_ = nullptr;
    QAction* rollLeft_ = nullptr;
    QAction* rollRight_ = nullptr;
    QByteArray windowedGeometry_;
    bool closing_ = false;
    bool layoutSaved_ = false;
    QPointer<titania::SettingsWindow> settings_;
};

}
