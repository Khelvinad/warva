#include "Scene3D.h"

#include "Camera.h"
#include "NpcModels.h"

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace warva {
namespace {

constexpr float kTau = 6.28318530718f;

using Mesh = Scene3D::Mesh;

const glm::vec3 kWood{0.46f, 0.30f, 0.17f};
const glm::vec3 kWoodDark{0.28f, 0.18f, 0.10f};
const glm::vec3 kStone{0.44f, 0.38f, 0.29f};
const glm::vec3 kMetal{0.30f, 0.31f, 0.33f};
const glm::vec3 kWarmGlow{1.00f, 0.78f, 0.42f};

glm::vec3 rotateY(const glm::vec3& v, float yaw) {
    const float c = std::cos(yaw);
    const float s = std::sin(yaw);
    return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
}

void pushTri(Mesh& mesh, const glm::vec3& a, const glm::vec3& b,
             const glm::vec3& c, const glm::vec3& normal, const glm::vec3& color,
             float alpha = 1.0f, float emissive = 0.0f) {
    mesh.vertices.push_back({a, normal, color, alpha, emissive});
    mesh.vertices.push_back({b, normal, color, alpha, emissive});
    mesh.vertices.push_back({c, normal, color, alpha, emissive});
}

void pushQuad(Mesh& mesh, const glm::vec3& a, const glm::vec3& b,
              const glm::vec3& c, const glm::vec3& d, const glm::vec3& normal,
              const glm::vec3& color, float alpha = 1.0f,
              float emissive = 0.0f) {
    pushTri(mesh, a, b, c, normal, color, alpha, emissive);
    pushTri(mesh, a, c, d, normal, color, alpha, emissive);
}

void addRotatedBox(Mesh& mesh, const glm::vec3& pivot,
                   const glm::vec3& localCenter, const glm::vec3& half,
                   float yaw, const glm::vec3& color, float alpha = 1.0f,
                   float emissive = 0.0f) {
    auto corner = [&](float sx, float sy, float sz) {
        const glm::vec3 local = localCenter +
                                glm::vec3{sx * half.x, sy * half.y, sz * half.z};
        return pivot + rotateY(local, yaw);
    };
    const glm::vec3 p000 = corner(-1, -1, -1);
    const glm::vec3 p001 = corner(-1, -1, 1);
    const glm::vec3 p010 = corner(-1, 1, -1);
    const glm::vec3 p011 = corner(-1, 1, 1);
    const glm::vec3 p100 = corner(1, -1, -1);
    const glm::vec3 p101 = corner(1, -1, 1);
    const glm::vec3 p110 = corner(1, 1, -1);
    const glm::vec3 p111 = corner(1, 1, 1);

    pushQuad(mesh, p100, p101, p111, p110, rotateY({1, 0, 0}, yaw), color, alpha,
             emissive);
    pushQuad(mesh, p000, p010, p011, p001, rotateY({-1, 0, 0}, yaw), color, alpha,
             emissive);
    pushQuad(mesh, p010, p110, p111, p011, rotateY({0, 1, 0}, yaw), color, alpha,
             emissive);
    pushQuad(mesh, p000, p001, p101, p100, rotateY({0, -1, 0}, yaw), color, alpha,
             emissive);
    pushQuad(mesh, p001, p011, p111, p101, rotateY({0, 0, 1}, yaw), color, alpha,
             emissive);
    pushQuad(mesh, p000, p100, p110, p010, rotateY({0, 0, -1}, yaw), color, alpha,
             emissive);
}

void addBox(Mesh& mesh, const glm::vec3& center, const glm::vec3& half,
            const glm::vec3& color, float alpha = 1.0f,
            float emissive = 0.0f) {
    addRotatedBox(mesh, {0, 0, 0}, center, half, 0.0f, color, alpha, emissive);
}

void addCylinderY(Mesh& mesh, const glm::vec3& base, float height, float radius,
                  int segments, const glm::vec3& color,
                  float emissive = 0.0f) {
    for (int i = 0; i < segments; ++i) {
        const float a0 = kTau * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 =
            kTau * static_cast<float>(i + 1) / static_cast<float>(segments);
        const float am = (a0 + a1) * 0.5f;
        const glm::vec3 n{std::cos(am), 0.0f, std::sin(am)};
        const glm::vec3 b0{base.x + std::cos(a0) * radius, base.y,
                           base.z + std::sin(a0) * radius};
        const glm::vec3 b1{base.x + std::cos(a1) * radius, base.y,
                           base.z + std::sin(a1) * radius};
        const glm::vec3 t0{b0.x, base.y + height, b0.z};
        const glm::vec3 t1{b1.x, base.y + height, b1.z};
        pushQuad(mesh, b0, b1, t1, t0, n, color, 1.0f, emissive);
    }
    const glm::vec3 top{base.x, base.y + height, base.z};
    for (int i = 0; i < segments; ++i) {
        const float a0 = kTau * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 =
            kTau * static_cast<float>(i + 1) / static_cast<float>(segments);
        const glm::vec3 p0{base.x + std::cos(a0) * radius, top.y,
                           base.z + std::sin(a0) * radius};
        const glm::vec3 p1{base.x + std::cos(a1) * radius, top.y,
                           base.z + std::sin(a1) * radius};
        pushTri(mesh, top, p0, p1, {0, 1, 0}, color, 1.0f, emissive);
    }
}

void addDiscY(Mesh& mesh, const glm::vec3& center, float radius, int segments,
              const glm::vec3& color, float alpha = 1.0f,
              float emissive = 0.0f) {
    for (int i = 0; i < segments; ++i) {
        const float a0 = kTau * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 =
            kTau * static_cast<float>(i + 1) / static_cast<float>(segments);
        const glm::vec3 p0{center.x + std::cos(a0) * radius, center.y,
                           center.z + std::sin(a0) * radius};
        const glm::vec3 p1{center.x + std::cos(a1) * radius, center.y,
                           center.z + std::sin(a1) * radius};
        pushTri(mesh, center, p0, p1, {0, 1, 0}, color, alpha, emissive);
    }
}

void addRingY(Mesh& mesh, const glm::vec3& center, float inner, float outer,
              int segments, const glm::vec3& color, float alpha = 1.0f,
              float emissive = -1.0f) {
    for (int i = 0; i < segments; ++i) {
        const float a0 = kTau * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 =
            kTau * static_cast<float>(i + 1) / static_cast<float>(segments);
        const glm::vec3 o0{center.x + std::cos(a0) * outer, center.y,
                           center.z + std::sin(a0) * outer};
        const glm::vec3 o1{center.x + std::cos(a1) * outer, center.y,
                           center.z + std::sin(a1) * outer};
        const glm::vec3 i0{center.x + std::cos(a0) * inner, center.y,
                           center.z + std::sin(a0) * inner};
        const glm::vec3 i1{center.x + std::cos(a1) * inner, center.y,
                           center.z + std::sin(a1) * inner};
        pushQuad(mesh, i0, o0, o1, i1, {0, 1, 0}, color, alpha, emissive);
    }
}

void addConeY(Mesh& mesh, const glm::vec3& base, float radius, float height,
              int segments, const glm::vec3& color) {
    const glm::vec3 apex{base.x, base.y + height, base.z};
    for (int i = 0; i < segments; ++i) {
        const float a0 = kTau * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 =
            kTau * static_cast<float>(i + 1) / static_cast<float>(segments);
        const float am = (a0 + a1) * 0.5f;
        const glm::vec3 p0{base.x + std::cos(a0) * radius, base.y,
                           base.z + std::sin(a0) * radius};
        const glm::vec3 p1{base.x + std::cos(a1) * radius, base.y,
                           base.z + std::sin(a1) * radius};
        const glm::vec3 normal = glm::normalize(
            glm::vec3{std::cos(am) * height, radius, std::sin(am) * height});
        pushTri(mesh, p0, p1, apex, normal, color);
    }
}

void addSphere(Mesh& mesh, const glm::vec3& center, float radius, int segments,
               int rings, const glm::vec3& color) {
    for (int r = 0; r < rings; ++r) {
        const float phi0 = kTau * 0.5f * static_cast<float>(r) /
                           static_cast<float>(rings);
        const float phi1 = kTau * 0.5f * static_cast<float>(r + 1) /
                           static_cast<float>(rings);
        const float y0 = std::cos(phi0) * radius;
        const float y1 = std::cos(phi1) * radius;
        const float r0 = std::sin(phi0) * radius;
        const float r1 = std::sin(phi1) * radius;
        for (int s = 0; s < segments; ++s) {
            const float t0 =
                kTau * static_cast<float>(s) / static_cast<float>(segments);
            const float t1 =
                kTau * static_cast<float>(s + 1) / static_cast<float>(segments);
            const glm::vec3 p00{center.x + std::cos(t0) * r0, center.y + y0,
                                center.z + std::sin(t0) * r0};
            const glm::vec3 p01{center.x + std::cos(t1) * r0, center.y + y0,
                                center.z + std::sin(t1) * r0};
            const glm::vec3 p11{center.x + std::cos(t1) * r1, center.y + y1,
                                center.z + std::sin(t1) * r1};
            const glm::vec3 p10{center.x + std::cos(t0) * r1, center.y + y1,
                                center.z + std::sin(t0) * r1};
            const glm::vec3 mid = (p00 + p01 + p11 + p10) * 0.25f;
            const glm::vec3 normal = glm::length(mid - center) > 0.0001f
                                         ? glm::normalize(mid - center)
                                         : glm::vec3{0, 1, 0};
            pushQuad(mesh, p00, p01, p11, p10, normal, color);
        }
    }
}

void addCylinderX(Mesh& mesh, const glm::vec3& center, float halfLength,
                  float radius, int segments, const glm::vec3& color) {
    for (int i = 0; i < segments; ++i) {
        const float a0 = kTau * static_cast<float>(i) / static_cast<float>(segments);
        const float a1 =
            kTau * static_cast<float>(i + 1) / static_cast<float>(segments);
        const float am = (a0 + a1) * 0.5f;
        const glm::vec3 n{0.0f, std::cos(am), std::sin(am)};
        const glm::vec3 l0{center.x - halfLength, center.y + std::cos(a0) * radius,
                           center.z + std::sin(a0) * radius};
        const glm::vec3 l1{center.x - halfLength, center.y + std::cos(a1) * radius,
                           center.z + std::sin(a1) * radius};
        const glm::vec3 r1{center.x + halfLength, center.y + std::cos(a1) * radius,
                           center.z + std::sin(a1) * radius};
        const glm::vec3 r0{center.x + halfLength, center.y + std::cos(a0) * radius,
                           center.z + std::sin(a0) * radius};
        pushQuad(mesh, l0, r0, r1, l1, n, color);
    }
    for (int side = 0; side < 2; ++side) {
        const float x = center.x + (side == 0 ? -halfLength : halfLength);
        const glm::vec3 normal{side == 0 ? -1.0f : 1.0f, 0, 0};
        for (int i = 0; i < segments; ++i) {
            const float a0 =
                kTau * static_cast<float>(i) / static_cast<float>(segments);
            const float a1 =
                kTau * static_cast<float>(i + 1) / static_cast<float>(segments);
            const glm::vec3 p0{x, center.y + std::cos(a0) * radius,
                               center.z + std::sin(a0) * radius};
            const glm::vec3 p1{x, center.y + std::cos(a1) * radius,
                               center.z + std::sin(a1) * radius};
            pushTri(mesh, {x, center.y, center.z}, p0, p1, normal, color);
        }
    }
}

void addSegment(Mesh& mesh, const glm::vec3& a, const glm::vec3& b,
                float thickness, const glm::vec3& color,
                float emissive = 0.0f) {
    const glm::vec3 delta = b - a;
    const float length = glm::length(delta);
    if (length < 0.0001f) return;
    const glm::vec3 dir = delta / length;
    const glm::vec3 up = std::fabs(dir.y) > 0.9f ? glm::vec3{1, 0, 0}
                                                 : glm::vec3{0, 1, 0};
    const glm::vec3 right = glm::normalize(glm::cross(up, dir));
    const glm::vec3 up2 = glm::normalize(glm::cross(dir, right));
    const glm::vec3 center = (a + b) * 0.5f;
    const glm::vec3 r = right * thickness;
    const glm::vec3 u = up2 * thickness;
    const glm::vec3 f = dir * (length * 0.5f);

    const glm::vec3 p0 = center - r - u - f;
    const glm::vec3 p1 = center + r - u - f;
    const glm::vec3 p2 = center + r - u + f;
    const glm::vec3 p3 = center - r - u + f;
    const glm::vec3 p4 = center - r + u - f;
    const glm::vec3 p5 = center + r + u - f;
    const glm::vec3 p6 = center + r + u + f;
    const glm::vec3 p7 = center - r + u + f;

    pushQuad(mesh, p0, p1, p2, p3, -up2, color, 1.0f, emissive);
    pushQuad(mesh, p4, p7, p6, p5, up2, color, 1.0f, emissive);
    pushQuad(mesh, p0, p4, p5, p1, -r, color, 1.0f, emissive);
    pushQuad(mesh, p3, p2, p6, p7, r, color, 1.0f, emissive);
    pushQuad(mesh, p0, p3, p7, p4, -f, color, 1.0f, emissive);
    pushQuad(mesh, p1, p5, p6, p2, f, color, 1.0f, emissive);
}

struct Look {
    glm::vec3 skin{0.84f, 0.62f, 0.46f};
    glm::vec3 hair{0.12f, 0.09f, 0.08f};
    glm::vec3 shirt{0.35f, 0.42f, 0.40f};
    glm::vec3 pants{0.22f, 0.22f, 0.26f};
    glm::vec3 accent{0.55f, 0.25f, 0.18f};
    bool hijab = false;
    bool apron = false;
};

Look lookFor(int color, bool staff) {
    Look look;
    if (staff) {
        look.skin = {0.84f, 0.63f, 0.47f};
        look.hair = {0.14f, 0.10f, 0.09f};
        look.shirt = {0.86f, 0.80f, 0.63f};
        look.pants = {0.27f, 0.30f, 0.26f};
        look.accent = {0.20f, 0.42f, 0.28f};
        look.apron = true;
        return look;
    }
    switch (color & 3) {
    case 1:
        look.skin = {0.80f, 0.58f, 0.42f};
        look.shirt = {0.54f, 0.22f, 0.27f};
        look.pants = {0.24f, 0.22f, 0.30f};
        look.accent = {0.90f, 0.84f, 0.70f};
        look.hijab = true;
        break;
    case 2:
        look.skin = {0.74f, 0.52f, 0.38f};
        look.shirt = {0.36f, 0.42f, 0.24f};
        look.pants = {0.24f, 0.26f, 0.22f};
        look.accent = {0.64f, 0.44f, 0.22f};
        break;
    case 3:
        look.skin = {0.88f, 0.66f, 0.50f};
        look.shirt = {0.26f, 0.33f, 0.55f};
        look.pants = {0.20f, 0.22f, 0.32f};
        look.accent = {0.80f, 0.72f, 0.50f};
        break;
    default:
        look.skin = {0.82f, 0.60f, 0.44f};
        look.shirt = {0.24f, 0.45f, 0.47f};
        look.pants = {0.22f, 0.24f, 0.28f};
        look.accent = {0.62f, 0.42f, 0.22f};
        break;
    }
    return look;
}

// WARVA NPC Wave 1: textured, depth-tested geometry in world space.
void addVoxelNpc(Mesh& mesh, const npc::Face* faces, std::size_t count,
                 glm::vec3 base, float yaw, float phase, bool moving,
                 bool seated, bool ghost, bool attendant, bool floating = false) {
    constexpr float scale = 0.80f;
    if (floating) base.y += 0.12f + 0.055f * std::sin(phase);
    else if (ghost) base.y += moving ? 0.08f + 0.19f * std::abs(std::sin(phase)) : 0.04f;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& f = faces[i];
        glm::vec3 p[3];
        for (int j = 0; j < 3; ++j) {
            glm::vec3 v{f.p[3*j], f.p[3*j+1], f.p[3*j+2]};
            if (!ghost && f.part != 0) {
                const bool leg = f.part <= 2;
                const float pivot = leg ? 0.77f : 1.34f;
                float angle = 0.0f;
                if (seated) angle = leg ? -1.45f : -0.22f;
                else if (moving) angle = std::sin(phase) * 0.32f *
                    ((f.part == 1 || f.part == 4) ? 1.0f : -1.0f);
                if (attendant && f.part == 4) angle = -0.75f + 0.35f * std::sin(phase);
                const float y = v.y-pivot, z = v.z;
                v.y = pivot + y*std::cos(angle)-z*std::sin(angle);
                v.z = y*std::sin(angle)+z*std::cos(angle);
            }
            if (seated && !ghost) v.y -= 0.13f;
            p[j] = base + rotateY(v * scale, yaw);
        }
        const glm::vec3 cross = glm::cross(p[1]-p[0], p[2]-p[0]);
        const float length = glm::length(cross);
        if (length < 1e-8f) continue;
        const glm::vec3 n = cross / length;
        for (int j = 0; j < 3; ++j)
            mesh.vertices.push_back({p[j], n, glm::vec3(1.0f), 1.0f, 0.0f,
                                     {f.uv[2*j], f.uv[2*j+1]}});
    }
}

void addCharacter(Mesh& mesh, const World& world, const Character& character) {
    if (!character.player && character.npcStyle != NpcStyle::Legacy) {
        const bool floating = character.npcStyle == NpcStyle::Kuntilanak;
        const bool ghost = character.npcStyle == NpcStyle::Pocong || floating;
        const bool seated = character.state == CustomerState::Seated ||
                            character.state == CustomerState::OrderReady ||
                            character.state == CustomerState::Eating;
        const auto base = tileToWorld(character.position, 0.02f);
        const npc::Face* model = npc::anak_skena;
        std::size_t count = sizeof(npc::anak_skena)/sizeof(npc::Face);
        switch (character.npcStyle) {
        case NpcStyle::Pocong: model = npc::pocong; count = sizeof(npc::pocong)/sizeof(npc::Face); break;
        case NpcStyle::Kuntilanak: model = npc::kuntilanak; count = sizeof(npc::kuntilanak)/sizeof(npc::Face); break;
        case NpcStyle::AnakMotor: model = npc::anak_motor; count = sizeof(npc::anak_motor)/sizeof(npc::Face); break;
        case NpcStyle::IbuDaster: model = npc::ibu_daster; count = sizeof(npc::ibu_daster)/sizeof(npc::Face); break;
        case NpcStyle::IbuHijab: model = npc::ibu_hijab; count = sizeof(npc::ibu_hijab)/sizeof(npc::Face); break;
        case NpcStyle::AnakMuda: model = npc::anak_muda; count = sizeof(npc::anak_muda)/sizeof(npc::Face); break;
        case NpcStyle::Mahasiswa: model = npc::mahasiswa; count = sizeof(npc::mahasiswa)/sizeof(npc::Face); break;
        case NpcStyle::BapakTetangga: model = npc::bapak_tetangga; count = sizeof(npc::bapak_tetangga)/sizeof(npc::Face); break;
        case NpcStyle::Ojol: model = npc::ojol; count = sizeof(npc::ojol)/sizeof(npc::Face); break;
        case NpcStyle::PekerjaKantoran: model = npc::pekerja_kantoran; count = sizeof(npc::pekerja_kantoran)/sizeof(npc::Face); break;
        default: break;
        }
        addVoxelNpc(mesh, model, count, base, character.heading,
                    floating ? world.elapsed()*3.0f : character.walkPhase,
                    character.moving, seated, ghost, false, floating);
        // Keep the existing ready-order indicator and all service state logic.
        if (character.state == CustomerState::OrderReady) {
            const float bob = 0.08f + std::sin(world.elapsed()*4.5f +
                static_cast<float>(character.id))*0.06f;
            addBox(mesh, base+glm::vec3(0.0f,2.16f+bob,0.0f),
                   {0.075f,0.075f,0.075f},{1.0f,0.80f,0.32f},1.0f,1.0f);
            addBox(mesh, base+glm::vec3(0.0f,2.16f+bob,0.0f),
                   {0.11f,0.02f,0.02f},{1.0f,0.92f,0.60f},1.0f,1.0f);
        }
        return;
    }
    const glm::vec3 base = tileToWorld(character.position, 0.02f);
    const Look look = lookFor(character.color, character.player);
    const float yaw = character.heading;
    const bool seated = !character.player &&
                        (character.state == CustomerState::Seated ||
                         character.state == CustomerState::OrderReady ||
                         character.state == CustomerState::Eating);
    const float swing = character.moving ? std::sin(character.walkPhase) * 0.16f
                                         : 0.0f;

    auto part = [&](const glm::vec3& local, const glm::vec3& half,
                    const glm::vec3& color, float emissive = 0.0f) {
        addRotatedBox(mesh, base, local, half, yaw, color, 1.0f, emissive);
    };

    if (seated) {
        part({-0.13f, 0.50f, 0.24f}, {0.085f, 0.09f, 0.26f}, look.pants);
        part({0.13f, 0.50f, 0.24f}, {0.085f, 0.09f, 0.26f}, look.pants);
        part({-0.13f, 0.40f, 0.50f}, {0.09f, 0.05f, 0.08f},
             {0.16f, 0.12f, 0.09f});
        part({0.13f, 0.40f, 0.50f}, {0.09f, 0.05f, 0.08f},
             {0.16f, 0.12f, 0.09f});
        part({0.0f, 0.99f, 0.0f}, {0.23f, 0.30f, 0.14f}, look.shirt);
        part({0.0f, 1.02f, 0.145f}, {0.16f, 0.20f, 0.02f}, look.accent);
        part({-0.30f, 0.98f, 0.02f}, {0.06f, 0.24f, 0.075f}, look.shirt);
        part({0.30f, 0.98f, 0.02f}, {0.06f, 0.24f, 0.075f}, look.shirt);
        part({-0.30f, 0.80f, 0.16f}, {0.055f, 0.06f, 0.07f}, look.skin);
        part({0.30f, 0.80f, 0.16f}, {0.055f, 0.06f, 0.07f}, look.skin);
        part({0.0f, 1.32f, 0.0f}, {0.07f, 0.05f, 0.07f}, look.skin);
        if (look.hijab) {
            part({0.0f, 1.53f, 0.0f}, {0.18f, 0.19f, 0.17f}, look.accent);
            part({0.0f, 1.51f, 0.155f}, {0.10f, 0.10f, 0.02f}, look.skin);
        } else {
            part({0.0f, 1.51f, 0.0f}, {0.15f, 0.15f, 0.14f}, look.skin);
            part({0.0f, 1.66f, 0.0f}, {0.16f, 0.05f, 0.15f}, look.hair);
            part({0.0f, 1.57f, -0.10f}, {0.16f, 0.10f, 0.06f}, look.hair);
            part({-0.07f, 1.53f, 0.135f}, {0.025f, 0.03f, 0.02f},
                 {0.10f, 0.08f, 0.06f});
            part({0.07f, 1.53f, 0.135f}, {0.025f, 0.03f, 0.02f},
                 {0.10f, 0.08f, 0.06f});
        }
    } else {
        part({-0.13f, 0.50f, swing}, {0.085f, 0.35f, 0.10f}, look.pants);
        part({0.13f, 0.50f, -swing}, {0.085f, 0.35f, 0.10f}, look.pants);
        part({-0.13f, 0.07f, 0.05f + swing}, {0.09f, 0.045f, 0.14f},
             {0.16f, 0.12f, 0.09f});
        part({0.13f, 0.07f, 0.05f - swing}, {0.09f, 0.045f, 0.14f},
             {0.16f, 0.12f, 0.09f});
        part({0.0f, 1.16f, 0.0f}, {0.23f, 0.31f, 0.14f}, look.shirt);
        part({0.0f, 0.94f, 0.0f}, {0.235f, 0.03f, 0.145f}, look.accent);
        if (look.apron) {
            part({0.0f, 1.04f, 0.145f}, {0.16f, 0.26f, 0.02f}, look.accent);
        }
        part({-0.30f, 1.14f, -swing}, {0.06f, 0.25f, 0.075f}, look.shirt);
        part({0.30f, 1.14f, swing}, {0.06f, 0.25f, 0.075f}, look.shirt);
        part({-0.30f, 0.88f, -swing}, {0.055f, 0.06f, 0.07f}, look.skin);
        part({0.30f, 0.88f, swing}, {0.055f, 0.06f, 0.07f}, look.skin);
        part({0.0f, 1.50f, 0.0f}, {0.07f, 0.05f, 0.07f}, look.skin);
        if (look.hijab) {
            part({0.0f, 1.70f, 0.0f}, {0.18f, 0.19f, 0.17f}, look.accent);
            part({0.0f, 1.68f, 0.155f}, {0.10f, 0.10f, 0.02f}, look.skin);
            part({0.0f, 1.86f, 0.0f}, {0.17f, 0.04f, 0.16f}, look.accent);
        } else {
            part({0.0f, 1.68f, 0.0f}, {0.15f, 0.15f, 0.14f}, look.skin);
            part({0.0f, 1.84f, 0.0f}, {0.16f, 0.05f, 0.15f}, look.hair);
            part({0.0f, 1.74f, -0.10f}, {0.16f, 0.10f, 0.06f}, look.hair);
            part({-0.07f, 1.70f, 0.135f}, {0.025f, 0.03f, 0.02f},
                 {0.10f, 0.08f, 0.06f});
            part({0.07f, 1.70f, 0.135f}, {0.025f, 0.03f, 0.02f},
                 {0.10f, 0.08f, 0.06f});
        }
    }

    if (character.state == CustomerState::OrderReady) {
        const float bob = 0.08f + std::sin(world.elapsed() * 4.5f +
                                           static_cast<float>(character.id)) *
                                     0.06f;
        part({0.0f, 2.16f + bob, 0.0f}, {0.075f, 0.075f, 0.075f},
             {1.0f, 0.80f, 0.32f}, 1.0f);
        part({0.0f, 2.16f + bob, 0.0f}, {0.11f, 0.02f, 0.02f},
             {1.0f, 0.92f, 0.60f}, 1.0f);
    }
}

void addTable(Mesh& mesh, const Table& table) {
    const glm::vec3 base = tileToWorld(table.position);
    addCylinderY(mesh, base, 0.68f, 0.10f, 8, kWoodDark);
    addCylinderY(mesh, base, 0.07f, 0.34f, 10, kWoodDark);
    addCylinderY(mesh, {base.x, 0.68f, base.z}, 0.10f, 0.64f, 14,
                 {0.62f, 0.44f, 0.25f});
    addCylinderY(mesh, {base.x, 0.78f, base.z}, 0.03f, 0.58f, 14,
                 {0.72f, 0.52f, 0.30f});

    const glm::vec2 offsets[4] = {{0.0f, 0.95f}, {0.0f, -0.95f},
                                  {0.95f, 0.0f}, {-0.95f, 0.0f}};
    for (const glm::vec2& offset : offsets) {
        const glm::vec3 seat{base.x + offset.x, 0.0f, base.z + offset.y};
        addCylinderY(mesh, seat, 0.40f, 0.05f, 6, kWoodDark);
        addCylinderY(mesh, {seat.x, 0.40f, seat.z}, 0.07f, 0.21f, 10,
                     {0.50f, 0.34f, 0.20f});
    }

    if (table.guestId >= 0) {
        addCylinderY(mesh, {base.x - 0.18f, 0.81f, base.z + 0.10f}, 0.025f,
                     0.13f, 10, {0.84f, 0.82f, 0.74f});
        addCylinderY(mesh, {base.x + 0.18f, 0.81f, base.z - 0.06f}, 0.09f, 0.045f,
                     8, {0.72f, 0.44f, 0.20f});
    }
}

void addPlant(Mesh& mesh, const glm::vec3& base, int variant) {
    addCylinderY(mesh, base, 0.32f, 0.24f, 8, {0.46f, 0.24f, 0.15f});
    const glm::vec3 leaves = variant == 1 ? glm::vec3{0.22f, 0.42f, 0.24f}
                                          : glm::vec3{0.27f, 0.48f, 0.26f};
    addSphere(mesh, {base.x, 0.66f, base.z}, 0.30f, 7, 4, leaves);
    addSphere(mesh, {base.x + 0.20f, 0.82f, base.z - 0.10f}, 0.22f, 6, 4,
              leaves * 1.12f);
    addSphere(mesh, {base.x - 0.18f, 0.86f, base.z + 0.08f}, 0.20f, 6, 4,
              leaves * 0.92f);
}

void addBarrel(Mesh& mesh, const glm::vec3& base) {
    addCylinderY(mesh, base, 0.74f, 0.29f, 12, {0.40f, 0.26f, 0.15f});
    addCylinderY(mesh, {base.x, base.y + 0.14f, base.z}, 0.05f, 0.305f, 12,
                 {0.22f, 0.20f, 0.19f});
    addCylinderY(mesh, {base.x, base.y + 0.56f, base.z}, 0.05f, 0.305f, 12,
                 {0.22f, 0.20f, 0.19f});
    addCylinderY(mesh, {base.x, base.y + 0.74f, base.z}, 0.02f, 0.285f, 12,
                 {0.34f, 0.22f, 0.13f});
}

void addCrate(Mesh& mesh, const glm::vec3& base, int variant) {
    const glm::vec3 color = variant == 1 ? glm::vec3{0.50f, 0.36f, 0.20f}
                                         : glm::vec3{0.44f, 0.31f, 0.18f};
    addBox(mesh, {base.x, base.y + 0.31f, base.z}, {0.38f, 0.31f, 0.38f}, color);
    addBox(mesh, {base.x, base.y + 0.60f, base.z}, {0.40f, 0.035f, 0.40f},
           kWoodDark);
    addBox(mesh, {base.x, base.y + 0.31f, base.z + 0.39f},
           {0.40f, 0.035f, 0.02f}, kWoodDark);
    addBox(mesh, {base.x, base.y + 0.31f, base.z}, {0.40f, 0.035f, 0.02f},
           kWoodDark);
}

void addMotorcycle(Mesh& mesh, const glm::vec3& base) {
    addCylinderX(mesh, {base.x, base.y + 0.32f, base.z + 0.48f}, 0.055f, 0.30f,
                 12, {0.10f, 0.09f, 0.09f});
    addCylinderX(mesh, {base.x, base.y + 0.32f, base.z - 0.50f}, 0.055f, 0.30f,
                 12, {0.10f, 0.09f, 0.09f});
    addCylinderX(mesh, {base.x, base.y + 0.32f, base.z + 0.48f}, 0.06f, 0.12f,
                 8, kMetal);
    addCylinderX(mesh, {base.x, base.y + 0.32f, base.z - 0.50f}, 0.06f, 0.12f,
                 8, kMetal);
    addBox(mesh, {base.x, base.y + 0.56f, base.z + 0.05f},
           {0.10f, 0.10f, 0.52f}, kMetal);
    addBox(mesh, {base.x, base.y + 0.74f, base.z - 0.16f},
           {0.15f, 0.13f, 0.24f}, {0.58f, 0.20f, 0.14f});
    addBox(mesh, {base.x, base.y + 0.80f, base.z + 0.30f},
           {0.12f, 0.05f, 0.28f}, {0.12f, 0.10f, 0.10f});
    addSegment(mesh, {base.x - 0.24f, base.y + 0.98f, base.z - 0.44f},
               {base.x + 0.24f, base.y + 0.98f, base.z - 0.44f}, 0.025f, kMetal);
    addBox(mesh, {base.x, base.y + 0.93f, base.z - 0.52f},
           {0.07f, 0.07f, 0.05f}, kWarmGlow, 1.0f, 0.7f);
}

void addTree(Mesh& mesh, float x, float z, float scale) {
    addCylinderY(mesh, {x, 0.0f, z}, 1.05f * scale, 0.13f * scale, 7,
                 {0.30f, 0.21f, 0.13f});
    addConeY(mesh, {x, 0.85f * scale, z}, 0.95f * scale, 1.7f * scale, 8,
             {0.18f, 0.33f, 0.21f});
    addConeY(mesh, {x, 1.72f * scale, z}, 0.68f * scale, 1.35f * scale, 8,
             {0.22f, 0.39f, 0.24f});
}

void addFence(Mesh& mesh, float x, float z0, float z1) {
    addSegment(mesh, {x, 0.46f, z0}, {x, 0.46f, z1}, 0.035f,
               {0.52f, 0.40f, 0.24f});
    addSegment(mesh, {x, 0.82f, z0}, {x, 0.82f, z1}, 0.03f,
               {0.46f, 0.35f, 0.21f});
    for (float z = z0; z <= z1 + 0.01f; z += 1.75f) {
        addCylinderY(mesh, {x, 0.0f, z}, 0.95f, 0.045f, 6,
                     {0.36f, 0.27f, 0.17f});
    }
}

void addStringLights(Mesh& mesh, const glm::vec3& a, const glm::vec3& b,
                     int spans) {
    glm::vec3 previous = a;
    for (int i = 1; i <= spans; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(spans);
        glm::vec3 point = glm::mix(a, b, t);
        point.y -= std::sin(t * 3.14159265f) * 0.42f;
        addSegment(mesh, previous, point, 0.012f, {0.09f, 0.08f, 0.08f});
        if (i % 2 == 0) {
            addBox(mesh, {point.x, point.y - 0.08f, point.z},
                   {0.045f, 0.06f, 0.045f}, kWarmGlow, 1.0f, 1.0f);
        }
        previous = point;
    }
}

const glm::vec3 kPaint{0.86f, 0.82f, 0.66f};

void addParkingBay(Mesh& mesh, float cx, float cz) {
    const float y = 0.068f;
    addBox(mesh, {cx - 0.70f, y, cz}, {0.028f, 0.004f, 1.04f}, kPaint, 1.0f,
           -1.0f);
    addBox(mesh, {cx + 0.70f, y, cz}, {0.028f, 0.004f, 1.04f}, kPaint, 1.0f,
           -1.0f);
    addBox(mesh, {cx, y, cz - 1.04f}, {0.70f, 0.004f, 0.028f}, kPaint, 1.0f,
           -1.0f);
    addBox(mesh, {cx, y, cz + 1.04f}, {0.70f, 0.004f, 0.028f}, kPaint, 1.0f,
           -1.0f);
    // Flat "P" glyph painted into the bay.
    addBox(mesh, {cx - 0.16f, y, cz + 0.02f}, {0.028f, 0.004f, 0.30f}, kPaint,
           1.0f, -1.0f);
    addBox(mesh, {cx - 0.01f, y, cz + 0.28f}, {0.15f, 0.004f, 0.028f}, kPaint,
           1.0f, -1.0f);
    addBox(mesh, {cx - 0.01f, y, cz + 0.02f}, {0.13f, 0.004f, 0.028f}, kPaint,
           1.0f, -1.0f);
    addBox(mesh, {cx - 0.09f, y, cz + 0.15f}, {0.08f, 0.004f, 0.028f}, kPaint,
           1.0f, -1.0f);
}

void addParkedCar(Mesh& mesh, const glm::vec3& base) {
    addBox(mesh, {base.x, base.y + 0.42f, base.z}, {0.48f, 0.26f, 0.92f},
           {0.28f, 0.36f, 0.44f});
    addBox(mesh, {base.x, base.y + 0.78f, base.z - 0.12f},
           {0.40f, 0.20f, 0.48f}, {0.34f, 0.44f, 0.52f});
    addBox(mesh, {base.x, base.y + 0.78f, base.z - 0.13f},
           {0.36f, 0.16f, 0.02f}, {0.12f, 0.20f, 0.28f});
    for (float dx : {-0.50f, 0.50f}) {
        for (float dz : {-0.60f, 0.60f}) {
            addCylinderX(mesh, {base.x + dx, base.y + 0.26f, base.z + dz},
                         0.05f, 0.24f, 8, {0.08f, 0.08f, 0.09f});
        }
    }
    addBox(mesh, {base.x, base.y + 0.44f, base.z + 0.93f},
           {0.30f, 0.08f, 0.02f}, kWarmGlow, 1.0f, 0.8f);
    addBox(mesh, {base.x, base.y + 0.44f, base.z - 0.93f},
           {0.26f, 0.07f, 0.02f}, {0.62f, 0.18f, 0.14f}, 1.0f, 0.4f);
}

void addParkingBooth(Mesh& mesh, float x, float z) {
    addBox(mesh, {x, 0.06f, z}, {0.85f, 0.08f, 0.70f}, {0.30f, 0.24f, 0.16f});
    addBox(mesh, {x, 0.70f, z}, {0.72f, 0.56f, 0.58f}, {0.58f, 0.44f, 0.27f});
    addBox(mesh, {x, 0.80f, z + 0.59f}, {0.52f, 0.30f, 0.02f},
           {0.14f, 0.16f, 0.18f});
    addBox(mesh, {x, 1.32f, z}, {0.86f, 0.08f, 0.72f}, {0.26f, 0.16f, 0.10f});
    addBox(mesh, {x, 1.48f, z + 0.56f}, {0.48f, 0.13f, 0.03f},
           {0.12f, 0.32f, 0.26f});
    addBox(mesh, {x - 0.15f, 1.48f, z + 0.60f}, {0.025f, 0.10f, 0.005f},
           kPaint, 1.0f, -1.0f);
    addBox(mesh, {x - 0.02f, 1.56f, z + 0.60f}, {0.12f, 0.025f, 0.005f},
           kPaint, 1.0f, -1.0f);
    addBox(mesh, {x - 0.02f, 1.46f, z + 0.60f}, {0.10f, 0.025f, 0.005f},
           kPaint, 1.0f, -1.0f);
}

void addParkingSign(Mesh& mesh, float x, float z) {
    addCylinderY(mesh, {x, 0.0f, z}, 1.65f, 0.055f, 7, kMetal);
    addBox(mesh, {x, 1.82f, z}, {0.40f, 0.32f, 0.04f}, {0.10f, 0.30f, 0.22f});
    addBox(mesh, {x - 0.10f, 1.82f, z + 0.05f}, {0.025f, 0.21f, 0.005f},
           kPaint, 1.0f, -1.0f);
    addBox(mesh, {x + 0.02f, 1.99f, z + 0.05f}, {0.12f, 0.025f, 0.005f},
           kPaint, 1.0f, -1.0f);
    addBox(mesh, {x + 0.02f, 1.83f, z + 0.05f}, {0.10f, 0.025f, 0.005f},
           kPaint, 1.0f, -1.0f);
}

void addParkingLot(Mesh& mesh) {
    addBox(mesh, {4.9f, 0.0f, -4.3f}, {2.55f, 0.035f, 2.65f},
           {0.26f, 0.22f, 0.16f});
    addBox(mesh, {4.9f, 0.04f, -4.3f}, {2.40f, 0.025f, 2.50f},
           {0.15f, 0.16f, 0.17f});
    for (float cx : {3.25f, 4.85f, 6.45f}) addParkingBay(mesh, cx, -4.6f);
    addMotorcycle(mesh, {3.25f, 0.065f, -4.6f});
    addParkedCar(mesh, {4.85f, 0.065f, -4.6f});
    addConeY(mesh, {6.45f, 0.065f, -4.6f}, 0.22f, 0.46f, 8,
             {0.92f, 0.44f, 0.18f});
    addConeY(mesh, {6.45f, 0.525f, -4.6f}, 0.15f, 0.02f, 8, kPaint);
    addParkingBooth(mesh, 2.55f, -1.55f);
    addParkingSign(mesh, 6.85f, -1.60f);
}

void addParkingAttendant(Mesh& mesh, const World& world) {
    addVoxelNpc(mesh, npc::tukang_parkir,
                sizeof(npc::tukang_parkir)/sizeof(npc::Face),
                tileToWorld(world.parkingAttendant(), 0.02f),
                0.25f, world.elapsed()*5.0f, false, false, false, true);
}

} // namespace

