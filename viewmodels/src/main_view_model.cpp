#include <tubecity/main_view_model.hpp>

#include <tubecity/core.hpp>
#include <tubecity/version.hpp>

#include <iterator>
#include <algorithm>

tubecity::MainViewModel::MainViewModel(QObject* parent)
    : QObject(parent)
{
    if (const auto profile = tubecity::route()) {
        lengthMeters_ = profile->length_m;
        stopMeters_ = profile->stop_m;
        terminalMeters_ = profile->terminal_m;
        std::ranges::copy(profile->lane_branches, laneBranches_.begin());
        laneCount_ = profile->lane_count;
        for (size_t index = 0; index < std::size(profile->junctions_m); ++index) {
            junctions_.append(Junction{profile->junctions_m[index], profile->merges_m[index]});
        }
        pills_.reserve(profile->pill_count);
        for (quint32 index = 0; index < profile->pill_count; ++index) {
            if (const auto marker = tubecity::pillAt(index)) {
                pills_.append(PillMarker{marker->distance_m, marker->branch, marker->lane,
                    static_cast<PillKind>(marker->kind)});
            }
        }
        resetTally();
    } else {
        setStatus(tr("The route preview could not be loaded."));
    }
}

QString tubecity::MainViewModel::applicationVersion()
{
    const auto value = tubecity::version();
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

QString tubecity::MainViewModel::version() const
{
    return applicationVersion();
}

QString tubecity::MainViewModel::status() const
{
    return status_;
}

int tubecity::MainViewModel::lane() const
{
    return lane_;
}

int tubecity::MainViewModel::laneCount() const
{
    return laneCount_;
}

quint32 tubecity::MainViewModel::lengthMeters() const
{
    return lengthMeters_;
}

const QVector<tubecity::MainViewModel::Junction>& tubecity::MainViewModel::junctions() const
{
    return junctions_;
}

const QVector<tubecity::MainViewModel::PillMarker>& tubecity::MainViewModel::pills() const
{
    return pills_;
}

double tubecity::MainViewModel::speed() const
{
    return speed_;
}

quint32 tubecity::MainViewModel::pointsMultiplier() const
{
    return pointsMultiplier_;
}

double tubecity::MainViewModel::pointsPerMeter() const
{
    return pointsPerMeter_;
}

void tubecity::MainViewModel::tryPill(PillKind kind)
{
    if (const auto next = tubecity::applyPill(static_cast<quint32>(kind), {speed_, pointsMultiplier_, pointsPerMeter_})) {
        if (speed_ != next->speed || pointsMultiplier_ != next->points_multiplier) {
            speed_ = next->speed;
            pointsMultiplier_ = next->points_multiplier;
            pointsPerMeter_ = next->points_per_meter;
            emit tallyChanged();
        }
    }
}

void tubecity::MainViewModel::resetTally()
{
    if (const auto initial = tubecity::applyPill(TUBECITY_PILL_RESET, {1.0, 1, 0.0})) {
        if (speed_ != initial->speed || pointsMultiplier_ != initial->points_multiplier
            || pointsPerMeter_ != initial->points_per_meter) {
            speed_ = initial->speed;
            pointsMultiplier_ = initial->points_multiplier;
            pointsPerMeter_ = initial->points_per_meter;
            emit tallyChanged();
        }
    }
}

void tubecity::MainViewModel::roll(int steps)
{
    if (laneCount_ == 0) {
        return;
    }
    if (const auto nextLane = tubecity::rollLane(lane_, steps)) {
        setStatus({});
        if (*nextLane != lane_) {
            lane_ = *nextLane;
            emit laneChanged();
        }
    } else {
        setStatus(tr("The lane could not be changed."));
    }
}

void tubecity::MainViewModel::setStatus(const QString& status)
{
    if (status_ != status) {
        status_ = status;
        emit statusChanged();
    }
}
