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
                    marker->kind});
            }
        }
    } else {
        setStatus(tr("The route could not be loaded."));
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

void tubecity::MainViewModel::setStatus(const QString& status)
{
    if (status_ != status) {
        status_ = status;
        emit statusChanged();
    }
}
