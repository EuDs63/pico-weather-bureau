#include "scene.h"
void sound(int,float,float,float,float,int){}
extern "C" __declspec(dllexport) void frame(float elapsed,float angle,float aspect,int mode,int index){
    Scene s;
    s.mr=mode==1;
    V eye{};
    V front{0,0,-1};
    for(int i=0;i<175;i++)step(s,1/90.f,eye,front);
    s.idle=0;s.autoMode=false;s.lost=0;s.time=67;
    s.selected=index;s.air=s.store[index];
    for(int i=0;i<4;i++){
        s.cover[i]=s.blend[i]=i==index?1.f:0.f;
    }
    for(int i=0;i<110;++i)step(s,1/90.f,eye,front);
    s.time=elapsed;
    if(mode==3){s.spin=4.4f;s.flash=0;}
    if(mode==4)s.expand=1;
    if(mode==2)s.flash=.93f;
    if(mode==5)s.time=1.63f;
    float pitch=angle*tau/360+(mode==4?-.13f:mode==6?-.38f:-.265f);
    float turn=mode==6?-.36f:0;
    float f=mode==4?1.18f:mode==6?3.62f:1.89f;
    V z={-sinf(turn)*cosf(pitch),-sinf(pitch),cosf(turn)*cosf(pitch)};
    V x=unit(cross(up,z)),y=cross(z,x);
    float n=.032f,farClip=100;
    float b=(n+farClip)/(n-farClip),d=2*n*farClip/(n-farClip);
    x=x*(f/aspect);y=y*f;
    float vp[]={x.x,y.x,b*z.x,-z.x,x.y,y.y,b*z.y,-z.y,x.z,y.z,b*z.z,-z.z,
        -dot(x,eye),-dot(y,eye),d-b*dot(z,eye),dot(z,eye)};
    initGraphics();
    prepare(s);
    render(s,vp,eye);
    shutdownHands();shutdownGraphics();
}
