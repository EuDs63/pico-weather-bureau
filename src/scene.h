#pragma once
#include "geometry.h"
struct Hand {
    bool active=false;
    V joints[26]{};
    float radii[26]{};
    V palmUp{};
};
struct Pose {
    V origin{},right{1,0,0},fwd{0,0,-1};
    V point(V a)const{return origin+right*a.x+up*a.y-fwd*a.z;}
    V local(V p)const{V d=p-origin;return {dot(d,right),d.y,-dot(d,fwd)};}
};
enum Control {None=-1,Storm,Snow,Evening,Aurora,Base,Sun,Thermometer,Air,Stretch};
constexpr V xAxis{1,0,0},zAxis{0,0,1};
constexpr V handle{0,.036f,.197f},sunStart{.203f,.334f,.035f};
constexpr V track{-.201f,.31f,.053f},cyclone{0,.258f,.094f};
constexpr unsigned palette[]={0x8c9bff,0x94e8ff,0xff9b53,0x4bf0bb};
inline V vessel(int i){return {i==0?-.298f:i==1?-.171f:i==2?.171f:.298f,0,(i==0||i==3)?.058f:.147f};}
struct Sample{
    float heat=0,showers=0,rainbow=0,front=0;
};
struct Scene {
    Pose desk{},seat{};
    Hand hands[2];
    V head{},facing{},sun=sunStart,previous{},grab{},turnVec{};
    Sample store[4]={{.61f,.94f},{.06f,.99f},{.85f,0,.95f},{.2f,0}};
    Sample air=store[0];
    bool ready=false,mr=false,open=true,dual=false,down[2]{},armed[2]{},wide=false;
    int selected=0,owner=-1,control=None,hover=None,orbit=-1,look=None,loop=-1,swirl=1;
    float time=0,age=0,idle=0,lost=0,autoTime=0,wait=0,flash=0,strike=2.9f;
    float dragged=0,held=0,gap=0,gapBase=0,turn=0,turnAge=0,spin=0,expand=0,dwell=0;
    float shower=0,chill=0,band=0,shear=0,level=0,cover[4]{},blend[4]{};
    bool autoMode=false;
    V cap(int i)const{return vessel(i)+up*(.161f+cover[i]*.052f);}
    V tempPoint()const{return track+up*((air.heat-.5f)*.127f);}
};
void step(Scene&,float,V,V);
void sound(int,float,float,float,float,int);
void initGraphics();
void prepare(const Scene&);
void render(const Scene&,const float*,V);
void shutdownGraphics();
void drawHands(const Scene&,const float*,V);
void shutdownHands();
void instrument(Mesh& m,Mesh& glass);
void atmosphere(Mesh& m,Mesh& clouds,Mesh& silk,const Scene&);
