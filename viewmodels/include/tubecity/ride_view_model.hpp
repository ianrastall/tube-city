#pragma once

#include <QObject>
#include <array>
#include <memory>

namespace tubecity {

class Ride;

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
    enum class State { Idle, Running, Paused, Finished, Failed };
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
    };

    explicit RideViewModel(Storage storage, QObject* parent = nullptr);
    ~RideViewModel() override;

    [[nodiscard]] State state() const noexcept { return state_; }
    [[nodiscard]] const Frame& frame() const noexcept { return frame_; }
    [[nodiscard]] const RideRecords& records() const noexcept { return records_; }
    [[nodiscard]] const std::array<RideRecords, 2>& previousRecords() const noexcept { return previousRecords_; }
    [[nodiscard]] RideRecords::Changes newRecords() const noexcept { return newRecords_; }
    [[nodiscard]] bool hasPendingRecordWrite() const noexcept { return pendingRecordWrites_ != 0; }

    void start();
    void pause();
    void resume();
    void advance(quint32 ticks, int laneSteps = 0);

signals:
    void stateChanged();
    void frameChanged();
    void recordsChanged();
    void recordWriteFailed();
    void recordWritesFinished();

private:
    void setState(State state);
    void finish();

    Storage storage_;
    State state_ = State::Idle;
    Frame frame_;
    RideRecords records_;
    std::array<RideRecords, 2> previousRecords_;
    RideRecords::Changes newRecords_{};
    int pendingRecordWrites_ = 0;
    std::unique_ptr<Ride> ride_;
};

}