Scene3D::~Scene3D() { shutdown(); }

bool Scene3D::init(std::string& error) {
    static const char* kLitVertex = R"GLSL(
#version 330 core
layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in float aAlpha;
layout (location = 4) in float aEmissive;
layout (location = 5) in vec2 aNpcUV;

uniform mat4 uViewProj;

out vec3 vWorld;
out vec3 vNormal;
out vec3 vColor;
out float vAlpha;
out float vEmissive;
out vec2 vNpcUV;

void main() {
    vWorld = aPosition;
    vNormal = aNormal;
    vColor = aColor;
    vAlpha = aAlpha;
    vEmissive = aEmissive;
    vNpcUV = aNpcUV;
    gl_Position = uViewProj * vec4(aPosition, 1.0);
}
)GLSL";

    static const char* kLitFragment = R"GLSL(
#version 330 core
in vec3 vWorld;
in vec3 vNormal;
in vec3 vColor;
in float vAlpha;
in float vEmissive;
in vec2 vNpcUV;

uniform vec3 uEye;
uniform sampler2D uNpcAtlas;

out vec4 FragColor;

void main() {
    if (vEmissive < 0.0) {
        FragColor = vec4(vColor, vAlpha);
        return;
    }
    vec3 n = normalize(vNormal);
    if (vNpcUV.x >= 0.0) {
        vec3 texel = texture(uNpcAtlas, vNpcUV).rgb;
        float diffuse = max(dot(n, normalize(vec3(-0.35,0.65,0.68))),0.0);
        float light = 0.78 + 0.22*floor(clamp(diffuse,0.0,1.0)*3.0+0.0001)/3.0;
        FragColor = vec4(texel * light, 1.0);
        return;
    }
    vec3 toEye = normalize(uEye - vWorld);
    vec3 sunDir = normalize(vec3(-0.45, 0.80, 0.40));
    float diff = max(dot(n, sunDir), 0.0);

    vec3 skyAmbient = vec3(0.33, 0.40, 0.58);
    vec3 groundAmbient = vec3(0.46, 0.31, 0.20);
    vec3 ambient = mix(groundAmbient, skyAmbient,
                       clamp(n.y * 0.5 + 0.5, 0.0, 1.0)) * 0.60;
    vec3 lit = vColor * (ambient + vec3(1.05, 0.84, 0.60) * diff * 0.95);

    vec3 lampPos = vec3(-4.5, 2.1, -4.6);
    vec3 lampDelta = lampPos - vWorld;
    float lampDist = max(length(lampDelta), 0.001);
    float falloff = 1.0 / (1.0 + 0.20 * lampDist * lampDist);
    lit += vColor * vec3(1.0, 0.50, 0.20) * falloff * 2.4 *
           max(dot(n, lampDelta / lampDist), 0.0);

    float rim = pow(1.0 - max(dot(n, toEye), 0.0), 3.0);
    lit += vec3(0.95, 0.72, 0.45) * rim * 0.10;

    vec3 shaded = mix(lit, vColor * 1.8 + 0.10, clamp(vEmissive, 0.0, 1.0));
    float fog = smoothstep(18.0, 44.0, length(uEye - vWorld));
    vec3 color = mix(shaded, vec3(0.17, 0.15, 0.24), fog * 0.85);
    FragColor = vec4(color, vAlpha);
}
)GLSL";

    static const char* kSkyVertex = R"GLSL(
