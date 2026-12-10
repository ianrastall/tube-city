#pragma once

#include "ride_scene.hpp"
#include <tubecity/ride_view_model.hpp>
#include <QImage>
#include <QPointF>
#include <QRegion>
#include <QString>
#include <optional>

namespace tubecity::ui {

struct RideHud {
    QString title, subtitle, detail, status, pickup, prompt, controls;
    int choiceJunction = -1;
    bool operator==(const RideHud&) const = default;
};

using LaneLabels = std::array<QPointF, laneKeys.size()>;

[[nodiscard]] QRegion paintRideHud(QImage& image, QSize logical, const SceneRoute& route,
    const RideViewModel::Frame& frame, const RideHud& hud, const LaneLabels& labels);
[[nodiscard]] std::optional<int> hudLaneAt(const LaneLabels& labels, QPointF point);
[[nodiscard]] bool hudCovers(QSize size, QPointF point);

}
