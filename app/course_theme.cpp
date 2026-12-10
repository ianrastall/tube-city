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
    const char* spokenName;
    const char* colorName;
    Tint tint;
};

constexpr Theme themes[]{
    {QT_TRANSLATE_NOOP("Destination", "The Scenic Loop"), QT_TRANSLATE_NOOP("Dispatch", "Scenic Loop"),
        QT_TRANSLATE_NOOP("Dispatch", "lime"), {.65f, .88f, .21f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "Central"), QT_TRANSLATE_NOOP("Dispatch", "Central"),
        QT_TRANSLATE_NOOP("Dispatch", "white"), {.83f, .88f, .96f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Express"), QT_TRANSLATE_NOOP("Dispatch", "Express"),
        QT_TRANSLATE_NOOP("Dispatch", "gold"), {1.0f, .72f, .13f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Harbor"), QT_TRANSLATE_NOOP("Dispatch", "Harbor"),
        QT_TRANSLATE_NOOP("Dispatch", "teal"), {.08f, .81f, .77f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Skyline"), QT_TRANSLATE_NOOP("Dispatch", "Skyline"),
        QT_TRANSLATE_NOOP("Dispatch", "light blue"), {.42f, .60f, .99f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Gardens"), QT_TRANSLATE_NOOP("Dispatch", "Gardens"),
        QT_TRANSLATE_NOOP("Dispatch", "green"), {.12f, .81f, .38f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Overpass"), QT_TRANSLATE_NOOP("Dispatch", "Overpass"),
        QT_TRANSLATE_NOOP("Dispatch", "orange"), {.98f, .40f, .15f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Canal"), QT_TRANSLATE_NOOP("Dispatch", "Canal"),
        QT_TRANSLATE_NOOP("Dispatch", "blue"), {.14f, .39f, .98f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Market"), QT_TRANSLATE_NOOP("Dispatch", "Market"),
        QT_TRANSLATE_NOOP("Dispatch", "pink"), {.98f, .29f, .55f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Towers"), QT_TRANSLATE_NOOP("Dispatch", "Towers"),
        QT_TRANSLATE_NOOP("Dispatch", "violet"), {.72f, .28f, .95f, 1}},
    {QT_TRANSLATE_NOOP("Destination", "The Terminal"), QT_TRANSLATE_NOOP("Dispatch", "Terminal"),
        QT_TRANSLATE_NOOP("Dispatch", "ivory"), {.90f, .91f, .88f, 1}},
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

QString junctionAnnouncement(std::size_t junction)
{
    const auto& first = themes[static_cast<std::size_t>(destinationAt(junction, -1))];
    const auto& second = themes[static_cast<std::size_t>(destinationAt(junction, 0))];
    const auto& third = themes[static_cast<std::size_t>(destinationAt(junction, 1))];
    const auto spoken = [](const char* word) { return QCoreApplication::translate("Dispatch", word); };
    return QCoreApplication::translate("Dispatch", "%1 for %2, %3 for %4, %5 for %6.")
        .arg(spoken(first.colorName), spoken(first.spokenName), spoken(second.colorName), spoken(second.spokenName),
            spoken(third.colorName), spoken(third.spokenName));
}

QString districtName(int district)
{
    switch (district) {
    case 0: return QCoreApplication::translate("Route", "City Center");
    case 1: return QCoreApplication::translate("Route", "Harbor and Canal");
    case 2: return QCoreApplication::translate("Route", "Skyline and Gardens");
    case 3: return QCoreApplication::translate("Route", "Market and Towers");
    default: return {};
    }
}

}