#version 330 core
out vec2 vUV;
void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vUV = p;
    gl_Position = vec4(p * 2.0 - 1.0, 1.0, 1.0);
}
)GLSL";

    static const char* kSkyFragment = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 FragColor;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void main() {
    float t = clamp(vUV.y, 0.0, 1.0);
    vec3 horizon = vec3(0.60, 0.35, 0.26);
    vec3 mid = vec3(0.18, 0.16, 0.28);
    vec3 top = vec3(0.05, 0.07, 0.16);
    vec3 color = mix(horizon, mid, smoothstep(0.02, 0.36, t));
    color = mix(color, top, smoothstep(0.34, 0.92, t));

    float glow = distance(vec2(vUV.x, vUV.y), vec2(0.76, 0.18));
    color += vec3(0.62, 0.30, 0.12) * exp(-glow * 7.0) * 0.85;

    vec2 cell = floor(vUV * vec2(190.0, 95.0));
    float star = step(0.9955, hash(cell)) * smoothstep(0.40, 0.92, t);
    color += vec3(0.92, 0.88, 0.74) * star;

    FragColor = vec4(color, 1.0);
}
)GLSL";

    if (!litShader_.build(kLitVertex, kLitFragment, error)) return false;
    if (!skyShader_.build(kSkyVertex, kSkyFragment, error)) return false;

    viewProjLocation_ = litShader_.uniformLocation("uViewProj");
    eyeLocation_ = litShader_.uniformLocation("uEye");
    npcAtlasLocation_ = litShader_.uniformLocation("uNpcAtlas");
    if (npcAtlasLocation_ < 0) { error = "NPC shader uniform missing"; return false; }
    glGenTextures(1, &npcAtlas_);
    if (!npcAtlas_) { error = "NPC atlas allocation failed"; return false; }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, npcAtlas_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, npc::atlasWidth, npc::atlasHeight,
                 0, GL_RGB, GL_UNSIGNED_BYTE, npc::atlasPixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (viewProjLocation_ < 0 || eyeLocation_ < 0) {
        error = "3D shader is missing a required uniform";
        return false;
    }

    if (!createBuffers(error)) return false;

    buildEnvironment();
    upload(staticVao_, staticVbo_, staticMesh_, GL_STATIC_DRAW);
    return true;
}

