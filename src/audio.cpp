#include "scene.h"
#include <atomic>
#ifdef __ANDROID__
#include <aaudio/AAudio.h>
#include <android/log.h>
#endif
namespace {
constexpr int rate=48000;
std::atomic<unsigned> packet{0},gestures{0};
struct Note{
    float phase=0,att=0,value=0,pan=0,pitch=0,fall=0;
    int delay=0;
    void add(float& left,float& right){
        if(value<.00001f)return;
        if(delay>0){delay--;return;}
        att+=.005f*(1-att);
        float x=value*att*(sinf(phase)+.28f*sinf(phase*2.03f)+.14f*sinf(phase*3.95f));
        phase+=pitch*tau/rate;
        value*=fall;
        left+=x*(1-pan);right+=x*(1+pan);
    }
};
struct Channel{
    unsigned seed;
    float hiss=0,wash=0,wind=0,bass=0;
    float tick(float rain,float cold,float vortex,float thunder){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        float a=float(seed>>8)/8388608.f-1;
        hiss+=.29f*(a-hiss);
        wash+=.05f*(hiss-wash);
        wind+=.008f*(wash-wind);
        bass+=.009f*(wind-bass);
        return (hiss-wash)*rain*(1-cold)*.13f+(wash-wind)*rain*.075f+
            (wind-bass)*(.052f+.44f*cold+.75f*vortex)+bass*thunder*2.13f;
    }
};
template<int N> struct Tail{
    float ring[N]{},low=0;
    int index=0;
    float tick(float x){
        low+=.34f*(ring[index]-low);ring[index]=x*.34f+low*.52f;
        if(++index==N)index=0;
        return low;
    }
};
struct Forecast{
    Channel l{91813},r{8359};
    Tail<9781> lTail;
    Tail<14317> rTail;
    Note voices[20];
    float fade=0,storm=0,ice=0,wind=0,space=0,gust=0,rumble=0;
    float drone=0,sub=0,surge=0,cycle=0;
    int tick=0,thunderWait=0;
    unsigned beat=0;
    void ping(float pitch,float strength,float decay,float pan=0,int delay=0){
        Note* v=voices;
        for(auto& n:voices)if(n.value<v->value)v=&n;
        if(v->value>.00045f)return;
        *v={};v->value=strength;v->pan=pan;v->pitch=pitch;v->delay=delay*48;
        v->fall=expf(-1.f/(rate*decay));
    }
    void render(float* pixels,int count){
        unsigned input=packet.load(std::memory_order_relaxed);
        unsigned notes=gestures.exchange(0u,std::memory_order_relaxed);
        int mode=input&3;
        float rain=((input>>2)&127)/127.f,snow=((input>>9)&127)/127.f;
        float expand=((input>>16)&127)/127.f,vortex=((input>>23)&127)/127.f;
        constexpr float chimes[]={196,293.665f,392,493.88f};
        if(notes&2){
            ping(chimes[mode]*2,.099f,.38f,(mode-1.5f)*.34f);
            ping(chimes[mode]*3,.064f,.35f,(mode-1.5f)*.31f,115);
        }
        if(notes&4){ping(440,.089f,.16f);ping(293.665f,.068f,.19f,.18f,78);}
        if(notes&8)ping(195.997f,.068f,.18f);
        if(notes&16)ping(587.3f,.047f,.41f,-.15f);
        if(notes&32)for(int n=0;n<4;n++)ping(chimes[n],.036f,.79f,.54f-.31f*n,83*n);
        if(notes&64)for(int n=0;n<4;n++)ping(chimes[n]*2,.053f,.48f,-.46f+.27f*n,109*n);
        if(notes&128)thunderWait=6768;
        constexpr float phrase[]={392,587.33f,493.88f,440,293.665f,392,659.26f,739.99f,523.25f,440,329.63f,293.665f};
        for(int i=0;i<count;i++){
            fade+=.00019f*(1-fade);
            storm+=.00013f*(rain-storm);ice+=.00014f*(snow-ice);
            space+=.00018f*(expand-space);wind+=.00016f*(vortex-wind);
            if(thunderWait>0 && !--thunderWait)rumble=1.f;
            rumble*=.999968f;
            gust+=.0003f*(rumble-gust);
            if(--tick<=0){
                float pan=hash(++beat+427)-.5f;
                float hz=phrase[(beat+mode*3)%12]*(mode==3?2.f:1.f);
                ping(hz,.018f+.014f*float(mode==2),.72f,pan);
                if((beat&3)==0)ping(196,.019f,1.18f,-pan,256);
                tick=rate*(mode==0?.844f:mode==1?.937f:mode==2?.72f:.68f);
            }
            float left=l.tick(storm,ice,wind,gust),right=r.tick(storm,ice,wind,gust);
            cycle+=.51f*tau/rate;drone+=146.832f*tau/rate;sub+=51.87f*tau/rate;
            surge+=(174.f+16.f*sinf(cycle))*tau/rate;
            if(drone>=tau)drone-=tau;
            if(surge>=tau)surge-=tau;
            if(cycle>=tau)cycle-=tau;
            if(sub>=tau)sub-=tau;
            float deep=sinf(drone)*(.014f+.006f*sinf(cycle))+.073f*gust*sinf(sub);
            deep+=.018f*wind*sinf(surge);
            left+=deep;right+=deep;
            for(auto& n:voices)n.add(left,right);
            left+=lTail.tick(right);right+=rTail.tick(left);
            float volume=fade*(.84f+.16f*space);
            *pixels++=tanhf(left*volume);
            *pixels++=tanhf(right*volume);
        }
    }
};
}
void sound(int mode,float rain,float cold,float expand,float spin,int event){
    auto u=[](float f){return unsigned(sat(f)*127+.5f);};
    packet.store((mode&3)|(u(rain)<<2)|(u(cold)<<9)|(u(expand)<<16)|(u(spin)<<23),std::memory_order_relaxed);
    if(event>0 && event<=7)gestures.fetch_or(1u<<event,std::memory_order_relaxed);
}
#ifdef __ANDROID__
namespace {
Forecast synth;
AAudioStream* stream=nullptr;
aaudio_data_callback_result_t fill(AAudioStream*,void*,void* dst,int32_t count){
    synth.render(static_cast<float*>(dst),count);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
}

void stopAudio(){
    if(!stream)return;
    AAudioStream_requestStop(stream);
    AAudioStream_close(stream);
    stream=nullptr;
}

void startAudio(){
    stopAudio();
    synth.fade=0;
    gestures.store(0);
    AAudioStreamBuilder* b=nullptr;
    auto status=AAudio_createStreamBuilder(&b);
    if(status==AAUDIO_OK){
        AAudioStreamBuilder_setSampleRate(b,rate);
        AAudioStreamBuilder_setChannelCount(b,2);
        AAudioStreamBuilder_setFormat(b,AAUDIO_FORMAT_PCM_FLOAT);
        AAudioStreamBuilder_setUsage(b,AAUDIO_USAGE_GAME);
        AAudioStreamBuilder_setPerformanceMode(b,AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
        AAudioStreamBuilder_setDataCallback(b,fill,nullptr);
        status=AAudioStreamBuilder_openStream(b,&stream);
        AAudioStreamBuilder_delete(b);
    }
    if(status==AAUDIO_OK)status=AAudioStream_requestStart(stream);
    __android_log_print(ANDROID_LOG_INFO,"WeatherBureau","Audio %s",AAudio_convertResultToText(status));
    if(status!=AAUDIO_OK)stopAudio();
}
#endif
