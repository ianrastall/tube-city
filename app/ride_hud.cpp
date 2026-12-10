#include "ride_hud.hpp"
#include "ride_minimap.hpp"

#include <QFontMetricsF>
#include <QGuiApplication>
#include <QPainter>
#include <QPalette>
#include <QStringList>
#include <algorithm>
#include <cmath>

namespace tubecity::ui {
namespace {

QColor hudColor(QPalette::ColorRole role, float opacity)
{
    auto color = QGuiApplication::palette().color(role);
    color.setAlphaF(opacity);
    return color;
}

QColor swatch(Destination destination)
{
    const auto& tint = destinationTint(destination);
    return QColor::fromRgbF(tint[0], tint[1], tint[2]).lighter(126);
}

QRectF mapBounds(QSize size)
{
    const int wide = std::clamp(size.width() / 6, 116, 188);
    return {size.width() - wide - 14.0, 79, static_cast<qreal>(wide),
        static_cast<qreal>(std::clamp(size.height() / 6, 58, 104))};
}

void card(QPainter& painter, QRectF rect)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(hudColor(QPalette::Base, .76f));
    painter.drawRoundedRect(rect, 6, 6);
}

void font(QPainter& painter, int pixelSize, QFont::Weight weight = QFont::Normal)
{
    auto face = QGuiApplication::font();
    face.setPixelSize(pixelSize);
    face.setWeight(weight);
    painter.setFont(face);
}

void centered(QPainter& painter, QRectF rect, const QString& text, QColor color)
{
    painter.setPen(color);
    painter.drawText(rect, Qt::AlignCenter, text);
}

Destination laneTint(const SceneRoute& route, const RideViewModel::Frame& frame, int lane)
{
    if (frame.junction >= route.junctions.size()) {
        return Destination::Terminal;
    }
    const auto& fork = route.junctions[frame.junction];
    if (frame.distance >= fork.split) {
        return destinationAt(frame.junction, frame.branch);
    }
    if (fork.split - frame.distance <= laneTintApproach) {
        return destinationAt(frame.junction, route.laneBranches[lane]);
    }
    return destinationAt(frame.junction ? frame.junction - 1 : 0, 0);
}

QRectF drawChoices(QPainter& painter, QSize size, const SceneRoute& route, const RideViewModel::Frame& frame, int junction)
{
    std::array<QString, 3> labels;
    std::array<qreal, 3> widths;
    font(painter, size.width() < 680 ? 11 : 13);
    const QFontMetricsF metrics(painter.font());
    qreal total = 0;
    for (int branch = -1; branch <= 1; ++branch) {
        QStringList keys;
        for (auto lane = 0; lane < static_cast<int>(laneKeys.size()); ++lane) {
            if (route.laneBranches[lane] == branch) {
                keys.append(QString::number(laneKeys[lane]));
            }
        }
        labels[branch + 1] = QStringLiteral("%1  %2").arg(destinationName(destinationAt(junction, branch)),
            keys.join(QLatin1Char('/')));
        widths[branch + 1] = metrics.horizontalAdvance(labels[branch + 1]) + 31;
        total += widths[branch + 1] + 5;
    }
    qreal x = (size.width() - total + 5) * .5;
    const QRectF bounds(x, 49, total - 5, 23);
    const auto ink = hudColor(QPalette::Text, .90f);
    const auto subdued = hudColor(QPalette::Text, .72f);
    for (int branch = -1; branch <= 1; ++branch) {
        const QRectF area(x, 49, widths[branch + 1], 23);
        card(painter, area);
        const auto tint = swatch(destinationAt(junction, branch));
        const bool selected = route.laneBranches[frame.lane] == branch;
        painter.setBrush(tint);
        painter.drawEllipse(QPointF(x + 11, area.center().y()), selected ? 3.9 : 2.5, selected ? 3.9 : 2.5);
        centered(painter, area.adjusted(17, 0, -5, 0), labels[branch + 1], selected ? ink : subdued);
        x += area.width() + 5;
    }
    return bounds;
}

}

std::optional<int> hudLaneAt(const LaneLabels& labels, QPointF point)
{
    std::optional<int> closest;
    qreal limit = 19 * 19;
    for (int lane = 0; lane < static_cast<int>(labels.size()); ++lane) {
        const QPointF delta = point - labels[lane];
        const auto distance = QPointF::dotProduct(delta, delta);
        if (distance <= limit) {
            closest = lane;
            limit = distance;
        }
    }
    return closest;
}

