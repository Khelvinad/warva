#include "Scene3D.h"

#include "Camera.h"
#include "NpcModels.h"
#include "CharacterModels.h"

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

float rainRandom(unsigned seed) {
    return static_cast<float>(progression::hash(seed) & 0xFFFFu) / 65536.0f;
}

bool inside(const glm::vec2& point, const map::Rect& rect) {
    return point.x >= rect.x0 && point.x <= rect.x1 &&
           point.y >= rect.z0 && point.y <= rect.z1;
}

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
                 bool seated, bool ghost, bool attendant, bool floating = false, bool carrying = false) {
    constexpr float scale = 0.93f; // WARVA visual V1: NPC visibility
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
                if(carrying&&!leg&&!seated)angle=-.95f;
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

// Real character mesh: same original Bapak/Emak atlas, now in world space.
void addPlayable(Mesh& mesh,const World& world,const Character& actor){
    const auto* model=world.playerChoice()==0?bapakModel:emakModel;
    const std::size_t count=world.playerChoice()==0?sizeof(bapakModel)/sizeof(ModelFace):sizeof(emakModel)/sizeof(ModelFace);
    const auto* meal=world.orderBook().find(world.visibleCarry());
    const bool carrying=meal!=nullptr;
    const float wave=actor.moving?std::sin(actor.walkPhase):0.f;
    const float bob=actor.moving?.035f*std::abs(std::sin(actor.walkPhase)):.008f*std::sin(world.elapsed()*2.4f);
    constexpr float scale=.76f;
    const auto base=tileToWorld(actor.position,.025f);
    for(std::size_t i=0;i<count;++i){const auto& f=model[i];glm::vec3 p[3];
        for(int j=0;j<3;++j){glm::vec3 v{f.p[j*3],f.p[j*3+1],f.p[j*3+2]};
            if(f.part){const bool leg=f.part<=2;const float pivot=leg?.30f:1.30f;
                const float sign=(f.part==1||f.part==4)?1.f:-1.f;
                const float angle=leg?.56f*wave*sign:carrying?-1.05f:.40f*wave*sign;
                const float y=v.y-pivot,z=v.z;
                v.y=pivot+y*std::cos(angle)-z*std::sin(angle);v.z=y*std::sin(angle)+z*std::cos(angle);
                if(!leg)v.y+=bob;
            }else if(v.y>1.f)v.y+=bob;
            // Feet must not go below the ground plane during a stride.
            v.y=std::max(0.f,v.y);
            p[j]=base+rotateY(v*scale,actor.heading);
        }
        auto n=glm::cross(p[1]-p[0],p[2]-p[0]);float len=glm::length(n);if(len<1e-8f)continue;n=n/len;
        for(int j=0;j<3;++j)mesh.vertices.push_back({p[j],n,{1.f,1.f,1.f},1.f,0.f,{f.uv[j*2],f.uv[j*2+1]}});
    }
    if(meal){
        auto part=[&](glm::vec3 p,glm::vec3 h,glm::vec3 c){p.y+=bob;addRotatedBox(mesh,base,p*scale,h*scale,actor.heading,c);};
        // Both hands hold the tray in front of the torso. Selected meal is visible.
        part({0,1.05f,.67f},{.58f,.035f,.30f},{.51f,.33f,.18f});
        const bool drink=meal->dish==3||meal->dish==4;
        if(drink){part({0,1.16f,.67f},{.13f,.095f,.13f},{.92f,.85f,.67f});part({0,1.26f,.67f},{.105f,.012f,.105f},{.30f,.17f,.09f});}
        else{part({0,1.11f,.67f},{.24f,.025f,.22f},{.96f,.91f,.76f});part({0,1.17f,.67f},{.16f,.04f,.15f},meal->dish==2?glm::vec3{.51f,.26f,.12f}:glm::vec3{.79f,.57f,.26f});}
    }
}

// WARVA V4.8: identical textured NPC mesh pipeline, custom staff geometry.
void addStaffRole(Mesh& mesh,const World& world,const Character& w,int role){
    const npc::Face* model=npc::staff_cashier;std::size_t count=sizeof(npc::staff_cashier)/sizeof(npc::Face);
    if(role==1){model=npc::staff_chef;count=sizeof(npc::staff_chef)/sizeof(npc::Face);}
    else if(role==2){model=npc::staff_waiter;count=sizeof(npc::staff_waiter)/sizeof(npc::Face);}
    else if(role==3){model=npc::staff_dukun;count=sizeof(npc::staff_dukun)/sizeof(npc::Face);}
    const bool shaman=role==3,duel=shaman&&world.dukunFighting();
    const bool carry=role==2&&world.orderBook().carriedBy(w.id)>=0;
    const bool clean=role==2&&world.cleaningActor()==w.id;
    const bool cook=role==1&&!w.moving&&world.cookingCount()>0;
    const float phase=w.moving?w.walkPhase:world.elapsed()*(duel?15.f:clean?10.f:7.f);
    const float bob=w.moving?.022f*std::abs(std::sin(phase)):.009f*std::sin(world.elapsed()*2.5f);
    auto base=tileToWorld(w.position,.025f+bob);
    // Existing arm animation supports both hands carrying and one working arm.
    addVoxelNpc(mesh,model,count,base,w.heading,phase,w.moving,false,false,duel||cook||clean,false,carry||shaman);
    auto part=[&](glm::vec3 p,glm::vec3 h,glm::vec3 c,float e=0.f){addRotatedBox(mesh,base,p,h,w.heading,c,1.f,e);};
    if(shaman){
        // Wooden staff and gold binding, kept in hand during patrol and ritual.
        part({-.30f,.82f,.42f},{.038f,.78f,.038f},{.36f,.23f,.13f});
        part({-.30f,1.53f,.42f},{.057f,.055f,.057f},{.71f,.53f,.25f});
        if(duel)part({-.30f,1.62f+.04f*std::sin(phase),.42f},{.055f,.07f,.055f},{1.f,.76f,.28f},1.f);
    }else if(carry){
        // Existing dish rendering places food on top; this is the wooden tray.
        part({0,.92f,.56f},{.31f,.025f,.30f},{.49f,.30f,.16f});
    }else if(clean&&!w.moving){
        part({.28f,.85f,.40f+.035f*std::sin(phase)},{.09f,.025f,.06f},{.66f,.79f,.56f});
    }else if(cook){
        part({.27f,.90f,.38f+.035f*std::sin(phase)},{.025f,.025f,.18f},{.55f,.35f,.19f});
    }
}

void addCharacter(Mesh& mesh, const World& world, const Character& character) {
    if (!character.player && character.npcStyle != NpcStyle::Legacy) {
        const bool floating = character.npcStyle == NpcStyle::Kuntilanak;
        const bool ghost = character.npcStyle == NpcStyle::Pocong || floating;
        const bool seated = sittingAtTable(character.state);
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
                    character.moving, seated, ghost, false, floating, world.orderBook().carriedBy(character.id)>=0);
        // Keep the existing ready-order indicator and all service state logic.
        if (character.state == CustomerState::OrderReady) {
            const float bob = 0.08f + std::sin(world.elapsed()*4.5f +
                static_cast<float>(character.id))*0.06f;
            addBox(mesh, base+glm::vec3(0.0f,2.55f+bob,0.0f),
                   {0.075f,0.075f,0.075f},{1.0f,0.80f,0.32f},1.0f,1.0f);
            addBox(mesh, base+glm::vec3(0.0f,2.55f+bob,0.0f),
                   {0.11f,0.02f,0.02f},{1.0f,0.92f,0.60f},1.0f,1.0f);
        }
        return;
    }
    const glm::vec3 base = tileToWorld(character.position, 0.02f);
    const Look look = lookFor(character.color, character.player);
    const float yaw = character.heading;
    const bool seated = !character.player && sittingAtTable(character.state);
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

void addTable(Mesh& mesh, const Table& table, const Character* guest) {
    const glm::vec3 b = tileToWorld(table.position);
    auto box = [&](float x,float y,float z,float hx,float hy,float hz,glm::vec3 c) {
        addBox(mesh,b+glm::vec3{x,y,z},{hx,hy,hz},c);
    };
    const glm::vec3 dark{.36f,.22f,.13f}, wood{.65f,.43f,.24f};
    for(float x : {-.45f,.45f}) for(float z : {-.45f,.45f})
        box(x,.39f,z,.065f,.39f,.065f,dark);
    box(0,.69f,0,.57f,.075f,.57f,dark);
    for(int i=0;i<5;++i) {
        const float x=-.48f+i*.24f;
        box(x,.78f,0,.117f,.035f,.60f,wood*(i%2==0?1.08f:.96f));
        box(x-.065f,.817f,.15f,.018f,.002f,.29f,wood*.83f);
    }
    for (const glm::vec2& offset : {glm::vec2{0,.95f},glm::vec2{0,-.95f},
                                    glm::vec2{.95f,0},glm::vec2{-.95f,0}}) {
        for(float x : {-.145f,.145f}) for(float z : {-.145f,.145f})
            box(offset.x+x,.20f,offset.y+z,.045f,.20f,.045f,dark);
        box(offset.x,.43f,offset.y,.215f,.045f,.215f,wood);
        box(offset.x,.478f,offset.y,.18f,.003f,.025f,wood*.80f);
    }
    box(-.38f,.89f,-.36f,.052f,.075f,.052f,{.63f,.18f,.12f});
    box(-.38f,.975f,-.36f,.055f,.015f,.055f,{.89f,.73f,.37f});
    box(-.23f,.89f,-.36f,.052f,.075f,.052f,{.27f,.19f,.12f});
    box(-.23f,.975f,-.36f,.055f,.015f,.055f,{.92f,.79f,.49f});
    box(.34f,.85f,-.34f,.14f,.035f,.10f,{.26f,.47f,.38f});
    box(.34f,.89f,-.34f,.09f,.012f,.07f,{.92f,.88f,.75f});
    if (table.dirty != Tableware::None || (guest && guest->state == CustomerState::PayingBill)) {
        const bool cup = table.dirty == Tableware::Cup || (guest && isDrink(guest->dish));
        const glm::vec3 ceramic{.89f,.82f,.65f};
        const glm::vec3 residue{.33f,.19f,.10f};
        if (cup) {
            box(0,.91f,.12f,.10f,.094f,.095f,ceramic);
            box(0,1.007f,.12f,.076f,.009f,.071f,residue);
            box(.109f,.916f,.12f,.028f,.045f,.055f,ceramic);
        } else {
            box(0,.832f,.12f,.24f,.016f,.19f,ceramic);
            box(-.07f,.855f,.14f,.055f,.008f,.035f,residue);
            box(.05f,.855f,.07f,.039f,.008f,.023f,{.62f,.37f,.17f});
            box(.265f,.834f,.14f,.027f,.012f,.14f,{.68f,.68f,.63f});
        }
    } else if(guest && guest->state==CustomerState::Eating){
        if(isDrink(guest->dish)){
            box(0,.89f,.10f,.075f,.075f,.075f,{.92f,.86f,.72f});
            box(0,.968f,.10f,.06f,.008f,.06f,{.25f,.12f,.07f});
            box(.085f,.89f,.10f,.018f,.04f,.035f,{.92f,.86f,.72f});
        }else{
            box(0,.832f,.10f,.20f,.016f,.17f,{.87f,.85f,.70f});
            if(guest->dish==Dish::NasiGoreng){
                box(-.035f,.865f,.10f,.12f,.026f,.10f,{.74f,.48f,.22f});
                box(.075f,.893f,.09f,.05f,.012f,.05f,{.99f,.94f,.76f});
                box(.075f,.909f,.09f,.022f,.008f,.022f,{.98f,.69f,.18f});
            }else if(guest->dish==Dish::MieGoreng){
                for(int i=0;i<5;++i)box(-.12f+i*.055f,.862f,.10f,.023f,.018f,.095f,{.83f,.58f,.24f});
                box(.05f,.886f,.07f,.04f,.012f,.033f,{.35f,.60f,.25f});
            }else{
                for(int i=0;i<3;++i){float x=-.10f+i*.09f;
                    box(x,.856f,.10f,.009f,.006f,.16f,{.81f,.64f,.33f});
                    for(int j=0;j<3;++j)box(x,.878f,.03f+j*.06f,.028f,.019f,.026f,{.57f,.30f,.14f});
                }
            }
        }
    }
    const bool dirty = table.dirty!=Tableware::None;
    const bool served = guest&&(guest->state==CustomerState::Eating||guest->state==CustomerState::PayingBill);
    const int portions=dirty?table.dirtyPortions:served?guest->portions:0;
    for(int i=1;i<portions;++i){
        const float x=i==1?.35f:-.35f;
        const bool cup=dirty?table.dirty==Tableware::Cup:isDrink(guest->dish);
        const glm::vec3 ceramic{.89f,.82f,.65f};
        if(cup){
            box(x,.89f,.10f,.075f,.075f,.075f,ceramic);
            box(x,.968f,.10f,.06f,.008f,.06f,{.25f,.12f,.07f});
            box(x+.085f,.89f,.10f,.018f,.04f,.035f,ceramic);
        }else{
            box(x,.832f,.02f,.14f,.016f,.17f,ceramic);
            box(x,.856f,.02f,.08f,.012f,.065f,dirty?glm::vec3{.35f,.22f,.12f}:glm::vec3{.77f,.52f,.25f});
        }
    }
}

void addPlant(Mesh& mesh, const glm::vec3& base, int variant) {
    auto b=[&](float x,float y,float z,float hx,float hy,float hz,glm::vec3 c){
        addBox(mesh,base+glm::vec3{x,y,z},{hx,hy,hz},c);
    };
    b(0,.075f,0,.19f,.075f,.19f,{.52f,.26f,.15f});
    b(0,.22f,0,.23f,.14f,.23f,{.69f,.35f,.20f});
    b(0,.345f,0,.25f,.045f,.25f,{.83f,.44f,.25f});
    b(0,.393f,0,.195f,.008f,.195f,{.27f,.18f,.12f});
    b(0,.58f,0,.045f,.19f,.045f,{.34f,.40f,.17f});
    const glm::vec3 green=variant==1?glm::vec3{.37f,.63f,.28f}:glm::vec3{.27f,.53f,.29f};
    b(0,.70f,0,.20f,.12f,.18f,green);
    b(-.20f,.78f,.06f,.16f,.10f,.15f,green*.88f);
    b(.19f,.85f,-.08f,.15f,.105f,.14f,green*1.12f);
    b(-.04f,.95f,.035f,.14f,.10f,.13f,green*1.24f);
    b(.10f,.65f,.18f,.14f,.085f,.12f,green*.96f);
}

void addBarrel(Mesh& mesh, const glm::vec3& base) {
    auto b=[&](float x,float y,float z,float hx,float hy,float hz,glm::vec3 c){
        addBox(mesh,base+glm::vec3{x,y,z},{hx,hy,hz},c);
    };
    b(0,.37f,0,.27f,.37f,.27f,{.51f,.35f,.22f});
    for(float y : {.12f,.61f}) b(0,y,0,.29f,.045f,.29f,{.25f,.26f,.24f});
    b(0,.75f,0,.28f,.035f,.28f,{.64f,.45f,.27f});
    for(float x : {-.15f,.03f,.17f}) b(x,.37f,.272f,.013f,.19f,.005f,{.36f,.23f,.15f});
    b(.12f,.40f,.279f,.045f,.11f,.005f,{.66f,.47f,.29f});
}

void addCrate(Mesh& mesh, const glm::vec3& base, int variant) {
    const glm::vec3 wood=variant==1?glm::vec3{.67f,.49f,.26f}:glm::vec3{.57f,.39f,.22f};
    auto b=[&](float x,float y,float z,float hx,float hy,float hz,glm::vec3 c){
        addBox(mesh,base+glm::vec3{x,y,z},{hx,hy,hz},c);
    };
    b(0,.30f,0,.37f,.30f,.37f,wood*.68f);
    for(int i=0;i<4;++i) {
        float y=.085f+i*.145f;
        b(0,y,.375f,.36f,.063f,.013f,wood*(i%2?1.03f:.92f));
        b(.375f,y,0,.013f,.063f,.36f,wood*.91f);
    }
    for(float x:{-.32f,.32f}) b(x,.31f,.396f,.035f,.31f,.02f,wood*.76f);
    for(int i=0;i<4;++i) b(-.2775f+i*.185f,.61f,0,.09f,.02f,.37f,wood);
}

void addMotorcycle(Mesh& mesh, const glm::vec3& base) {
    addCylinderX(mesh, {base.x, base.y + 0.32f, base.z + 0.48f}, 0.055f, 0.30f,
                 8, {0.10f, 0.09f, 0.09f});
    addCylinderX(mesh, {base.x, base.y + 0.32f, base.z - 0.50f}, 0.055f, 0.30f,
                 8, {0.10f, 0.09f, 0.09f});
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
    // Voxel panels and contrasting highlights on the original motorcycle.
    addBox(mesh,base+glm::vec3{0,.67f,-.16f},{.17f,.04f,.22f},{.40f,.12f,.10f});
    addBox(mesh,base+glm::vec3{0,.88f,.15f},{.13f,.035f,.18f},{.20f,.19f,.18f});
    for(float x:{-.155f,.155f}) {
        addBox(mesh,base+glm::vec3{x,.77f,-.12f},{.009f,.055f,.14f},{.80f,.31f,.20f});
        addBox(mesh,base+glm::vec3{x,.49f,.24f},{.032f,.04f,.19f},{.32f,.33f,.34f});
    }
    addBox(mesh,base+glm::vec3{0,.79f,.59f},{.10f,.04f,.02f},{.76f,.18f,.12f},1.0f,.30f);
}

void addTree(Mesh& mesh, float x, float z, float scale) {
    auto b=[&](float dx,float y,float dz,float hx,float hy,float hz,glm::vec3 c){
        addBox(mesh,{x+dx*scale,y*scale,z+dz*scale},
               {hx*scale,hy*scale,hz*scale},c);
    };
    b(0,.72f,0,.16f,.72f,.16f,{.41f,.28f,.17f});
    b(.13f,.65f,.04f,.045f,.52f,.05f,{.53f,.36f,.21f});
    b(0,1.46f,0,.64f,.28f,.63f,{.24f,.43f,.24f});
    b(-.42f,1.85f,.08f,.56f,.32f,.48f,{.31f,.54f,.28f});
    b(.40f,1.91f,-.12f,.52f,.36f,.55f,{.28f,.49f,.25f});
    b(.08f,2.29f,.07f,.56f,.32f,.53f,{.38f,.60f,.31f});
    b(-.19f,2.65f,-.10f,.35f,.22f,.35f,{.44f,.66f,.33f});
    b(.51f,2.20f,.22f,.20f,.18f,.23f,{.40f,.63f,.31f});
    b(-.57f,2.03f,.47f,.23f,.18f,.13f,{.37f,.59f,.30f});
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
    // Dark window bands, pixel trim and bumpers on the existing car.
    for(float x:{-.405f,.405f}) {
        addBox(mesh,base+glm::vec3{x,.79f,-.34f},{.008f,.13f,.19f},{.16f,.25f,.31f});
        addBox(mesh,base+glm::vec3{x,.79f,.09f},{.008f,.13f,.18f},{.20f,.29f,.36f});
        addBox(mesh,base+glm::vec3{x,.49f,.05f},{.008f,.025f,.12f},{.61f,.70f,.72f});
    }
    addBox(mesh,base+glm::vec3{0,.80f,.37f},{.35f,.13f,.014f},{.15f,.24f,.30f});
    addBox(mesh,base+glm::vec3{0,.30f,.94f},{.46f,.055f,.035f},{.23f,.25f,.25f});
    addBox(mesh,base+glm::vec3{0,.35f,.98f},{.14f,.045f,.008f},{.76f,.74f,.65f});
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
    // Timber boards and a stepped roof on the existing parking booth.
    for(int i=0;i<5;++i) {
        float dx=-.56f+i*.28f;
        addBox(mesh,{x+dx,.29f,z+.601f},{.13f,.19f,.014f},
               i%2?glm::vec3{.64f,.43f,.24f}:glm::vec3{.54f,.34f,.19f});
        addBox(mesh,{x+dx,1.425f,z},{.133f,.045f,.69f},{.43f,.24f,.16f});
    }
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
    if(world.parkingWorkerInCar())return;
    addVoxelNpc(mesh, npc::tukang_parkir,
                sizeof(npc::tukang_parkir)/sizeof(npc::Face),
                tileToWorld(world.parkingAttendant(), world.parkingWorkerRiding()?.36f:.02f),
                world.parkingWorkerHeading(), world.elapsed()*5.0f, world.parkingWorkerMoving(), world.parkingWorkerRiding(), false, true);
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
uniform vec3 uKitchenLight,uDiningLight,uParkingLight;
uniform sampler2D uNpcAtlas;
uniform float uDaylight;
uniform float uDayPhase;
uniform float uRain;
uniform float uPower;

out vec4 FragColor;

float groundNoise(vec2 p) {
    vec2 cell = floor(p);
    vec2 f = fract(p);
    f = f*f*(3.0-2.0*f);
    vec4 h = fract(sin(vec4(dot(cell, vec2(71.3, 53.7))) +
                       vec4(0.0, 71.3, 53.7, 125.0))*15637.17);
    return mix(mix(h.x,h.y,f.x),mix(h.z,h.w,f.x),f.y);
}

void main() {
    if (vEmissive < 0.0) {
        FragColor = vec4(vColor, vAlpha);
        return;
    }
    vec3 n=normalize(vNormal);
    float sun=clamp(uDaylight,0.0,1.0);
    float sunset=max(0.0,1.0-abs(uDayPhase-.66)*7.0);
    float warmth=max(0.0,1.0-uDayPhase*4.0)*.22+sunset*.75;
    vec3 solar=mix(vec3(1.0,.98,.92),vec3(1.0,.60,.30),clamp(warmth,0.0,1.0));
    vec3 ambient=mix(vec3(.105,.145,.28),vec3(.70,.76,.82),sun);
    solar=mix(solar,vec3(.53,.63,.73),uRain*.57);
    float diffuse=max(dot(n,normalize(vec3(-.45,.80,.40))),0.0);
    float band=floor(diffuse*4.0+.0001)/4.0;
    vec3 albedo=vColor;
    if(vNpcUV.x>=0.0)albedo=texture(uNpcAtlas,vNpcUV).rgb;
    else{
        vec3 an=abs(n);vec2 surface=an.y>=max(an.x,an.z)?vWorld.xz:(an.x>=an.z?vWorld.zy:vWorld.xy);
        float h=fract(sin(dot(floor(surface*8.0),vec2(12.9898,78.233)))*43758.5453);
        albedo*=h<.10?.94:h>.93?1.045:1.0;
    }
    vec3 illumination=ambient*(.80+.20*clamp(n.y*.5+.5,0.0,1.0))+solar*sun*(.20+.40*band);
    // Coordinate uniforms follow actual map positions; light is localized, not a full-scene tint.
    float kitchen=1.0/(1.0+.23*dot(uKitchenLight-vWorld,uKitchenLight-vWorld));
    float dining=1.0/(1.0+.24*dot(uDiningLight-vWorld,uDiningLight-vWorld));
    float parking=1.0/(1.0+.28*dot(uParkingLight-vWorld,uParkingLight-vWorld));
    float local=pow(1.0-sun,1.4)*(kitchen*1.65+dining*1.15+parking*.90);
    illumination+=vec3(1.0,.76,.42)*local*uPower;
    if(vNpcUV.x>=0.0)illumination=max(illumination,vec3(.20,.25,.37));
    vec3 shaded=mix(albedo*illumination,albedo*1.65+.08,clamp(vEmissive,0.0,1.0));
    vec3 eyeDelta=uEye-vWorld;
    if(uRain>0.0 && vWorld.y>0.012 && vWorld.y<0.057 && n.y>0.96 &&
       vNpcUV.x<0.0 && vColor.g<vColor.r*1.13) {
        vec2 p = floor(vWorld.xz*22.0)/22.0;
        float basin = groundNoise(p*vec2(.93,1.37))*.78 + groundNoise(p*4.7)*.22;
        float puddle = smoothstep(.60,.77,basin);
        float grazing = 1.0-clamp(normalize(eyeDelta).y,0.0,1.0);
        vec3 reflection = mix(vec3(.13,.18,.25),vec3(.48,.58,.64),sun);
        shaded = mix(shaded*(1.0-.21*uRain),reflection,
                     uRain*puddle*(.20+.28*grazing));
        shaded += vec3(1.0,.63,.29)*local*puddle*uRain*.26;
    }
    float distanceToEye=length(eyeDelta);
    float fog=smoothstep(32.0,65.0,distanceToEye);
    vec3 haze=mix(vec3(.075,.10,.18),vec3(.46,.52,.57),sun);
    haze=mix(haze,mix(vec3(.10,.15,.23),vec3(.40,.48,.54),sun),uRain);
    float rainHaze=smoothstep(14.0,51.0,distanceToEye)*.46*uRain;
    FragColor=vec4(mix(shaded,haze,max(fog*.22,rainHaze)),vAlpha);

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
uniform float uDaylight;
uniform float uDayPhase;
uniform float uRain;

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

    vec3 morning=mix(vec3(.98,.76,.47),vec3(.32,.62,.88),t);
    vec3 noon=mix(vec3(.74,.88,1.0),vec3(.18,.48,.86),t);
    vec3 evening=mix(vec3(.99,.36,.13),vec3(.25,.20,.48),t);
    vec3 night=mix(vec3(.09,.13,.25),vec3(.015,.025,.085),t)+vec3(.85,.86,1.0)*star;
    color=mix(morning,noon,smoothstep(0.0,.24,uDayPhase));
    color=mix(color,evening,smoothstep(.49,.68,uDayPhase));
    color=mix(color,night,smoothstep(.68,.81,uDayPhase));
    if(uDaylight<.8&&uDayPhase<.65)color*=.88;
    vec3 overcast=mix(vec3(.37,.45,.52),vec3(.19,.26,.34),t);
    overcast*=mix(.34,1.0,clamp(uDaylight,0.0,1.0));
    color=mix(color,overcast,uRain*.92);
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
    glGenTextures(1,&playerAtlas_);
    if(!playerAtlas_){error="Player atlas allocation failed";return false;}
    glBindTexture(GL_TEXTURE_2D,playerAtlas_);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,characterAtlasWidth,characterAtlasHeight,0,GL_RGB,GL_UNSIGNED_BYTE,characterAtlasPixels);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D,0);
    if (viewProjLocation_ < 0 || eyeLocation_ < 0) {
        error = "3D shader is missing a required uniform";
        return false;
    }

    if (!createBuffers(error)) return false;

    environmentRevision_ = -1; // rebuilt from the actual world on first render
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
    if(playerAtlas_)glDeleteTextures(1,&playerAtlas_);playerAtlas_=0;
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

void Scene3D::buildEnvironment(const World& world) {
    staticMesh_.clear();
    // WARVA MAP REDESIGN V4: compact roadside pavilion, landscaped forecourt.
    const auto& l=world.layout();
    auto box=[&](float x,float y,float z,float hx,float hy,float hz,glm::vec3 c,float e=0.f){addBox(staticMesh_,tileToWorld({x,z},y),{hx,hy,hz},c,1.f,e);};
    auto rect=[&](map::Rect r,float y,float h,glm::vec3 c){box((r.x0+r.x1)*.5f,y,(r.z0+r.z1)*.5f,(r.x1-r.x0)*.5f,h,(r.z1-r.z0)*.5f,c);};
    const glm::vec3 wood{.43f,.25f,.14f}, honey{.68f,.43f,.23f}, cream{.83f,.76f,.57f}, green{.20f,.43f,.36f}, clay{.70f,.29f,.17f}, dark{.22f,.18f,.16f}, metal{.48f,.53f,.53f};
    // WARVA V4.1 CONTINUOUS WORLD: scenery beyond the buildable plot.
    // Keep map::size and all collision coordinates unchanged.
    box(12,-.31f,12,128,.30f,128,{.29f,.39f,.23f});
    // Sparse flat grass patches outside the simulation. Never cover the road.
    for(int z=-42;z<66;z+=2)for(int x=-42;x<66;x+=2){
        if(x>=0&&x<24&&z>=0&&z<24)continue;
        if(z>=18&&z<=26)continue;
        unsigned h=static_cast<unsigned>(x+80)*73856093u ^ static_cast<unsigned>(z+80)*19349663u;
        if(h%7u==0u)box(x+.5f,-.006f,z+.5f,.48f,.006f,.34f,{.32f,.43f,.25f});
    }
    // Pixel clusters in grass, not noisy one-pixel speckles.
    for(int z=0;z<24;++z)for(int x=0;x<24;++x)if((x*19+z*13)%7==0){box(x+.5f,-.006f,z+.5f,.36f,.006f,.23f,{.35f,.46f,.27f});box(x+.18f,-.005f,z+.72f,.13f,.006f,.12f,{.32f,.43f,.25f});}
    // Road extends past the camera's visible footprint in both directions.
    constexpr float roadLeft=-112.f, roadRight=136.f;
    const glm::vec3 roadColor{.20f,.23f,.26f}, shoulder{.62f,.59f,.48f};
    rect({roadLeft,map::road.z0,roadRight,map::road.z1},.005f,.035f,roadColor);
    // Leave openings for the pedestrian path and parking driveway.
    rect({roadLeft,19.45f,12.7f,20},.008f,.025f,shoulder);
    rect({15.1f,19.45f,21.5f,20},.008f,.025f,shoulder);
    rect({23,19.45f,roadRight,20},.008f,.025f,shoulder);
    rect({roadLeft,24,roadRight,24.55f},.008f,.025f,shoulder);
    // Continuous center dashes and solid outer edge on the far shoulder.
    for(float x=roadLeft+1.1f;x<roadRight-.57f;x+=2.2f)
        if(std::abs(x-map::entrance.x)>1.25f)box(x,.045f,22.f,.57f,.005f,.035f,{.89f,.80f,.54f},-1.f);
    box((roadLeft+roadRight)*.5f,.045f,23.78f,(roadRight-roadLeft)*.5f,.005f,.027f,{.72f,.73f,.66f});
    // Pedestrian sidewalk beyond the plot and crossing at the entrance.
    rect({roadLeft,24.55f,roadRight,25.75f},.008f,.023f,{.47f,.49f,.43f});
    for(float x=roadLeft+.5f;x<roadRight-.5f;x+=1.f)box(x,.034f,25.15f,.012f,.002f,.58f,{.32f,.35f,.32f});
    for(float z=20.25f;z<23.9f;z+=.62f)box(map::entrance.x,.047f,z,.65f,.003f,.16f,{.85f,.84f,.72f});
    // Cashier queue markers are rendered with the service bar below.
    // Two surface materials: small checker-edged terrazzo, staggered courtyard pavers.
    auto paving=[&](map::Rect r,bool indoor){
        rect(r,.003f,.012f,indoor?glm::vec3{.54f,.43f,.30f}:glm::vec3{.36f,.35f,.31f});
        const float step=indoor?.75f:.60f;
        for(float z=r.z0;z<r.z1-.001f;z+=step)for(float x=r.x0;x<r.x1-.001f;x+=step){
            float w=std::min(step,r.x1-x),d=std::min(step,r.z1-z);if(w<.035f||d<.035f)continue;
            int tone=(int(x*7)+int(z*13))%4;
            glm::vec3 c=indoor?glm::vec3{.81f,.72f,.55f}:glm::vec3{.61f,.59f,.51f};
            box(x+w*.5f,.017f,z+d*.5f,w*.5f-.006f,.003f,d*.5f-.006f,c*(.92f+.035f*tone));
        }
    };
    auto asphalt=[&](map::Rect r){rect(r,.015f,.020f,{.31f,.35f,.36f});for(float z=r.z0+.5f;z<r.z1;z+=1.f)for(float x=r.x0+.5f;x<r.x1;x+=1.f)if((int(x)*3+int(z)*5)%5==0)box(x,.036f,z,.28f,.001f,.19f,{.34f,.38f,.38f});};
    auto shrub=[&](float x,float z,float s){box(x,.15f*s,z,.25f*s,.15f*s,.22f*s,{.25f,.39f,.20f});box(x-.12f*s,.32f*s,z,.22f*s,.15f*s,.18f*s,{.38f,.54f,.25f});box(x+.14f*s,.24f*s,z+.1f*s,.19f*s,.12f*s,.17f*s,{.47f,.61f,.29f});};
    // Brick planter / tropical broad-leaf foliage; use only blocked positions.
    auto planter=[&](float x,float z){box(x,.16f,z,.28f,.16f,.28f,clay*.8f);box(x,.33f,z,.31f,.04f,.31f,clay);box(x,.38f,z,.24f,.015f,.24f,dark);box(x,.64f,z,.045f,.27f,.045f,wood);for(int i=0;i<3;++i){float y=.57f+i*.19f;box(x+.15f,y,z,.18f,.045f,.10f,green*1.35f);box(x-.15f,y+.08f,z,.18f,.045f,.10f,green*1.15f);box(x,y+.10f,z+.13f,.10f,.04f,.16f,green*1.5f);}};
    auto sign=[&](float x,float y,float z,const char* word,int n,float scale,glm::vec3 bg){
        const float half=(n*6-1)*scale*.5f;box(x,y,z,half+.14f,3.5f*scale+.12f,.055f,wood);box(x,y,z+.059f,half+.08f,3.5f*scale+.065f,.005f,bg);
        auto glyph=[](char c)->const char*{switch(c){
            case 'W':return "10001100011000110101101011010101010";case 'A':return "01110100011000111111100011000110001";case 'R':return "11110100011000111110101001001010001";case 'V':return "10001100011000110001100010101000100";
            case 'P':return "11110100011000111110100001000010000";case 'K':return "10001100101010011000101001001010001";case 'I':return "11111001000010000100001000010011111";
            case 'L':return "10000100001000010000100001000011111";case 'H':return "10001100011000111111100011000110001";case 'N':return "10001110011010110011100011000110001";
            case 'M':return "10001110111010110101100011000110001";case 'E':return "11111100001000011110100001000011111";case 'U':return "10001100011000110001100011000101110";case 'D':return "11110100011000110001100011000111110";
            default:return "00000000000000000000000000000000000";}};
        for(int i=0;i<n;++i)for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(glyph(word[i])[row*5+col]=='1')box(x-half+(i*6+col+.5f)*scale,y+(3-row)*scale,z+.068f,scale*.48f,scale*.48f,.003f,{.98f,.89f,.65f},-1.f);
    };
    auto locked=[&](map::Rect r){
        rect(r,.005f,.01f,{.43f,.43f,.27f});
        for(float x=r.x0+.35f;x<r.x1-.2f;x+=1.2f){box(x,.25f,r.z0+.17f,.06f,.25f,.06f,wood);box(x,.25f,r.z1-.17f,.06f,.25f,.06f,wood);}
        for(float z=r.z0+.7f;z<r.z1-.3f;z+=1.4f){box(r.x0+.16f,.25f,z,.06f,.25f,.06f,wood);box(r.x1-.16f,.25f,z,.06f,.25f,.06f,wood);}
        for(float y:{.17f,.38f}){box((r.x0+r.x1)*.5f,y,r.z0+.17f,(r.x1-r.x0)*.5f-.13f,.035f,.032f,honey);box((r.x0+r.x1)*.5f,y,r.z1-.17f,(r.x1-r.x0)*.5f-.13f,.035f,.032f,honey);box(r.x0+.16f,y,(r.z0+r.z1)*.5f,.032f,.035f,(r.z1-r.z0)*.5f-.14f,honey);box(r.x1-.16f,y,(r.z0+r.z1)*.5f,.032f,.035f,(r.z1-r.z0)*.5f-.14f,honey);}
        for(float x=r.x0+.7f;x<r.x1-.5f;x+=1.15f){shrub(x,r.z0+.7f,.75f);if(int(x)%3==0)shrub(x,r.z1-.7f,.9f);}
        float x=(r.x0+r.x1)*.5f,z=r.z1-.55f;box(x,.43f,z,.06f,.43f,.06f,wood);sign(x,.95f,z,"LAHAN",5,.045f,green);
        auto p=tileToWorld({r.x0+1.5f,r.z0+1.7f});addTree(staticMesh_,p.x,p.z,.58f);
    };
    paving(map::dining,true);asphalt(map::parking);
    if(l.moreDining)paving(map::diningExtra,true);else locked(map::diningExtra);
    if(l.moreParking)asphalt(map::parkingExtra);else locked(map::parkingExtra);
    paving({5,16.5f,15.1f,19.45f},false);paving({12.5f,11.5f,15,16.5f},false);paving({12.7f,19.45f,15.1f,20},false);
    asphalt({16.9f,17,21.5f,19.45f});asphalt({21.5f,9,23,20});if(l.moreParking)asphalt({21.5f,3,23,9});
    for(float z=9.5f;z<20;z+=1.2f)box(22.78f,.04f,z,.023f,.003f,.30f,{.76f,.74f,.60f},-1.f);
    // Wall silhouettes: masonry plinth, open timber lattice windows and substantial eaves.
    for(auto wall:l.walls()){
        const bool along=wall.x1-wall.x0>wall.z1-wall.z0;
        const bool tall=(!along&&wall.x0<2.1f)||(along&&wall.z0<8.1f);
        const float len=along?wall.x1-wall.x0:wall.z1-wall.z0;
        if(tall){
            rect(wall,.26f,.26f,green);rect(wall,.54f,.035f,honey);
            // Solid lower wall plus open panels, not a continuous flat panel.
            rect(wall,.83f,.27f,cream);rect(wall,2.50f,.10f,wood);
            for(float d=.13f;d<len;d+=.95f){float x=along?wall.x0+d:(wall.x0+wall.x1)*.5f,z=along?(wall.z0+wall.z1)*.5f:wall.z0+d;
                box(x,1.63f,z,along?.073f:.12f,.91f,along?.12f:.073f,wood);
                if(d+.48f<len)box(x+(along?.48f:0),1.78f,z+(along?0:.48f),along?.035f:.105f,.58f,along?.105f:.035f,honey);
            }
            for(float y:{1.16f,2.30f})rect(wall,y,.045f,honey);
            for(float d=.15f;d<len;d+=.30f)for(int row=0;row<4;++row){float off=(row-1.5f)*.25f;float x=along?wall.x0+d:(wall.x0+wall.x1)*.5f+off,z=along?(wall.z0+wall.z1)*.5f+off:wall.z0+d;box(x,2.65f+.10f*(3-row),z,along?.148f:.13f,.065f,along?.13f:.148f,clay*(.89f+.06f*((int(d*10)+row)%4)));}
        }else{rect(wall,.34f,.34f,green);rect(wall,.72f,.04f,honey);}
    }
    const float north=l.moreDining?3.f:8.f;
    sign(9.5f,2.02f,north+.18f,"WARVA",5,.11f,green);
    // V4 functional service bar: all standing geometry is inside its collider.
    // The narrow aisle is physically clear, with an entrance at the open right end.
    auto worktop=[&](map::Rect r,glm::vec3 base){rect(r,.44f,.44f,base);rect(r,.91f,.03f,honey);};
    worktop(map::kitchenBench,green);worktop(map::cashierDesk,wood);worktop(map::servingBench,green);
    // Register on front counter, display faces the guest at the open end.
    box(3.90f,.99f,9.90f,.26f,.05f,.17f,metal);
    box(3.94f,1.15f,9.84f,.23f,.13f,.11f,dark);
    box(3.94f,1.16f,9.965f,.18f,.075f,.012f,{.37f,.65f,.45f});
    for(int i=0;i<4;++i)box(3.72f+i*.11f,1.045f,9.98f,.033f,.01f,.024f,cream);
    // Kitchen behind the front counter, stove aligned with the chef's work spot.
    box(5.62f,1.00f,8.73f,.63f,.055f,.21f,dark);
    for(float x:{5.31f,5.92f}){
        box(x,1.08f,8.73f,.22f,.025f,.19f,metal*.7f);
        box(x,1.11f,8.73f,.14f,.025f,.14f,dark);
        box(x,1.23f,8.73f,.19f,.095f,.17f,metal);
        box(x,1.34f,8.73f,.17f,.015f,.15f,dark);
    }
    // Prep jars and a low display shelf. No roof over the working aisle.
    for(int i=0;i<5;++i){float x=2.78f+i*.40f;box(x,1.10f,8.72f,.12f,.15f,.13f,i%2?cream:green);box(x,1.27f,8.72f,.13f,.025f,.14f,honey);}
    // Colored worktop accents distinguish the three stations without any labels.
    box(5.62f,.947f,8.975f,.67f,.014f,.018f,{.89f,.48f,.20f});
    box(3.40f,.947f,10.085f,.85f,.014f,.015f,{.80f,.65f,.32f});
    box(5.90f,.947f,10.085f,.49f,.014f,.015f,{.39f,.76f,.46f});
    // Empty serving dishes are visible even before the first order.
    for(float x:{5.61f,6.08f})box(x,.96f,9.89f,.15f,.025f,.14f,cream);
    // Delineate the work aisle and guest queue with subtle floor inlays.
    for(const auto q:world.cashierLine()){
        for(float d:{-.34f,.34f}){box(q.x+d,.051f,q.z,.018f,.004f,.34f,{.74f,.62f,.39f});box(q.x,.051f,q.z+d,.34f,.004f,.018f,{.74f,.62f,.39f});}}

    // Front posts give the room a recognizable pavilion silhouette; no roof over tables.
    for(float x:{2.6f,11.95f}){box(x,.17f,16.02f,.22f,.17f,.20f,green);box(x,1.43f,16.02f,.095f,1.15f,.095f,wood);box(x,2.65f,16.02f,.14f,.09f,.14f,honey);box(x,2.53f,16.02f,.14f,.055f,.14f,cream);}
    // Potted plants mark the side of the building, outside the main walking path.
    planter(1.15f,12.f);planter(13.75f,9.3f);
    // Parking forecourt: true bays, separate approach lane, low curbs outside wheel path.
    for(int i=0;i<l.slotCount();++i){auto p=map::slots[i];auto b=tileToWorld({p.x,p.z});if(i==parking::carSlot){
        for(float dx:{-.90f,.90f})box(p.x+dx,.043f,p.z,.025f,.004f,1.40f,{.94f,.82f,.54f},-1.f);
        for(float dz:{-1.40f,1.40f})box(p.x,.043f,p.z+dz,.90f,.004f,.025f,{.94f,.82f,.54f},-1.f);
        }else{addParkingBay(staticMesh_,b.x,b.z);box(p.x,.036f,p.z-1.16f,.58f,.025f,.065f,{.83f,.68f,.32f});}}
    auto b=tileToWorld({16,15.9f});addParkingBooth(staticMesh_,b.x,b.z);
    sign(16,1.66f,16.62f,"PARKIR",6,.041f,green);
    // Three visual waiting positions outside the shared vehicle lane.
    for(int i=0;i<3;++i){float x=17.5f+i*1.4f;for(float z:{17.15f,19.45f})box(x,.043f,z,.64f,.002f,.025f,{.70f,.66f,.48f},-1.f);}
    for(auto p:{map::Point{.45f,6},map::Point{.45f,17.2f},map::Point{23.6f,2},map::Point{.45f,2}}){auto a=tileToWorld({p.x,p.z});addTree(staticMesh_,a.x,a.z,.60f);}
    // Background verge is outside the navigable plots.
    for(float z=1.5f;z<19;z+=1.8f)shrub(.40f,z,.7f);
    // Decorative neighborhood beyond the 24x24 gameplay boundary.
    // Keep the foreground road and camera-to-warung sightline unobstructed.
    for(int i=0;i<7;++i){float x=-18.f+i*10.f,z=-8.f-(i%2)*5.f;
        const glm::vec3 wall=i%2?glm::vec3{.64f,.72f,.62f}:glm::vec3{.80f,.71f,.53f};
        box(x,.12f,z,3.1f,.12f,2.8f,{.51f,.47f,.38f});box(x,1.45f,z,2.75f,1.35f,2.30f,wall);
        box(x,1.13f,z+2.33f,.46f,1.02f,.06f,{.28f,.20f,.14f});
        for(float dx:{-1.75f,1.75f}){box(x+dx,1.70f,z+2.34f,.56f,.48f,.05f,{.25f,.37f,.39f});box(x+dx,1.70f,z+2.40f,.035f,.48f,.035f,{.74f,.62f,.43f});}
        for(int k=0;k<9;++k)box(x,2.83f+k*.17f,z,3.10f,.10f,2.65f-k*.27f,{.58f+.016f*(k%3),.28f,.17f});
        auto t=tileToWorld({x+4.2f,z+1.8f});addTree(staticMesh_,t.x,t.z,.9f);
    }
    for(int i=0;i<12;++i){auto t=tileToWorld({-6.f-float(i%2)*3.f,-3.f+i*3.3f});addTree(staticMesh_,t.x,t.z,.8f+.1f*(i%3));}
    for(int i=0;i<8;++i){float x=-32.f+i*12.f;box(x,2.25f,24.9f,.075f,2.25f,.075f,{.36f,.34f,.29f});box(x,4.48f,24.9f,.55f,.06f,.06f,{.36f,.34f,.29f});}

}

void Scene3D::buildDynamic(const World& world) {
    dynamicMesh_.clear();

    for (const Table& table : world.tables()) {
        const Character* guest=nullptr;
        for(const auto& c:world.characters())if(c.id==table.guestId){guest=&c;break;}
        addTable(dynamicMesh_,table,guest);
    }
    if (world.wipingTable()) {
        const auto& table = world.tables()[world.cleaningTable()];
        const float sweep = std::sin(world.cleaningProgress() * kTau * 1.5f) * .34f;
        const glm::vec3 cloth = tileToWorld(table.position + glm::vec2{sweep, .39f}, .84f);
        addBox(dynamicMesh_, cloth, {.13f,.023f,.095f}, {.42f,.73f,.60f});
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


    // WARVA compact voxel car: dimensions fit dedicated bay 2.
    auto compactCar=[&](const glm::vec3& origin){
        auto b=[&](float x,float y,float z,float hx,float hy,float hz,glm::vec3 c){addBox(dynamicMesh_,origin+glm::vec3{x,y,z},{hx,hy,hz},c);};
        const glm::vec3 paint{.27f,.54f,.63f}, dark{.12f,.17f,.19f}, glass{.30f,.43f,.46f}, rubber{.10f,.10f,.11f};
        b(0,.37f,0,.59f,.20f,1.00f,paint);b(0,.67f,-.10f,.49f,.15f,.53f,glass);b(0,.84f,-.10f,.52f,.055f,.56f,paint);
        b(0,.56f,.75f,.55f,.05f,.23f,paint);b(0,.27f,1.01f,.56f,.075f,.045f,dark);b(0,.27f,-1.01f,.56f,.075f,.045f,dark);
        for(float x:{-.45f,.45f}){b(x,.41f,1.005f,.12f,.07f,.035f,{.98f,.87f,.55f});b(x,.41f,-1.005f,.12f,.07f,.035f,{.83f,.20f,.14f});}
        for(float x:{-.53f,.53f})for(float z:{-.64f,.64f}){b(x,.19f,z,.12f,.19f,.19f,rubber);b(x,.19f,z,.126f,.09f,.09f,{.59f,.61f,.60f});}
    };
    // Ambient traffic in the outer lane, separate from parked customer vehicles.
    if(!world.buildActive())for(int i=0;i<3;++i){
        const float x=-52.f+std::fmod(world.elapsed()*5.f+40.f*i,120.f);
        const auto base=tileToWorld({x,23.0f},.055f);const bool car=i!=1;
        const std::size_t first=dynamicMesh_.vertices.size();
        if(car)compactCar({0,0,0});else addMotorcycle(dynamicMesh_,{0,0,0});
        const float yaw=1.57079633f+(car?0.f:3.14159265f);
        for(std::size_t j=first;j<dynamicMesh_.vertices.size();++j){auto& v=dynamicMesh_.vertices[j];v.position=base+rotateY(v.position,yaw);v.normal=rotateY(v.normal,yaw);}
        if(!car)addVoxelNpc(dynamicMesh_,npc::anak_motor,sizeof(npc::anak_motor)/sizeof(npc::Face),base+glm::vec3{0,.30f,0},1.57079633f,0,false,true,false,false);
    }

    // Queue display is a staging area, not a reservation or a simulated road lane.
    for(int i=0;i<world.parkingWaiting();++i){
        auto q=tileToWorld({parking::queueX(world.queuedSpot(i)),parking::queueZ},.055f);
        if(world.queuedCar(i))compactCar(q);else addMotorcycle(dynamicMesh_,q);
    }

    // Build bikes and cars with heading rotation.
    for(const auto& v:world.vehicles()){
        const auto base=tileToWorld(v.position,.055f);
        const std::size_t first=dynamicMesh_.vertices.size();if(v.car)compactCar({0,0,0});else addMotorcycle(dynamicMesh_,{0,0,0});
        for(std::size_t i=first;i<dynamicMesh_.vertices.size();++i){auto& vert=dynamicMesh_.vertices[i];const float yaw=v.heading+(v.car?0.f:3.14159265f);vert.position=base+rotateY(vert.position,yaw);vert.normal=rotateY(vert.normal,yaw);}
    }
    for (const Character& character : world.characters()) {
        if(character.player)continue;
        if(character.state==CustomerState::RidingIn||character.state==CustomerState::RidingOut){
            if(character.car)continue;
            // Seated rider mesh is reused; elevate it to the motorcycle seat.
            const npc::Face* model=npc::anak_motor;std::size_t count=sizeof(npc::anak_motor)/sizeof(npc::Face);
            switch(character.npcStyle){
#define WARVA_RIDER(style,asset) case NpcStyle::style: model=npc::asset;count=sizeof(npc::asset)/sizeof(npc::Face);break;
                WARVA_RIDER(AnakSkena,anak_skena) WARVA_RIDER(AnakMuda,anak_muda)
                WARVA_RIDER(Mahasiswa,mahasiswa) WARVA_RIDER(BapakTetangga,bapak_tetangga)
                WARVA_RIDER(IbuDaster,ibu_daster) WARVA_RIDER(IbuHijab,ibu_hijab)
                WARVA_RIDER(Ojol,ojol) WARVA_RIDER(PekerjaKantoran,pekerja_kantoran)
#undef WARVA_RIDER
                default:break;
            }
            addVoxelNpc(dynamicMesh_,model,count,tileToWorld(character.position,.36f),character.heading,0,false,true,false,false);
        }else{
            addCharacter(dynamicMesh_,world,character);
            for(int i=1;i<character.portions;++i){
                Character companion;
                companion.id=-1;
                companion.npcStyle=i==1?NpcStyle::Mahasiswa:NpcStyle::AnakSkena;
                if(companion.npcStyle==character.npcStyle)companion.npcStyle=NpcStyle::IbuHijab;
                companion.heading=character.heading;
                companion.moving=character.moving;
                companion.state=sittingAtTable(character.state)?CustomerState::Seated:CustomerState::WalkingIn;
                companion.walkPhase=character.walkPhase+i*1.2f;
                if(sittingAtTable(character.state)&&character.seat>=0){
                    const float side=i==1?1.f:-1.f;
                    companion.position=world.tables()[character.seat].position+glm::vec2{side*.95f,0.f};
                    companion.heading=-side*1.5707963f;
                }else{
                    const glm::vec2 forward{std::sin(character.heading),std::cos(character.heading)};
                    const glm::vec2 across{forward.y,-forward.x};
                    companion.position=character.position-forward*(.8f+.52f*(i-1))+across*(i==1?.42f:-.30f);
                }
                addCharacter(dynamicMesh_,world,companion);
            }
        }
    }

    if(world.buildActive()){
        const auto& l=world.layout();
        const float north=l.moreDining?3.f:8.f;
        const glm::vec3 grid{.36f,.45f,.36f};
        // World-space grid, depth-tested below furniture, on top of paving.
        for(float x=2.f;x<=12.5f;x+=.5f)
            addBox(dynamicMesh_,tileToWorld({x,(north+16.5f)*.5f},.035f),{.012f,.004f,(16.5f-north)*.5f},grid);
        for(float z=north;z<=16.5f;z+=.5f)
            addBox(dynamicMesh_,tileToWorld({7.25f,z},.035f),{5.25f,.004f,.012f},grid);
        auto outline=[&](map::Point p,glm::vec3 color){
            constexpr float r=1.22f,w=.035f;
            for(float side:{-1.f,1.f}){
                addBox(dynamicMesh_,tileToWorld({p.x+side*r,p.z},.055f),{w,.012f,r},color);
                addBox(dynamicMesh_,tileToWorld({p.x,p.z+side*r},.055f),{r,.012f,w},color);
            }
        };
        const int i=world.buildSelection();
        if(i>=0&&i<l.tableCount())outline(l.furniture[i],{1.f,.73f,.22f});
        if(world.buildPreviewShown()){
            auto p=world.buildPreviewPoint();const bool valid=world.buildPreviewError().empty();
            outline(p,valid?glm::vec3{.22f,.92f,.38f}:glm::vec3{1.f,.20f,.15f});
            bool same=i>=0&&i<l.tableCount()&&std::hypot(p.x-l.furniture[i].x,p.z-l.furniture[i].z)<.15f;
            if(valid&&!same){Table ghost;ghost.position={p.x,p.z};addTable(dynamicMesh_,ghost,nullptr);}
        }
    }
    if(!world.buildActive()){
        for(int i=0;i<3;++i)if(world.employeeActive(i))addStaffRole(dynamicMesh_,world,world.employees()[i],i);
        if(world.dukunActive()){
            const auto& w=world.dukunActor();addStaffRole(dynamicMesh_,world,w,3);
            auto base=tileToWorld(w.position,1.05f);base+=glm::vec3{std::sin(w.heading)*.48f,0,std::cos(w.heading)*.48f};
            addBox(dynamicMesh_,base,{.24f,.045f,.18f},{.52f,.34f,.17f});
            addBox(dynamicMesh_,base+glm::vec3{0,.075f,0},{.13f,.055f,.12f},{.88f,.72f,.38f});
            if(world.dukunFighting()){
                float pulse=.65f+.25f*std::sin(world.elapsed()*18.f);
                addRingY(decalMesh_,tileToWorld(w.position,.06f),pulse,pulse+.09f,24,{.92f,.72f,.30f},1.f,1.f);
                addBox(dynamicMesh_,base+glm::vec3{0,.25f,0},{.08f,.10f,.08f},{1.f,.77f,.31f},1.f,1.f);
            }
        }
        // Each waiting ticket has its own stack on the pass.
        int displayed=0;
        for(const auto& o:world.orderBook().orders())if(o.stage==service::Stage::Ready&&displayed<2){
            float x=5.61f+.47f*displayed++;auto p=tileToWorld({x,9.89f},1.015f);
            for(int i=0;i<o.portions;++i){
                const auto plate=p+glm::vec3{0,.06f*i,0};
                addBox(dynamicMesh_,plate,{.15f,.026f,.14f},{.95f,.88f,.72f});
            }
            addBox(dynamicMesh_,p+glm::vec3{0,.06f*o.portions,0},{.105f,.045f,.105f},{.79f,.51f,.25f});
        }
        // Burner glow and soft moving steam only for the number of active burners.
        for(int i=0;i<world.cookingCount()&&i<2;++i){float x=5.31f+.61f*i;
            addBox(dynamicMesh_,tileToWorld({x,8.73f},1.115f),{.20f,.02f,.18f},{1.f,.39f,.10f},1.f,1.f);
            for(int j=0;j<3;++j){float t=std::fmod(world.elapsed()*.9f+j/3.f,1.f);
                addBox(dynamicMesh_,tileToWorld({x+.06f*std::sin(t*6.28f),8.73f},1.43f+t*.48f),{.037f,.045f,.037f},{.78f,.81f,.76f},.30f*(1.f-t));}
        }
        if(world.readyCount()>0&&!world.powerOut())addBox(dynamicMesh_,tileToWorld({5.9f,10.08f},.95f),{.49f,.025f,.025f},{.35f,.95f,.37f},1.f,1.f);
        for(auto p:{map::Point{5.2f,8.6f},map::Point{2.6f,16.02f},map::Point{11.95f,16.02f}}){
            const auto light=tileToWorld({p.x,p.z},2.63f);
            addBox(dynamicMesh_,light,{.19f,.045f,.16f},{.34f,.27f,.17f});
            addBox(dynamicMesh_,light-glm::vec3{0,.073f,0},{.12f,.035f,.10f},
                   world.powerOut()?glm::vec3{.35f,.32f,.26f}:glm::vec3{.98f,.79f,.43f},1.f,world.powerOut()?0.f:.88f);
        }

        // Plates travel with workers, not with the destination table.
        auto carry=[&](const Character& w){if(world.orderBook().carriedBy(w.id)<0)return;auto p=tileToWorld(w.position,1.15f);p+=glm::vec3{std::sin(w.heading)*.56f,-.16f,std::cos(w.heading)*.56f};addBox(dynamicMesh_,p,{.28f,.035f,.28f},{.95f,.88f,.72f});addBox(dynamicMesh_,p+glm::vec3{0,.055f,0},{.15f,.04f,.15f},{.72f,.44f,.20f});};
        // Player tray is part of the true 3D model, not a second floating plate.
        for(int i=0;i<3;++i)if(world.employeeActive(i))carry(world.employees()[i]);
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

    if(!world.buildActive()&&world.result()==ShiftResult::Playing&&!world.characters().empty()){
        auto p=tileToWorld(world.characters().front().position,.052f);
        addRingY(decalMesh_,p,.31f,.47f,28,{.56f,.95f,.47f},1.f,1.f);
        const auto a=world.interactionTarget();if(a.action!=service_ui::Action::None){
            auto q=tileToWorld({a.point.x,a.point.z},.052f);
            addRingY(decalMesh_,q,.39f,.49f,24,{.95f,.81f,.42f},.90f,1.f);
        }
        if(world.readyCount()>0){auto q=tileToWorld({service_ui::pass.x,service_ui::pass.z},.052f);
            addRingY(decalMesh_,q,.48f,.57f,24,{.41f,.94f,.43f},.9f,1.f);
        }
        if(const int i=world.deliveryTable();i>=0){
            auto q=tileToWorld(world.tables()[i].position,.048f);
            const glm::vec3 color=world.deliveryInRange()?glm::vec3{.40f,1.f,.43f}:glm::vec3{1.f,.78f,.20f};
            addRingY(decalMesh_,q,1.12f,1.17f,36,color,.85f,1.f);
        }
    }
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

void Scene3D::buildRain(const World& world) {
    rainMesh_.clear();
    const float time = world.animationTime();
    const glm::vec2 wind{.18f + .06f * std::sin(time * .73f), -.085f};
    const glm::vec3 color{.70f, .83f, .93f};
    const glm::vec3 eye = world.camera().eye;
    const auto& layout = world.layout();

    // Each streak and its impact share one landing point and one clock. The
    // renderer samples them without consuming the gameplay random sequence.
    for (unsigned i = 0; i < 1350; ++i) {
        const unsigned seed = (i + 1u) * 179u;
        const float speed = 11.f + 6.f * rainRandom(seed + 1u);
        const float fallTime = 10.f / speed;
        const float duration = fallTime + .29f;
        const float clock = time + duration * rainRandom(seed + 2u);
        const auto cycle = static_cast<unsigned>(clock / duration);
        const float age = clock - static_cast<float>(cycle) * duration;
        const unsigned landingSeed = seed ^ (cycle * 991u);
        const glm::vec2 tile{-12.f + 48.f * rainRandom(landingSeed + 3u),
                              -8.f + 46.f * rainRandom(landingSeed + 4u)};

        float surface = .025f;
        bool hardSurface = true;
        if (inside(tile, map::booth)) {
            surface = 1.48f;
            hardSurface = false;
        } else if (inside(tile, map::parking) || (layout.moreParking && inside(tile, map::parkingExtra)) ||
                   (tile.x >= 16.9f && tile.x <= 23.f && tile.y >= 9.f && tile.y < 20.f) ||
                   (tile.y >= map::road.z0 && tile.y <= map::road.z1)) {
            surface = .055f;
        } else {
            hardSurface = inside(tile, map::dining) || (layout.moreDining && inside(tile, map::diningExtra)) ||
                          inside(tile, {5.f, 16.5f, 15.1f, 19.45f}) ||
                          inside(tile, {12.5f, 11.5f, 15.f, 16.5f});
        }
        const glm::vec3 impact = tileToWorld(tile, surface);
        if (age < fallTime) {
            const float height = (fallTime - age) * speed;
            const float length = .26f + .46f * rainRandom(seed + 5u);
            const glm::vec3 tilt{-wind.x, 1.f, -wind.y};
            const glm::vec3 head = impact + tilt * height;
            const glm::vec3 tail = head + tilt * length;
            const glm::vec3 side = glm::normalize(glm::cross(tilt, eye - head)) *
                                   (.017f + .009f * rainRandom(seed + 6u));
            const float opacity = .24f + .29f * rainRandom(seed + 7u);
            rainMesh_.vertices.push_back({head - side, {0, 1, 0}, color, opacity * .75f, -1.f});
            rainMesh_.vertices.push_back({head + side, {0, 1, 0}, color, opacity, -1.f});
            rainMesh_.vertices.push_back({tail, {0, 1, 0}, color, 0.f, -1.f});
        } else if (hardSurface && i % 4u == 0u) {
            const float splash = (age - fallTime) / .29f;
            const float fade = 1.f - splash;
            const float radius = .05f + splash * .19f;
            addRingY(rainMesh_, impact, radius - .023f, radius, 9, color, .38f * fade);
            if (splash < .6f) {
                const float lift = .22f * splash * (1.f - splash) * 4.f;
                const glm::vec3 a = impact + glm::vec3{-.12f * splash, lift, .13f * splash};
                const glm::vec3 b = impact + glm::vec3{ .16f * splash, lift * .72f, -.08f * splash};
                const glm::vec3 tip{0.f, .052f * fade, 0.f};
                const glm::vec3 width{.022f, 0.f, 0.f};
                pushTri(rainMesh_, a - width, a + width, a + tip, {0,1,0}, color, .65f * fade, -1.f);
                pushTri(rainMesh_, b - width, b + width, b + tip, {0,1,0}, color, .65f * fade, -1.f);
            }
        }
    }
}

void Scene3D::render(const World& world, float aspect) {
    const Camera& camera = world.camera();
    const glm::mat4 viewProjection =
        camera.projection(aspect) * camera.view();
    const bool raining = !world.buildActive() && world.rainToday();
    const float rain = raining ? .83f + .17f * std::sin(world.animationTime() * .43f) : 0.f;

    if(environmentRevision_!=world.layoutRevision()){
        buildEnvironment(world);upload(staticVao_,staticVbo_,staticMesh_,GL_STATIC_DRAW);
        environmentRevision_=world.layoutRevision();
    }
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
    glUniform1f(skyShader_.uniformLocation("uDaylight"),world.daylight());
    glUniform1f(skyShader_.uniformLocation("uDayPhase"),world.dayPhase());
    glUniform1f(skyShader_.uniformLocation("uRain"), rain);
    glBindVertexArray(staticVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    litShader_.use();
    glUniform1f(litShader_.uniformLocation("uDaylight"),world.daylight());
    glUniform1f(litShader_.uniformLocation("uDayPhase"),world.dayPhase());
    glUniform1f(litShader_.uniformLocation("uRain"), rain);
    glUniform1f(litShader_.uniformLocation("uPower"),world.powerOut()?0.f:1.f);
    const auto kitchenLight=tileToWorld({5.2f,9.2f},2.45f),diningLight=tileToWorld({8.5f,13.2f},2.7f),parkingLight=tileToWorld({16.f,17.f},2.6f);
    glUniform3fv(litShader_.uniformLocation("uKitchenLight"),1,glm::value_ptr(kitchenLight));
    glUniform3fv(litShader_.uniformLocation("uDiningLight"),1,glm::value_ptr(diningLight));
    glUniform3fv(litShader_.uniformLocation("uParkingLight"),1,glm::value_ptr(parkingLight));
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
    // Keep the same depth buffer, view and perspective. Reuse dynamic VBO after its draw.
    if(!world.buildActive()&&!world.characters().empty()){
        Mesh player;addPlayable(player,world,world.characters().front());
        upload(litVao_,litVbo_,player,GL_DYNAMIC_DRAW);
        glBindTexture(GL_TEXTURE_2D,playerAtlas_);drawMesh(litVao_,player.vertices.size());
    }
    if (raining) {
        buildRain(world);
        upload(decalVao_, decalVbo_, rainMesh_, GL_STREAM_DRAW);
        glDepthMask(GL_FALSE);
        drawMesh(decalVao_, rainMesh_.vertices.size());
        glDepthMask(GL_TRUE);
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    glDisable(GL_DEPTH_TEST);
}

} // namespace warva
