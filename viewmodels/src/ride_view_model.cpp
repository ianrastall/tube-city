#include <tubecity/ride_view_model.hpp>

#include <titania/settings.hpp>
#include <tubecity/core.hpp>
#include <tubecity/course_pilot.hpp>

#include <QDir>
#include <QFutureWatcher>
#include <QLockFile>
#include <QPromise>
#include <QStandardPaths>
#include <QThreadPool>
#include <cmath>

namespace {

const QString recordsKey = QStringLiteral("records/expanded-course-7/result");
const QString previousRecordsKeys[]{
    QStringLiteral("records/expanded-course-1/result"), QStringLiteral("records/expanded-course-2/result"),
    QStringLiteral("records/expanded-course-3/result"),
    QStringLiteral("records/expanded-course-4/result"),
    QStringLiteral("records/expanded-course-5/result"),
    QStringLiteral("records/expanded-course-6/result"),
};
const QString scoreKey = QStringLiteral("score");
const QString timeKey = QStringLiteral("timeMs");

tubecity::RideRecords readRecords(const QVariant& value)
{
    const auto pair = value.toMap();
    return {pair.value(scoreKey).toULongLong(), pair.value(timeKey).toULongLong()};
}

struct StoredRecords {
    tubecity::RideRecords records;
    bool saved = false;
};

StoredRecords saveRecords(tubecity::RideRecords candidate)
{
    const auto location = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (location.isEmpty() || !QDir().mkpath(location)) {
        return {};
    }
    QLockFile lock(QDir(location).filePath(QStringLiteral("expanded-course-records.lock")));
    if (!lock.tryLock(2000)) {
        return {};
    }
    QSettings settings;
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        return {};
    }
    auto records = readRecords(settings.value(recordsKey));
    records.observe(candidate.highestScore, candidate.fastestMs);
    settings.setValue(recordsKey, QVariantMap{{scoreKey, records.highestScore}, {timeKey, records.fastestMs}});
    settings.sync();
    return {records, settings.status() == QSettings::NoError};
}

}

tubecity::RideRecords::Changes tubecity::RideRecords::observe(quint64 score, quint64 elapsedMs) noexcept
{
    if (elapsedMs == 0) {
        return {};
    }
    const Changes changed{score > highestScore, fastestMs == 0 || elapsedMs < fastestMs};
    if (changed.score) {
        highestScore = score;
    }
    if (changed.time) {
        fastestMs = elapsedMs;
    }
    return changed;
}

tubecity::RideViewModel::RideViewModel(Storage storage, QObject* parent)
    : QObject(parent)
    , storage_(storage)
{
    if (storage_ == Storage::Local) {
        auto* watcher = new QFutureWatcher<QVariantMap>(this);
        connect(watcher, &QFutureWatcher<QVariantMap>::finished, this, [this, watcher] {
            const auto settings = watcher->result();
            const auto saved = readRecords(settings.value(recordsKey));
            records_.observe(saved.highestScore, saved.fastestMs);
            for (std::size_t index = 0; index < previousRecords_.size(); ++index) {
                previousRecords_[index] = readRecords(settings.value(previousRecordsKeys[index]));
            }
            emit recordsChanged();
            watcher->deleteLater();
        });
        QVariantMap defaults{{recordsKey, QVariantMap{}}};
        for (const auto& key : previousRecordsKeys) {
            defaults.insert(key, QVariantMap{});
        }
        watcher->setFuture(titania::readSettings(defaults));
    }
}

tubecity::RideViewModel::~RideViewModel() = default;

void tubecity::RideViewModel::setState(State state)
{
    if (state_ != state) {
        state_ = state;
        emit stateChanged();
    }
}

void tubecity::RideViewModel::start()
{
    begin(std::make_unique<Ride>(), std::nullopt);
}

void tubecity::RideViewModel::startPractice(quint32 junction)
{
    begin(std::make_unique<Ride>(junction), junction);
}