bool hudCovers(QSize size, QPointF point)
{
    return point.y() < 76 || mapBounds(size).contains(point);
}

QRegion paintRideHud(QImage& image, QSize logical, const SceneRoute& route,
    const RideViewModel::Frame& frame, const RideHud& hud, const LaneLabels& labels)
{
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(static_cast<qreal>(image.width()) / logical.width(),
        static_cast<qreal>(image.height()) / logical.height());
    QRegion coverage;
    const auto mark = [&](QRectF bounds) {
        coverage += painter.transform().mapRect(bounds).toAlignedRect().adjusted(-2, -2, 2, 2);
    };
    const auto ink = hudColor(QPalette::Text, .90f);
    const auto subdued = hudColor(QPalette::Text, .72f);
    const auto plate = hudColor(QPalette::Base, .76f);

    font(painter, 18, QFont::DemiBold);
    const qreal titleWidth = QFontMetricsF(painter.font()).horizontalAdvance(hud.title) + 30;
    const QRectF title((logical.width() - titleWidth) * .5, 9, titleWidth, 25);
    mark(title);
    card(painter, title);
    centered(painter, title, hud.title, ink);
    font(painter, 12);
    const qreal subWidth = QFontMetricsF(painter.font()).horizontalAdvance(hud.subtitle) + 22;
    const QRectF subtitle((logical.width() - subWidth) * .5, 34, subWidth, 15);
    mark(subtitle);
    card(painter, subtitle);
    centered(painter, subtitle, hud.subtitle, subdued);
    if (hud.choiceJunction >= 0) {
        mark(drawChoices(painter, logical, route, frame, hud.choiceJunction));
    } else if (!hud.detail.isEmpty()) {
        const qreal detailWidth = QFontMetricsF(painter.font()).horizontalAdvance(hud.detail) + 22;
        const QRectF detail((logical.width() - detailWidth) * .5, 51, detailWidth, 19);
        mark(detail);
        card(painter, detail);
        centered(painter, detail, hud.detail, subdued);
    }
    if (frame.distance < route.terminal) {
        const auto map = mapBounds(logical);
        mark(map);
        drawRideMinimap(painter, map, route, frame);

        font(painter, 14, QFont::DemiBold);
        for (int lane = 0; lane < static_cast<int>(laneKeys.size()); ++lane) {
            const QPointF center = labels[lane];
            const QRectF badge(center.x() - 13, center.y() - 13, 26, 26);
            mark(badge.adjusted(-2, -2, 2, 2));
            const auto tint = swatch(laneTint(route, frame, lane));
            const bool selected = frame.lane == lane;
            painter.setPen(QPen(tint, selected ? 2.4 : 1.15));
            painter.setBrush(plate);
            painter.drawEllipse(badge);
            centered(painter, badge, QString::number(laneKeys[lane]), selected ? ink : subdued);
        }
    }

    font(painter, 13);
    const QFontMetricsF metrics(painter.font());
    const qreal statusWidth = metrics.horizontalAdvance(hud.status) + 20;
    const QRectF status(13, logical.height() - 33.0, statusWidth, 23);
    mark(status);
    card(painter, status);
    centered(painter, status, hud.status, subdued);
    if (!hud.pickup.isEmpty()) {
        const qreal width = metrics.horizontalAdvance(hud.pickup) + 20;
        const QRectF pickup((logical.width() - width) * .5, logical.height() - 58.0, width, 22);
        mark(pickup);
        card(painter, pickup);
        centered(painter, pickup, hud.pickup, ink);
    }
    if (!hud.prompt.isEmpty()) {
        const QRectF prompt(logical.width() * .5 - 192, logical.height() * .5 - 78, 384, 65);
        mark(prompt);
        card(painter, prompt);
        font(painter, 19, QFont::DemiBold);
        centered(painter, prompt.adjusted(0, 4, 0, -26), hud.prompt, ink);
        font(painter, 13);
        centered(painter, prompt.adjusted(0, 36, 0, -6), hud.controls, subdued);
    }
    return coverage.intersected(image.rect());
}

}
