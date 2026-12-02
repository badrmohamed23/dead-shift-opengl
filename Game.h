#pragma once
#include <GL/gl.h>
#include <cstddef>
#include <cmath>
#include <vector>
#include <string>
#include <sstream>
#include <map>
#include <algorithm>
#include <array>

namespace ward {
struct Vec {
    float x,y,z;
    Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float s)const{return {x*s,y*s,z*s};}
};
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec unit(Vec a){return a*(1/std::sqrt(std::max(.000001f,dot(a,a))));}
struct Mesh {
    int first=0,count=0;
    Vec minimum={0,0,0},maximum={0,0,0};
};
struct Prop {const char* mesh; Vec position,tint; float angle; int interaction;};
inline const Prop* props(int room) {
    static const Prop lobby[]={
        {"desk",{-4,0,-6},{.55f,.38f,.24f},0,0},
        {"gurney",{3,0,-5},{.68f,.33f,.27f},.25f,1},
        {"bench",{-5,0,1},{.31f,.52f,.45f},1.57f,-1},
        {"locker",{5,0,-8},{.35f,.47f,.44f},0,-1},
        {"chair",{4,0,1},{.57f,.40f,.28f},-.6f,-1},
        {"sign",{-.7f,0,-9},{.67f,.29f,.19f},0,-1},
        {"cart",{-4,0,4},{.51f,.57f,.46f},.1f,-1},
        {"plant",{5,0,5},{.45f,.52f,.27f},0,-1}
    };
    static const Prop morgue[]={
        {"table",{-3,0,-5},{.60f,.42f,.39f},.2f,2},
        {"light",{3,0,-5},{.68f,.56f,.38f},0,3},
        {"freezer",{0,0,-9},{.42f,.55f,.59f},0,-1},
        {"shelf",{-5,0,-8},{.39f,.51f,.54f},1.57f,-1},
        {"stool",{4,0,1},{.55f,.38f,.31f},0,-1},
        {"cabinet",{5,0,-1},{.43f,.54f,.49f},1.57f,-1},
        {"cylinder",{-5,0,2},{.42f,.55f,.33f},0,-1},
        {"screen",{5,0,5},{.45f,.56f,.53f},-.7f,-1}
    };
    return room?morgue:lobby;
}

constexpr GLenum GL_VERTEX_SHADER=0x8B31, GL_FRAGMENT_SHADER=0x8B30;
constexpr GLenum GL_COMPILE_STATUS=0x8B81, GL_LINK_STATUS=0x8B82;
constexpr GLenum GL_ARRAY_BUFFER=0x8892, GL_STATIC_DRAW=0x88E4;

#define WARD_GL(X) \
 X(GLuint,CreateShader,(GLenum)) X(void,ShaderSource,(GLuint,GLsizei,const char* const*,const GLint*)) \
 X(void,CompileShader,(GLuint)) X(void,GetShaderiv,(GLuint,GLenum,GLint*)) X(void,DeleteShader,(GLuint)) \
 X(GLuint,CreateProgram,()) X(void,AttachShader,(GLuint,GLuint)) X(void,LinkProgram,(GLuint)) \
 X(void,GetProgramiv,(GLuint,GLenum,GLint*)) X(void,UseProgram,(GLuint)) \
 X(void,GenVertexArrays,(GLsizei,GLuint*)) X(void,BindVertexArray,(GLuint)) \
 X(void,GenBuffers,(GLsizei,GLuint*)) X(void,BindBuffer,(GLenum,GLuint)) \
 X(void,BufferData,(GLenum,std::ptrdiff_t,const void*,GLenum)) \
 X(void,VertexAttribPointer,(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)) \
 X(void,EnableVertexAttribArray,(GLuint)) X(GLint,GetUniformLocation,(GLuint,const char*)) \
 X(void,Uniform3f,(GLint,GLfloat,GLfloat,GLfloat)) X(void,Uniform1f,(GLint,GLfloat))

