#pragma once
#include "AdvancedParking.h"
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <queue>
#include <limits>

namespace warva::map {
constexpr int size = 24;
struct Point { float x, z; };
struct Rect { float x0,z0,x1,z1; };
constexpr Rect dining{2,8,12.5f,16.5f}, parking{15,9,23,17};
constexpr Rect diningExtra{2,3,12.5f,8}, parkingExtra{15,3,23,9};
constexpr Rect road{0,20,24,24};
constexpr Point home{7.1f,9.3f}, entrance{13.7f,21.5f}, attendant{15.6f,17.6f}, pay{15.6f,18.6f};
constexpr std::array<Point,5> tables{{{9.8f,10.5f},{4.5f,12.3f},{9,13.6f},{5.2f,4.6f},{9.5f,4.6f}}};
constexpr std::array<Point,4> slots{{{17.3f,11},{20.1f,11},{17.3f,5},{20.1f,5}}};
// V4 service bar: keep the old footprint reserved for furniture saves.
constexpr Rect counter{2.5f,8.45f,6.4f,10.1f};
constexpr Rect kitchenBench{2.5f,8.45f,6.4f,9.0f};
constexpr Rect cashierDesk{2.5f,9.70f,4.30f,10.1f};
constexpr Rect servingBench{5.40f,9.70f,6.40f,10.1f};
constexpr Rect booth{15.2f,15.2f,16.8f,16.6f};
constexpr int parkingPrice=40, diningPrice=60;
struct Layout {
    bool moreDining=false, moreParking=false;
    std::vector<Point> furniture{tables.begin(),tables.begin()+3};
    int tableCapacity() const {return moreDining?5:3;}
    int tableCount() const {return static_cast<int>(furniture.size());}
    int slotCount() const {return moreParking?4:2;}
    std::vector<Rect> walls() const {
        const float north=moreDining?3.f:8.f;
        // V4: open frontage and side entrance; walls shared with renderer.
        return {{2,north,2.2f,16.5f},{2,north,12.5f,north+.2f},
                {12.3f,north,12.5f,11.5f},{12.3f,15.7f,12.5f,16.5f},
                {2,16.3f,5,16.5f},{11.7f,16.3f,12.5f,16.5f}};
    }
    std::vector<Rect> obstacles() const {
        auto out=walls(); out.push_back(kitchenBench);out.push_back(cashierDesk);out.push_back(servingBench);out.push_back(booth);
        // Decorative posts and planters have real collision footprints.
        out.push_back({2.35f,15.8f,2.85f,16.25f});
        out.push_back({11.75f,15.8f,12.15f,16.25f});
        out.push_back({.8f,11.6f,1.5f,12.4f});
        out.push_back({13.40f,8.95f,14.10f,9.65f});
        out.push_back({.25f,.3f,.72f,19.f});
        out.push_back({23.35f,1.75f,23.85f,2.25f});
        for(int i=0;i<slotCount();++i){auto p=slots[i];float w=i==warva::parking::carSlot?.66f:.34f,d=i==warva::parking::carSlot?1.04f:.76f;out.push_back({p.x-w,p.z-d,p.x+w,p.z+d});}
        if(!moreDining)out.push_back(diningExtra);if(!moreParking)out.push_back(parkingExtra);
        for(int i=0;i<tableCount();++i){auto p=furniture[i];out.push_back({p.x-.60f,p.z-.60f,p.x+.60f,p.z+.60f});}
        return out;
    }
};
inline bool blocked(Point p,const std::vector<Rect>& obstacles,float r=.20f){
    if(p.x<.3f||p.z<.3f||p.x>size-.3f||p.z>size-.3f)return true;
    for(auto b:obstacles) if(p.x>b.x0-r&&p.x<b.x1+r&&p.z>b.z0-r&&p.z<b.z1+r)return true;
    return false;
}
inline bool segmentClear(Point a,Point b,const std::vector<Rect>& obstacles){
    const int n=std::max(1,int(std::ceil(std::hypot(b.x-a.x,b.z-a.z)/.10f)));
    for(int i=1;i<=n;++i){float t=float(i)/n;if(blocked({a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t},obstacles))return false;}return true;
}
// A* at half-tile resolution with line-of-sight simplification; no diagonal corner cutting.
inline std::vector<Point> route(Point start,Point goal,const std::vector<Rect>& obstacles){
    if(blocked(goal,obstacles))return {};
    if(segmentClear(start,goal,obstacles))return {goal};
    constexpr int N=size*2, total=N*N;
    auto point=[](int i){return Point{(i%N)*.5f+.25f,(i/N)*.5f+.25f};};
    auto nearest=[&](Point p){int best=-1;float d=1e9f;for(int i=0;i<total;++i){auto q=point(i);float h=std::hypot(q.x-p.x,q.z-p.z);if(h<d&&!blocked(q,obstacles)&&segmentClear(p,q,obstacles)){d=h;best=i;}}return best;};
    int source=nearest(start), target=nearest(goal);if(source<0||target<0)return {};
    std::array<float,total> dist;dist.fill(std::numeric_limits<float>::infinity());
    std::array<int,total> parent;parent.fill(-1);
    using Node=std::pair<float,int>;std::priority_queue<Node,std::vector<Node>,std::greater<Node>> open;
    auto h=[&](int i){auto a=point(i),b=point(target);return std::abs(a.x-b.x)+std::abs(a.z-b.z);};
    dist[source]=0;open.push({h(source),source});
    while(!open.empty()){auto [f,i]=open.top();open.pop();if(f>dist[i]+h(i)+.0001f)continue;if(i==target)break;
        const int x=i%N,z=i/N;for(auto d:std::array<std::array<int,2>,4>{{{{1,0}},{{-1,0}},{{0,1}},{{0,-1}}}}){
            int nx=x+d[0],nz=z+d[1];if(nx<0||nz<0||nx>=N||nz>=N)continue;int j=nz*N+nx;
            if(!segmentClear(point(i),point(j),obstacles)||dist[j]<=dist[i]+.5f)continue;
            dist[j]=dist[i]+.5f;parent[j]=i;open.push({dist[j]+h(j),j});}}
    if(!std::isfinite(dist[target]))return {};
    std::vector<Point> raw{goal};for(int i=target;i>=0;i=parent[i]){raw.push_back(point(i));if(i==source)break;}
    std::reverse(raw.begin(),raw.end());std::vector<Point> result;Point a=start;
    for(std::size_t i=0;i<raw.size();){std::size_t j=raw.size()-1;while(j>i&&!segmentClear(a,raw[j],obstacles))--j;result.push_back(raw[j]);a=raw[j];i=j+1;}return result;
}
} // namespace warva::map
