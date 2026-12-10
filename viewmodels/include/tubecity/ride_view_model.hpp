#pragma once

#include <QObject>
#include <array>
#include <memory>
#include <optional>

namespace tubecity {

class Ride;
class CoursePilot;

struct RideRecords {
    quint64 highestScore = 0;
    quint64 fastestMs = 0;

    struct Changes {
        bool score;
        bool time;
    };
    Changes observe(quint64 score, quint64 elapsedMs) noexcept;
};

class RideViewModel final : public QObject {
    Q_OBJECT

public:
    enum class State { Idle, Ready, Running, Paused, Finished, Failed };
    enum class Storage { Local, Memory };

    struct Frame {
        double distance = 0;
        double time = 0;
        double speed = 0;
        double targetSpeed = 1;
        double score = 0;
        double roll = 0;
        int lane = 0;
        int branch = 0;
        quint32 junction = 0;
        quint32 multiplier = 1;
        quint32 collected = 0;
        quint32 lastPill = 0;
        quint32 availablePills = 0;

        [[nodiscard]] bool pillAvailable(quint32 kind) const noexcept
        {
            return kind < 4 && (availablePills & (1u << kind)) != 0;
        }
    };

    explicit RideViewModel(Storage storage, QObject* parent = nullptr);
    ~RideViewModel() override;

    [[nodiscard]] State state() const noexcept { return state_; }
    [[nodiscard]] const Frame& frame() const noexcept { return frame_; }
    [[nodiscard]] const RideRecords& records() const noexcept { return records_; }
    [[nodiscard]] const std::array<RideRecords, 6>& previousRecords() const noexcept { return previousRecords_; }
    [[nodiscard]] RideRecords::Changes newRecords() const noexcept { return newRecords_; }
    [[nodiscard]] bool hasPendingRecordWrite() const noexcept { return pendingRecordWrites_ != 0; }
    [[nodiscard]] std::optional<quint32> practiceJunction() const noexcept { return practiceJunction_; }

    void start();
    void startPractice(quint32 junction);
    void pause();
    void resume();
    void advance(quint32 ticks, int laneSteps = 0);
    void selectLane(int lane);
    void adjustSpeed(int steps);
    void enableCoursePilot();
    [[nodiscard]] QString playthroughReport() const;
    [[nodiscard]] bool playthroughPassed() const;

signals:
    void stateChanged();
    void frameChanged();
    void recordsChanged();
    void recordWriteFailed();
    void recordWritesFinished();

private:
    void setState(State state);
    void finish();
    void begin(std::unique_ptr<Ride> ride, std::optional<quint32> practiceJunction);

    Storage storage_;
    State state_ = State::Idle;
    Frame frame_;
    RideRecords records_;
    std::array<RideRecords, 6> previousRecords_;
    RideRecords::Changes newRecords_{};
    int pendingRecordWrites_ = 0;
    std::optional<quint32> practiceJunction_;
    std::unique_ptr<Ride> ride_;
    std::unique_ptr<CoursePilot> pilot_;
};

}
