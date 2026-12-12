#include "craft.h"
using namespace craft;
namespace {
float fract(float t){return t-floorf(t);}
void drop(Mesh& m,V p,float length,float thickness,unsigned color,float tilt=0){
    V x=xAxis*thickness,y=up*length+xAxis*tilt;
    m.quad(p-x,p+x,p+x+y,p-x+y,color);
}
void bolt(Mesh& m,V from,V to,float r,unsigned seed){
    V prev=from;
    float len=(to-from).len();
    for(int i=1;i<=13;i++){
        V p=mix(from,to,float(i)/13);
        if(i<13)p=p+V{hash(i+seed)-.5f,0,hash(i*7+seed)-.5f}*(len*.149f);
        m.tube(prev,p,r,r*.83f,0xf5f2ff,3);
        m.glow(p,r*29,0x8bb2ff,.57f);
        if(i==5||i==8){
            V c=prev+V{i==5?-.077f:.066f,-.074f,0}*len;
            m.tube(prev,c,r*.62f,r*.44f,0xbbcdff,3);
            m.tube(c,c+V{-.044f,-.13f,.1f}*len,r*.48f,0,0xe1eaff,3);
        }
        prev=p;
    }
}
void curtain(Mesh& m,V base,float size,float opacity,float t,int steps,int kind){
    if(opacity<.02f)return;
    auto foot=[&](float u){
        float a=(u-.5f)*2.4f;
        float f=t*.54f+kind*3.34f;
        return base+V{a,.23f*sinf(3.9f*a+f)+.064f*cosf(8*a-f),
            .2f*cosf(4*a-f)+.074f*cosf(9*a+f)}*size;
    };
    for(int j=0;j<steps;j++){
        float u=float(j)/steps;
        V p=foot(u),q=foot(float(j+1)/steps);
        float h=.65f+.19f*sinf(8*u+t)+.06f*cosf(j*.52f+t);
        float a=sinf(u*tau*.5f)*(.4f+.54f*hash(j*13+64)+.09f*sinf(j+t));
        V high=V{.14f,h,.05f}*size;
        unsigned tint=tone(0x32ffbf,0x5ac8ff,.5f+.47f*sinf(5*u+t*.72f));
        ribbon(m,p,q,q+high,p+high,tint,0xa664ff,.88f*a*opacity,0);
        ribbon(m,p,q,q-high*.18f,p-high*.18f,tint,0x5efcff,.7f*a*opacity,0);
    }
}
void jar(Mesh& m,Mesh& clouds,Mesh& silk,const Scene& s,int i){
    float t=s.time;
    V p=vessel(i);
    float k=s.cover[i];
    unsigned col=palette[i];
    V cap=s.cap(i);
    lathe(m,cap,-.012f,.002f,.019f,.024f,rose,20);
    lathe(m,cap,0,.006f,.026f,.024f,gilt,20);
    lathe(m,cap,.006f,.013f,.023f,.018f,enamel,20);
    m.emission=.85f;
    sphere(m,cap+up*.014f,{.012f,.009f,.012f},col,10,5);
    m.glow(cap+up*.018f,.083f,col,.67f+k*.57f);
    m.emission=0;
    if(s.hover==i || s.control==i){
        hoop(m,cap+up*.002f,xAxis,zAxis,.032f,.0014f,gilt);
        float progress=s.control==i?sat(s.held/1.2f):sat(s.dwell/1.52f);
        for(int j=0;j<int(progress*48);j++){
            V q=cap+(xAxis*sinf(j*tau/48)+up*cosf(j*tau/48))*.036f;
            m.glow(q,.016f,0xffe198,1.57f);
        }
    }
    lathe(m,p,.026f,.033f,.041f,.040f,i==1?0x7aa8bd:i==2?0xe67450:0x286493,18);
    for(int j=0;j<9;j++){
        float a=(j-4)*.3f;
        V q=p+V{.036f*sinf(a),.033f,-.026f*cosf(a)};
        float h=.013f+.043f*hash(i*23+j);
        m.tube(q,q+up*h,.011f,0,i==1?pearl:0x344062,5);
        m.tube(q+up*h*.75f,q+up*h,.003f,0,i==2?gilt:pearl,4);
    }
    m.emission=1;
    if(i==0){
        for(int j=0;j<7;j++){
            V q=p+V{.035f*cosf(j+2*t*.16f),.098f+.004f*cosf(j),.017f*sinf(j)};
            sphere(clouds,q,{.015f,.009f,.013f},0x8987cc,8,4);
        }
        bolt(m,p+V{-.007f,.097f,.015f},p+V{.008f,.036f,.019f},.00073f,unsigned(t*3));
    }else if(i==2){
        V sun=p+up*.082f;
        sphere(m,sun,{.022f,.022f,.022f},0xffb158);
        m.glow(sun,.124f,0xff793c,1.15f);
        for(int j=0;j<6;j++){
            float y=.039f+.004f*j;
            m.box(p+V{.005f*sinf(j+t),y,.016f},{.033f-.003f*j,.0015f,.003f},0xffdd8a);
        }
    }else if(i==3){
        for(int j=0;j<2;j++)curtain(silk,p+V{0,.077f+.011f*j,.011f*j},.029f,.9f,t,28,j);
    }
    for(int j=0;j<58;j++){
        float u=fract(hash(i*557+j)+t*(.19f+.16f*hash(j+24)));
        float a=j*2.4f+t*.91f;
        V q=p+radial(a)*(.036f*hash(j+12))+up*(.038f+.07f*(1-u));
        if(i==0)drop(m,q,.005f,.00025f,0x98baff);
        else m.glow(q,i==1?.007f:.0045f,i==1?0xffffff:col,.64f+.57f*hash(j+45));
    }
    // The spray arcs from the unstoppered bottle into the cloud.
    if(k>.05f)for(int j=0;j<94;j++){
        float u=fract(hash(j+78)+t*(.43f+.24f*hash(j+1)));
        V q=mix(p+up*.144f,{0,.317f,0},u);
        float a=t*6+j*2.4f;
        q=q+up*(.049f*sinf(u*tau*.5f))+radial(a)*(.006f+.028f*u);
        m.glow(q,.008f+.008f*hash(j+46),col,(1-u)*k*1.5f);
    }
    m.emission=0;
}
void front(Mesh& m,const Scene& s){
    if(s.level<.05f)return;
    float t=s.time;
    float spread=1+.79f*s.shear;
    int count=45;
    float mode=s.blend[2]+s.blend[3];
    for(int j=0;j<count;j++){
        float phase=hash(j+423)*tau;
        float angle=t*.13f+phase;
        float side=hash(j+11)*2-1;
        float r=(.024f+.027f*hash(j+250))*(1.10f-.61f*fabsf(side));
        float h=.038f*(1-fabsf(side));
        V c={side*.136f*spread+.012f*sinf(angle),.299f+h*hash(j+31)+.009f*sinf(2*angle),.059f*cosf(angle)};
        c.x+=mode*(c.x>0?.105f:-.105f);
        float k=(1.f-.44f*mode)*s.level;
        sphere(m,c,V{1.46f,.87f,1.19f}*(r*k),s.selected==1?0xf6fbff:s.selected==2?0xffaa63:0x8ab6db,12,7);
    }
}
void precipitation(Mesh& m,const Scene& s){
    float today=s.shower,freeze=s.chill;
    if(today<.01f)return;
    float t=s.time;
    m.emission=.94f;
    for(int j=0;j<today*455;j++){
        bool snow=hash(j+616)<freeze;
        float speed=(snow?.31f:1.3f)*(.8f+hash(j+15)*.74f);
        float u=fract(hash(j+551)+t*speed);
        float a=hash(j+451)*tau;
        V p=radial(a)*(.132f*sqrtf(hash(j+97)));
        p.x=p.x*(1+.46f*s.shear)+.019f*sinf(a+3*u+t*.5f)*(snow?1:.24f);
        p.y=.29f-.257f*(snow?u:.63f*u+.37f*u*u);
        if(snow)m.glow(p,.004f+.008f*hash(j+81),0xedf8ff,1.84f);
        else{
            drop(m,p,.01f+.013f*u,.00055f,0x9adfff,-.0021f*s.shear);
            if(u>.94f && j%4==0){
                p.y=.0326f;
                hoop(m,p,xAxis,zAxis,.002f+(u-.94f)*.113f,.00041f,skyBlue,10);
            }
        }
    }
    if(s.flash>.24f&&s.spin<.1f){
        unsigned seed=unsigned(t*11);
        V bottom{.05f,.037f,.04f};
        bolt(m,{-.022f,.295f,.037f},bottom,.0024f*s.flash,seed);
        m.glow(bottom+up*.03f,.131f,0xc0d8ff,.83f*s.flash);
    }
    m.emission=0;
}
void vortex(Mesh& m,const Scene& s){
    if(s.spin<=0)return;
    float t=s.time,k=ease(std::min(s.spin,7.5f-s.spin)*1.9f);
    float spin=t*5.8f*s.swirl;
    for(int j=0;j<1280;j++){
        float h=fract(t*.329f+hash(j+41));
        float r=(.009f+.078f*h*h)*(.48f+.72f*hash(j+212))*k;
        float a=(j%3)*tau/3+hash(j+37)*.89f+spin-h*19.f;
        V c{.024f*sinf(h*4+t*.8f),.033f+.265f*h,.01f*cosf(h*4+t)};
        V p=c+radial(a)*r;
        m.glow(p,(.006f+.017f*h)*k,j%11==0?0xffca68:0x8dc7fa,.18f*k);
        if(j%46==0)m.tri(p,p+V{.004f,.005f,.006f},p+radial(a+1.57f)*.012f,0xff983e);
    }
}
void rainbow(Mesh& m,V c,float r,float strength){
    if(strength<.01f)return;
    constexpr unsigned colors[]={0xff4b56,0xff953a,0xffd453,0x67e789,0x49caed,0x7482ff,0xad57fa};
    for(int b=0;b<7;b++){
        float radius=r*(1-.027f*b);
        auto point=[&](int k,float a){return c+(xAxis*cosf(k*tau/160)+up*sinf(k*tau/160))*a;};
        for(int k=0;k<80;k++){
            V a=point(k,radius),q=point(k+1,radius);
            float opacity=.66f*strength*ease(std::min(k,79-k)*.12f);
            ribbon(m,a,q,point(k+1,radius-r*.027f),point(k,radius-r*.027f),colors[b],colors[b],opacity,opacity);
        }
    }
}
void roomWeather(Mesh& m,Mesh& silk,const Scene& s){
    float t=s.time,w=s.expand;
    if(w<.018f)return;
    V c=s.desk.local(s.head);
    V centre{0,.345f,.59f};
    m.emission=.85f;
    for(int j=0;j<int(w*1780);j++){
        float a=j*2.3999f;
        float h=hash(j+31)+t*(s.shower<.1f?-.04f:s.chill>.52f?.12f:.64f)*(.61f+.73f*hash(j+19));
        V p=centre+radial(a)*(.76f+3.71f*hash(j+23))+up*(fract(h)*4.15f-1.95f);
        if((p-c).len()<.48f)continue;
        if(s.shower>.2f && s.chill<.5f)drop(m,p,.097f,.0017f,0x96cfee,.013f);
        else m.glow(p,.014f+.031f*hash(j+76),s.chill>.5f?0xe2fbff:palette[s.selected],w*1.45f);
    }
    if(s.band>.01f)rainbow(silk,{0,-1.2f,-2.4f},3.6f,s.band*w);
    if(s.blend[3]>.02f){
        for(int j=0;j<4;j++)curtain(silk,{0,1.19f,-1.82f-.52f*j},2.8f,w*.94f,t,138,j);
    }
    m.emission=0;
}
}
void atmosphere(Mesh& m,Mesh& clouds,Mesh& silk,const Scene& s){
    for(int i=0;i<4;i++)jar(m,clouds,silk,s,i);
    float t=s.time;
    front(clouds,s);precipitation(m,s);vortex(m,s);roomWeather(m,silk,s);
    V lamp={-.068f,.126f,.014f};
    V d=radial(t*1.23f);
    ribbon(silk,lamp+up*.003f,lamp-up*.003f,lamp+d*.18f-up*.024f,lamp+d*.18f+up*.017f,0xffda82,0xffbd50,.87f,0);
    V boat=V{.031f+.075f*sinf(t*.21f),.035f+.001f*sinf(t*4),.071f+.036f*sinf(t*.37f)};
    for(int i=0;i<11;i++){
        V q=boat+V{-.013f-.0035f*i,-.0017f,.004f*sinf(i+t)};
        m.glow(q,.015f,skyBlue,.37f-.03f*i);
    }
    m.ball(boat,{.015f,.004f,.006f},coral,8,4);
    m.tube(boat,boat+up*.029f,.0008f,.0006f,metal,4);
    m.tri(boat+up*.03f,boat+up*.007f,boat+V{-.014f,.008f,.001f*sinf(t*4)},pearl);
    m.tri(boat+up*.026f,boat+up*.007f,boat+V{.011f,.008f,.001f*cosf(t*4)},coral);
    if(s.chill>.05f)for(int k=0;k<135;k++){
        V p=radial(k*2.39f)*(.049f+.084f*hash(k+51))+up*.033f;
        m.glow(p+up*.003f,.015f,0xbbf9ff,s.chill*.35f);
    }
    V p=s.tempPoint();
    unsigned heat=tone(0x67eaff,0xff5a21,s.air.heat);
    m.emission=.81f;
    m.tube(track-up*.065f,p,.0054f,.0054f,heat,7);
    sphere(m,p,{.012f,.012f,.012f},heat);
    m.glow(p,.072f,heat,.78f);
    hoop(m,p,xAxis,up,.015f,.0018f,gilt);
    float r=.03f+.018f*s.blend[2];
    sphere(m,s.sun,{r,r,r},0xffcf5d,16,9);
    m.glow(s.sun,.232f,0xff9147,.81f);
    for(int j=0;j<15;j++){
        float a=j*tau/15+t*.28f;
        V ray=xAxis*cosf(a)+up*sinf(a);
        m.tube(s.sun+ray*r*1.19f,s.sun+ray*r*(1.49f+.14f*cosf(j+t*2)),.00135f,.0004f,gilt,4);
    }
    if(s.hover==Base||s.control==Base)hoop(m,handle,xAxis,up,.036f,.0018f,gilt);
    if(s.hover==Sun||s.control==Sun)hoop(m,s.sun,xAxis,up,r*1.8f,.0015f,gilt);
    if(s.hover==Thermometer||s.control==Thermometer)hoop(m,p,xAxis,up,.022f,.0015f,gilt);
    m.emission=0;
    rainbow(silk,{0,.063f,-.18f},.361f,s.band);
    if(s.blend[3]>.025f)for(int i=0;i<4;i++)
        curtain(silk,{0,.19f+.04f*i,-.02f-.034f*i},.25f,s.blend[3],t,95,i);
}
