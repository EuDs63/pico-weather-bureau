#pragma once
#include "scene.h"
namespace craft{
constexpr unsigned brass=0xd3954d,rose=0x804130,gilt=0xffda88,metal=0x283745,
    pearl=0xfff1df,enamel=0x14364a,lagoon=0x187987,skyBlue=0xa5eeff,coral=0xeb5c3a;
inline V radial(float a){return {sinf(a),0,cosf(a)};}
inline unsigned tone(unsigned a,unsigned b,float t){
    unsigned out=0;
    for(int i=0;i<=16;i+=8)out|=(unsigned((1-t)*float((a>>i)&255)+t*float((b>>i)&255))&255)<<i;
    return out;
}
inline Vertex vertex(V p,V n,unsigned color,float emission=0){
    return {p,color,int8_t(n.x*127),int8_t(n.y*127),int8_t(n.z*127),int8_t(127*sat(emission))};
}
inline void panel(Mesh& m,Vertex a,Vertex b,Vertex c,Vertex d){
    m.data.push_back(a);m.data.push_back(b);m.data.push_back(c);
    m.data.push_back(a);m.data.push_back(c);m.data.push_back(d);
}
inline void ribbon(Mesh& m,V a,V b,V c,V d,unsigned start,unsigned end,float opacity,float fade){
    panel(m,vertex(a,up,start,opacity),vertex(b,up,start,opacity),vertex(c,up,end,fade),vertex(d,up,end,fade));
}
inline void hoop(Mesh& m,V c,V x,V y,float r,float radius,unsigned color,int steps=32){
    V prev=c+x*r;
    for(int i=1;i<=steps;i++){
        float a=i*tau/steps;
        V p=c+(x*cosf(a)+y*sinf(a))*r;
        m.tube(prev,p,radius,radius,color,4);prev=p;
    }
}
inline void lathe(Mesh& m,V base,float y0,float y1,float r0,float r1,unsigned color,int count=32,bool caps=true){
    V a=base+up*y0,b=base+up*y1;
    V n=unit(V{y1-y0,r0-r1,0});
    auto point=[&](int i){return radial(i*tau/count);};
    V last=point(0);
    for(int j=1;j<=count;j++){
        V cur=point(j);
        V p=a+last*r0,q=a+cur*r0,t=b+cur*r1,s=b+last*r1;
        V l=last*n.x+up*n.y,r=cur*n.x+up*n.y;
        panel(m,vertex(p,l,color,m.emission),vertex(q,r,color,m.emission),vertex(t,r,color,m.emission),vertex(s,l,color,m.emission));
        if(caps){
            m.tri(a,q,p,color);
            m.tri(b,s,t,color);
        }
        last=cur;
    }
}
inline void sphere(Mesh& m,V centre,V size,unsigned color,int sides=12,int rows=8){
    Vertex lower[33];
    for(int i=0;i<=sides;i++)lower[i]=vertex(centre-up*size.y,up*-1,color,m.emission);
    for(int j=1;j<=rows;++j){
        float a=-tau*.25f+tau*.5f*j/rows;
        Vertex prior{},previous{};
        for(int i=0;i<=sides;i++){
            V d=radial(i*tau/sides)*cosf(a)+up*sinf(a);
            V p=centre+V{d.x*size.x,d.y*size.y,d.z*size.z};
            Vertex v=vertex(p,d,color,m.emission);
            if(i)panel(m,previous,lower[i],v,prior);
            prior=v;previous=lower[i];lower[i]=v;
        }
    }
}
inline void pinwheel(Mesh& m,V p,float r,float spin,unsigned color){
    for(int i=0;i<8;i++){
        float a=i*tau/8+spin;
        V x=xAxis*cosf(a)+up*sinf(a),y=up*cosf(a)-xAxis*sinf(a);
        V middle=p+x*r*.58f;
        m.quad(p,middle+y*r*.16f,p+x*(i%2?r*.74f:r),middle-y*r*.16f,color);
    }
}
}
