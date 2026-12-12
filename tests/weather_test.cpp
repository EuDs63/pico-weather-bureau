#include "scene.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL line %d %s\n",__LINE__, #x);std::exit(1);}}while(0)
namespace {
int events[8]{};
bool near(V p,V q){return (p-q).len()<.0001f;}
struct Rig{
    Scene s;
    V head{.24f,1.24f,-.52f};
    V look=unit(V{.59f,-.27f,-.83f});
    float dt;
    Rig(int hz):dt(1.f/hz){
        step(s,dt,head,look);
        CHECK(near(s.desk.local(head),{0,.345f,.59f}));
    }
    void hand(int i,V p,float gap){
        Hand& h=s.hands[i];h.active=true;
        h.joints[10]=s.desk.point(p+up*(gap*.5f));
        h.joints[5]=s.desk.point(p-up*(gap*.5f));
    }
    void run(float seconds){
        for(int n=0;n<int(std::round(seconds/dt));n++){
            step(s,dt,head,look);
            CHECK(s.shower>=0 && s.shower<=1 && s.expand>=0 && s.expand<=1);
            CHECK(std::isfinite(s.level)&&s.selected>=0&&s.selected<4);
        }
    }
    void tap(int i,V p,float hold=.15f){
        hand(i,p,.066f);run(.12f);
        hand(i,p,.015f);run(hold);
        hand(i,p,.067f);run(.41f);
    }
    void grasp(int i,V p){
        hand(i,p,.065f);run(.15f);
        hand(i,p,.017f);run(.08f);
    }
    void letGo(int i){
        hand(i,{0,.104f,.232f},.066f);run(.47f);
    }
    void two(float distance,bool down){
        for(int i=0;i<2;i++)hand(i,V{(i?.5f:-.5f)*distance,.263f,.11f},down?.015f:.065f);
        run(.26f);
    }
};
void controls(int hz,int hand){
    Rig r(hz);auto& s=r.s;
    r.tap(hand,s.cap(Snow));CHECK(s.open&&s.selected==Snow&&s.air.heat<.1f);
    r.tap(hand,s.cap(Snow));CHECK(!s.open);
    r.tap(hand,s.cap(Evening));CHECK(s.open&&s.selected==Evening&&s.band>.68f);
    r.tap(hand,s.cap(Aurora));CHECK(s.open&&s.selected==Aurora);
    r.grasp(hand,s.tempPoint());CHECK(s.control==Thermometer);
    r.hand(hand,track+up*.08f,.015f);r.run(.4f);CHECK(s.air.heat>.99f);
    r.hand(hand,track-up*.09f,.015f);r.run(.4f);CHECK(s.air.heat<.01f);
    r.letGo(hand);CHECK(s.chill>.91f && s.air.showers>.6f);
    r.grasp(hand,s.sun);CHECK(s.control==Sun);
    r.hand(hand,V{0,.32f,.04f},.015f);r.run(.6f);
    CHECK(s.air.rainbow>.99f&&s.shower<.17f);
    r.letGo(hand);
    r.tap(hand,s.cap(Aurora));CHECK(!s.open);
    r.tap(hand,s.cap(Aurora));CHECK(s.open&&s.air.rainbow>.99f);
    r.tap(hand,s.cap(Aurora),1.55f);CHECK(s.open&&s.air.rainbow<.01f&&s.air.heat<.25f);
    r.tap(hand,{0,.16f,.12f});CHECK(s.selected==Storm);
    V o=s.desk.origin;r.grasp(hand,handle);CHECK(s.control==Base);
    r.hand(hand,handle+V{.09f,-.077f,.05f},.015f);r.run(.28f);r.letGo(hand);
    CHECK(near(s.desk.origin,o+s.desk.right*.09f-up*.077f-s.desk.fwd*.05f));
    r.two(.22f,false);r.two(.22f,true);r.two(.65f,true);
    CHECK(s.dual&&s.wide&&s.air.front>.99f);
    r.two(.72f,false);r.run(.85f);CHECK(s.expand>.97f&&!s.dual);
    r.two(.34f,true);r.two(.08f,true);r.two(.09f,false);
    CHECK(!s.wide&&s.air.showers>.9f&&s.air.front<.03f);
    r.two(.25f,true);r.two(.40f,true);r.two(.43f,false);
    CHECK(s.air.front>.5f && !s.wide);
    s.hands[1-hand].active=false;
    auto previous=s.air;
    r.tap(hand,s.cap(Snow));CHECK(s.selected==Snow);
    r.tap(hand,s.cap(Storm));CHECK(s.selected==Storm);
    CHECK(previous.showers==s.air.showers && previous.front==s.air.front && previous.heat==s.air.heat);
    int direction=hand?-1:1;
    for(int i=0;i<hz;i++){
        float a=direction*i*tau/hz;
        r.hand(hand,cyclone+V{.094f*cosf(a),.094f*sinf(a)-.033f,0},.066f);r.run(r.dt);
    }
    CHECK(s.spin>6.9f&&s.swirl==direction);
    r.grasp(hand,s.cap(Evening));CHECK(s.control==Evening);
    s.hands[hand].active=false;r.run(.15f);
    r.hand(hand,s.cap(Evening),.012f);r.run(.3f);r.letGo(hand);
    CHECK(s.selected==Storm);
    r.grasp(hand,s.cap(Evening));
    float before=s.time;
    step(s,0,r.head,r.look);CHECK(!s.down[hand]&&s.time==before);
    r.run(.15f);r.letGo(hand);CHECK(s.selected==Storm);
}
void automatic(int hz){
    Rig r(hz);auto& s=r.s;
    r.run(5.91f);CHECK(s.spin>3&&s.autoMode);
    r.run(3.f);CHECK(s.expand>.92f);
    r.run(6.1f);CHECK(s.selected==Snow);
    r.run(12.3f);CHECK(s.selected==Evening);
    r.run(12.3f);CHECK(s.selected==Aurora);
    r.run(7.14f);CHECK(s.expand>.95f);
    r.look=unit(s.desk.point(s.cap(Snow))-r.head);r.run(1.76f);
    CHECK(s.selected==Snow&&s.open&&!s.autoMode);
    r.run(1.7f);CHECK(s.selected==Snow);
    r.look=s.desk.fwd;r.run(.48f);
    r.look=unit(s.desk.point(s.cap(Snow))-r.head);r.run(1.76f);
    CHECK(s.selected==Snow&&!s.open&&!s.autoMode);
    r.look=s.desk.fwd;r.run(13.5f);CHECK(s.autoMode);
    r.hand(0,{},.08f);r.run(.1f);CHECK(!s.autoMode);
}
}
void sound(int m,float r,float f,float w,float v,int event){
    CHECK(m>=0 && m<4 && event>=0 && event<8);
    for(float x:{r,f,w,v})CHECK(x>=0&&x<=1);
    events[event]++;
}
int main(){
    for(int hz:{60,72,90,120}){
        controls(hz,0);controls(hz,1);automatic(hz);
        std::printf("PASS %d Hz gestures, capture, restoration, loss, room mode and no-hands tour\n",hz);
    }
    for(int i=1;i<8;i++)CHECK(events[i]>0);
}