class Game {
public:
    HWND surface=nullptr;
    int room=0, view=0, focus=-1, inspected=0;
    bool horror=false, overShoulder=false;
    Vec player={0,0,6};
    float yaw=0,pitch=0,time=0,focusTime=0;
    std::array<bool,256> keys={};
    bool initialize(HWND window);
    void render();
    void reset(){room=0; view=0; horror=false; inspected=0; overShoulder=false; keys.fill(false); spawn();}
    void spawn(){player={0,0,6};yaw=0;pitch=0; focus=-1;focusTime=0;}
    Vec heading() const {return {std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch)};}
    void tick(float dt);
    int target() const;
    bool inspect() {
        if(focus>=0)return false;
        focus=target();
        focusTime=0;
        if(focus<0)return false;
        inspected |= 1<<props(room)[focus].interaction;
        return true;
    }
    void close(){
        if(context){wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);context=nullptr;}
        if(dc){ReleaseDC(surface,dc);dc=nullptr;}
        meshes.clear();
        uniforms.clear();
    }
private:
    HDC dc=nullptr;
    HGLRC context=nullptr;
    GLuint program=0;
    std::map<std::string,Mesh> meshes;
    std::map<std::string,GLint> uniforms;
#define DECLARE(R,N,A) using N##Proc=R(APIENTRY*) A; N##Proc N=nullptr;
    WARD_GL(DECLARE)
#undef DECLARE
    void vec(const char* n,Vec v){Uniform3f(location(n),v.x,v.y,v.z);}
    void scalar(const char* n,float v){Uniform1f(location(n),v);}
    GLint location(const char* n){
        auto it=uniforms.find(n);
        if(it!=uniforms.end())return it->second;
        return uniforms.emplace(n,GetUniformLocation(program,n)).first->second;
    }
    GLuint shader(GLenum type,const char* source){
        GLuint result=CreateShader(type);ShaderSource(result,1,&source,nullptr);CompileShader(result);
        GLint okay=0;GetShaderiv(result,GL_COMPILE_STATUS,&okay);
        if(!okay){DeleteShader(result);return 0;}return result;
    }
    bool loadMeshes();
    void draw(const char* name,Vec offset,Vec scale,Vec tint,float angle=0){
        const auto it=meshes.find(name);
        if(it==meshes.end())return;
        vec("offset",offset);vec("size",scale);vec("tint",tint);scalar("angle",angle);
        glDrawArrays(GL_TRIANGLES,it->second.first,it->second.count);
    }
};

inline bool Game::initialize(HWND window){
    surface=window;dc=GetDC(window);
    if(!dc)return false;
    PIXELFORMATDESCRIPTOR format={};
    format.nSize=sizeof(format);format.nVersion=1;
    format.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    format.iPixelType=PFD_TYPE_RGBA;format.cColorBits=32;format.cDepthBits=24;
    const int pixel=ChoosePixelFormat(dc,&format);
    if(!pixel||!SetPixelFormat(dc,pixel,&format))return false;
    HGLRC basic=wglCreateContext(dc);
    if(!basic)return false;
    if(!wglMakeCurrent(dc,basic)){wglDeleteContext(basic);return false;}
    using MakeContext=HGLRC(WINAPI*)(HDC,HGLRC,const int*);
    auto makeContext=reinterpret_cast<MakeContext>(wglGetProcAddress("wglCreateContextAttribsARB"));
    const int attributes[]={0x2091,3,0x2092,3,0x9126,1,0};
    if(makeContext)context=makeContext(dc,nullptr,attributes);
    wglMakeCurrent(nullptr,nullptr);wglDeleteContext(basic);
    if(!context||!wglMakeCurrent(dc,context))return false;
#define LOAD(R,N,A) N=reinterpret_cast<N##Proc>(wglGetProcAddress("gl" #N)); if(!N)return false;
    WARD_GL(LOAD)
#undef LOAD
    const char* vertex=R"GLSL(#version 330 core
layout(location=0) in vec3 point;
layout(location=1) in vec3 normal;
uniform vec3 offset,size,tint,eye,forward,right,up;
uniform float angle,aspect,overview;
out vec3 world,N,local;
void main(){
    float c=cos(angle),s=sin(angle);
    mat2 turn=mat2(c,s,-s,c);
    mat4 model=mat4(vec4(c*size.x,0,s*size.x,0),vec4(0,size.y,0,0),
                    vec4(-s*size.z,0,c*size.z,0),vec4(offset,1));
    world=(model*vec4(point,1)).xyz;
    N=normal/size; N.xz=turn*N.xz; local=point*size;
    vec3 d=world-eye; float z=dot(d,forward);
    if(overview>0.5) gl_Position=vec4(dot(d,right)/(13.3*aspect),dot(d,up)/13.3,z/45.0,1);
    else gl_Position=vec4(dot(d,right)*1.42/aspect,dot(d,up)*1.42,z*1.003-.14,z);
})GLSL";
    const char* fragment=R"GLSL(#version 330 core