void Scene3D::shutdown() {
    const GLuint vaos[3] = {litVao_, staticVao_, decalVao_};
    for (std::size_t i = 0; i < 3; ++i) {
        if (vaos[i] != 0) glDeleteVertexArrays(1, &vaos[i]);
    }
    litVao_ = staticVao_ = decalVao_ = 0;
    const GLuint buffers[3] = {litVbo_, staticVbo_, decalVbo_};
    for (std::size_t i = 0; i < 3; ++i) {
        if (buffers[i] != 0) glDeleteBuffers(1, &buffers[i]);
    }
    litVbo_ = staticVbo_ = decalVbo_ = 0;
    if (npcAtlas_) glDeleteTextures(1, &npcAtlas_);
    npcAtlas_ = 0;
    litShader_.destroy();
    skyShader_.destroy();
}

bool Scene3D::createBuffers(std::string& error) {
    auto make = [&](GLuint& vao, GLuint& vbo) {
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        if (vao == 0 || vbo == 0) {
            error = "could not allocate 3D vertex buffers";
            return false;
        }
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, position)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, normal)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, color)));
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, alpha)));
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, emissive)));
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, npcUV)));
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        return true;
    };
    return make(litVao_, litVbo_) && make(staticVao_, staticVbo_) &&
           make(decalVao_, decalVbo_);
}