void tubecity::RideViewModel::begin(std::unique_ptr<Ride> ride, std::optional<quint32> practiceJunction)
{
    if (!ride->step(0)) {
        return;
    }
    ride_ = std::move(ride);
    practiceJunction_ = practiceJunction;
    pilot_.reset();
    frame_ = {};
    newRecords_ = {};
    if (state_ == State::Ready) {
        emit stateChanged();
    } else {
        setState(State::Ready);
    }
    advance(0);
}

void tubecity::RideViewModel::pause()
{
    if (state_ == State::Running) {
        setState(State::Paused);
    }
}

void tubecity::RideViewModel::resume()
{
    if (state_ == State::Paused || state_ == State::Ready) {
        setState(State::Running);
    }
}

void tubecity::RideViewModel::advance(quint32 ticks, int laneSteps)
{
    if (state_ != State::Running && state_ != State::Ready && state_ != State::Paused) {
        return;
    }
    if (state_ != State::Running) {
        ticks = 0;
        if (laneSteps != 0) {
            selectLane((frame_.lane + laneSteps + 8) % 8);
            return;
        }
    }
    if (pilot_) {
        if (const auto lane = pilot_->commandAt(frame_.distance)) {
            if (!ride_->selectLane(*lane)) {
                setState(State::Failed);
                return;
            }
        }
    }
    const auto next = ride_->step(ticks, laneSteps);
    if (!next) {
        setState(State::Failed);
        return;
    }
    if (pilot_) {
        pilot_->observe(*next);
    }
    frame_ = {
        next->distance_m, next->elapsed_s, next->speed_mps, next->target_speed, next->score,
        next->roll_lanes, next->lane, next->branch, next->junction, next->points_multiplier,
        next->collected, next->last_pill_kind,
    };
    if (pillHasEffect(TUBECITY_PILL_POINTS, frame_.targetSpeed, frame_.multiplier)) {
        frame_.availablePills = 1u << TUBECITY_PILL_POINTS;
    }
    emit frameChanged();
    if (next->finished) {
        finish();
    }
}

void tubecity::RideViewModel::selectLane(int lane)
{
    if (state_ == State::Running || state_ == State::Ready || state_ == State::Paused) {
        if (ride_->selectLane(lane, state_ != State::Running)) {
            advance(0);
        }
    }
}

void tubecity::RideViewModel::enableCoursePilot()
{
    if (ride_ && ride_->adjustSpeed(8)) {
        pilot_ = std::make_unique<CoursePilot>();
        advance(0);
    }
}

void tubecity::RideViewModel::adjustSpeed(int steps)
{
    if (state_ == State::Running && ride_->adjustSpeed(steps)) {
        advance(0);
    }
}

QString tubecity::RideViewModel::playthroughReport() const
{
    return pilot_ ? QString::fromStdString(pilot_->report()) : QString{};
}

bool tubecity::RideViewModel::playthroughPassed() const
{
    return pilot_ && pilot_->passed();
}

void tubecity::RideViewModel::finish()
{
    if (practiceJunction_) {
        setState(State::Finished);
        return;
    }
    newRecords_ = records_.observe(static_cast<quint64>(frame_.score),
        static_cast<quint64>(std::llround(frame_.time * 1000)));
    if (newRecords_.score || newRecords_.time) {
        emit recordsChanged();
        if (storage_ == Storage::Local) {
            ++pendingRecordWrites_;
            auto* watcher = new QFutureWatcher<StoredRecords>(this);
            connect(watcher, &QFutureWatcher<StoredRecords>::finished, this, [this, watcher] {
                const auto result = watcher->result();
                if (!result.saved) {
                    emit recordWriteFailed();
                } else {
                    const auto changes = records_.observe(result.records.highestScore, result.records.fastestMs);
                    if (changes.score || changes.time) {
                        emit recordsChanged();
                    }
                }
                watcher->deleteLater();
                if (--pendingRecordWrites_ == 0) {
                    emit recordWritesFinished();
                }
            });
            QPromise<StoredRecords> promise;
            watcher->setFuture(promise.future());
            QThreadPool::globalInstance()->start([promise = std::move(promise), candidate = records_]() mutable {
                promise.start();
                promise.addResult(saveRecords(candidate));
                promise.finish();
            });
        }
    }
    setState(State::Finished);
}