in vec3 world,N,local;out vec4 color;
uniform sampler2D surfaceTexture;
uniform vec3 eye,torch,torchDirection,tint;
uniform float fright,clockTime;
void main(){
    vec3 n=normalize(N);
    vec3 weights=abs(n); weights/=weights.x+weights.y+weights.z;
    float wear=texture(surfaceTexture,local.zy*.72).r*weights.x+
               texture(surfaceTexture,local.xz*.72).r*weights.y+
               texture(surfaceTexture,local.xy*.72).r*weights.z;
    vec3 toLamp=vec3(0,3.65,-4)-world;
    float point=max(0,dot(n,normalize(toLamp)))/(1+.085*dot(toLamp,toLamp));
    vec3 toFlash=torch-world;
    float spot=smoothstep(.78,.965,dot(-normalize(toFlash),torchDirection));
    spot*=max(0,dot(n,normalize(toFlash)))/(1+.037*dot(toFlash,toFlash));
    float sun=max(0,dot(n,normalize(vec3(-.4,.9,.2))));
    float flicker=.68+.22*sin(clockTime*19)+.10*sin(clockTime*41);
    vec3 light=(.14+.19*sun)*vec3(.76,.83,.86)+1.9*spot*vec3(.90,.82,.66);
    light+=point*mix(vec3(1.01,.66,.43),vec3(1.45,.12,.07)*flicker,fright);
    vec3 base=tint*(.44+.66*wear);
    float visibility=exp(-length(eye-world)*.024);
    color=vec4(mix(vec3(.045,.036,.04),sqrt(base*light),visibility),1);
})GLSL";
    GLuint vs=shader(GL_VERTEX_SHADER,vertex),fs=shader(GL_FRAGMENT_SHADER,fragment);
    if(!vs||!fs)return false;
    program=CreateProgram();AttachShader(program,vs);AttachShader(program,fs);LinkProgram(program);
    DeleteShader(vs);DeleteShader(fs);GLint linked=0;GetProgramiv(program,GL_LINK_STATUS,&linked);
    if(!linked||!loadMeshes())return false;
    GLuint texture;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
    std::vector<unsigned char> pixels(128*128*3);
    unsigned seed=18;
    for(int y=0;y<128;++y)for(int x=0;x<128;++x){
        seed=1664525u*seed+1013904223u;
        int grain=int((seed>>25)&63);
        int stain=int(18*std::sin(x*.21f+y*.11f)+17*std::sin(x*.085f-y*.09f));
        int tone=(x<2||y<2)?66:std::max(43,std::min(246,132+grain+stain));
        for(int channel=0;channel<3;++channel)pixels[(y*128+x)*3+channel]=static_cast<unsigned char>(tone);
    }
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,128,128,0,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glEnable(GL_DEPTH_TEST);UseProgram(program);
    return true;
}

