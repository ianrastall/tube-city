#include "course_theme.hpp"

#include <QCoreApplication>

namespace tubecity::ui {
namespace {

using enum Destination;
constexpr Destination destinations[][3]{
    {Scenic, Central, Express}, {Gardens, Harbor, Skyline}, {Overpass, Central, Canal},
    {Market, Express, Harbor}, {Scenic, Central, Towers}, {Skyline, Express, Gardens},
    {Canal, Harbor, Overpass}, {Harbor, Central, Canal}, {Gardens, Harbor, Express},
    {Canal, Overpass, Harbor}, {Scenic, Harbor, Market}, {Overpass, Canal, Skyline},
    {Gardens, Skyline, Express}, {Scenic, Central, Towers}, {Gardens, Skyline, Overpass},
    {Canal, Express, Gardens}, {Skyline, Central, Scenic}, {Gardens, Skyline, Market},
    {Market, Towers, Express}, {Canal, Market, Towers}, {Scenic, Towers, Market},
    {Market, Express, Overpass}, {Gardens, Towers, Market}, {Market, Terminal, Towers},
};

struct Theme {
    const char* name;
    Tint tint;
};

constexpr Theme themes[]{
    {QT_TRANSLATE_NOOP("Destination", "The Scenic Loop"), {.56f, .71f, .42f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "Central"), {.68f, .66f, .76f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Express"), {.94f, .65f, .24f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Harbor"), {.21f, .68f, .70f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Skyline"), {.58f, .58f, .89f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Gardens"), {.33f, .66f, .43f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Overpass"), {.86f, .48f, .25f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Canal"), {.28f, .48f, .80f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Market"), {.92f, .46f, .58f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Towers"), {.52f, .41f, .69f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Terminal"), {.90f, .91f, .88f, 1}},
};

}

Destination destinationAt(std::size_t junction, int branch)
{
    return junction < std::size(destinations) ? destinations[junction][branch + 1] : Destination::Terminal;
}

const Tint& destinationTint(Destination destination)
{
    return themes[static_cast<std::size_t>(destination)].tint;
}

QString destinationName(Destination destination)
{
    return QCoreApplication::translate("Destination", themes[static_cast<std::size_t>(destination)].name);
}

}
