#include "route_preview.hpp"
#include "course_theme.hpp"

#include <tubecity/main_view_model.hpp>

#include <QCoreApplication>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

QString tubecity::ui::districtName(int district)
{
    switch (district) {
    case 0: return QCoreApplication::translate("Route", "City Center");
    case 1: return QCoreApplication::translate("Route", "Harbor and Canal");
    case 2: return QCoreApplication::translate("Route", "Skyline and Gardens");
    case 3: return QCoreApplication::translate("Route", "Market and Towers");
    default: return {};
    }
}

tubecity::ui::RoutePreview::RoutePreview(MainViewModel& viewModel, QWidget* parent)
    : QWidget(parent)
    , viewModel_(viewModel)
{
    setMinimumHeight(200);
    setAccessibleName(tr("Tube lane diagram"));
    connect(&viewModel, &MainViewModel::laneChanged, this, [this] { update(); });
}

void tubecity::ui::RoutePreview::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), palette().brush(QPalette::Base));
    if (viewModel_.laneCount() == 0) {
        return;
    }
    painter.setRenderHint(QPainter::Antialiasing);

    const QPointF center = QRectF(rect()).center();
    const qreal radius = std::min(width() * 0.42, height() * 0.46);
    const int lanes = viewModel_.laneCount();
    const qreal laneAngle = 2 * std::numbers::pi_v<qreal> / lanes;
    const auto point = [&](int side, qreal scale, qreal offset = 0) {
        const qreal angle = (side + offset) * laneAngle;
        return center + QPointF(std::sin(angle), std::cos(angle)) * (radius * scale);
    };
    constexpr std::array rings{0.13, 0.20, 0.29, 0.41, 0.56, 0.75, 1.0};
    const int lane = viewModel_.lane();

    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().brush(QPalette::Highlight));
    painter.setOpacity(0.42);
    painter.drawPolygon(QPolygonF{
        point(lane, rings.front(), -0.5), point(lane, rings.front(), 0.5),
        point(lane, rings.back(), 0.5), point(lane, rings.back(), -0.5),
    });
    painter.setOpacity(1);
    painter.setBrush(Qt::NoBrush);
    painter.setOpacity(0.75);
    painter.setPen(QPen(palette().brush(QPalette::Midlight), 1));
    for (const qreal scale : rings) {
        QPolygonF ring;
        for (int side = 0; side < lanes; ++side) {
            ring << point(side, scale, 0.5);
        }
        painter.drawPolygon(ring);
    }
    for (int side = 0; side < lanes; ++side) {
        painter.drawLine(point(side, rings.front(), 0.5), point(side, rings.back(), 0.5));
    }
    painter.setOpacity(1);
    const qreal laneCenterScale = std::cos(laneAngle / 2);
    painter.setPen(QPen(palette().brush(QPalette::Link), 2));
    painter.drawLine(point(lane, rings.front() * laneCenterScale), point(lane, rings.back() * laneCenterScale));
    painter.setBrush(palette().brush(QPalette::Link));
    painter.drawEllipse(point(lane, 0.88 * laneCenterScale), 4, 4);
}

namespace {

using Pill = tubecity::MainViewModel::PillKind;

constexpr int sectorHeight = 144;
constexpr int sectorCount = 4;

struct PillStyle {
    QRgb color;
    const char* symbol;
};

PillStyle pillStyle(Pill kind)
{
    // These colors encode gameplay items on the map.
    switch (kind) {
    case Pill::Faster: return {qRgb(175, 235, 49), "+"};
    case Pill::Slower: return {qRgb(70, 132, 255), "−"};
    case Pill::Reset: return {qRgb(190, 140, 251), "↺"};
    case Pill::Points: return {qRgb(255, 113, 121), "×"};
    }
    return {qRgb(225, 225, 225), "?"};
}

}

tubecity::ui::RouteMap::RouteMap(const MainViewModel& viewModel, QWidget* parent)
    : QWidget(parent)
    , viewModel_(viewModel)
{
    setMinimumHeight(sectorHeight * sectorCount);
    setAccessibleName(tr("Expanded route map"));
    setAccessibleDescription(tr("%1 km, %2 junctions and %3 pills from departure to terminal.")
        .arg(QLocale().toString(viewModel_.lengthMeters() / 1000.0, 'f', 2))
        .arg(viewModel_.junctions().size()).arg(viewModel_.pills().size()));
}