inline bool Game::loadMeshes(){
    HMODULE module=GetModuleHandleW(nullptr);
    HRSRC resource=FindResourceW(module,MAKEINTRESOURCEW(103),MAKEINTRESOURCEW(10));
    if(!resource)return false;
    HGLOBAL bytes=LoadResource(module,resource);
    const char* data=static_cast<const char*>(bytes?LockResource(bytes):nullptr);
    if(!data)return false;
    std::istringstream obj(std::string(data,SizeofResource(module,resource)));
    std::vector<Vec> points,vertices;
    Mesh* mesh=nullptr;
    std::string line;
    while(std::getline(obj,line)){
        std::istringstream row(line);std::string type;row>>type;
        if(type=="o"){
            std::string name;row>>name;
            mesh=&meshes[name];mesh->first=static_cast<int>(vertices.size()/2);
        } else if(type=="v"){
            Vec position={};if(!(row>>position.x>>position.y>>position.z))return false;
            points.push_back(position);
            if (mesh) {
                mesh->minimum.x=std::min(mesh->minimum.x,position.x);
                mesh->minimum.z=std::min(mesh->minimum.z,position.z);
                mesh->maximum.x=std::max(mesh->maximum.x,position.x);
                mesh->maximum.z=std::max(mesh->maximum.z,position.z);
            }
        } else if(type=="f"&&mesh){
            int a,b,c;if(!(row>>a>>b>>c)||std::min({a,b,c})<1||
                static_cast<size_t>(std::max({a,b,c}))>points.size())return false;
            const Vec n=unit(cross(points[b-1]-points[a-1],points[c-1]-points[a-1]));
            for(int index:{a,b,c}){vertices.push_back(points[index-1]);vertices.push_back(n);}
            mesh->count+=3;
        }
    }
    if(meshes.size()!=18||vertices.empty())return false;
    GLuint vao,vbo;GenVertexArrays(1,&vao);BindVertexArray(vao);
    GenBuffers(1,&vbo);BindBuffer(GL_ARRAY_BUFFER,vbo);
    BufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vec),vertices.data(),GL_STATIC_DRAW);
    VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,2*sizeof(Vec),nullptr);
    VertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,2*sizeof(Vec),reinterpret_cast<const void*>(sizeof(Vec)));
    EnableVertexAttribArray(0);EnableVertexAttribArray(1);
    return true;
}

inline void Game::tick(float dt){
    time+=dt;
    if(focus>=0){focusTime+=dt;if(focusTime>=2.15f)focus=-1;return;}
    if(keys[VK_LEFT])yaw-=dt*1.8f;
    if(keys[VK_RIGHT])yaw+=dt*1.8f;
    if(keys[VK_UP])pitch+=dt;
    if(keys[VK_DOWN])pitch-=dt;
    pitch=std::max(-1.25f,std::min(1.25f,pitch));
    float ahead=float(keys['W'])-float(keys['S']);
    float side=float(keys['D'])-float(keys['A']);
    Vec direction=unit(Vec{std::sin(yaw),0,-std::cos(yaw)}*ahead+Vec{std::cos(yaw),0,std::sin(yaw)}*side);
    const Vec next=player+direction*(3.3f*dt);
    const auto clear=[&](Vec position){
        for(int i=0;i<8;++i){
            const auto& prop=props(room)[i];
            const auto mesh=meshes.find(prop.mesh);
            if(mesh==meshes.end())continue;
            const Vec delta=position-prop.position;
            const float c=std::cos(prop.angle),s=std::sin(prop.angle);
            const float x=c*delta.x+s*delta.z,z=-s*delta.x+c*delta.z;
            const auto& bounds=mesh->second;
            if(x>bounds.minimum.x-.19f&&x<bounds.maximum.x+.19f&&
               z>bounds.minimum.z-.19f&&z<bounds.maximum.z+.19f)return false;
        }
        return true;
    };
    const float x=std::max(-5.65f,std::min(5.65f,next.x));
    const float z=std::max(-9.45f,std::min(8.7f,next.z));
    if(clear({x,0,player.z}))player.x=x;
    if(clear({player.x,0,z}))player.z=z;
}
inline int Game::target()const{
    const Prop* items=props(room);
    int best=-1;float nearest=3.9f;
    for(int i=0;i<8;++i){
        if(items[i].interaction<0)continue;
        Vec delta=items[i].position+Vec{0,1,0}-(player+Vec{0,1.68f,0});
        float distance=std::sqrt(dot(delta,delta));
        if(distance<nearest&&dot(unit(delta),heading())>.81f){nearest=distance;best=i;}
    }
    return best;
}