void Scene3D::upload(GLuint vao, GLuint vbo, const Mesh& mesh, GLenum usage) {
    if (vao == 0 || vbo == 0) return;
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    const GLsizeiptr bytes =
        static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(Vertex));
    glBufferData(GL_ARRAY_BUFFER, bytes,
                 mesh.vertices.empty() ? nullptr : mesh.vertices.data(), usage);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Scene3D::drawMesh(GLuint vao, std::size_t vertexCount) {
    if (vao == 0 || vertexCount == 0) return;
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertexCount));
    glBindVertexArray(0);
}

void Scene3D::buildEnvironment() {
    staticMesh_.clear();

    // Ground and courtyard.
    addBox(staticMesh_, {0.0f, -0.34f, 0.0f}, {46.0f, 0.30f, 46.0f},
           {0.20f, 0.26f, 0.18f});
    addBox(staticMesh_, {0.0f, -0.06f, 0.0f}, {7.16f, 0.07f, 7.16f},
           {0.22f, 0.17f, 0.12f});
    for (int ty = 0; ty < kGridSize; ++ty) {
        for (int tx = 0; tx < kGridSize; ++tx) {
            const float wx = static_cast<float>(tx) - kGridCenter + 0.5f;
            const float wz = static_cast<float>(ty) - kGridCenter + 0.5f;
            const int shade = (tx * 7 + ty * 13) % 3;
            const glm::vec3 color =
                glm::vec3{0.44f, 0.37f, 0.27f} +
                glm::vec3{0.03f, 0.025f, 0.018f} * static_cast<float>(shade);
            addBox(staticMesh_, {wx, 0.012f, wz}, {0.465f, 0.014f, 0.465f},
                   color);
        }
    }
    addBox(staticMesh_, {0.0f, 0.02f, 7.10f}, {7.15f, 0.10f, 0.10f},
           {0.32f, 0.27f, 0.19f});
    addBox(staticMesh_, {-7.10f, 0.02f, 0.0f}, {0.10f, 0.10f, 7.15f},
           {0.32f, 0.27f, 0.19f});
    addBox(staticMesh_, {7.10f, 0.02f, 0.0f}, {0.10f, 0.10f, 7.15f},
           {0.32f, 0.27f, 0.19f});

    // Parking lot at the back-right of the yard: bays, vehicles and a booth.
    addParkingLot(staticMesh_);

    // Street in front of the courtyard.
    addBox(staticMesh_, {0.0f, -0.04f, 8.6f}, {26.0f, 0.05f, 1.7f},
           {0.13f, 0.13f, 0.15f});
    for (float x = -10.0f; x <= 10.0f; x += 2.0f) {
        addBox(staticMesh_, {x, 0.02f, 8.6f}, {0.55f, 0.012f, 0.06f},
               {0.78f, 0.72f, 0.52f});
    }

    // Warung structure at the back-left of the courtyard.
    addBox(staticMesh_, {-4.5f, 0.09f, -5.4f}, {2.8f, 0.09f, 1.55f},
           {0.38f, 0.28f, 0.18f});
    addBox(staticMesh_, {-4.5f, 1.30f, -6.80f}, {2.70f, 1.30f, 0.10f},
           {0.46f, 0.36f, 0.24f});
    addBox(staticMesh_, {-7.15f, 1.30f, -5.35f}, {0.10f, 1.30f, 1.45f},
           {0.42f, 0.33f, 0.22f});
    addBox(staticMesh_, {-1.85f, 1.30f, -5.35f}, {0.10f, 1.30f, 1.45f},
           {0.42f, 0.33f, 0.22f});
    addBox(staticMesh_, {-4.5f, 2.66f, -5.4f}, {3.00f, 0.12f, 1.75f},
           {0.27f, 0.16f, 0.11f});
    addBox(staticMesh_, {-4.5f, 2.55f, -3.72f}, {3.00f, 0.05f, 0.10f},
           {0.62f, 0.30f, 0.18f});

    addBox(staticMesh_, {-4.5f, 0.55f, -4.10f}, {2.20f, 0.55f, 0.28f},
           {0.44f, 0.29f, 0.16f});
    addBox(staticMesh_, {-4.5f, 1.14f, -4.10f}, {2.32f, 0.06f, 0.36f},
           {0.66f, 0.48f, 0.28f});
    addBox(staticMesh_, {-4.5f, 0.62f, -3.80f}, {2.10f, 0.30f, 0.03f},
           {0.52f, 0.24f, 0.16f});

    addBox(staticMesh_, {-4.5f, 1.92f, -6.66f}, {1.10f, 0.52f, 0.05f},
           {0.24f, 0.16f, 0.10f});
    addBox(staticMesh_, {-4.5f, 1.92f, -6.60f}, {0.98f, 0.40f, 0.02f},
           {0.12f, 0.10f, 0.08f});
    addBox(staticMesh_, {-4.5f, 2.10f, -6.57f}, {0.80f, 0.025f, 0.01f},
           {0.86f, 0.66f, 0.32f}, 1.0f, 1.0f);
    addBox(staticMesh_, {-4.5f, 1.94f, -6.57f}, {0.62f, 0.02f, 0.01f},
           {0.70f, 0.52f, 0.26f});
    addBox(staticMesh_, {-4.5f, 1.78f, -6.57f}, {0.50f, 0.02f, 0.01f},
           {0.70f, 0.52f, 0.26f});

    // Jars on the counter.
    for (int i = 0; i < 4; ++i) {
        addCylinderY(staticMesh_, {-6.2f + static_cast<float>(i) * 0.55f, 1.20f,
                                   -4.18f},
                     0.18f, 0.09f, 7, {0.72f, 0.62f, 0.42f});
    }

    // Hanging lamp and its cable.
    addSegment(staticMesh_, {-4.5f, 2.54f, -4.9f}, {-4.5f, 2.08f, -4.9f}, 0.014f,
               {0.10f, 0.09f, 0.08f});
    addBox(staticMesh_, {-4.5f, 2.02f, -4.9f}, {0.12f, 0.06f, 0.12f},
           kWarmGlow, 1.0f, 1.0f);

    // String lights from the warung roof to a pole by the yard.
    addCylinderY(staticMesh_, {6.6f, 0.0f, -3.0f}, 2.85f, 0.07f, 7,
                 {0.28f, 0.20f, 0.12f});
    addStringLights(staticMesh_, {-1.9f, 2.55f, -4.2f}, {6.6f, 2.85f, -3.0f}, 10);

    // Street lamp near the entrance.
    addCylinderY(staticMesh_, {7.4f, 0.0f, 6.4f}, 3.30f, 0.08f, 7, kMetal);
    addBox(staticMesh_, {7.05f, 3.26f, 6.4f}, {0.38f, 0.05f, 0.05f}, kMetal);
    addBox(staticMesh_, {6.68f, 3.16f, 6.4f}, {0.16f, 0.08f, 0.12f},
           kWarmGlow, 1.0f, 1.0f);
    addBox(staticMesh_, {6.68f, 3.26f, 6.4f}, {0.20f, 0.03f, 0.16f},
           {0.20f, 0.21f, 0.22f});

    // Low bamboo fences on the side edges.
    addFence(staticMesh_, -7.55f, -7.0f, 6.6f);
    addFence(staticMesh_, 7.55f, -7.0f, 6.2f);
    addFence(staticMesh_, 7.55f, -7.0f, -7.0f);

    // Trees and the distant ridge.
    addTree(staticMesh_, -8.6f, 4.4f, 1.05f);
    addTree(staticMesh_, 8.8f, -6.2f, 1.15f);
    addTree(staticMesh_, -8.2f, -1.4f, 0.85f);
    addTree(staticMesh_, 9.4f, 4.6f, 0.8f);
    addTree(staticMesh_, -3.0f, 10.6f, 0.9f);
    addConeY(staticMesh_, {-18.0f, -0.4f, -28.0f}, 13.0f, 10.0f, 9,
             {0.12f, 0.17f, 0.19f});
    addConeY(staticMesh_, {4.0f, -0.4f, -32.0f}, 17.0f, 8.0f, 9,
             {0.10f, 0.15f, 0.18f});
    addConeY(staticMesh_, {26.0f, -0.4f, -24.0f}, 12.0f, 9.0f, 9,
             {0.12f, 0.16f, 0.18f});
    addConeY(staticMesh_, {-30.0f, -0.4f, -6.0f}, 10.0f, 7.0f, 8,
             {0.12f, 0.17f, 0.18f});
}

