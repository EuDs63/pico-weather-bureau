#include "scene.h"
namespace {
void cancel(Scene& s){
    s.owner=s.orbit=s.control=s.hover=None;
    s.turn=s.turnAge=s.held=s.dwell=0;
    s.dual=false;s.down[0]=s.down[1]=s.armed[0]=s.armed[1]=false;
}
int closest(const Scene& s,V p){
    float best=1;
    int pick=None;
    auto check=[&](int id,V point,float r){
        float f=(p-point).len()/r;
        if(f<best){best=f;pick=id;}
    };
    for(int i=0;i<4;i++){
        check(i,s.cap(i),.068f);
        check(i,vessel(i)+up*.101f,.062f);
    }
    check(Base,handle,.075f);check(Sun,s.sun,.089f);
    V d=p-track;d.y-=std::clamp(d.y,-.073f,.073f);
    check(Thermometer,p-d,.058f);
    return pick;
}
void switchTo(Scene& s,int i,bool toggle,int& event){
    if(s.open)s.store[s.selected]=s.air;
    s.open=!toggle || i!=s.selected || !s.open;
    s.selected=i;
    s.air=s.store[i];s.spin=0;s.wide=false;s.wait=.32f;s.age=0;
    s.strike=1.5f;s.flash=0;s.dwell=0;s.turn=0;
    event=s.open?1:2;
}
void modify(Scene& s){
    s.open=true;s.idle=0;s.autoMode=false;s.loop=-1;
}
void turnFinger(Scene& s,float dt,int hand,V tip,int& event){
    V d=tip-cyclone;
    float z=d.z;d.z=0;
    float r=d.len();
    if(r<.035f || r>.171f || fabsf(z)>.172f){
        s.orbit=-1;s.turn=0;return;
    }
    V now=unit(d);
    if(hand==s.orbit){
        float a=atan2f(cross(s.turnVec,now).z,dot(s.turnVec,now));
        s.turnAge+=dt;
        if(s.turnAge>3.6f || fabsf(a)>.75f){s.turn=0;s.turnAge=0;}
        else s.turn+=a;
        if(fabsf(s.turn)>4.85f){
            s.swirl=s.turn>0?1:-1;s.turn=s.turnAge=0;
            s.spin=7.5f;modify(s);event=4;
        }
    }else{s.turn=s.turnAge=0;s.orbit=hand;}
    s.turnVec=now;
}
}
void step(Scene& s,float dt,V head,V forward){
    s.head=head;s.facing=unit(forward);
    if(!s.ready){
        V f=unit({forward.x,0,forward.z});
        if(f.len()<.99f)f={0,0,-1};
        s.seat={head,cross(f,up),f};
        s.desk=s.seat;s.desk.origin=s.seat.point({0,-.345f,-.59f});
        s.ready=true;cancel(s);
    }
    if(dt<=0){cancel(s);return;}
    dt=std::min(.05f,dt);
    s.time+=dt;s.age+=dt;s.idle+=dt;
    s.spin=std::max(0.f,s.spin-dt);
    s.wait=std::max(0.f,s.wait-dt);
    int event=0,count=0,pressed=-1,stationary=-1;
    int prior=s.owner;
    bool any=false;
    V tips[2]{};
    s.hover=None;
    for(int j=0;j<2;j++){
        auto& h=s.hands[j];
        if(!h.active){
            s.down[j]=s.armed[j]=false;
            if(j==s.owner)s.owner=-1;
            continue;
        }
        any=true;
        tips[j]=(h.joints[5]+h.joints[10])*.5f;
        float gap=(h.joints[5]-h.joints[10]).len();
        if(gap>.044f){s.down[j]=false;s.armed[j]=true;}
        if(gap<.026f && s.armed[j]){
            s.down[j]=true;s.armed[j]=false;pressed=j;
        }
        if(s.down[j])count++;
        else{
            int hover=closest(s,s.desk.local(h.joints[10]));
            if(hover!=None)s.hover=hover;
            if(stationary==-1 || j==s.orbit)stationary=j;
        }
    }
    if(any){s.lost=s.dwell=0;s.look=None;}else s.lost+=dt;
    if(any && s.autoMode){s.autoMode=false;s.loop=-1;s.idle=0;}
    if(count==2){
        modify(s);
        float distance=(tips[0]-tips[1]).len();
        if(!s.dual){
            s.dual=true;s.gap=distance;s.gapBase=s.air.front;s.held=0;
            s.control=Stretch;s.owner=None;s.turn=0;s.orbit=None;event=3;
        }
        s.held+=dt;
        float delta=distance-s.gap;
        s.air.front=sat(s.gapBase+delta*3.8f);
        if(delta<-.045f||distance<.115f){
            s.air.showers=sat(.41f+std::max(-delta,.165f-distance)*4);
            s.air.rainbow=0;s.wide=false;
        }
        if(distance>.57f && delta>.08f && s.held>.12f && !s.wide){s.wide=true;event=5;}
        if(distance<.26f)s.wide=false;
    }else if(s.dual){
        s.dual=false;s.owner=s.control=None;s.held=0;s.idle=0;
    }else if(pressed>=0 && s.wait<=0){
        s.owner=pressed;s.held=s.dragged=0;s.idle=0;
        s.previous=tips[pressed];s.grab=s.previous;
        s.control=closest(s,s.desk.local(s.grab));
        if(s.control==None)s.control=Air;
        s.orbit=None;
    }else if(s.owner>=0){
        int j=s.owner,c=s.control;
        V a=tips[j],p=s.desk.local(a);
        if(!s.down[j]){
            if(c>=Storm&&c<=Aurora){
                if(s.held>1.2f){
                    Scene defaults;
                    if(s.selected==c)s.air=defaults.store[c];
                    s.store[c]=defaults.store[c];switchTo(s,c,false,event);
                }else switchTo(s,c,true,event);
            }
            if(c==Air && s.held<.45f && s.dragged<.065f)switchTo(s,(s.selected+1)%4,false,event);
            s.owner=s.control=None;s.held=0;s.idle=0;
        }else{
            s.held+=dt;s.idle=0;
            s.dragged=std::max(s.dragged,(a-s.grab).len());
            if(c==Base){
                V b=s.seat.local(s.desk.origin+a-s.previous);
                b.x=std::clamp(b.x,-.42f,.42f);
                b.z=std::clamp(b.z,-.88f,-.415f);
                b.y=std::clamp(b.y,-.66f,-.12f);
                s.desk.origin=s.seat.point(b);
            }
            if(c==Thermometer){
                modify(s);s.air.heat=sat((p.y-track.y)/.127f+.5f);
                s.air.showers=std::max(.68f,s.air.showers);s.air.rainbow=0;
            }
            if(c==Sun){
                modify(s);
                s.sun={std::clamp(p.x,-.36f,.36f),std::clamp(p.y,.109f,.54f),std::clamp(p.z,-.19f,.23f)};
                float near=1.f-ease(((p-V{0,.323f,0}).len()-.09f)/.16f);
                if(near>.74f&&s.air.rainbow<.74f)event=6;
                s.air.rainbow=near;s.air.showers=1-near;s.air.heat=.83f;
            }
            s.previous=a;
        }
    }else if(prior>=0)s.control=None;
    if(s.control!=Sun)s.sun=mix(s.sun,sunStart,1-expf(-dt*7));
    if(!count && stationary!=-1 && s.control==None)
        turnFinger(s,dt,stationary,s.desk.local(s.hands[stationary].joints[10]),event);
    else s.orbit=None;
    if(s.lost>1.5f && s.wait<=0){
        int pick=None;float score=.99735f;
        for(int j=0;j<4;j++){
            float d=dot(s.facing,unit(s.desk.point(s.cap(j))-head));
            if(d>score){score=d;pick=j;}
        }
        if(s.look!=pick){s.look=pick;s.dwell=0;}
        s.hover=pick;
        if(pick==None)s.dwell=0;
        else if(s.dwell>=0){
            s.dwell+=dt;
            if(s.dwell>1.52f){
                switchTo(s,pick,true,event);s.idle=0;s.autoMode=false;s.loop=-1;
                s.dwell=-1;s.look=pick;
            }
        }
        if(s.idle>12.f||s.idle>s.time-.02f){
            if(!s.autoMode){s.autoMode=true;s.autoTime=0;}
            s.autoTime+=dt;
            const int phase=int(s.autoTime/12)%4;
            float clock=fmodf(s.autoTime,12.f);
            if(s.loop!=phase){
                s.loop=phase;switchTo(s,phase,false,event);
            }
            s.wide=clock>6.2f&&clock<10.65f;
            if(phase==0 && clock>3.5f && clock<3.5f+dt+.001f && s.spin<.01f){s.spin=5.f;event=4;}
        }
    }
    float slow=1-expf(-dt*3.2f),fast=1-expf(-dt*8);
    s.expand+=((s.wide?1.f:0.f)-s.expand)*slow;
    s.level+=(float(s.open)-s.level)*slow;
    s.shower+=(s.air.showers*s.open-s.shower)*slow;
    s.chill+=((1-ease((s.air.heat-.32f)/.29f))*s.open-s.chill)*slow;
    s.band+=(s.air.rainbow*s.open-s.band)*slow;
    s.shear+=(s.air.front-s.shear)*slow;
    for(int i=0;i<4;i++){
        float lit=(s.selected==i&&s.open)?1.f:0.f;
        s.cover[i]+=(lit-s.cover[i])*fast;
        s.blend[i]+=(lit-s.blend[i])*slow;
    }
    s.strike-=dt;
    s.flash=std::max(0.f,s.flash-dt*2.6f);
    if(s.strike<0){
        s.strike=4.4f+2.3f*hash(unsigned(s.time*100));
        if(s.shower>.34f&&s.chill<.51f){s.flash=1;event=7;}
    }
    sound(s.selected,s.shower,s.chill,s.expand,ease(s.spin),event);
}