inline void Game::render(){
    if(!context)return;
    RECT screen;GetClientRect(surface,&screen);
    glViewport(0,0,screen.right,screen.bottom);
    glClearColor(.035f,.025f,.03f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    Vec eye=player+Vec{0,1.68f,0}, forward=heading(), right=unit(cross(forward,{0,1,0}));
    bool overview=view!=0&&focus<0;
    const Prop* items=props(room);
    if(focus>=0){
        Vec targetPosition=items[focus].position+Vec{0,1.05f,0};
        eye=targetPosition+Vec{1.0f,.65f,2.6f};forward=unit(targetPosition-eye);
        right=unit(cross(forward,{0,1,0}));
    } else if(view==1){eye={0,20,-.4f};forward={0,-1,0};right={1,0,0};}
    else if(view==2){eye={0,2,18};forward={0,0,-1};right={1,0,0};}
    else if(view==3){eye={15,2,-.4f};forward={-1,0,0};right={0,0,-1};}
    else if(overShoulder){
        eye=eye-Vec{std::sin(yaw),0,-std::cos(yaw)}*2.35f+right*.44f+Vec{0,.55f,0};
        eye.x=std::max(-5.8f,std::min(5.8f,eye.x));
        eye.z=std::max(-9.65f,std::min(9.15f,eye.z));
        forward=unit(forward+Vec{0,-.18f,0});
    }
    if(horror&&!overview){eye.x+=.035f*std::sin(time*23);eye.y+=.025f*std::sin(time*33);}
    vec("eye",eye);vec("forward",forward);vec("right",right);vec("up",cross(right,forward));
    vec("torch",player+Vec{0,1.57f,0});vec("torchDirection",heading());
    scalar("aspect",float(screen.right)/std::max(1L,screen.bottom));scalar("overview",overview?1.f:0.f);
    scalar("fright",horror?1.f:0.f);scalar("clockTime",time);
    const Vec wall=room?Vec{.21f,.34f,.39f}:Vec{.37f,.32f,.25f};
    draw("box",{0,-.15f,-.4f},{12,.3f,20},room?Vec{.23f,.31f,.33f}:Vec{.36f,.29f,.24f});
    if(!overview)draw("box",{0,4.1f,-.4f},{12,.18f,20},{.23f,.24f,.21f});
    draw("box",{0,overview?.42f:2,-10.2f},{12,overview?.84f:4,.18f},wall);
    if(view!=3||focus>=0)draw("box",{6,overview?.42f:2,-.4f},{.2f,overview?.84f:4,20},wall);
    draw("box",{-6,overview?.42f:2,-.4f},{.2f,overview?.84f:4,20},wall);
    if(!overview){
        draw("box",{0,2,9.6f},{12,4,.18f},wall);
        draw("box",{0,1.37f,-10.06f},{1.85f,2.74f,.14f},{.23f,.23f,.21f});
        draw("box",{0,2.18f,-9.97f},{1.62f,.39f,.035f},{.22f,.35f,.38f});
        draw("box",{.55f,1.11f,-9.92f},{.31f,.055f,.08f},{.60f,.56f,.47f});
        for(float z:{-8.f,-3.5f,1.f,5.5f}){
            draw("box",{0,3.83f,z},{2.1f,.14f,.27f},horror?Vec{.95f,.20f,.12f}:Vec{.82f,.72f,.50f});
            for(float x:{-5.85f,5.85f})
                draw("box",{x,1.1f,z},{.21f,.17f,4.45f},{.44f,.26f,.20f});
        }
    }
    for(int i=0;i<8;++i){
        const auto& p=items[i];Vec position=p.position,tint=p.tint,scale={1,1,1};
        float angle=p.angle;
        if(horror&&(i==1||i==4))angle+=.12f*std::sin(time*3+i);
        if(i==focus){
            const float wave=std::sin(focusTime*3.14159f/2.15f);
            if(p.interaction==0)position.x+=.52f*wave;
            if(p.interaction==1)angle+=1.05f*wave;
            if(p.interaction==2)scale={1+wave*.22f,1+wave*.22f,1+wave*.22f};
            if(p.interaction==3)tint=tint+Vec{.34f,.10f,.28f}*wave;
        }
        draw(p.mesh,position,scale,tint,angle);
    }
    if(overview||(overShoulder&&focus<0))
        draw("orderly",player,{1,1,1},{.47f,.62f,.55f},yaw);
    if (view == 0 && focus < 0) {
        const bool available = target() >= 0;
        glEnable(GL_SCISSOR_TEST);
        glScissor(screen.right / 2 - 2, screen.bottom / 2 - 2, 4, 4);
        glClearColor(available ? .95f : .61f, available ? .67f : .58f, .53f, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_SCISSOR_TEST);
    }
    SwapBuffers(dc);
}
#undef WARD_GL
}
