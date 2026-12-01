#pragma once
#include "CharacterModels.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

namespace warva {
// Orthographic, depth-tested pixel render of the actual 3D mesh. Fixed pixel
// resolution and nearest sampling keep the look stable at different UI scales.
inline std::vector<unsigned char> rasterCharacter(int choice, int width, int height,
                                                  float yaw, float time, bool walking) {
    struct Point { float x,y,z; };
    std::vector<unsigned char> pixels(width*height*4,0);
    std::vector<float> depths(width*height,-std::numeric_limits<float>::infinity());
    const auto* mesh=choice==0?bapakModel:emakModel;
    const auto count=choice==0?std::size(bapakModel):std::size(emakModel);
    const float scale=height/2.65f, cy=std::cos(yaw), sy=std::sin(yaw);
    const float cp=std::cos(.30f),sp=std::sin(.30f);
    auto edge=[](Point a,Point b,float x,float y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);};
    for (std::size_t i=0;i<count;++i) {
        const auto& face=mesh[i];
        Point v[3],world[3];
        for (int j=0;j<3;++j) {
            float x=face.p[j*3],y=face.p[j*3+1],z=face.p[j*3+2];
            if (walking && face.part) {
                const float a=std::sin(time*9)*.30f*((face.part==1||face.part==4)?1:-1);
                const float pivot=face.part<=2?.28f:1.20f;
                const float local=y-pivot;
                y=pivot+local*std::cos(a)-z*std::sin(a);
                z=local*std::sin(a)+z*std::cos(a);
            }
            world[j]=Point{x*cy+z*sy,y,-x*sy+z*cy};
            v[j]=Point{width*.5f+world[j].x*scale,height-18+(-y*cp+world[j].z*sp)*scale,
                       world[j].z*cp+y*sp};
        }
        const float area=edge(v[0],v[1],v[2].x,v[2].y);
        if (std::abs(area)<.00001f) continue;
        Point a{world[1].x-world[0].x,world[1].y-world[0].y,world[1].z-world[0].z};
        Point b{world[2].x-world[0].x,world[2].y-world[0].y,world[2].z-world[0].z};
        Point n{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
        const float len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
        // Voxel lighting: four discrete directional light levels.
        const float diffuse=len>0?std::max(0.0f,(-.35f*n.x+.65f*n.y+.68f*n.z)/len):1;
        const float light=.57f+.43f*std::floor(std::clamp(diffuse,0.0f,1.0f)*3.0f+0.0001f)/3.0f;
        const int x0=std::max(0,int(std::floor(std::min({v[0].x,v[1].x,v[2].x}))));
        const int x1=std::min(width-1,int(std::ceil(std::max({v[0].x,v[1].x,v[2].x}))));
        const int y0=std::max(0,int(std::floor(std::min({v[0].y,v[1].y,v[2].y}))));
        const int y1=std::min(height-1,int(std::ceil(std::max({v[0].y,v[1].y,v[2].y}))));
        for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
            const float a0=edge(v[1],v[2],x+.5f,y+.5f)/area;
            const float a1=edge(v[2],v[0],x+.5f,y+.5f)/area;
            const float a2=1-a0-a1;
            if(a0<-.00001f||a1<-.00001f||a2<-.00001f) continue;
            const float depth=a0*v[0].z+a1*v[1].z+a2*v[2].z;
            const int index=y*width+x;
            if(depth<depths[index]) continue;
            depths[index]=depth;
            const float u=a0*face.uv[0]+a1*face.uv[2]+a2*face.uv[4];
            const float texV=a0*face.uv[1]+a1*face.uv[3]+a2*face.uv[5];
            const int tx=std::clamp(int(u*characterAtlasWidth),0,characterAtlasWidth-1);
            const int ty=std::clamp(int(texV*characterAtlasHeight),0,characterAtlasHeight-1);
            for(int k=0;k<3;++k)
                pixels[index*4+k]=static_cast<unsigned char>(std::clamp(characterAtlasPixels[(ty*characterAtlasWidth+tx)*3+k]*light,0.0f,255.0f));
            pixels[index*4+3]=255;
        }
    }
    return pixels;
}
}
