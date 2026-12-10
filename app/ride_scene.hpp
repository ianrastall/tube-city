#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace tubecity::ui {

struct Vector3 {
    float x, y, z;
};

Vector3 operator+(Vector3 a, Vector3 b);
Vector3 operator-(Vector3 a, Vector3 b);
Vector3 operator*(Vector3 a, float scale);
Vector3 cross(Vector3 a, Vector3 b);
Vector3 unit(Vector3 v);

using Tint = std::array<float, 4>;

enum class Surface { Metal, Facade, Light, Glass, Water, Ground, CurtainWall, Brick, PillCue };

struct Vertex {
    Vector3 position;
    Vector3 normal;
    Tint color;
    float u, v;
    Surface surface;
};

static_assert(sizeof(Vertex) == 52);
using Mesh = std::vector<Vertex>;

struct SceneJunction {
    float split, merge;
};

struct ScenePill {
    float distance;
    int branch, lane;
    unsigned kind;
};

struct SceneRoute {
    std::vector<SceneJunction> junctions;
    std::vector<ScenePill> pills;
    float length = 0;
};

struct TubePose {
    Vector3 center, right, up, forward;

    [[nodiscard]] Vector3 at(float angle, float radius) const;
};

struct SceneChunk {
    Mesh opaque;
    Mesh glass;
};

inline constexpr int chunkLength = 144;
inline constexpr float tubeRadius = 3.5f;
inline constexpr float laneAngle = 0.7853981634f;
inline constexpr float sectorLength = 8240;

[[nodiscard]] TubePose tubePose(const SceneRoute& route, float distance, int branch);
[[nodiscard]] SceneChunk buildSceneChunk(const SceneRoute& route, int chunk);
[[nodiscard]] Mesh buildCraft(const TubePose& pose, float roll);
void appendPillMesh(Mesh& mesh, const SceneRoute& route, const ScenePill& pill);

}
