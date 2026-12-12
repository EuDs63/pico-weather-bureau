// Exercise the shipped callback directly without needing an Android sound device.
#include "../src/audio.cpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cmath>

static Forecast synth;
constexpr int block=192, take=6*rate, frames=4*take;
static_assert(take%block==0);
static float samples[block*2];

static void little(std::FILE* file,unsigned v,int count){
    for(int i=0;i<count;++i)std::fputc((v>>(i*8))&255,file);
}
static std::FILE* beginWave(){
    auto* f=std::fopen("build/forecast-demo.wav","wb");
    assert(f);
    std::fputs("RIFF",f); little(f,frames*4+36,4);
    std::fputs("WAVEfmt ",f); little(f,16,4);
    little(f,1,2); little(f,2,2);
    little(f,rate,4); little(f,rate*4,4); little(f,4,2); little(f,16,2);
    std::fputs("data",f); little(f,frames*4,4);
    return f;
}
int main(){
    auto* f=beginWave();
    const char* names[]={"Shower","Snow","Dusk","Aurora"};
    for(int mode=0;mode<4;++mode){
        double energy=0,side=0;
        float peak=0;
        for(int j=0;j<take;j+=block){
            int event=(j==0)?1:0;
            if(j==rate)event=(mode==0)?7:(mode==1)?3:(mode==2)?6:5;
            if(j==3*rate && mode==0)event=4;
            if(j==5*rate)event=2;
            float rain=mode==0?.96f:mode==1?.85f:mode==2?.09f:0;
            auto update=[&](int ev){ sound(mode,rain,mode==1,mode==3 && j>=rate,mode==0 && j>=3*rate,ev); };
            update(event);
            update(0); // Later XR frames never discard pending events.
            assert(!event || (gestures.load()&(1u<<event)));
            synth.render(samples,block);
            assert(gestures.load()==0);
            if(event==7)assert(synth.thunderWait==6768-block);
            if(mode==0 && j==rate+36*block)assert(synth.rumble>.9f);
            for(int i=0;i<block;++i){
                float a=samples[2*i],b=samples[2*i+1];
                assert(std::isfinite(a)&&std::isfinite(b));
                peak=std::fmax(peak,std::fmax(std::fabs(a),std::fabs(b)));
                energy+=a*a+b*b;side+=(a-b)*(a-b);
                float gain=sat((frames-(mode*take+j+i)-1)/float(rate));
                little(f,unsigned(int(std::lround(a*32767*gain))),2);
                little(f,unsigned(int(std::lround(b*32767*gain))),2);
            }
        }
        double rms=std::sqrt(energy/(2*take)),width=std::sqrt(side/take);
        std::printf("%-7s rms=%.4f stereoDelta=%.4f peak=%.4f\n",names[mode],rms,width,peak);
        assert(rms>.001 && width>.001 && peak<.99f);
    }
    assert(std::ftell(f)==44+4*frames);
    int result=std::fclose(f);
    assert(result==0);
    for(int j=0;j<3000;++j){
        for(int event=1;event<=7;++event)sound(j&3,1,1,1,1,event);
        assert(gestures.load()==254);
        int n=1+j%block;
        synth.render(samples,n);
        for(int i=0;i<n*2;++i)assert(std::isfinite(samples[i]) && std::fabs(samples[i])<.99f);
    }
    std::puts("PASS stereo synth, simultaneous events, stress and build/forecast-demo.wav");
}
