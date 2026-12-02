#pragma once
namespace warva::ui_layout {
struct Rect {
    float x,y,right,bottom;
    constexpr float width()const{return right-x;}
    constexpr float height()const{return bottom-y;}
    constexpr bool contains(float px,float py)const{return px>=x&&px<right&&py>=y&&py<bottom;}
    constexpr bool intersects(Rect r)const{return x<r.right&&r.x<right&&y<r.bottom&&r.y<bottom;}
};
inline constexpr Rect full{0,0,1280,720}, buildMap{16,64,944,668}, buildHeader{16,8,1264,56}, buildSidebar{960,64,1264,668}, buildFooter{16,680,1264,712};
}
