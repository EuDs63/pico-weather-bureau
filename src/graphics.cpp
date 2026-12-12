#include "scene.h"
#include "shaders.h"

#include <cstddef>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <stdexcept>
#include <string>
#include "caption.h"

namespace {
Caption caption;
GLuint link(const char* vs,const char* fs){
    GLuint program=glCreateProgram();
    for(GLenum stage:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}){
        GLuint shader=glCreateShader(stage);
        glShaderSource(shader,1,stage==GL_VERTEX_SHADER?&vs:&fs,nullptr);
        glCompileShader(shader);
        GLint ok=0;
        glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if(!ok){
            char msg[2048]{};
            glGetShaderInfoLog(shader,sizeof(msg),nullptr,msg);
            __android_log_print(ANDROID_LOG_ERROR,"WeatherBureau","Shader %s",msg);
            throw std::runtime_error("shader failed");
        }
        glAttachShader(program,shader);
        glDeleteShader(shader);
    }
    glLinkProgram(program);
    GLint ok=0;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){
        char msg[2048]{};
        glGetProgramInfoLog(program,sizeof(msg),nullptr,msg);
        __android_log_print(ANDROID_LOG_ERROR,"WeatherBureau","Link %s",msg);
        throw std::runtime_error("link failed");
    }
    return program;
}
struct Stream:Mesh{
    GLuint vao[2]{},buffer[2]{};
    void init(){
        glGenVertexArrays(2,vao);glGenBuffers(2,buffer);
        for(int i=0;i<2;++i){
            glBindVertexArray(vao[i]);glBindBuffer(GL_ARRAY_BUFFER,buffer[i]);
            GLsizei n=i?sizeof(Glow):sizeof(Vertex);
            auto attr=[&](int id,int count,GLenum type,bool norm,int off){
                glEnableVertexAttribArray(id);
                glVertexAttribPointer(id,count,type,norm,n,reinterpret_cast<const void*>(uintptr_t(off)));
            };
            attr(0,3,GL_FLOAT,false,0);
            if(i){
                attr(1,1,GL_FLOAT,false,offsetof(Glow,size));
                attr(2,4,GL_UNSIGNED_BYTE,true,offsetof(Glow,color));
                attr(3,1,GL_FLOAT,false,offsetof(Glow,opacity));
            }else{
                attr(1,4,GL_UNSIGNED_BYTE,true,offsetof(Vertex,color));
                attr(2,4,GL_BYTE,true,offsetof(Vertex,nx));
            }
        }
        glBindVertexArray(0);
    }
    void upload(GLenum usage=GL_STREAM_DRAW){
        if(!data.empty()){
            glBindBuffer(GL_ARRAY_BUFFER,buffer[0]);
            glBufferData(GL_ARRAY_BUFFER,sizeof(Vertex)*data.size(),data.data(),usage);
        }
        if(!lights.empty()){
            glBindBuffer(GL_ARRAY_BUFFER,buffer[1]);
            glBufferData(GL_ARRAY_BUFFER,sizeof(Glow)*lights.size(),lights.data(),usage);
        }
    }
    void draw(bool points=false){
        GLsizei n=GLsizei(points?lights.size():data.size());
        if(!n)return;
        glBindVertexArray(vao[points]);
        glDrawArrays(points?GL_POINTS:GL_TRIANGLES,0,n);
    }
    void drop(){
        reset();glDeleteBuffers(2,buffer);glDeleteVertexArrays(2,vao);
    }
};
Stream island,glass,model,weather,veil,cube;
GLuint solid,glow,texture;
float noise(float u,float v,int n){
    u*=n;v*=n;
    int a=int(u),b=int(v);
    float x=ease(u-a),y=ease(v-b);
    auto val=[&](int i,int j){return hash(((a+i)&(n-1))+127*((b+j)&(n-1)));};
    return (1-x)*((1-y)*val(0,0)+y*val(0,1))+x*((1-y)*val(1,0)+y*val(1,1));
}
GLuint grain(){
    constexpr int size=256;
    std::vector<uint8_t> pixels(size*size*4);
    for(int j=0;j<size;j++)for(int i=0;i<size;i++){
        float u=float(i)/size,v=float(j)/size;
        int k=4*(i+j*size);
        pixels[k]=uint8_t(255*(.49f*noise(u,v,8)+.27f*noise(u,v,16)+.15f*noise(u,v,32)+.09f*noise(u,v,64)));
        pixels[k+1]=uint8_t(255*hash(k+33));
        pixels[k+2]=hash(k+18)>.986f?255:0;
        pixels[k+3]=255;
    }
    GLuint id;
    glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    return id;
}
}
void initGraphics(){
    solid=link(solidVS,solidFS);glow=link(glowVS,glowFS);
    texture=grain();
    for(auto* m:{&island,&glass,&model,&weather,&veil,&cube})m->init();
    cube.box({},{80,80,80},0);
    instrument(island,glass);
    for(auto* m:{&cube,&island,&glass})m->upload(GL_STATIC_DRAW);
    caption.init(link(lineVS,lineFS));
}
void prepare(const Scene& s){
    model.reset();weather.reset();veil.reset();
    atmosphere(model,weather,veil,s);
    model.upload();weather.upload();veil.upload();
}
void render(const Scene& s,const float* vp,V eye){
    glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_STENCIL_TEST);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LEQUAL);
    glClearColor(0,0,0,s.mr?0:1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
    GLint rect[4];glGetIntegerv(GL_VIEWPORT,rect);
    for(auto pr:{glow,solid}){
        glUseProgram(pr);
        auto loc=[&](const char* name){return glGetUniformLocation(pr,name);};
        auto v=[&](const char* name,V p){glUniform3f(loc(name),p.x,p.y,p.z);};
        glUniformMatrix4fv(loc("vp"),1,GL_FALSE,vp);
        v("right",s.desk.right);v("forward",s.desk.fwd);v("origin",s.desk.origin);v("eye",eye);
        glUniform1f(loc("time"),s.time);
        glUniform1f(loc("flash"),s.flash*s.shower);
        glUniform1f(loc("snow"),s.chill);
        glUniform1fv(loc("wide"),1,&s.expand);
        glUniform4fv(loc("climate"),1,s.blend);
        glUniform1f(loc("scale"),.749f*rect[3]);
    }
    auto draw=[](Stream& stream,int type){
        glUniform1i(glGetUniformLocation(solid,"kind"),type);stream.draw();
    };
    if(!s.mr){glDisable(GL_DEPTH_TEST);draw(cube,4);glEnable(GL_DEPTH_TEST);}
    drawHands(s,vp,eye);glUseProgram(solid);
    draw(island,0);draw(model,0);draw(weather,1);
    glDepthMask(GL_FALSE);glEnable(GL_BLEND);
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    draw(veil,3);draw(glass,2);
    glBlendFuncSeparate(GL_ONE,GL_ONE,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(glow);
    for(auto* m:{&island,&model,&weather,&veil})m->draw(true);
    caption.draw(s,vp);
    glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    glBindVertexArray(0);glUseProgram(0);
}
void shutdownGraphics(){
    for(auto* m:{&island,&glass,&model,&weather,&veil,&cube})m->drop();
    glDeleteTextures(1,&texture);glDeleteProgram(glow);glDeleteProgram(solid);caption.drop();
}
