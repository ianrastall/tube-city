#include "ride_minimap.hpp"

#include <QPainter>
#include <QPainterPath>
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

RideMinimap::RideMinimap(std::shared_ptr<const SceneRoute> route, QWidget* parent)
    : QWidget(parent)
    , route_(std::move(route))
{
    setFixedSize(188, 104);
    setAccessibleName(tr("Ride minimap"));
    setAccessibleDescription(tr("Heading-up view of the next 520 metres and nearby branches."));
}

void RideMinimap::setFrame(const RideViewModel::Frame& frame)
{
    if (std::abs(frame.distance - frame_.distance) >= 4.0 || frame.lane != frame_.lane
        || frame.junction != frame_.junction || frame.branch != frame_.branch) {
        frame_ = frame;
        update();
    }
}

void RideMinimap::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF panel = QRectF(rect()).adjusted(.5, .5, -.5, -.5);
    painter.setPen(QPen(palette().brush(QPalette::Mid), 1));
    painter.setBrush(palette().brush(QPalette::Base));
    painter.drawRoundedRect(panel, 4, 4);
    painter.setClipRect(panel.adjusted(4, 5, -4, -4));
    const float position = static_cast<float>(frame_.distance);
    const float from = std::max(0.0f, position - 72);
    const float to = std::min(route_->length, position + 520);
    const auto here = tubePose(*route_, position, frame_.branch);
    const auto forward = unit({here.forward.x, 0, here.forward.z});
    const Vector3 right{forward.z, 0, -forward.x};
    const QPointF player(width() * .5, height() - 17.0);
    const auto point = [&](float distance, int branch) {
        const auto offset = tubePose(*route_, distance, branch).center - here.center;
        return player + QPointF(dot(offset, right) * .52, -dot(offset, forward) * .151);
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
    path(from, to, 0, QPen(palette().brush(QPalette::Midlight), 1.4));
    for (std::size_t index = 0; index < route_->junctions.size(); ++index) {
        const auto& junction = route_->junctions[index];
        const float a = std::max(from, junction.split);
        const float b = std::min(to, junction.merge);
        if (b <= a) {
            continue;
        }
        const int choice = position >= junction.split ? frame_.branch : route_->laneBranches[frame_.lane];
        for (int branch = -1; branch <= 1; ++branch) {
            path(a, b, branch, QPen(mapColor(destinationAt(index, branch)), branch == choice ? 2.5 : 1.5));
        }
        if (junction.split >= from) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(palette().brush(QPalette::Text));
            painter.drawEllipse(point(junction.split, 0), 2.5, 2.5);
        }
    }
    if (route_->terminal >= from && route_->terminal <= to) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(mapColor(Destination::Terminal));
        painter.drawRect(QRectF(point(route_->terminal, 0) - QPointF(3, 3), QSizeF(6, 6)));
    }
    const auto first = std::lower_bound(route_->pills.begin(), route_->pills.end(), position,
        [](const ScenePill& pill, float s) { return pill.distance < s; });
    painter.setPen(QPen(palette().brush(QPalette::Base), 1));
    for (auto it = first; it != route_->pills.end() && it->distance <= to; ++it) {
        const auto& tint = pillTint(it->kind);
        painter.setBrush(QColor::fromRgbF(tint[0], tint[1], tint[2]));
        const qreal offset = std::sin(static_cast<float>(it->lane) * laneAngle) * 3.0;
        painter.drawEllipse(point(it->distance, it->branch) + QPointF(offset, 0), 2.6, 2.6);
    }
    painter.setPen(QPen(palette().brush(QPalette::Base), 1.5));
    painter.setBrush(palette().brush(QPalette::Text));
    painter.drawPolygon(QPolygonF{player + QPointF(0, -7), player + QPointF(5, 5),
        player + QPointF(0, 3), player + QPointF(-5, 5)});
}

}
