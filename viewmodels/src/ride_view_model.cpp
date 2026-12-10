#include <tubecity/ride_view_model.hpp>

#include <titania/settings.hpp>
#include <tubecity/core.hpp>

#include <QDir>
#include <QFutureWatcher>
#include <QLockFile>
#include <QPromise>
#include <QStandardPaths>
#include <QThreadPool>
#include <cmath>

namespace {

const QString recordsKey = QStringLiteral("records/expanded-course-3/result");
const QString previousRecordsKeys[]{
    QStringLiteral("records/expanded-course-1/result"), QStringLiteral("records/expanded-course-2/result"),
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
        watcher->setFuture(titania::readSettings({{recordsKey, QVariantMap{}},
            {previousRecordsKeys[0], QVariantMap{}}, {previousRecordsKeys[1], QVariantMap{}}}));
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
    ride_ = std::make_unique<Ride>();
    frame_ = {};
    newRecords_ = {};
    setState(State::Running);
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
    if (state_ == State::Paused) {
        setState(State::Running);
    }
}

void tubecity::RideViewModel::advance(quint32 ticks, int laneSteps)
{
    if (state_ != State::Running) {
        return;
    }
    const auto next = ride_->step(ticks, laneSteps);
    if (!next) {
        setState(State::Failed);
        return;
    }
    frame_ = {
        next->distance_m, next->elapsed_s, next->speed_mps, next->target_speed, next->score,
        next->roll_lanes, next->lane, next->branch, next->junction, next->points_multiplier,
        next->collected, next->last_pill_kind,
    };
    emit frameChanged();
    if (next->finished) {
        finish();
    }
}

void tubecity::RideViewModel::finish()
{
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
