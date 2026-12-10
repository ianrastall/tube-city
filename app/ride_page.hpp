#pragma once

#include "ride_audio.hpp"

#include <tubecity/ride_view_model.hpp>

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>
#include <limits>

class QLabel;
class QProgressBar;
class QPushButton;
class QStackedWidget;

namespace tubecity {
class MainViewModel;
}

namespace tubecity::ui {

class RideViewport;
class RideMinimap;

[[nodiscard]] QString formatRideTime(quint64 milliseconds, bool record = false);

class RidePage final : public QWidget {
    Q_OBJECT

public:
    explicit RidePage(const MainViewModel& route, RideViewModel& ride, QWidget* parent = nullptr);
    void roll(int steps);
    void togglePause();
    void setSoundEnabled(bool enabled);
    void startRenderCheck(const QString& reportPath);
    [[nodiscard]] bool canRender() const noexcept { return renderError_.isEmpty(); }

signals:
    void mapRequested();

private:
    void tick();
    void updateFrame();
    void updateState();
    void updateAudio();

    const MainViewModel& route_;
    RideViewModel& ride_;
    QTimer timer_;
    RideAudio audio_;
    bool soundEnabled_ = true;
    QElapsedTimer clock_;
    qint64 tickNumerator_ = 0;
    RideViewport* viewport_ = nullptr;
    RideMinimap* minimap_ = nullptr;
    QWidget* viewportContainer_ = nullptr;
    QStackedWidget* display_ = nullptr;
    QWidget* terminal_ = nullptr;
    QLabel* score_ = nullptr;
    QLabel* speed_ = nullptr;
    QLabel* time_ = nullptr;
    QLabel* lane_ = nullptr;
    QLabel* district_ = nullptr;
    QLabel* junction_ = nullptr;
    QLabel* branchChoices_ = nullptr;
    QLabel* message_ = nullptr;
    QLabel* finalScore_ = nullptr;
    QLabel* finalTime_ = nullptr;
    QProgressBar* progress_ = nullptr;
    QPushButton* pause_ = nullptr;
    QPushButton* restart_ = nullptr;
    quint32 previousPills_ = 0;
    quint32 legendJunction_ = std::numeric_limits<quint32>::max();
    double pillMessageUntil_ = 0;
    QString renderError_;
};

}
