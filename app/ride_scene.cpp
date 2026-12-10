#include "ride_scene.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace tubecity::ui {

Vector3 operator+(Vector3 a, Vector3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vector3 operator-(Vector3 a, Vector3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vector3 operator*(Vector3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
Vector3 cross(Vector3 a, Vector3 b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Vector3 unit(Vector3 v)
{
    const float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return length > 0 ? v * (1.0f / length) : Vector3{0, 1, 0};
}

Vector3 TubePose::at(float angle, float radius) const
{
    return center + right * (radius * std::sin(angle)) - up * (radius * std::cos(angle));
}

namespace {

constexpr float pi = std::numbers::pi_v<float>;
constexpr Tint cobalt{0.19f, 0.36f, 0.49f, 1};
constexpr Tint pearl{0.44f, 0.62f, 0.69f, 1};
constexpr Tint frameBlue{0.24f, 0.38f, 0.49f, 1};
constexpr Tint amber{0.98f, 0.50f, 0.20f, 1};
constexpr Tint mint{0.27f, 0.77f, 0.66f, 1};
constexpr Tint pale{0.77f, 0.88f, 0.91f, 1};
constexpr Tint pills[]{{0.49f, 0.98f, 0.055f, 1}, {0.035f, 0.25f, 1.0f, 1},
    {0.71f, 0.48f, 1.0f, 1}, {1.0f, 0.30f, 0.36f, 1}};
constexpr Vector3 worldUp{0, 1, 0};
constexpr std::array landmarkOffsets{302.0f, 2940.0f, 5880.0f};

struct TubeFinish {
    Tint glass;
    Tint rib;
    Tint rail;
};

constexpr TubeFinish tubeFinishes[]{
    {{.30f, .44f, .60f, .15f}, {.61f, .48f, .39f, 1}, {1, .66f, .33f, 1}},
    {{.20f, .52f, .52f, .14f}, {.36f, .61f, .63f, 1}, {.37f, .82f, .88f, 1}},
    {{.20f, .47f, .65f, .13f}, {.71f, .77f, .71f, 1}, {.79f, .86f, 1, 1}},
    {{.30f, .26f, .61f, .17f}, {.42f, .27f, .56f, 1}, {1, .35f, .72f, 1}},
};

int districtAt(float distance)
{
    return std::clamp(static_cast<int>(distance / sectorLength), 0, 3);
}

const SceneJunction* junctionAt(const SceneRoute& route, float distance)
{
    const auto found = std::lower_bound(route.junctions.begin(), route.junctions.end(), distance,
        [](const SceneJunction& j, float s) { return j.merge < s; });
    return found != route.junctions.end() && distance >= found->split ? &*found : nullptr;
}

bool approachingSplit(const SceneRoute& route, float distance)
{
    const auto found = std::lower_bound(route.junctions.begin(), route.junctions.end(), distance,
        [](const SceneJunction& j, float s) { return j.split < s; });
    return found != route.junctions.end() && found->split - distance < 155;
}

Vector3 centerAt(const SceneRoute& route, float s, int branch)
{
    Vector3 center{
        16.0f * std::sin(s / 119.0f) + 28.0f * std::sin(s / 341.0f),
        24.0f + 6.0f * std::sin(s / 154.0f) + 12.0f * std::sin(s / 573.0f),
        s,
    };
    if (const auto* j = junctionAt(route, s); branch && j) {
        const float travel = s - j->split;
        const float fade = std::clamp(std::min(travel, j->merge - s) / 145.0f, 0.0f, 1.0f);
        const float smooth = fade * fade * (3.0f - 2.0f * fade);
        const float dir = static_cast<float>(branch);
        center.x += dir * smooth * 35.0f;
        center.y += smooth * (dir > 0 ? 13.0f : -5.0f);
    }
    return center;
}

void face(Mesh& mesh, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 normal,
    Tint tint, Surface surface = Surface::Metal, float u = 1, float v = 1)
{
    const Vertex va{a, normal, tint, 0, 0, surface};
    const Vertex vb{b, normal, tint, u, 0, surface};
    const Vertex vc{c, normal, tint, u, v, surface};
    const Vertex vd{d, normal, tint, 0, v, surface};
    mesh.insert(mesh.end(), {va, vb, vc, va, vc, vd});
}

void box(Mesh& mesh, Vector3 p, Vector3 size, Tint color, Surface walls = Surface::Metal)
{
    const auto a = p;
    const auto b = p + Vector3{size.x, 0, 0};
    const auto c = p + Vector3{size.x, 0, size.z};
    const auto d = p + Vector3{0, 0, size.z};
    const auto h = Vector3{0, size.y, 0};
    face(mesh, a, b, b + h, a + h, {0, 0, -1}, color, walls, size.x, size.y);
    face(mesh, b, c, c + h, b + h, {1, 0, 0}, color, walls, size.z, size.y);
    face(mesh, c, d, d + h, c + h, {0, 0, 1}, color, walls, size.x, size.y);
    face(mesh, d, a, a + h, d + h, {-1, 0, 0}, color, walls, size.z, size.y);
    face(mesh, a + h, b + h, c + h, d + h, worldUp, color);
}

void beam(Mesh& mesh, Vector3 a, Vector3 b, float width, Tint tint, Surface material = Surface::Metal)
{
    const auto along = unit(b - a);
    const auto across = unit(cross(along, std::abs(along.y) > .94f ? Vector3{1, 0, 0} : worldUp));
    const auto vertical = unit(cross(along, across));
    const std::array corners{
        (across + vertical) * (width * .5f), (vertical - across) * (width * .5f),
        (across + vertical) * (-width * .5f), (across - vertical) * (width * .5f),
    };
    for (size_t edge = 0; edge < corners.size(); ++edge) {
        const auto u = corners[edge];
        const auto v = corners[(edge + 1) % corners.size()];
        face(mesh, a + u, a + v, b + v, b + u, unit(u + v), tint, material);
    }
}

void frustum(Mesh& mesh, Vector3 base, float low, float high, float height, Tint tint,
    Surface material = Surface::Metal, int sides = 16)
{
    const float step = 2.0f * pi / static_cast<float>(sides);
    for (int side = 0; side < sides; ++side) {
        const float angle = static_cast<float>(side) * step;
        const Vector3 a{std::sin(angle), 0, std::cos(angle)};
        const Vector3 b{std::sin(angle + step), 0, std::cos(angle + step)};
        const auto top = base + Vector3{0, height, 0};
        face(mesh, base + a * low, base + b * low, top + b * high, top + a * high,
            unit((a + b) * .5f + worldUp * ((low - high) / height)), tint, material);
    }
}

void ribbon(Mesh& mesh, const TubePose& from, const TubePose& to, float left, float right,
    float radius, Tint color, Surface surface)
{
    const auto a = from.at(left, radius);
    const auto b = from.at(right, radius);
    face(mesh, a, b, to.at(right, radius), to.at(left, radius),
        unit((a + b) * 0.5f - from.center), color, surface);
}

void ring(Mesh& mesh, const TubePose& a, const TubePose& b, float step, Tint tint)
{
    const int sides = static_cast<int>(2.0f * pi / step + 0.5f);
    for (int side = 0; side < sides; ++side) {
        const float angle = static_cast<float>(side) * step;
        ribbon(mesh, a, b, angle, angle + step, tubeRadius - 0.035f, tint, Surface::Metal);
    }
}

void structuralRing(Mesh& mesh, const TubePose& a, const TubePose& b, Tint tint, Tint lamps)
{
    constexpr float step = pi / 16.0f;
    ring(mesh, a, b, step, tint);
    for (int side = 0; side < 8; ++side) {
        const float angle = laneAngle * static_cast<float>(side) + laneAngle * .5f;
        const float width = side % 2 == 0 ? .059f : .034f;
        ribbon(mesh, a, b, angle - width, angle + width, 3.375f, frameBlue, Surface::Metal);
        ribbon(mesh, a, b, angle - .018f, angle + .018f, 3.365f, lamps, Surface::Light);
    }
}

void tube(SceneChunk& chunk, const SceneRoute& route, float start, float end, int branch)
{
    constexpr int sides = 32;
    constexpr float slice = 2.0f * pi / sides;
    constexpr float pitch = 6.0f;
    for (float s = start; s < end; s += pitch) {
        const float next = std::min(s + pitch, end);
        const TubePose a = tubePose(route, s, branch);
        const TubePose b = tubePose(route, next, branch);
        const float glassWidth = next - s;
        const auto* junction = junctionAt(route, s);
        const bool throat = branch == 0 && junction
            && std::min(s - junction->split, junction->merge - s) < 54;
        const bool guideLanes = branch == 0 && approachingSplit(route, s);
        const auto& style = tubeFinishes[districtAt(s)];
        const Tint accent = branch < 0 ? mint : (branch > 0 ? amber : style.rail);
        const auto longitudinal = tubePose(route, s + std::min(3.7f, glassWidth), branch);
        for (int side = 0; side < sides; ++side) {
            const float angle = slice * static_cast<float>(side);
            if (throat && std::abs(std::sin(angle + slice * 0.5f)) > 0.55f) {
                continue;
            }
            ribbon(chunk.glass, a, b, angle, angle + slice, tubeRadius,
                style.glass, Surface::Glass);
        }
        const bool wideRing = static_cast<int>(s / pitch) % 4 == 0;
        const auto rib = tubePose(route, s + std::min(wideRing ? 0.19f : 0.055f, glassWidth), branch);
        if (!throat && wideRing) {
            structuralRing(chunk.opaque, a, rib, style.rib, style.rail);
            if (glassWidth > .43f) {
                const auto collarA = tubePose(route, s + .30f, branch);
                const auto collarB = tubePose(route, s + .42f, branch);
                ring(chunk.opaque, collarA, collarB, slice, frameBlue);
            }
        } else if (!throat) {
            ring(chunk.opaque, a, rib, slice, frameBlue);
        }
        for (int lane = 0; lane < 8; ++lane) {
            const float angle = static_cast<float>(lane) * laneAngle;
            ribbon(chunk.opaque, a, b, angle - 0.396f, angle - 0.377f, 3.438f, style.rib, Surface::Metal);
            ribbon(chunk.opaque, a, b, angle - 0.043f, angle + 0.043f, 3.464f, cobalt, Surface::Metal);
            const Tint lightColor = guideLanes && lane % 4 != 0 ? (lane < 4 ? amber : mint) : accent;
            const float width = guideLanes ? .023f : .011f;
            ribbon(chunk.opaque, a, longitudinal, angle - width, angle + width, 3.42f, lightColor, Surface::Light);
        }
    }
}

std::uint32_t scramble(std::uint32_t value)
{
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    return value ^ (value >> 16);
}

float sample(int index, unsigned salt)
{
    return static_cast<float>(scramble(static_cast<unsigned>(index) + salt) & 0xffffu) / 65535.0f;
}

void tower(Mesh& mesh, Vector3 p, float width, float depth, float height, Tint color,
    Surface facade, bool stepped, bool foreground)
{
    if (stepped && height > 23) {
        const float firstRoof = height * .64f;
        box(mesh, p, {width, firstRoof, depth}, color, facade);
        box(mesh, p + Vector3{-.22f, firstRoof, -.22f}, {width + .44f, .38f, depth + .44f}, pearl);
        box(mesh, p + Vector3{width * .14f, firstRoof, depth * .12f},
            {width * .71f, height - firstRoof, depth * .70f}, color, facade);
        box(mesh, p + Vector3{width * .25f, height, depth * .27f}, {width * .48f, 2.1f, depth * .40f}, frameBlue);
    } else {
        box(mesh, p, {width, height, depth}, color, facade);
        box(mesh, p + Vector3{-.22f, height - .65f, -.22f}, {width + .44f, .82f, depth + .44f}, pearl);
    }
    if (!foreground || height < 8) {
        return;
    }
    const float finHeight = stepped ? height * .62f : height * .95f;
    for (float fraction : {.12f, .46f, .81f}) {
        box(mesh, p + Vector3{width * fraction, .2f, -.20f}, {.22f, finHeight, .38f}, color);
        box(mesh, p + Vector3{-.20f, .2f, depth * fraction}, {.38f, finHeight, .22f}, color);
    }
    const float crownWidth = std::min(width * .36f, 4.0f);
    box(mesh, p + Vector3{width * .32f, height + (stepped ? 2.0f : 0.0f), depth * .35f},
        {crownWidth, 1.7f, depth * .29f}, frameBlue);
    if (facade != Surface::Brick) {
        box(mesh, p + Vector3{width * .49f, height + 2, depth * .47f}, {.27f, 6, .27f}, pearl);
        box(mesh, p + Vector3{width * .49f - .13f, height + 8, depth * .47f - .13f},
            {.52f, .32f, .52f}, amber, Surface::Light);
    } else {
        for (float story = 6.0f; story < height * .83f; story += 6.6f) {
            box(mesh, p + Vector3{width * .10f, story, -.85f},
                {width * .8f, .28f, 1.2f}, pearl);
        }
    }
}

void crane(Mesh& mesh, Vector3 origin)
{
    constexpr Tint paint{.54f, .38f, .21f, 1};
    box(mesh, origin, {1.25f, 18.5f, 1.25f}, paint);
    box(mesh, origin + Vector3{-3.5f, 17.3f, -.25f}, {21.0f, .9f, 1.7f}, paint);
    box(mesh, origin + Vector3{12.0f, 12, .5f}, {.13f, 5.3f, .13f}, pearl);
    box(mesh, origin + Vector3{11.45f, 11.2f, -.05f}, {1.2f, .8f, 1.2f}, cobalt);
    box(mesh, origin + Vector3{16.4f, 18, .55f}, {.38f, .42f, .38f}, amber, Surface::Light);
}

void crown(Mesh& mesh, Vector3 center, float radius, Tint color)
{
    for (int side = 0; side < 8; ++side) {
        const float angle = laneAngle * static_cast<float>(side);
        const auto a = center + Vector3{std::cos(angle) * radius, 0, std::sin(angle) * radius};
        const auto b = center + Vector3{std::cos(angle + laneAngle) * radius, 0, std::sin(angle + laneAngle) * radius};
        const auto tip = center + Vector3{0, radius * 1.55f, 0};
        face(mesh, a, b, tip, tip, unit(cross(b - a, tip - a) * -1.0f), color);
    }
}

void trees(Mesh& mesh, Vector3 origin, int count, float separation)
{
    constexpr Tint greens[]{{.14f, .37f, .18f, 1}, {.26f, .48f, .21f, 1}, {.26f, .37f, .14f, 1}};
    for (int index = 0; index < count; ++index) {
        const auto p = origin + Vector3{0, 0, separation * static_cast<float>(index)};
        box(mesh, p, {.25f, 2.65f, .25f}, {.31f, .22f, .14f, 1});
        crown(mesh, p + Vector3{.13f, 1.7f, .13f}, 1.91f, greens[index % 3]);
    }
}

void sunsetViaduct(Mesh& mesh, Vector3 center)
{
    const float deckY = center.y + 24.0f;
    constexpr Tint sandstone{.68f, .41f, .26f, 1};
    for (float side : {-1.f, 1.f}) {
        auto foot = Vector3{center.x + side * 52, 0, center.z};
        box(mesh, foot + Vector3{-7, 0, -6}, {14, deckY + 17, 12}, sandstone, Surface::Facade);
        box(mesh, foot + Vector3{-8, deckY + 13, -7}, {16, 3.4f, 14}, pearl);
        box(mesh, foot + Vector3{-5, deckY + 17, -5}, {10, 8, 10}, sandstone, Surface::CurtainWall);
        frustum(mesh, foot + Vector3{0, deckY + 25, 0}, 4.3f, .7f, 10.0f, sandstone);
        box(mesh, foot + Vector3{-.25f, deckY + 35, -.25f}, {.5f, 5, .5f}, amber, Surface::Light);
    }
    box(mesh, {center.x - 52, deckY, center.z - 5}, {104, 1.8f, 10}, sandstone);
    for (float z : {center.z - 5, center.z + 5}) {
        for (int panel = 0; panel < 13; ++panel) {
            const float x = center.x - 52 + static_cast<float>(panel) * 8;
            beam(mesh, {x, deckY + 2, z}, {x + 4, deckY + 8, z}, .26f, pearl);
            beam(mesh, {x + 4, deckY + 8, z}, {x + 8, deckY + 2, z}, .26f, pearl);
            beam(mesh, {x, deckY + 2.1f, z}, {x + 8, deckY + 2.1f, z}, .18f, amber, Surface::Light);
        }
    }
}

void harborBeacon(SceneChunk& chunk, Vector3 center)
{
    const Vector3 base{center.x + 54, 1, center.z - 3};
    auto& mesh = chunk.opaque;
    box(mesh, base + Vector3{-8, -2, -9}, {18, 2.5f, 21}, frameBlue);
    frustum(mesh, base, 5.7f, 3.5f, 34, {.62f, .66f, .61f, 1});
    frustum(mesh, base + Vector3{0, 16, 0}, 4.8f, 4.54f, 3.1f, {.52f, .16f, .12f, 1});
    frustum(mesh, base + Vector3{0, 34, 0}, 4.2f, 4.2f, .75f, cobalt);
    frustum(chunk.glass, base + Vector3{0, 35, 0}, 3.1f, 3.1f, 5.3f, {.26f, .59f, .59f, .22f}, Surface::Glass);
    frustum(mesh, base + Vector3{0, 36, 0}, 1.8f, 1.8f, 2.4f, amber, Surface::Light);
    frustum(mesh, base + Vector3{0, 40.3f, 0}, 3.7f, 0, 5.8f, cobalt);
    const Vector3 landing{center.x - 54, 1.8f, center.z - 13};
    box(mesh, landing, {8, .8f, 35}, frameBlue);
    for (int berth = 0; berth < 4; ++berth) {
        const auto lamp = landing + Vector3{.6f, .8f, 4 + 8.0f * static_cast<float>(berth)};
        box(mesh, lamp, {.16f, 2.9f, .16f}, pearl);
        box(mesh, lamp + Vector3{-.18f, 2.9f, -.18f}, {.51f, .31f, .51f}, mint, Surface::Light);
    }
}

void skyGarden(SceneChunk& chunk, Vector3 center)
{
    auto& mesh = chunk.opaque;
    constexpr Tint limestone{.78f, .79f, .64f, 1};
    const Vector3 base{center.x - 57, 0, center.z - 4};
    for (int terrace = 0; terrace < 3; ++terrace) {
        const float step = static_cast<float>(terrace);
        const auto p = base + Vector3{-4 * step, 6 * step, -2 * step};
        box(mesh, p + Vector3{-11, 0, -15}, {21, 5.4f, 31}, limestone);
        box(mesh, p + Vector3{-10, 5.4f, -14}, {19, .45f, 29}, {.36f, .49f, .22f, 1});
        trees(mesh, p + Vector3{6.5f, 5.8f, -12}, 6, 4.9f);
    }
    const auto canopy = base + Vector3{-7, 20, 1};
    frustum(chunk.glass, canopy, 14, 8, 6, {.25f, .55f, .65f, .36f}, Surface::Glass, 20);
    frustum(chunk.glass, canopy + Vector3{0, 6, 0}, 8, 0, 4.2f, {.28f, .61f, .69f, .34f}, Surface::Glass, 20);
    for (int rib = 0; rib < 10; ++rib) {
        const float angle = static_cast<float>(rib) * pi / 5;
        const Vector3 radial{std::sin(angle), 0, std::cos(angle)};
        beam(mesh, canopy + radial * 14, canopy + radial * 8 + Vector3{0, 6, 0}, .24f, limestone);
        beam(mesh, canopy + radial * 8 + Vector3{0, 6, 0}, canopy + Vector3{0, 10.2f, 0}, .24f, limestone);
    }
    frustum(mesh, {center.x + 55, 0, center.z + 17}, 6.4f, 1.8f, 68, pearl);
}

void clockMarket(Mesh& mesh, Vector3 center)
{
    const Vector3 base{center.x + 54, 0, center.z};
    constexpr Tint brick{.48f, .25f, .22f, 1};
    const float towerHeight = std::max(51.0f, center.y + 27.0f);
    box(mesh, base + Vector3{-5, 0, -4}, {10, towerHeight, 8}, brick, Surface::Brick);
    box(mesh, base + Vector3{-5.5f, towerHeight - 1.3f, -4.5f}, {11, 1.9f, 9}, pearl);
    frustum(mesh, base + Vector3{0, towerHeight + .5f, 0}, 5.2f, .4f, 10, brick);
    const auto dial = base + Vector3{0, towerHeight - 6, -4.12f};
    for (int mark = 0; mark < 12; ++mark) {
        const float angle = static_cast<float>(mark) * pi / 6;
        const auto radial = Vector3{std::sin(angle), std::cos(angle), 0};
        beam(mesh, dial + radial * 2.55f, dial + radial * 3.05f, .24f, amber, Surface::Light);
    }
    beam(mesh, dial, dial + Vector3{-.77f, 1.6f, 0}, .21f, amber, Surface::Light);
    beam(mesh, dial, dial + Vector3{2.10f, .76f, 0}, .15f, pale, Surface::Light);
    for (int stall = 0; stall < 8; ++stall) {
        const float z = center.z - 28 + static_cast<float>(stall) * 6.5f;
        const auto p = Vector3{center.x - 52, std::max(1.0f, center.y - 19), z};
        box(mesh, p + Vector3{-9, -1.5f, 0}, {13, 1.5f, 6.2f}, frameBlue);
        beam(mesh, p + Vector3{2, 0, .2f}, p + Vector3{2, 4, .2f}, .18f, pearl);
        beam(mesh, p + Vector3{-6.5f, 0, 6}, p + Vector3{-6.5f, 4.8f, 6}, .18f, pearl);
        face(mesh, p + Vector3{-7, 4.8f, 0}, p + Vector3{2.8f, 4.0f, 0},
            p + Vector3{2.8f, 4.0f, 6.2f}, p + Vector3{-7, 4.8f, 6.2f},
            worldUp, stall % 2 == 0 ? Tint{.64f, .16f, .33f, 1} : Tint{.15f, .48f, .55f, 1});
        box(mesh, p + Vector3{2.5f, 3.3f, 1.1f}, {.35f, .7f, .35f}, amber, Surface::Light);
        box(mesh, p + Vector3{2.5f, 3.3f, 4.6f}, {.35f, .7f, .35f}, amber, Surface::Light);
    }
}

void landmarks(SceneChunk& chunk, const SceneRoute& route, float start, float end)
{
    for (int district = 0; district < 4; ++district) {
        for (float landmark : landmarkOffsets) {
            const float position = static_cast<float>(district) * sectorLength + landmark;
            if (position < start || position >= end) {
                continue;
            }
            const auto center = centerAt(route, position, 0);
            switch (district) {
            case 0: sunsetViaduct(chunk.opaque, center); break;
            case 1: harborBeacon(chunk, center); break;
            case 2: skyGarden(chunk, center); break;
            case 3: clockMarket(chunk.opaque, center); break;
            }
        }
    }
}

void city(Mesh& mesh, const SceneRoute& route, float start, float end)
{
    const int district = districtAt(start);
    constexpr Tint grounds[]{{.23f, .25f, .30f, 1}, {.12f, .31f, .33f, 1},
        {.27f, .39f, .24f, 1}, {.27f, .22f, .28f, 1}};
    face(mesh, {-370, -1, start}, {370, -1, start}, {370, -1, end}, {-370, -1, end},
        worldUp, grounds[district], district == 1 ? Surface::Water : Surface::Ground, 740, end - start);
    constexpr Tint walls[][3]{
        {{.49f, .44f, .40f, 1}, {.35f, .44f, .56f, 1}, {.59f, .46f, .39f, 1}},
        {{.33f, .52f, .51f, 1}, {.37f, .47f, .49f, 1}, {.57f, .60f, .51f, 1}},
        {{.63f, .71f, .66f, 1}, {.36f, .53f, .59f, 1}, {.56f, .64f, .49f, 1}},
        {{.47f, .30f, .29f, 1}, {.30f, .34f, .54f, 1}, {.47f, .35f, .48f, 1}},
    };
    for (int slot = 0; slot < 5; ++slot) {
        const float z = start + 11.0f + static_cast<float>(slot) * 27.0f;
        if (z >= end) {
            break;
        }
        const auto center = centerAt(route, z, 0);
        const float local = z - static_cast<float>(district) * sectorLength;
        const bool landmarkBlock = std::ranges::any_of(landmarkOffsets,
            [local](float position) { return std::abs(position - local) < 49; });
        const Vector3 pier{center.x - 0.65f, -1, z - 0.65f};
        box(mesh, pier, {1.3f, center.y - 3.0f, 1.3f}, frameBlue);
        box(mesh, pier + Vector3{-2.0f, center.y - 5.0f, -1.2f}, {5.3f, 0.55f, 3.7f}, pearl);
        for (int side : {-1, 1}) {
            for (int row = 0; row < 4; ++row) {
                if (landmarkBlock && row < 2) {
                    continue;
                }
                const int index = (static_cast<int>(start) + slot * 101) * 31 + side * 559 + row * 107;
                const auto offset = 50.0f + 31.0f * static_cast<float>(row) + 21.0f * sample(index, 3);
                const float width = 9.0f + 16.0f * sample(index, 71);
                const float depth = 8.0f + 13.0f * sample(index, 313);
                const float x = center.x + static_cast<float>(side) * offset - (side < 0 ? width : 0);
                const auto style = scramble(static_cast<unsigned>(index)) % 3;
                const auto color = walls[district][style];
                float height = 12.0f + 66.0f * sample(index, 951);
                if (district == 2) {
                    height *= row == 0 ? 0.46f : 1.45f;
                } else if (district == 1) {
                    height *= row == 0 ? 0.25f : 0.65f;
                    if (row < 2) {
                        box(mesh, {x - 5, -1, z - 5}, {width + 10, 2.1f, depth + 10}, frameBlue);
                    }
                } else if (district == 3 && row == 0) {
                    height *= 0.19f;
                }
                const auto facade = district == 3 || (district == 1 && row == 0) ? Surface::Brick
                    : (style == 1 || district == 2 ? Surface::CurtainWall : Surface::Facade);
                tower(mesh, {x, 0.5f, z}, width, depth, height, color, facade, style != 2, row < 2);
                if (district == 1 && row == 0 && slot % 3 == 0) {
                    crane(mesh, {x - 4.0f, 1.2f, z - 3.4f});
                }
                if (district == 3 && row == 0) {
                    box(mesh, {x - 1.5f, 3.0f, z - 1}, {width + 3, .5f, 3.0f}, slot % 2 == 0 ? amber : mint);
                }
                if ((district == 2 || district == 3) && row == 0) {
                    trees(mesh, {x - 4, -1, z}, 3, 4);
                }
            }
        }
    }
}

void pillGlyph(Mesh& mesh, unsigned kind, Vector3 origin, Vector3 horizontal, Vector3 vertical,
    Vector3 normal, Tint tint, float weight)
{
    const auto stroke = [&](float ax, float ay, float bx, float by) {
        const auto a = origin + horizontal * ax + vertical * ay;
        const auto b = origin + horizontal * bx + vertical * by;
        const auto across = unit(cross(normal, b - a)) * weight;
        face(mesh, a + across, a - across, b - across, b + across, normal, tint, Surface::PillCue);
    };
    switch (kind) {
    case 0:
        stroke(0, -.78f, 0, .78f);
        [[fallthrough]];
    case 1:
        stroke(-.78f, 0, .78f, 0);
        break;
    case 2:
        stroke(0, -.92f, -.83f, 0);
        stroke(-.83f, 0, 0, .92f);
        stroke(0, .92f, .83f, 0);
        stroke(.83f, 0, 0, -.92f);
        break;
    default:
        stroke(-.64f, -.64f, .64f, .64f);
        stroke(-.64f, .64f, .64f, -.64f);
    }
}

void capsule(Mesh& mesh, const TubePose& pose, const ScenePill& pill)
{
    const Tint color = pills[pill.kind];
    const float angle = static_cast<float>(pill.lane) * laneAngle;
    const Vector3 radial = unit(pose.at(angle, 1) - pose.center);
    const Vector3 across = unit(cross(radial, pose.forward));
    const Vector3 center = pose.at(angle, 2.22f);
    const bool braking = pill.kind == 1;
    const int sides = braking ? 8 : 12;
    const float step = 2.0f * pi / static_cast<float>(sides);
    const float length = braking ? .40f : .77f;
    const float width = braking ? .70f : .53f;
    for (int side = 0; side < sides; ++side) {
        const float a = step * static_cast<float>(side);
        const auto normal = [&](float t) { return across * std::sin(t) + radial * std::cos(t); };
        const auto aroundA = normal(a);
        const auto aroundB = normal(a + step);
        for (int band = 0; band < 8; ++band) {
            const float t0 = -pi / 2 + pi * static_cast<float>(band) / 8.0f;
            const float t1 = t0 + pi / 8.0f;
            const auto point = [&](float t, Vector3 around) {
                return center + pose.forward * (std::sin(t) * length) + around * (std::cos(t) * width);
            };
            face(mesh, point(t0, aroundA), point(t0, aroundB), point(t1, aroundB), point(t1, aroundA),
                unit((aroundA + aroundB) * std::cos(t0) + pose.forward * (2 * std::sin(t0))), color,
                band == 3 || band == 4 ? Surface::PillCue : Surface::Metal);
        }
    }
    const auto front = center - pose.forward * (length + .008f);
    pillGlyph(mesh, pill.kind, front, across * .37f, radial * .37f, pose.forward * -1.0f, pale, .042f);
}

void guide(Mesh& mesh, const SceneRoute& route, const ScenePill& pill, float start, float end)
{
    const float angle = static_cast<float>(pill.lane) * laneAngle;
    for (float s : {pill.distance - 84, pill.distance - 62, pill.distance - 40, pill.distance - 18}) {
        if (s < start || s >= end) {
            continue;
        }
        const auto a = tubePose(route, s, pill.branch);
        const auto b = tubePose(route, s + 4, pill.branch);
        const auto tint = pills[pill.kind];
        ribbon(mesh, a, b, angle - .224f, angle + .224f, 3.40f, {.087f, .11f, .14f, 1}, Surface::Metal);
        ribbon(mesh, a, b, angle - .224f, angle - .199f, 3.36f, tint, Surface::PillCue);
        ribbon(mesh, a, b, angle + .199f, angle + .224f, 3.36f, tint, Surface::PillCue);
        const auto middle = tubePose(route, s + 2, pill.branch);
        const auto normal = unit(middle.center - middle.at(angle, 1));
        const auto tangent = unit(cross(middle.forward, normal)) * .82f;
        // A flat plate spans a chord of the tube, so its symbol sits inside that chord.
        pillGlyph(mesh, pill.kind, middle.at(angle, 3.23f), tangent,
            middle.forward * 1.8f, normal, tint, .10f);
    }
}

}

TubePose tubePose(const SceneRoute& route, float distance, int branch)
{
    const Vector3 forward = unit(centerAt(route, distance + 0.5f, branch) - centerAt(route, distance - 0.5f, branch));
    const Vector3 right = unit(cross(worldUp, forward));
    return {centerAt(route, distance, branch), right, unit(cross(forward, right)), forward};
}

SceneChunk buildSceneChunk(const SceneRoute& route, int chunk)
{
    SceneChunk result;
    result.opaque.reserve(24000);
    result.glass.reserve(16000);
    const float start = static_cast<float>(chunk * chunkLength);
    const float end = std::min(start + chunkLength, route.length);
    city(result.opaque, route, start, end);
    landmarks(result, route, start, end);
    tube(result, route, start, end, 0);
    for (const auto& junction : route.junctions) {
        const float begin = std::max(start, junction.split + 33);
        const float finish = std::min(end, junction.merge - 33);
        if (begin < finish) {
            tube(result, route, begin, finish, -1);
            tube(result, route, begin, finish, 1);
        }
    }
    for (const auto& pill : route.pills) {
        guide(result.opaque, route, pill, start, end);
    }
    if (chunk == 0 || end == route.length) {
        const float platformStart = chunk == 0 ? 2.0f : route.length - 100.0f;
        for (float s = platformStart; s < platformStart + 75; s += 7.0f) {
            const auto a = tubePose(route, s, 0);
            const auto b = tubePose(route, s + 0.42f, 0);
            ring(result.opaque, a, b, 2.0f * pi / 32, pearl);
            ribbon(result.opaque, a, tubePose(route, s + 6.8f, 0), -0.93f, -0.87f, 3.39f, amber, Surface::Light);
            ribbon(result.opaque, a, tubePose(route, s + 6.8f, 0), 0.87f, 0.93f, 3.39f, amber, Surface::Light);
        }
    }
    return result;
}

Mesh buildCraft(const TubePose& pose, float roll)
{
    Mesh mesh;
    mesh.reserve(48);
    const float angle = roll * laneAngle;
    const auto down = unit(pose.at(angle, 1) - pose.center);
    const auto across = unit(cross(pose.forward, down));
    const auto base = pose.center + down * 2.50f;
    const auto point = [&](float side, float height, float forward) {
        return base + across * side - down * height + pose.forward * forward;
    };
    const Vector3 nose = point(0, 0.12f, 1.48f);
    const Vector3 l = point(-0.76f, 0, -0.52f);
    const Vector3 r = point(0.76f, 0, -0.52f);
    const Vector3 roof = point(0, 0.41f, -0.18f);
    face(mesh, l, roof, nose, nose, across * -1.0f, pearl);
    face(mesh, r, nose, roof, roof, across, cobalt);
    face(mesh, l, r, roof, roof, pose.forward * -1.0f, frameBlue);
    face(mesh, point(-0.09f, 0.35f, 0), point(0.09f, 0.35f, 0), point(0.055f, 0.20f, 1.04f),
        point(-0.055f, 0.20f, 1.04f), down * -1.0f, mint, Surface::Light);
    return mesh;
}

void appendPillMesh(Mesh& mesh, const SceneRoute& route, const ScenePill& pill)
{
    capsule(mesh, tubePose(route, pill.distance, pill.branch), pill);
}

}
