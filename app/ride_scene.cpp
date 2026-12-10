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
constexpr Tint lilac{0.62f, 0.55f, 0.91f, 1};
constexpr Tint glassTint{0.23f, 0.51f, 0.68f, 0.12f};
constexpr Tint pills[]{{0.20f, 0.93f, 0.50f, 1}, {0.21f, 0.58f, 1.0f, 1},
    {0.71f, 0.48f, 1.0f, 1}, {1.0f, 0.30f, 0.36f, 1}};
constexpr Vector3 worldUp{0, 1, 0};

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

void tube(SceneChunk& chunk, const SceneRoute& route, float start, float end, int branch)
{
    constexpr int sides = 32;
    constexpr float slice = 2.0f * pi / sides;
    constexpr float pitch = 6.0f;
    const Tint accent = branch < 0 ? mint : (branch > 0 ? amber : lilac);
    for (float s = start; s < end; s += pitch) {
        const float next = std::min(s + pitch, end);
        const TubePose a = tubePose(route, s, branch);
        const TubePose b = tubePose(route, next, branch);
        const float glassWidth = next - s;
        const auto* junction = junctionAt(route, s);
        const bool throat = branch == 0 && junction
            && std::min(s - junction->split, junction->merge - s) < 54;
        const bool guideLanes = branch == 0 && approachingSplit(route, s);
        for (int side = 0; side < sides; ++side) {
            const float angle = slice * static_cast<float>(side);
            if (throat && std::abs(std::sin(angle + slice * 0.5f)) > 0.55f) {
                continue;
            }
            ribbon(chunk.glass, a, b, angle, angle + slice, tubeRadius,
                glassTint, Surface::Glass);
        }
        const bool wideRing = static_cast<int>(s / pitch) % 4 == 0;
        const auto rib = tubePose(route, s + std::min(wideRing ? 0.19f : 0.055f, glassWidth), branch);
        if (!throat) {
            ring(chunk.opaque, a, rib, slice, wideRing ? pearl : frameBlue);
        }
        for (int lane = 0; lane < 8; ++lane) {
            const float angle = static_cast<float>(lane) * laneAngle;
            const auto light = tubePose(route, s + std::min(3.6f, glassWidth), branch);
            ribbon(chunk.opaque, a, b, angle - 0.392f, angle - 0.382f, 3.43f, frameBlue, Surface::Metal);
            ribbon(chunk.opaque, a, b, angle - 0.065f, angle + 0.065f, 3.46f, cobalt, Surface::Metal);
            const Tint lightColor = guideLanes && lane % 4 != 0 ? (lane < 4 ? amber : mint) : accent;
            const float width = guideLanes ? .023f : .011f;
            ribbon(chunk.opaque, a, light, angle - width, angle + width, 3.42f, lightColor, Surface::Light);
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

void tower(Mesh& mesh, Vector3 p, float width, float depth, float height, Tint color, bool spire)
{
    box(mesh, p, {width, height, depth}, color, Surface::Facade);
    box(mesh, p + Vector3{-0.3f, height - 1.2f, -0.3f}, {width + 0.6f, 1.2f, depth + 0.6f}, pearl);
    box(mesh, p + Vector3{width * 0.16f, height, depth * 0.20f}, {width * 0.68f, 4.0f, depth * 0.60f}, color);
    if (spire) {
        box(mesh, p + Vector3{width * 0.48f, height + 4, depth * 0.47f}, {0.45f, 8.0f, 0.45f}, pearl);
        box(mesh, p + Vector3{width * 0.48f - 0.12f, height + 12, depth * 0.47f - 0.12f},
            {0.68f, 0.32f, 0.68f}, amber, Surface::Light);
        const float belt = height * .64f;
        box(mesh, p + Vector3{-0.20f, belt, -0.20f}, {width + .40f, .32f, depth + .40f}, frameBlue);
        box(mesh, p + Vector3{width * .12f, height + 0.15f, depth * .08f},
            {width * .27f, 1.8f, depth * .26f}, pearl);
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

void city(Mesh& mesh, const SceneRoute& route, float start, float end)
{
    const int district = std::clamp(static_cast<int>(start / sectorLength), 0, 3);
    const Tint ground = district == 1 ? Tint{0.10f, 0.28f, 0.33f, 1} : Tint{0.20f, 0.24f, 0.29f, 1};
    face(mesh, {-370, -1, start}, {370, -1, start}, {370, -1, end}, {-370, -1, end},
        worldUp, ground, district == 1 ? Surface::Water : Surface::Ground, 740, end - start);
    constexpr Tint walls[]{{0.30f, 0.41f, 0.49f, 1}, {0.27f, 0.31f, 0.39f, 1},
        {0.44f, 0.36f, 0.41f, 1}, {0.31f, 0.39f, 0.39f, 1}, {0.40f, 0.45f, 0.55f, 1}};
    for (int slot = 0; slot < 5; ++slot) {
        const float z = start + 11.0f + static_cast<float>(slot) * 27.0f;
        if (z >= end) {
            break;
        }
        const auto center = centerAt(route, z, 0);
        const Vector3 pier{center.x - 0.65f, -1, z - 0.65f};
        box(mesh, pier, {1.3f, center.y - 3.0f, 1.3f}, frameBlue);
        box(mesh, pier + Vector3{-2.0f, center.y - 5.0f, -1.2f}, {5.3f, 0.55f, 3.7f}, pearl);
        for (int side : {-1, 1}) {
            for (int row = 0; row < 4; ++row) {
                const int index = (static_cast<int>(start) + slot * 101) * 31 + side * 559 + row * 107;
                const auto offset = 50.0f + 31.0f * static_cast<float>(row) + 21.0f * sample(index, 3);
                const float width = 9.0f + 16.0f * sample(index, 71);
                const float depth = 8.0f + 13.0f * sample(index, 313);
                const float x = center.x + static_cast<float>(side) * offset - (side < 0 ? width : 0);
                const auto color = walls[scramble(static_cast<unsigned>(index)) % std::size(walls)];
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
                tower(mesh, {x, 0.5f, z}, width, depth, height, color, row > 0 && slot % 2 == 0);
                if (district == 1 && row == 0 && slot % 3 == 0) {
                    crane(mesh, {x - 4.0f, 1.2f, z - 3.4f});
                }
                if (district == 3 && row == 0) {
                    box(mesh, {x - 1.5f, 3.0f, z - 1}, {width + 3, .5f, 3.0f}, slot % 2 == 0 ? amber : mint);
                }
                if ((district == 2 || district == 3) && row == 0) {
                    for (int tree = 0; tree < 3; ++tree) {
                        const float tz = z + 4 * static_cast<float>(tree);
                        box(mesh, {x - 4, -1, tz}, {0.26f, 3.4f, 0.26f}, walls[2]);
                        crown(mesh, {x - 3.9f, 1.0f, tz}, 1.65f, {0.19f, 0.39f, 0.31f, 1});
                    }
                }
            }
        }
    }
}

void capsule(Mesh& mesh, const TubePose& pose, const ScenePill& pill)
{
    const Tint color = pills[pill.kind];
    const float angle = static_cast<float>(pill.lane) * laneAngle;
    const Vector3 radial = unit(pose.at(angle, 1) - pose.center);
    const Vector3 across = unit(cross(radial, pose.forward));
    const Vector3 center = pose.at(angle, 2.22f);
    constexpr int sides = 12;
    constexpr float step = 2.0f * pi / sides;
    for (int side = 0; side < sides; ++side) {
        const float a = step * static_cast<float>(side);
        const auto normal = [&](float t) { return across * std::sin(t) + radial * std::cos(t); };
        const auto aroundA = normal(a);
        const auto aroundB = normal(a + step);
        for (int band = 0; band < 8; ++band) {
            const float t0 = -pi / 2 + pi * static_cast<float>(band) / 8.0f;
            const float t1 = t0 + pi / 8.0f;
            const auto point = [&](float t, Vector3 around) {
                return center + pose.forward * (std::sin(t) * 0.75f) + around * (std::cos(t) * 0.49f);
            };
            face(mesh, point(t0, aroundA), point(t0, aroundB), point(t1, aroundB), point(t1, aroundA),
                unit((aroundA + aroundB) * std::cos(t0) + pose.forward * (2 * std::sin(t0))), color,
                band == 3 || band == 4 ? Surface::Light : Surface::Metal);
        }
    }
    constexpr Tint symbol{0.75f, 0.91f, 0.96f, 1};
    const auto front = center - pose.forward * .76f;
    const auto stroke = [&](float ax, float ay, float bx, float by) {
        const auto a = front + across * ax + radial * ay;
        const auto b = front + across * bx + radial * by;
        const auto edge = unit(cross(pose.forward, b - a)) * .030f;
        face(mesh, a + edge, a - edge, b - edge, b + edge, pose.forward * -1.0f, symbol, Surface::Light);
    };
    switch (pill.kind) {
    case 0:
        stroke(0, -.2f, 0, .2f);
        [[fallthrough]];
    case 1:
        stroke(-.2f, 0, .2f, 0);
        break;
    case 2:
        stroke(0, -.21f, -.21f, 0);
        stroke(-.21f, 0, 0, .21f);
        stroke(0, .21f, .21f, 0);
        stroke(.21f, 0, 0, -.21f);
        break;
    default:
        stroke(-.16f, -.16f, .16f, .16f);
        stroke(-.16f, .16f, .16f, -.16f);
    }
}

void guide(Mesh& mesh, const SceneRoute& route, const ScenePill& pill, float start, float end)
{
    const float angle = static_cast<float>(pill.lane) * laneAngle;
    for (float s : {pill.distance - 30, pill.distance - 20, pill.distance - 10}) {
        if (s < start || s >= end) {
            continue;
        }
        const auto a = tubePose(route, s, pill.branch);
        const auto b = tubePose(route, s + 2, pill.branch);
        const auto c = tubePose(route, s + 3, pill.branch);
        const auto tint = pills[pill.kind];
        const auto n = unit(a.center - a.at(angle, 1));
        face(mesh, a.at(angle - 0.10f, 3.38f), a.at(angle - 0.05f, 3.38f), b.at(angle, 3.38f),
            c.at(angle, 3.38f), n, tint, Surface::Light);
        face(mesh, a.at(angle + 0.10f, 3.38f), c.at(angle, 3.38f), b.at(angle, 3.38f),
            a.at(angle + 0.05f, 3.38f), n, tint, Surface::Light);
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
