#pragma once
constexpr char glowVS[]=R"(#version 300 es
layout(location=0) in vec3 pos;
layout(location=1) in float diameter;
layout(location=2) in vec4 color;
layout(location=3) in float opacity;
uniform vec3 right,forward,origin;
uniform mat4 vp;
uniform float scale;
out vec4 ink;
void main(){
    vec3 p=origin+right*pos.x+vec3(0,pos.y,0)-forward*pos.z;
    gl_Position=vp*vec4(p,1.);
    gl_PointSize=clamp(scale*diameter/max(.12,gl_Position.w),1.75,300.);
    ink=vec4(color.bgr,opacity*smoothstep(.1,.25,gl_Position.w));
}
)";
constexpr char glowFS[]=R"(#version 300 es
precision mediump float;
in vec4 ink;
out vec4 result;
void main(){
    vec2 uv=gl_PointCoord*2.-1.;
    float d=dot(uv,uv);
    float alpha=max(0.,exp2(-7.8*d)-.006)*ink.a;
    result=vec4(ink.rgb*alpha,min(alpha,.93));
}
)";
constexpr char solidVS[]=R"(#version 300 es
layout(location=0) in vec3 p;
layout(location=1) in vec4 color;
layout(location=2) in vec4 normal;
uniform mat4 vp;
uniform vec3 right,forward,origin,eye;
uniform highp int kind;
out vec3 pigment,coord,viewer,n;
out float light;
void main(){
    vec3 world=(kind==4?eye:origin)+right*p.x+vec3(0,p.y,0)-forward*p.z;
    gl_Position=vp*vec4(world,1.);
    coord=p;
    vec3 v=eye-world;
    viewer=vec3(dot(v,right),v.y,-dot(v,forward));
    pigment=color.bgr;
    n=normal.xyz;light=normal.w;
}
)";
constexpr char solidFS[]=R"(#version 300 es
precision highp float;
in vec3 pigment,coord,viewer,n;
in float light;
uniform highp int kind;
uniform vec4 climate;
uniform float time,flash,snow,wide;
uniform sampler2D grain;
out vec4 result;
void main(){
    vec3 eye=normalize(viewer);
    vec3 N=normalize(n);
    if(dot(N,eye)<0.)N=-N;
    vec3 sun=normalize(vec3(-.44,.81,.48));
    float side=1.-clamp(dot(N,eye),0.,1.);
    float key=clamp(dot(N,sun),0.,1.);
    float shine=clamp(dot(reflect(-sun,N),eye),0.,1.);
    vec3 color;
    vec2 uv=coord.xz+coord.y*vec2(.32,.81);
    vec3 amber=vec3(1.,.68,.31);
    vec3 ice=vec3(.27,.76,1.);
    vec3 accent=climate.x*vec3(.39,.47,1.)+climate.y*ice+climate.z*amber+climate.w*vec3(.36,1.,.78);
    if(kind==4){
        vec3 d=normalize(coord);
        float h=smoothstep(-.36,.78,d.y);
        vec3 horizon=vec3(.061,.104,.17)+accent*.125+climate.z*vec3(.55,.19,.076);
        color=mix(horizon,vec3(.013,.024,.071)+climate.w*vec3(.01,.08,.083),h);
        vec2 p=d.xz/(.48+abs(d.y));
        vec3 stars=texture(grain,vec2(d.x+.14*d.z,d.y-.18*d.z)*1.47).gbb;
        float mist=texture(grain,p*.166+vec2(.0017*time,0.)).r;
        color+=.046*mist;
        color*=.46+.54*smoothstep(-.56,-.16,d.y);
        color+=vec3(1.,.9,.67)*stars.g*stars.r*(.24+.48*h);
        color+=vec3(.13,.19,.23)*exp2(-abs(d.y+.28)*12.);
        result=vec4(color,1.);return;
    }
    if(kind==2){
        vec3 v=reflect(-eye,N);
        float edge=smoothstep(.17,.98,side);
        float slit=pow(max(0.,cos(v.x*5.5+1.55)),22.)*smoothstep(-.22,.84,v.y);
        float rim=pow(side,2.);
        float glint=pow(shine,81.);
        float a=min(.93,.08+edge*.68+.35*slit+glint);
        vec3 col=mix(pigment*.36,vec3(.91,.986,1.),clamp(rim+.85*slit+.68*glint,0.,1.));
        result=vec4(a*col,a);return;
    }
    if(kind==3){
        result=vec4(pigment*light,light);return;
    }
    if(kind==1){
        vec2 p=uv*2.41+vec2(time*.014,-.007*time);
        float q=texture(grain,p).r;
        float detail=texture(grain,p*2.38+vec2(.16*q,.11*q)).r;
        float value=.42*key+.39*smoothstep(-1.,1.,N.y)+.15*q+.08*detail;
        vec3 cool=mix(vec3(.12,.16,.31),vec3(.43,.66,.79),max(snow,climate.y));
        vec3 base=mix(cool,vec3(.52,.16,.24),climate.z);
        vec3 top=mix(vec3(.87,.94,1.),vec3(1.,.85,.51),climate.z);
        color=mix(base,top,value);
        color+=accent*.18*side*side+flash*vec3(.29,.38,.74)*(.42+q);
        color=mix(color,pigment,.21);
        result=vec4(color,1.);return;
    }
    vec3 l=vec3(.52,.53,.66)+vec3(.62,.55,.43)*key+vec3(.19,.22,.23)*max(0.,-N.y);
    l+=vec3(.1,.08,.08)*flash+accent*.17;
    color=pigment*l;
    if(abs(coord.y-.032)<.0001 && pigment.b>pigment.r && length(coord.xz)<.166){
        vec2 p=coord.xz*5.;
        float a=texture(grain,p+vec2(.029*time,.024*time)).r;
        float b=texture(grain,p*1.63-vec2(.021*time,.04*time)).r;
        color+=vec3(.08,.17,.25)*smoothstep(.16,.55,a*b);
        float wake=cos(360.*coord.z+3.*a+time*2.);
        color+=vec3(.28,.41,.54)*pow(max(wake,0.),8.)*smoothstep(.39,.67,a);
        color+=accent*.37*exp2(-abs(coord.x-.07*sin(p.y*13.+time)*.12)*58.);
    }
    float metal=smoothstep(.025,.21,pigment.r-pigment.b);
    color+=vec3(.89,.84,.71)*(.08+.61*metal)*pow(shine,33.);
    color+=side*side*vec3(.08,.126,.139);
    color=mix(color,pigment,light);
    result=vec4(color,1.);
}
)";