void Scene3D::buildDynamic(const World& world) {
    dynamicMesh_.clear();

    for (const Table& table : world.tables()) {
        addTable(dynamicMesh_, table);
    }

    for (const Prop& prop : world.props()) {
        const glm::vec3 base = tileToWorld(prop.position, 0.02f);
        switch (prop.kind) {
        case PropKind::Counter:
            break;
        case PropKind::Plant:
            addPlant(dynamicMesh_, base, prop.variant);
            break;
        case PropKind::Barrel:
            addBarrel(dynamicMesh_, base);
            break;
        case PropKind::Crate:
            addCrate(dynamicMesh_, base, prop.variant);
            break;
        case PropKind::Motorcycle:
            addMotorcycle(dynamicMesh_, base);
            break;
        case PropKind::Car:
            addBox(dynamicMesh_, {base.x, base.y + 0.45f, base.z},
                   {1.05f, 0.42f, 2.1f}, {0.30f, 0.34f, 0.38f});
            break;
        }
    }

    for (const Character& character : world.characters()) {
        if (!character.player) addCharacter(dynamicMesh_, world, character);
    }

    addParkingAttendant(dynamicMesh_, world);
}

void Scene3D::buildDecals(const World& world) {
    decalMesh_.clear();
    const glm::vec3 shadow{0.05f, 0.04f, 0.03f};

    for (const Character& character : world.characters()) {
        const glm::vec3 base = tileToWorld(character.position, 0.024f);
        addDiscY(decalMesh_, base, 0.34f, 12, shadow, 0.34f, -1.0f);
    }
    for (const Table& table : world.tables()) {
        const glm::vec3 base = tileToWorld(table.position, 0.023f);
        addDiscY(decalMesh_, base, 0.72f, 14, shadow, 0.26f, -1.0f);
    }
    for (const Prop& prop : world.props()) {
        if (prop.kind == PropKind::Counter) continue;
        const glm::vec3 base = tileToWorld(prop.position, 0.023f);
        addDiscY(decalMesh_, base, 0.38f, 10, shadow, 0.28f, -1.0f);
    }
    addDiscY(decalMesh_, tileToWorld(world.parkingAttendant(), 0.024f), 0.38f,
             12, shadow, 0.34f, -1.0f);

    const int hovered = world.hoveredCustomer();
    if (hovered >= 0) {
        for (const Character& character : world.characters()) {
            if (character.id != hovered) continue;
            const bool ready = character.state == CustomerState::OrderReady;
            const glm::vec3 base = tileToWorld(character.position, 0.03f);
            const float pulse = 0.5f + 0.5f * std::sin(world.elapsed() * 5.0f);
            const glm::vec3 color =
                ready ? glm::vec3{0.55f, 1.0f, 0.50f}
                      : glm::vec3{0.98f, 0.86f, 0.55f};
            addRingY(decalMesh_, base, 0.40f, 0.50f + pulse * 0.05f, 18, color,
                     0.85f);
            addRingY(decalMesh_, base, 0.56f, 0.60f, 18, color, 0.30f);
            break;
        }
    }
}

