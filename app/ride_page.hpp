#pragma once

#include "ride_audio.hpp"

#include <tubecity/ride_view_model.hpp>

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>
#include <optional>

class QLabel;
class QProgressBar;
class QPushButton;
class QStackedWidget;

namespace tubecity {
class MainViewModel;
}

namespace tubecity::ui {

class RideViewport;

[[nodiscard]] QString formatRideTime(quint64 milliseconds, bool record = false);

class RidePage final : public QWidget {
    Q_OBJECT

public:
    explicit RidePage(const MainViewModel& route, RideViewModel& ride, QWidget* parent = nullptr);
    void roll(int steps);
    void togglePause();
    void setSoundEnabled(bool enabled);
    void setAnnouncementsEnabled(bool enabled);
    void setAnnouncementFolder(QString folder);
    [[nodiscard]] static QString defaultAnnouncementFolder();
    void startRenderCheck(const QString& reportPath, int sampleMs = 11500);
    void showMessage(const QString& message);
    [[nodiscard]] bool canRender() const noexcept { return renderError_.isEmpty(); }
    [[nodiscard]] RideViewport* viewport() const noexcept { return viewport_; }

signals:
    void audioRequested();
    void recordsRequested();
    void restartRequested();
    void practiceRequested();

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
    bool announcementsEnabled_ = true;
    QString announcementFolder_;
    struct Announcement {
        quint32 junction;
        unsigned completedAtStart;
        bool deadlineReached = false;
    };
    std::optional<Announcement> announcement_;
    unsigned timelyAnnouncements_ = 0;
    QElapsedTimer clock_;
    QElapsedTimer liftClock_;
    qint64 tickNumerator_ = 0;
    RideViewport* viewport_ = nullptr;
    QWidget* viewportContainer_ = nullptr;
    QStackedWidget* display_ = nullptr;
    QWidget* terminal_ = nullptr;
    QLabel* message_ = nullptr;
    QLabel* finalScore_ = nullptr;
    QLabel* finalTime_ = nullptr;
    QProgressBar* progress_ = nullptr;
    QPushButton* pause_ = nullptr;
    QPushButton* restart_ = nullptr;
    QPushButton* restartButton_ = nullptr;
    QPushButton* practice_ = nullptr;
    quint32 previousPills_ = 0;
    double pillMessageUntil_ = 0;
    QString renderError_;
};

}
