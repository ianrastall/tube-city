#include "ride_minimap.hpp"

#include <QPainter>
#include <QPainterPath>
#include <QGuiApplication>
#include <QPalette>
#include <algorithm>
#include <cmath>

namespace tubecity::ui {
namespace {

QColor mapColor(Destination destination)
{
    const auto& color = destinationTint(destination);
    return QColor::fromRgbF(color[0], color[1], color[2]);
}

float dot(Vector3 a, Vector3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

}

void drawRideMinimap(QPainter& painter, QRectF panel, const SceneRoute& route, const RideViewModel::Frame& frame)
{
    painter.save();
    const auto palette = QGuiApplication::palette();
    auto plate = palette.color(QPalette::Base);
    auto rim = palette.color(QPalette::Text);
    auto ink = rim;
    plate.setAlphaF(.76f);
    rim.setAlphaF(.34f);
    ink.setAlphaF(.90f);
    painter.setPen(QPen(rim, 1));
    painter.setBrush(plate);
    painter.drawRoundedRect(panel, 5, 5);
    painter.setClipRect(panel.adjusted(4, 5, -4, -4));
    const float position = static_cast<float>(frame.distance);
    const float from = std::max(0.0f, position - 72);
    const float to = std::min(route.length, position + 520);
    const auto here = tubePose(route, position, frame.branch);
    const auto forward = unit({here.forward.x, 0, here.forward.z});
    const Vector3 right{forward.z, 0, -forward.x};
    const QPointF player(panel.center().x(), panel.bottom() - 17.0);
    const auto scale = panel.height() / 104;
    const auto point = [&](float distance, int branch) {
        const auto offset = tubePose(route, distance, branch).center - here.center;
        return player + QPointF(dot(offset, right) * .52, -dot(offset, forward) * .151 * scale);
    };
    const auto path = [&](float start, float end, int branch, const QPen& pen) {
        QPainterPath line(point(start, branch));
        for (float s = start + 12; s < end; s += 12) {
            line.lineTo(point(s, branch));
        }
        line.lineTo(point(end, branch));
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(line);
    };
    path(from, to, 0, QPen(rim, 1.4));
    for (std::size_t index = 0; index < route.junctions.size(); ++index) {
        const auto& junction = route.junctions[index];
        const float a = std::max(from, junction.split);
        const float b = std::min(to, junction.merge);
        if (b <= a) {
            continue;
        }
        const int choice = position >= junction.split ? frame.branch : route.laneBranches[frame.lane];
        for (int branch = -1; branch <= 1; ++branch) {
            path(a, b, branch, QPen(mapColor(destinationAt(index, branch)), branch == choice ? 2.5 : 1.5));
        }
        if (junction.split >= from) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(ink);
            painter.drawEllipse(point(junction.split, 0), 2.5, 2.5);
        }
    }
    if (route.terminal >= from && route.terminal <= to) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(mapColor(Destination::Terminal));
        painter.drawRect(QRectF(point(route.terminal, 0) - QPointF(3, 3), QSizeF(6, 6)));
    }
    const auto first = std::lower_bound(route.pills.begin(), route.pills.end(), position,
        [](const ScenePill& pill, float s) { return pill.distance < s; });
    painter.setPen(QPen(plate, 1));
    for (auto it = first; it != route.pills.end() && it->distance <= to; ++it) {
        if (!frame.pillAvailable(it->kind)) {
            continue;
        }
        const auto& tint = pillTint(it->kind);
        painter.setBrush(QColor::fromRgbF(tint[0], tint[1], tint[2]));
        const qreal offset = std::sin(static_cast<float>(it->lane) * laneAngle) * 3.0;
        painter.drawEllipse(point(it->distance, it->branch) + QPointF(offset, 0), 2.6, 2.6);
    }
    painter.setPen(QPen(plate, 1.5));
    painter.setBrush(ink);
    painter.drawPolygon(QPolygonF{player + QPointF(0, -7), player + QPointF(5, 5),
        player + QPointF(0, 3), player + QPointF(-5, 5)});
    painter.restore();
}

}