void tubecity::ui::RouteMap::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    if (viewModel_.lengthMeters() == 0) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const qreal margin = 16;
    const qreal end = width() - margin;
    const quint32 sectorLength = viewModel_.lengthMeters() / sectorCount;
    const auto theme = palette();
    QFont markerFont = font();
    markerFont.setBold(true);

    for (int sector = 0; sector < sectorCount; ++sector) {
        const qreal top = sector * sectorHeight;
        const qreal y = top + 81;
        const quint32 startMeters = sector * sectorLength;
        const quint32 endMeters = startMeters + sectorLength;
        const auto x = [&](quint32 meters) {
            return margin + (end - margin) * static_cast<qreal>(meters - startMeters) / sectorLength;
        };

        painter.fillRect(QRectF(0, top, width(), sectorHeight - 8), theme.brush(QPalette::Base));
        painter.setPen(theme.color(QPalette::Text));
        painter.setFont(markerFont);
        const QRectF heading(margin, top + 8, width() - margin * 2, 24);
        painter.drawText(heading, Qt::AlignLeft | Qt::AlignVCenter, districtName(sector));
        painter.setFont(font());
        painter.setPen(theme.color(QPalette::PlaceholderText));
        const QLocale locale;
        painter.drawText(heading, Qt::AlignRight | Qt::AlignVCenter, tr("%1–%2 km")
            .arg(locale.toString(startMeters / 1000.0, 'f', 2), locale.toString(endMeters / 1000.0, 'f', 2)));

        painter.setPen(QPen(theme.brush(QPalette::Midlight), 2));
        painter.drawLine(QPointF(margin, y), QPointF(end, y));

        for (qsizetype index = 0; index < viewModel_.junctions().size(); ++index) {
            const auto& junction = viewModel_.junctions().at(index);
            if (junction.splitMeters < startMeters || junction.splitMeters >= endMeters) {
                continue;
            }
            const qreal left = x(junction.splitMeters);
            const qreal right = x(junction.mergeMeters);
            const qreal slant = (right - left) * 0.22;
            for (const int side : {-1, 0, 1}) {
                const qreal branchY = y + side * 23;
                const QPolygonF branch{
                    QPointF(left, y), QPointF(left + slant, branchY),
                    QPointF(right - slant, branchY), QPointF(right, y),
                };
                const auto tint = destinationTint(destinationAt(static_cast<std::size_t>(index), side));
                painter.setPen(QPen(QColor::fromRgbF(tint[0], tint[1], tint[2], .72f), 1.5));
                painter.drawPolyline(branch);
            }
        }

        painter.setFont(markerFont);
        for (const auto& pill : viewModel_.pills()) {
            if (pill.distanceMeters < startMeters || pill.distanceMeters >= endMeters) {
                continue;
            }
            // Stagger the departure pills above and below the main line to make the close spacing readable.
            constexpr std::array departureHeights{0.0, -15.0, 15.0, -33.0, 0.0, -15.0, 28.0, 15.0};
            const qreal level = pill.branch == 0 ? departureHeights[pill.lane] : pill.branch * 23.0;
            const QPointF point(x(pill.distanceMeters), y + level);
            const auto style = pillStyle(pill.kind);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor::fromRgb(style.color));
            painter.drawEllipse(point, 7, 7);
            painter.setPen(theme.color(QPalette::Base));
            painter.drawText(QRectF(point.x() - 8, point.y() - 9, 16, 18),
                Qt::AlignCenter, QString::fromUtf8(style.symbol));
        }
        painter.setFont(font());
        painter.setPen(theme.color(QPalette::Text));
        const QRectF stations(margin, top + 106, width() - margin * 2, 24);
        if (sector == 0) {
            painter.drawText(stations, Qt::AlignLeft | Qt::AlignVCenter, tr("Departure"));
        }
        if (sector == sectorCount - 1) {
            painter.drawText(stations, Qt::AlignRight | Qt::AlignVCenter, tr("Terminal"));
        }
    }
}