void Scene3D::render(const World& world, float aspect) {
    const Camera& camera = world.camera();
    const glm::mat4 viewProjection =
        camera.projection(aspect) * camera.view();

    buildDynamic(world);
    buildDecals(world);
    upload(litVao_, litVbo_, dynamicMesh_, GL_DYNAMIC_DRAW);
    upload(decalVao_, decalVbo_, decalMesh_, GL_DYNAMIC_DRAW);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Sky gradient is drawn full-screen before any depth-tested geometry.
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    skyShader_.use();
    glBindVertexArray(staticVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    litShader_.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, npcAtlas_);
    glUniform1i(npcAtlasLocation_, 0);
    glUniformMatrix4fv(viewProjLocation_, 1, GL_FALSE,
                       glm::value_ptr(viewProjection));
    glUniform3fv(eyeLocation_, 1, glm::value_ptr(camera.eye));

    drawMesh(staticVao_, staticMesh_.vertices.size());

    glDepthMask(GL_FALSE);
    drawMesh(decalVao_, decalMesh_.vertices.size());
    glDepthMask(GL_TRUE);

    drawMesh(litVao_, dynamicMesh_.vertices.size());
    glBindTexture(GL_TEXTURE_2D, 0);

    glDisable(GL_DEPTH_TEST);
}

} // namespace warva
