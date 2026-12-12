#pragma once
#include "lettering.h"

constexpr char lineVS[]=R"(#version 300 es
out vec2 uv;
uniform vec3 centre,right;
uniform mat4 vp;
void main(){
    vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1)-.5;
    uv=vec2(p.x+.5,.5-p.y);
    vec3 pos=centre+.53*right*p.x+vec3(0.,.04969*p.y,0.);
    gl_Position=vp*vec4(pos,1.);
}
)";
constexpr char lineFS[]=R"(#version 300 es
precision highp float;
uniform sampler2D letters;
uniform vec2 row;
in vec2 uv;
out vec4 color;
void main(){
    vec2 p=vec2(uv.x,(uv.y+row.x)*.1);
    float glyph=texture(letters,p).r;
    float shadow=texture(letters,p-vec2(.002,.004)).r;
    float field=(1.-smoothstep(.34,.49,abs(uv.x-.5)))*(1.-smoothstep(.21,.50,abs(uv.y-.5)));
    float a=row.y*max(glyph,.4*shadow+.62*field);
    vec3 ink=(row.x>4.5&&row.x<7.5)||row.x<.5?vec3(1.,.88,.60):vec3(.86,.98,1.);
    color=vec4(mix(vec3(.01,.05,.10),ink,glyph)*a,a);
}
)";

struct Caption {
    GLuint program=0,texture=0;
    void init(GLuint shader){
        program=shader;
        std::vector<uint8_t> pixels;
        pixels.reserve(1024*960);
        for(auto r:lettering)pixels.insert(pixels.end(),r>>8,uint8_t(r&255));
        if(pixels.size()!=1024*960)throw std::runtime_error("lettering atlas");
        glGenTextures(1,&texture);
        glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_R8,1024,960,0,GL_RED,GL_UNSIGNED_BYTE,pixels.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    void draw(const Scene& s,const float* vp){
        auto fade=[](float t,float start,float end){
            return ease((t-start)*1.6f)*ease((end-t)*1.6f);
        };
        float alpha=0;
        int row=0;
        if(s.time<3){alpha=fade(s.time,0,3);}
        else if(s.autoMode||s.lost>1.5f){
            if(s.time<10){row=8;alpha=fade(s.time,3,10);}
            else if(s.age<4.5f){row=9;alpha=fade(s.age,1,4.5f);}
        }else{
            float clock=fmodf(std::max(0.f,s.time-3.f),84.f);
            row=1+int(clock/6.f);
            if(row<=7)alpha=fade(fmodf(clock,6.f),0.f,6.f);
        }
        if(alpha<.005f)return;
        auto& gate=s.desk;
        V p=gate.point({0,.467f,-.052f});
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program,"vp"),1,GL_FALSE,vp);
        glUniform3f(glGetUniformLocation(program,"centre"),p.x,p.y,p.z);
        glUniform3f(glGetUniformLocation(program,"right"),gate.right.x,gate.right.y,gate.right.z);
        glUniform2f(glGetUniformLocation(program,"row"),float(row),alpha);
        glBindTexture(GL_TEXTURE_2D,texture);
        glDisable(GL_DEPTH_TEST);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glBindVertexArray(0);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
        glEnable(GL_DEPTH_TEST);
    }
    void drop(){
        glDeleteProgram(program);
        glDeleteTextures(1,&texture);
    }
};
