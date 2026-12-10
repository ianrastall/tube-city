#pragma once

#include "ride_scene.hpp"

#include <tubecity/ride_view_model.hpp>
#include <QRectF>

class QPainter;

namespace tubecity::ui {
void drawRideMinimap(QPainter& painter, QRectF panel, const SceneRoute& route, const RideViewModel::Frame& frame);

}
