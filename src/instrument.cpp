#include "craft.h"
using namespace craft;
namespace {
void bottle(Mesh& m,Mesh& glass,int i){
    unsigned col=palette[i];V p=vessel(i);
    lathe(m,p,.001f,.012f,.050f,.049f,enamel);
    lathe(m,p,.012f,.017f,.049f,.047f,brass);
    lathe(m,p,.017f,.020f,.047f,.046f,gilt);
    lathe(m,p,.020f,.024f,.046f,.046f,enamel);
    lathe(m,p,.023f,.025f,.046f,.045f,col);
    // Revolved blown glass shoulder, neck and lip. Both sides refract
    // the stylized highlights, with the tiny weather diorama inside.
    const float shape[][2]={{.023f,.043f},{.029f,.046f},{.106f,.046f},{.115f,.044f},
        {.123f,.038f},{.129f,.025f},{.134f,.021f},{.149f,.021f},{.151f,.024f}};
    for(int j=0;j<8;j++)
        lathe(glass,p,shape[j][0],shape[j+1][0],shape[j][1],shape[j+1][1],col,36,false);
    lathe(m,p,.140f,.146f,.023f,.023f,brass);
    lathe(m,p,.146f,.149f,.024f,.024f,gilt);
    lathe(m,p,.027f,.029f,.0465f,.0465f,brass,28,false);
    for(float sign:{1.f,-1.f}){
        V dir=radial(1.62f*sign);
        m.tube(p+dir*.046f+up*.024f,p+dir*.046f+up*.110f,.0016f,.0011f,brass);
        m.tube(p+dir*.046f+up*.110f,p+dir*.021f+up*.135f,.0011f,.0011f,gilt);
    }
    m.emission=.87f;
    for(int j=0;j<20;j++){
        float a=j*tau/20;
        m.glow(p+radial(a)*.029f+up*.031f,.025f,col,.43f);
    }
    m.emission=0;
}
void rock(Mesh& m,V p,float r,float h){
    unsigned slope[]={0x4a6473,0x344958,0x77939a,0x465562,0xa4bcbd};
    for(int i=0;i<7;i++){
        V foot=p+radial(i*tau/7)*r;
        V next=p+radial((i+1)*tau/7)*r;
        V top=p+V{-.12f*r,h,.1f*r};
        V a=mix(foot,top,.52f+.2f*hash(i+31)),b=mix(next,top,.52f+.2f*hash((i+1)%7+31));
        m.quad(foot,next,b,a,slope[i%5]);
        m.tri(a,b,top,i%2?0xd8e7e1:0xfffcf0);
    }
}
void lighthouse(Mesh& m,V q){
    // Ceramic tower with Fresnel room, octagonal walkway and striped spire.
    m.tube(q,q+up*.009f,.019f,.019f,enamel,12);
    for(int k=0;k<5;k++){
        float r=.013f-k*.0007f;
        m.tube(q+up*(.009f+.011f*k),q+up*(.02f+.011f*k),r,r-.0007f,k%2?coral:pearl,12);
        if(k==2||k==4)m.box(q+up*(.014f+.011f*k)+zAxis*r,{.003f,.005f,.001f},enamel);
    }
    q=q+up*.064f;
    m.tube(q,q+up*.005f,.0145f,.0145f,brass,12);
    m.emission=1;
    m.tube(q+up*.005f,q+up*.017f,.009f,.009f,0xffdf84,10);
    m.glow(q+up*.012f,.065f,0xffbc56,.92f);
    m.emission=0;
    for(int j=0;j<8;j++){
        V r=radial(j*tau/8)*.0094f;
        m.tube(q+r,q+r+up*.018f,.00075f,.00075f,enamel,4);
    }
    m.tube(q+up*.017f,q+up*.029f,.014f,.003f,coral,12);
    m.tube(q+up*.026f,q+up*.043f,.0009f,.0006f,brass,4);
    m.tri(q+up*.042f,q+up*.033f,q+up*.04f+xAxis*.017f,coral);
}
}
void instrument(Mesh& m,Mesh& glass){
    // Observatory basin, tide ring, engraved compass and supply rail.
    V p{};
    lathe(m,p,.002f,.013f,.172f,.181f,rose,72);
    lathe(m,p,.013f,.018f,.181f,.184f,brass,72);
    lathe(m,p,.018f,.027f,.184f,.184f,enamel,72);
    lathe(m,p,.027f,.031f,.184f,.185f,gilt,72);
    lathe(m,p,.031f,.0317f,.183f,.181f,enamel,72);
    lathe(m,p,.0318f,.032f,.162f,.162f,0x146173,72);
    for(float r:{.162f,.179f})hoop(m,p+up*.032f,xAxis,zAxis,r,.0013f,brass,84);
    for(int k=0;k<96;k++){
        float a=k*tau/96;
        V d=radial(a);
        V c=d*.174f+up*.032f;
        m.tube(c,c-d*(k%4?.004f:.009f),.00045f,.00055f,gilt,4);
        if(k%12==0){
            m.emission=1;m.ball(c-d*.008f,{.0025f,.0025f,.0025f},skyBlue,5,3);m.emission=0;
        }
    }
    for(float sign:{1.f,-1.f}){
        V a{.171f*sign,.012f,.147f},b{.298f*sign,.012f,.058f};
        m.tube(a,b,.017f,.017f,enamel,8);
        m.tube(a*.75f,b*.86f,.005f,.012f,brass);
        m.tube(a,a*.60f,.013f,.013f,brass);
        m.tube(b,b*.5f,.012f,.012f,brass);
    }
    for(int i=0;i<4;i++)bottle(m,glass,i);
    hoop(m,handle,xAxis,up,.028f,.0043f,brass);
    hoop(m,handle,xAxis,up,.022f,.0011f,gilt);
    m.ball(handle,{.014f,.014f,.014f},lagoon,10,6);
    pinwheel(m,handle+zAxis*.014f,.012f,.1f,gilt);
    m.tube(handle,handle-zAxis*.038f,.013f,.013f,brass);
    // Craggy windward ridge and a little inhabited cape.
    for(int j=0;j<15;j++){
        float a=tau*(.29f+.42f*j/14);
        V base=radial(a)*.115f+up*.032f;
        rock(m,base,.02f+.023f*hash(457+j),.035f+.089f*hash(72+j));
    }
    V q{-.068f,.032f,.014f};
    lathe(m,q,0,.015f,.055f,.041f,0x516167,12);
    lathe(m,q,.015f,.018f,.041f,.044f,0x70a571,12);
    lighthouse(m,q+up*.018f);
    for(int j=0;j<24;j++){
        float a=1.31f+3.15f*j/24;
        V p=radial(a)*(.08f+hash(897+j)*.019f)+up*.032f;
        float r=.004f+.008f*hash(872+j);
        m.tube(p,p+up*r*3.4f,r,0,j%2?0x185c55:0x17987b,6);
        m.tube(p+up*r*2.1f,p+up*r*4.5f,r*.66f,0,0xa6ddd0,6);
    }
    // Raised temperature scale. The luminous thumb tracks the gesture.
    m.tube(track-up*.069f,track+up*.069f,.005f,.005f,enamel,12);
    for(int i=-6;i<=6;i++){
        V p=track+up*(i*.0105f)+zAxis*.005f;
        m.tube(p,p-xAxis*(i%3?.009f:.015f),.0008f,.0008f,gilt,4);
    }
    m.tube(track+up*.07f,track+up*.076f,.007f,.007f,brass);
    m.tube(track-up*.076f,track-up*.07f,.007f,.007f,brass);
}
