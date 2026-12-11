#define NOMINMAX
#include <windows.h>
#include <direct.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// The project uses small helper functions instead of a graphics engine.
const int WIDTH=1280, HEIGHT=720;
const float PI=3.14159265f;
struct V3 { float x,y,z; V3 operator+(V3 b)const{return{x+b.x,y+b.y,z+b.z};} V3 operator-(V3 b)const{return{x-b.x,y-b.y,z-b.z};} V3 operator*(float s)const{return{x*s,y*s,z*s};} };
struct V2 { float x,y; };
float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V3 norm(V3 a){float d=std::sqrt(dot(a,a));return d<.0001f?V3{0,0,0}:a*(1/d);}
struct Mat { float a[16]{}; };
Mat ident(){Mat m{};m.a[0]=m.a[5]=m.a[10]=m.a[15]=1;return m;}
Mat mul(Mat x,Mat y){Mat z{};for(int c=0;c<4;c++)for(int r=0;r<4;r++)for(int k=0;k<4;k++)z.a[c*4+r]+=x.a[k*4+r]*y.a[c*4+k];return z;}
Mat translate(V3 p){Mat m=ident();m.a[12]=p.x;m.a[13]=p.y;m.a[14]=p.z;return m;}
Mat scale(V3 s){Mat m=ident();m.a[0]=s.x;m.a[5]=s.y;m.a[10]=s.z;return m;}
Mat rotateY(float r){Mat m=ident();float c=cosf(r),s=sinf(r);m.a[0]=c;m.a[2]=-s;m.a[8]=s;m.a[10]=c;return m;}
Mat perspective(float f,float aspect,float n,float z){Mat m{};float q=1/tanf(f/2);m.a[0]=q/aspect;m.a[5]=q;m.a[10]=(z+n)/(n-z);m.a[11]=-1;m.a[14]=2*z*n/(n-z);return m;}
Mat ortho(float l,float r,float b,float t,float n,float f){Mat m=ident();m.a[0]=2/(r-l);m.a[5]=2/(t-b);m.a[10]=-2/(f-n);m.a[12]=-(r+l)/(r-l);m.a[13]=-(t+b)/(t-b);m.a[14]=-(f+n)/(f-n);return m;}
Mat lookAt(V3 eye,V3 target,V3 up){V3 f=norm(target-eye),r=norm(cross(f,up));if(dot(r,r)<.1f)r={1,0,0};V3 u=cross(r,f);Mat m=ident();m.a[0]=r.x;m.a[4]=r.y;m.a[8]=r.z;m.a[1]=u.x;m.a[5]=u.y;m.a[9]=u.z;m.a[2]=-f.x;m.a[6]=-f.y;m.a[10]=-f.z;m.a[12]=-dot(r,eye);m.a[13]=-dot(u,eye);m.a[14]=dot(f,eye);return m;}

const char* vs=R"GLSL(#version 330 core
layout(location=0)in vec3 pos;layout(location=1)in vec3 normal;layout(location=2)in vec2 tex;
uniform mat4 model,view,projection;out vec3 wp,wn;out vec2 uv;
void main(){vec4 p=model*vec4(pos,1);wp=p.xyz;wn=mat3(transpose(inverse(model)))*normal;uv=tex;gl_Position=projection*view*p;})GLSL";
const char* fs=R"GLSL(#version 330 core
in vec3 wp,wn;in vec2 uv;out vec4 color;uniform sampler2D image;
uniform vec3 cameraPos,sunDir,sunColor,pointPos,pointColor,spotPos,spotDir;uniform float horror,flicker,overview,surface,roomStyle; uniform vec3 materialTint; uniform float customMaterial;
vec3 lightTerm(vec3 L,vec3 lc,float power,vec3 base,vec3 n,vec3 v){float d=max(dot(n,L),0);float s=pow(max(dot(v,reflect(-L,n)),0),20);return base*(.12+d*power)*lc+lc*s*.065;}
void main(){vec3 base=mix(texture(image,uv).rgb,materialTint,min(customMaterial,1.0)),n=normalize(wn),v=normalize(cameraPos-wp);
vec3 sun=lightTerm(normalize(-sunDir),sunColor,.38,base,n,v);
vec3 delta=pointPos-wp;float fade=1/(1+.05*length(delta)+.016*dot(delta,delta));
vec3 lamp=lightTerm(normalize(delta),pointColor,.8,base,n,v)*fade;
vec3 toLamp=normalize(spotPos-wp);float cone=smoothstep(.78,.91,dot(normalize(-spotDir),toLamp));
vec3 spot=lightTerm(toLamp,vec3(.85,.89,1),1,base,n,v)*cone/(1+.025*length(spotPos-wp));
vec3 normalLight=(base*.32+sun+lamp+spot*.55)*mix(1,.7+.3*flicker,horror);
// Neutral architectural lighting with directional contrast and subtle horror tint.
if(surface>0.5){
 if(surface<1.5){vec2 tile=wp.xz*vec2(1.8,.55); float row=floor(tile.x); tile.y+=mod(row,2.0)*.5; vec2 edge=min(fract(tile),1.0-fract(tile)); float seam=smoothstep(.004,.018,min(edge.x,edge.y)); float grain=.93+.035*sin(wp.x*91+sin(wp.z*2)*1.3)+.035*sin(wp.x*37+sin(wp.z*.8)*2.0); float variation=.85+.15*fract(sin(dot(floor(tile),vec2(12.9898,78.233)))*43758.5453); vec3 wood=vec3(.28,.17,.095)*grain*variation; vec2 stone=wp.xz*.8; vec2 e=min(fract(stone),1.0-fract(stone)); float grout=smoothstep(.012,.035,min(e.x,e.y)); base=mix(mix(vec3(.055,.035,.025),wood,seam),mix(vec3(.09),vec3(.27,.29,.29)*variation,grout),roomStyle);}
 else if(surface<2.5){float grain=.96+.025*cos((wp.x+wp.z)*13)*cos(wp.y*8)+.015*sin((wp.x+wp.z)*27); base=mix(vec3(.15,.23,.20),vec3(.29,.27,.24),roomStyle)*grain; if(wp.y<1.0)base*=.55;}
 else if(surface<3.5){base=mix(vec3(.24,.12,.065),vec3(.18,.19,.19),roomStyle);}
 else {float d=length(uv-vec2(.5))*2.0; color=vec4(.025,.019,.016,.38*(1.0-smoothstep(.15,1.0,d)));return;}
 normalLight=(base*.32+lightTerm(normalize(-sunDir),sunColor,.38,base,n,v)+lightTerm(normalize(delta),pointColor,.8,base,n,v)*fade+lightTerm(toLamp,vec3(.85,.89,1),.55,base,n,v)*cone/(1+.025*length(spotPos-wp)))*mix(1,.7+.3*flicker,horror);
}
if(customMaterial>1.5){color=vec4(materialTint,1);return;}
vec3 candleDelta=vec3(-4.6,2.0,1.4)-wp; if(roomStyle<.5)normalLight+=base*vec3(1.0,.54,.20)*max(dot(n,normalize(candleDelta)),0.0)*1.5/(1.0+dot(candleDelta,candleDelta)*.65);
if(roomStyle<.5){for(int i=0;i<2;i++){vec3 d=vec3(i==0?-5.65:4.75,3.55,-5.45)-wp;normalLight+=base*vec3(1,.58,.27)*max(dot(n,normalize(d)),0.0)*2.2/(1.0+dot(d,d)*.48);}}
float key=max(dot(n,normalize(vec3(.45,1,.65))),0.0);
float rim=max(dot(n,normalize(vec3(-.7,.5,-.4))),0.0);
vec3 fill=base*(.68+.55*key+.18*rim)+lamp*.12;
fill*=mix(vec3(1),vec3(1,.83,.78)*(.91+.09*flicker),horror);
color=vec4(mix(normalLight,fill,overview),1);})GLSL";
const char* uvs=R"GLSL(#version 330 core
layout(location=0)in vec2 pos;layout(location=1)in vec3 tint;out vec3 color;void main(){color=tint;gl_Position=vec4(pos,0,1);})GLSL";
const char* ufs=R"GLSL(#version 330 core
in vec3 color;out vec4 pixel;void main(){pixel=vec4(color,1);})GLSL";

GLuint shader(GLenum type,const char* text){GLuint s=glCreateShader(type);glShaderSource(s,1,&text,nullptr);glCompileShader(s);int ok=0;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[1024];glGetShaderInfoLog(s,1024,nullptr,log);std::cerr<<log<<'\n';}return s;}
GLuint program(const char* a,const char* b){GLuint x=shader(GL_VERTEX_SHADER,a),y=shader(GL_FRAGMENT_SHADER,b),p=glCreateProgram();glAttachShader(p,x);glAttachShader(p,y);glLinkProgram(p);glDeleteShader(x);glDeleteShader(y);int ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char log[1024];glGetProgramInfoLog(p,1024,nullptr,log);std::cerr<<log<<'\n';}return p;}
struct Vertex{float x,y,z,nx,ny,nz,u,v;};
struct Mesh{GLuint vao=0,vbo=0,texture=0;GLsizei count=0;};
struct Prop{std::string name;V3 p;float yaw,size;int anim;};
struct Inspect{int prop;float range,angle;V3 cameraOffset,targetOffset;};
Mesh cube;std::map<std::string,Mesh> models;std::vector<Prop> props[2];std::vector<Inspect> inspect[2];
int room=0,viewMode=3;bool third=false,horror=false;V3 player{0,0,3.6f};float yaw=0,pitch=0,timeNow=0,horrorTime=0,inspectTime=0;int active=-1;V3 savedCamera{},savedTarget{};
void sound(const char* name){std::string path=std::string("Assets/Audio/")+name+".wav";PlaySoundA(path.c_str(),nullptr,SND_FILENAME|SND_ASYNC|SND_NODEFAULT);}
void selectView(int mode){if(active>=0)return;if(mode==3&&viewMode==3)third=!third;viewMode=mode;sound("camera");}
GLuint world=0,uiProgram=0,uiVAO=0,uiVBO=0;int winW=WIDTH,winH=HEIGHT;bool previousKey[GLFW_KEY_LAST+1]{};
bool tap(GLFWwindow*w,int k){bool d=glfwGetKey(w,k)==GLFW_PRESS,v=d&&!previousKey[k];previousKey[k]=d;return v;}
float clamp(float x,float a,float b){return std::max(a,std::min(x,b));}
V3 forward(){return norm({sinf(yaw)*cosf(pitch),sinf(pitch),-cosf(yaw)*cosf(pitch)});}
void uniformMat(GLuint p,const char*n,Mat m){glUniformMatrix4fv(glGetUniformLocation(p,n),1,GL_FALSE,m.a);}
void uniformVec(GLuint p,const char*n,V3 v){glUniform3f(glGetUniformLocation(p,n),v.x,v.y,v.z);}

GLuint texture(const std::string&path){std::ifstream f(path,std::ios::binary);std::string kind;int w,h,maxv;if(!(f>>kind>>w>>h>>maxv)||(kind!="P3"&&kind!="P6")||w<1||h<1||w>4096||h>4096||maxv!=255){unsigned char d[]={150,130,110};GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,d);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);return t;}
std::vector<unsigned char> data((size_t)w*h*3);if(kind=="P6"){char sep=0;f.get(sep);if(sep=='\r'&&f.peek()=='\n')f.get();f.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size()));}else{for(auto&c:data){int q=0;f>>q;c=(unsigned char)clamp((float)q,0,255);}}if(!f)std::cerr<<"Incomplete texture: "<<path<<"\n";
GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,data.data());glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);return t;}
Mesh loadOBJ(const std::string&path,const std::string&texPath){std::ifstream f(path);std::vector<V3>p;std::vector<V2>uv;std::vector<Vertex>out;std::string line;
while(std::getline(f,line)){std::istringstream row(line);std::string key;row>>key;if(key=="v"){V3 v;row>>v.x>>v.y>>v.z;p.push_back(v);}else if(key=="vt"){V2 v;row>>v.x>>v.y;uv.push_back(v);}else if(key=="f"){struct Ref{int p,t;};std::vector<Ref>face;std::string w;while(row>>w){int a=0,b=0;sscanf_s(w.c_str(),"%d/%d",&a,&b);face.push_back({a-1,b-1});}for(size_t i=1;i+1<face.size();i++){Ref q[]={face[0],face[i],face[i+1]};V3 a=p[q[0].p],b=p[q[1].p],c=p[q[2].p],n=norm(cross(b-a,c-a));for(auto r:q){V2 t=r.t>=0&&r.t<(int)uv.size()?uv[r.t]:V2{0,0};V3 v=p[r.p];out.push_back({v.x,v.y,v.z,n.x,n.y,n.z,t.x,t.y});}}}}
Mesh m;m.count=(GLsizei)out.size();glGenVertexArrays(1,&m.vao);glGenBuffers(1,&m.vbo);glBindVertexArray(m.vao);glBindBuffer(GL_ARRAY_BUFFER,m.vbo);glBufferData(GL_ARRAY_BUFFER,out.size()*sizeof(Vertex),out.data(),GL_STATIC_DRAW);
glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)0);glEnableVertexAttribArray(0);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(6*sizeof(float)));glEnableVertexAttribArray(2);m.texture=texture(texPath);return m;}

std::vector<float> boxVertices(){std::vector<float>v;struct Face{V3 a,b,c,d,n;};Face f[]={{{-.5f,-.5f,.5f},{.5f,-.5f,.5f},{.5f,.5f,.5f},{-.5f,.5f,.5f},{0,0,1}},{{.5f,-.5f,-.5f},{-.5f,-.5f,-.5f},{-.5f,.5f,-.5f},{.5f,.5f,-.5f},{0,0,-1}},{{-.5f,-.5f,-.5f},{-.5f,-.5f,.5f},{-.5f,.5f,.5f},{-.5f,.5f,-.5f},{-1,0,0}},{{.5f,-.5f,.5f},{.5f,-.5f,-.5f},{.5f,.5f,-.5f},{.5f,.5f,.5f},{1,0,0}},{{-.5f,.5f,.5f},{.5f,.5f,.5f},{.5f,.5f,-.5f},{-.5f,.5f,-.5f},{0,1,0}},{{-.5f,-.5f,-.5f},{.5f,-.5f,-.5f},{.5f,-.5f,.5f},{-.5f,-.5f,.5f},{0,-1,0}}};
for(auto q:f){V3 p[]={q.a,q.b,q.c,q.a,q.c,q.d};float t[]={0,0,1,0,1,1,0,0,1,1,0,1};for(int i=0;i<6;i++)v.insert(v.end(),{p[i].x,p[i].y,p[i].z,q.n.x,q.n.y,q.n.z,t[i*2],t[i*2+1]});}return v;}
Mesh makeCube(){auto v=boxVertices();Mesh m;m.count=(GLsizei)(v.size()/8);glGenVertexArrays(1,&m.vao);glGenBuffers(1,&m.vbo);glBindVertexArray(m.vao);glBindBuffer(GL_ARRAY_BUFFER,m.vbo);glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(float),v.data(),GL_STATIC_DRAW);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0);glEnableVertexAttribArray(0);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float)));glEnableVertexAttribArray(2);unsigned char c[]={120,100,82};glGenTextures(1,&m.texture);glBindTexture(GL_TEXTURE_2D,m.texture);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,c);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);return m;}
void drawMesh(Mesh&m,Mat model){uniformMat(world,"model",model);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,m.texture);glBindVertexArray(m.vao);glDrawArrays(GL_TRIANGLES,0,m.count);}
void drawCube(V3 p,V3 s){drawMesh(cube,mul(translate(p),scale(s)));}
void add(int r,const char*n,V3 p,float y,float s,int anim=0){props[r].push_back({n,p,y,s,anim});}
Mat modelMatrix(Prop&p,float t,bool interacting){
 V3 pos=p.p; float angle=p.yaw, size=p.size;
 if(interacting){float pulse=sinf(PI*clamp(t/5,0,1));
 switch(p.anim){case 1:angle+=2*PI*(t/5);break;case 2:pos.y+=.55f*pulse;break;case 3:size*=1+.32f*pulse;break;case 4:angle+=.65f*sinf(t*2*PI/5);break;}}
 else if(horror&&p.anim){float wave=sinf(horrorTime*2+p.p.x);if(p.anim==2)pos.y+=.12f*(1+wave);else if(p.anim==3)size*=1+.08f*wave;else angle+=.13f*wave;}
 return mul(mul(translate(pos),rotateY(angle)),scale({size,size,size}));}
void setupWorld(){
const char* names[]={"traveler","bookcase","reading_table","chair","coffin","candle_stand","portrait_frame","globe","grandfather_clock","boiler","workbench","gear_stand","pipe_stack","storage_chest","armor_stand","cauldron","wall_clock"};
for(auto n:names)models[n]=loadOBJ(std::string("Assets/Models/")+n+".obj",std::string("Assets/Textures/")+n+".ppm");
add(0,"bookcase",{-4.5f,1.2f,-4.7f},0,1.25f,1);add(0,"reading_table",{-1.5f,.8f,-2.8f},.4f,1.15f,2);add(0,"chair",{1.2f,.65f,-4.4f},-.3f,1.05f);add(0,"coffin",{4.5f,.7f,-4.4f},.2f,1.2f);add(0,"candle_stand",{-4.6f,.8f,1.4f},0,1.15f);add(0,"portrait_frame",{-.5f,2.6f,-5.55f},0,1.1f);add(0,"globe",{3.1f,.9f,1.8f},.3f,1.1f);add(0,"grandfather_clock",{5.2f,1.5f,2.6f},0,1.1f);
add(1,"boiler",{-4.5f,1.4f,-4.5f},0,1.2f,2);add(1,"workbench",{-1.6f,.85f,-4.5f},0,1.25f);add(1,"gear_stand",{2,1.2f,-4.2f},0,1.2f,1);add(1,"pipe_stack",{5,1.6f,-4.4f},0,1.1f);add(1,"storage_chest",{-4.5f,.8f,1.3f},.2f,1.15f);add(1,"armor_stand",{-.8f,1.1f,1.7f},0,1.2f);add(1,"cauldron",{2.6f,.85f,1.6f},0,1.15f,2);add(1,"wall_clock",{5.2f,2.8f,1.7f},0,1,1);
props[0][3].anim=3;props[0][6].anim=4;props[1][4].anim=3;props[1][6].anim=4;
inspect[0]={{0,3,.52f,{0,.5f,3.2f},{0,0,0}},{1,2.7f,.58f,{0,.9f,2.4f},{0,0,0}},{3,3,.55f,{0,1.1f,2.7f},{0,0,0}},{6,2.5f,.62f,{0,.6f,1.9f},{0,0,0}}};
inspect[1]={{0,3,.55f,{0,.5f,3.1f},{0,0,0}},{2,2.5f,.62f,{0,.6f,2.4f},{0,0,0}},{4,2.8f,.56f,{0,.9f,2.5f},{0,0,0}},{6,2.6f,.6f,{0,.8f,2.2f},{0,0,0}}};
}
V3 normalCamera(){if(viewMode==0)return{0,20,0};if(viewMode==1)return{0,15,26};if(viewMode==2)return{26,15,0};if(third){V3 d={sinf(yaw),0,-cosf(yaw)};V3 c=player-d*2.8f+V3{0,2.1f,0};c.x=clamp(c.x,-6.6f,6.6f);c.z=clamp(c.z,-5.6f,5.6f);return c;}return player+V3{0,1.55f,0};}
V3 normalTarget(){if(viewMode==0)return{0,0,0};if(viewMode==1||viewMode==2)return{0,1.5f,0};if(third)return player+V3{0,1.1f,0}+forward()*.7f;return normalCamera()+forward();}
float inspectBlend(){float t=clamp(std::min(inspectTime,5-inspectTime)/.65f,0,1);return t*t*(3-2*t);}
V3 cameraPos(){if(active<0)return normalCamera();auto q=inspect[room][active];V3 end=props[room][q.prop].p+q.cameraOffset;float t=inspectBlend();return savedCamera*(1-t)+end*t;}
V3 cameraTarget(){if(active<0)return normalTarget();auto q=inspect[room][active];float t=inspectBlend();return savedTarget*(1-t)+(props[room][q.prop].p+q.targetOffset)*t;}
int nearestInspect(){V3 d=forward();int best=-1;float distance=100;for(int i=0;i<(int)inspect[room].size();i++){auto q=inspect[room][i];V3 delta=props[room][q.prop].p-(player+V3{0,1.4f,0});float len=sqrtf(dot(delta,delta));if(len<q.range&&dot(norm(delta),d)>q.angle&&len<distance){best=i;distance=len;}}return best;}
void startInspect(){int best=nearestInspect();if(best>=0){savedCamera=normalCamera();savedTarget=normalTarget();active=best;inspectTime=0;sound("inspect");}}
void update(GLFWwindow*w,float dt){timeNow+=dt;if(tap(w,GLFW_KEY_TAB)){room=1-room;player={0,0,3.6f};active=-1;inspectTime=0;sound("room");}if(tap(w,GLFW_KEY_H)){horror=!horror;horrorTime=0;sound("horror");}if(horror)horrorTime+=dt;
if(tap(w,GLFW_KEY_V)&&active<0){third=!third;viewMode=3;sound("camera");}if(tap(w,GLFW_KEY_1))selectView(0);if(tap(w,GLFW_KEY_2))selectView(1);if(tap(w,GLFW_KEY_3))selectView(2);if(tap(w,GLFW_KEY_4))selectView(3);bool interact=tap(w,GLFW_KEY_E);
if(active>=0){inspectTime+=dt;if(inspectTime>=5){active=-1;inspectTime=0;}return;}
if(glfwGetKey(w,GLFW_KEY_LEFT)==GLFW_PRESS)yaw-=1.6f*dt;if(glfwGetKey(w,GLFW_KEY_RIGHT)==GLFW_PRESS)yaw+=1.6f*dt;if(glfwGetKey(w,GLFW_KEY_UP)==GLFW_PRESS)pitch=clamp(pitch+dt,-.8f,.8f);if(glfwGetKey(w,GLFW_KEY_DOWN)==GLFW_PRESS)pitch=clamp(pitch-dt,-.8f,.8f);
V3 f={sinf(yaw),0,-cosf(yaw)},r={cosf(yaw),0,sinf(yaw)},step{};if(glfwGetKey(w,GLFW_KEY_W)==GLFW_PRESS)step=step+f;if(glfwGetKey(w,GLFW_KEY_S)==GLFW_PRESS)step=step-f;if(glfwGetKey(w,GLFW_KEY_D)==GLFW_PRESS)step=step+r;if(glfwGetKey(w,GLFW_KEY_A)==GLFW_PRESS)step=step-r;step=norm(step)*(3*dt);V3 next=player+step;player.x=clamp(next.x,-6.1f,6.1f);player.z=clamp(next.z,-5.1f,5.1f);static float lastBump=-1;if((next.x!=player.x||next.z!=player.z)&&timeNow-lastBump>.65f){sound("boundary");lastBump=timeNow;}if(interact)startInspect();}

std::vector<float> ui;
void rect(float x,float y,float X,float Y,float r,float g,float b){float v[]={x,y,r,g,b,X,y,r,g,b,X,Y,r,g,b,x,y,r,g,b,X,Y,r,g,b,x,Y,r,g,b};ui.insert(ui.end(),v,v+30);}
const char* letter(char c){
switch(c){
case 'A':return "01110/10001/10001/11111/10001/10001/10001"; case 'B':return "11110/10001/10001/11110/10001/10001/11110";
case 'C':return "01111/10000/10000/10000/10000/10000/01111"; case 'D':return "11110/10001/10001/10001/10001/10001/11110";
case 'E':return "11111/10000/10000/11110/10000/10000/11111"; case 'F':return "11111/10000/10000/11110/10000/10000/10000";
case 'G':return "01111/10000/10000/10111/10001/10001/01111"; case 'H':return "10001/10001/10001/11111/10001/10001/10001";
case 'I':return "111/010/010/010/010/010/111"; case 'J':return "00111/00010/00010/00010/10010/10010/01100";
case 'K':return "10001/10010/10100/11000/10100/10010/10001"; case 'L':return "10000/10000/10000/10000/10000/10000/11111";
case 'M':return "10001/11011/10101/10101/10001/10001/10001"; case 'N':return "10001/11001/10101/10011/10001/10001/10001";
case 'O':return "01110/10001/10001/10001/10001/10001/01110"; case 'P':return "11110/10001/10001/11110/10000/10000/10000";
case 'Q':return "01110/10001/10001/10001/10101/10010/01101"; case 'R':return "11110/10001/10001/11110/10100/10010/10001";
case 'S':return "01111/10000/10000/01110/00001/00001/11110"; case 'T':return "11111/00100/00100/00100/00100/00100/00100";
case 'U':return "10001/10001/10001/10001/10001/10001/01110"; case 'V':return "10001/10001/10001/10001/10001/01010/00100";
case 'W':return "10001/10001/10001/10101/10101/10101/01010"; case 'X':return "10001/10001/01010/00100/01010/10001/10001";
case 'Y':return "10001/10001/01010/00100/00100/00100/00100"; case 'Z':return "11111/00001/00010/00100/01000/10000/11111";
case '0':return "01110/10001/10011/10101/11001/10001/01110"; case '1':return "00100/01100/00100/00100/00100/00100/01110";
case '2':return "01110/10001/00001/00010/00100/01000/11111"; case '3':return "11110/00001/00001/01110/00001/00001/11110";
case '4':return "00010/00110/01010/10010/11111/00010/00010"; case '5':return "11111/10000/10000/11110/00001/00001/11110";
case '6':return "01111/10000/10000/11110/10001/10001/01110"; case '7':return "11111/00001/00010/00100/01000/01000/01000";
case '8':return "01110/10001/10001/01110/10001/10001/01110"; case '9':return "01110/10001/10001/01111/00001/00001/11110";
default:return "00000/00000/00000/00000/00000/00000/00000";
}}
void text(float x,float y,float s,std::string t,float r=.9f,float g=.88f,float b=.8f){for(char c:t){if(c==' '){x+=s*6;continue;}const char*bits=letter(c);int row=0,col=0;for(const char*q=bits;*q;q++){if(*q=='/'){row++;col=0;continue;}if(*q=='1')rect(x+col*s,y-row*s,x+(col+1)*s,y-(row+1)*s,r,g,b);col++;}x+=s*6;}}
struct Button{const char*name;int mode;float l,r;};Button buttons[]={{"TOP",0,.48f,.59f},{"FRONT",1,.60f,.73f},{"SIDE",2,.74f,.85f},{"PERSPECTIVE",3,.86f,.99f}};
void mouse(GLFWwindow*w,int button,int action,int){if(button!=GLFW_MOUSE_BUTTON_LEFT||action!=GLFW_PRESS)return;double x,y;glfwGetCursorPos(w,&x,&y);int ww,hh;glfwGetWindowSize(w,&ww,&hh);if(ww<=0||hh<=0)return;float nx=(float)x/ww,ny=1-(float)y/hh;for(auto b:buttons)if(nx>=b.l&&nx<=b.r&&ny>=.96f && ny<=.995f)selectView(b.mode);}
void drawUI(){ui.clear();rect(-1,.9f,1,1,.035f,.045f,.065f);for(auto b:buttons){bool selected=viewMode==b.mode;rect(b.l*2-1,.92f,b.r*2-1,.99f,selected?.25f:.09f,selected?.23f:.105f,selected?.17f:.12f);if(selected)rect(b.l*2-1,.92f,b.r*2-1,.926f,.72f,.53f,.29f);text(b.l*2-.96f,.97f,.0031f,b.name);}
text(-.97f,.86f,.0042f,room==0?"HAUNTED LIBRARY":"OLD BOILER ROOM",.94f,.83f,.64f);text(-.97f,.80f,.0031f,"WASD MOVE  ARROWS LOOK  E INSPECT  TAB ROOM  V CAMERA  H HORROR",.75f,.78f,.82f);
int nearbyIndex=nearestInspect();if(active>=0||nearbyIndex>=0){int index=active>=0?active:nearbyIndex;std::string name=props[room][inspect[room][index].prop].name;for(char& c:name){if(c=='_')c=' ';else if(c>='a'&&c<='z')c-=32;}rect(-.48f,-.94f,.48f,-.75f,.07f,.08f,.09f);text(-.43f,-.78f,.0034f,name,1,.85f,.5f);text(-.43f,-.86f,.003f,active>=0?"INSPECTING":"PRESS E TO INSPECT");}if(horror)text(-.13f,-.86f,.004f,"HORROR MODE",.95f,.25f,.24f);
glUseProgram(uiProgram);glBindVertexArray(uiVAO);glBindBuffer(GL_ARRAY_BUFFER,uiVBO);glBufferData(GL_ARRAY_BUFFER,ui.size()*sizeof(float),ui.data(),GL_DYNAMIC_DRAW);glDrawArrays(GL_TRIANGLES,0,(GLsizei)(ui.size()/5));}
bool overviewView(){return viewMode!=3 && active<0;}
// Fit the projected room bounds, not a guessed zoom level.
Mat overviewProjection(V3 eye,V3 target,V3 up,float aspect){
    V3 f=norm(target-eye), r=norm(cross(f,up)), u=cross(r,f);
    float minX=1e6f,maxX=-1e6f,minY=1e6f,maxY=-1e6f;
    for(float x : {-7.2f,7.2f}) for(float y : {-.35f,4.8f}) for(float z : {-6.2f,6.2f}){
        V3 d=V3{x,y,z}-eye;
        float px=dot(r,d),py=dot(u,d); minX=std::min(minX,px);maxX=std::max(maxX,px);minY=std::min(minY,py);maxY=std::max(maxY,py);
    }
    float cx=(minX+maxX)*.5f,cy=(minY+maxY)*.5f;
    float half=std::max((maxY-minY)*.5f,(maxX-minX)*.5f/aspect)*1.045f;
    return ortho(cx-half*aspect,cx+half*aspect,cy-half,cy+half,.1f,80);
}
void drawRoom(){
    auto surface=[&](float v){glUniform1f(glGetUniformLocation(world,"surface"),v);};
    bool overview=overviewView();
    surface(1); drawCube({0,-.10f,0},{14,.20f,12});
    // Only the wall opposite the overview camera is full height.
    // Top view has no full-height walls or ceiling.
    auto wallZ=[&](float z,bool full){float h=full?4.65f:.18f;surface(2);drawCube({0,h/2,z},{14,h,.3f});surface(3);drawCube({0,.12f,z},{14,.24f,.36f});if(full){drawCube({0,1.0f,z},{14,.09f,.36f});drawCube({0,4.48f,z},{14,.16f,.39f});for(int i=-6;i<=6;i+=2)drawCube({(float)i,.55f,z},{.055f,.85f,.38f});}};
    auto wallX=[&](float x,bool full){float h=full?4.65f:.18f;surface(2);drawCube({x,h/2,0},{.3f,h,12});surface(3);drawCube({x,.12f,0},{.36f,.24f,12});if(full){drawCube({x,1.0f,0},{.36f,.09f,12});drawCube({x,4.48f,0},{.39f,.16f,12});for(int i=-5;i<=5;i+=2)drawCube({x,.55f,(float)i},{.38f,.85f,.055f});}};
    wallZ(-6,!overview||viewMode==1);wallZ(6,!overview);
    wallX(-7,!overview||viewMode==2);wallX(7,!overview);
    
    if(!overview&&active<0){surface(2);drawCube({0,4.8f,0},{14,.15f,12});}
    surface(0);
}
Mat rotateX(float a){Mat m=ident();m.a[5]=m.a[10]=cosf(a);m.a[6]=sinf(a);m.a[9]=-sinf(a);return m;}
void part(Mat parent,V3 p,V3 size,V3 tint,float angle=0,float glow=1){uniformVec(world,"materialTint",tint);glUniform1f(glGetUniformLocation(world,"customMaterial"),glow);drawMesh(cube,mul(mul(mul(parent,translate(p)),rotateX(angle)),scale(size)));glUniform1f(glGetUniformLocation(world,"customMaterial"),0);}
void details(Prop &p,Mat m){
 if(p.name=="bookcase") {for(int shelf=0;shelf<3;shelf++)for(int j=0;j<6;j++){float h=.30f+.07f*((j+shelf)%3);V3 colors[]={{.30f,.07f,.045f},{.12f,.24f,.20f},{.35f,.25f,.10f},{.12f,.16f,.27f}};part(m,{-.37f+j*.145f,-.78f+shelf*.64f+h/2,.23f},{.12f,h,.22f},colors[(j+shelf)%4]);}}
 if(p.name=="reading_table"||p.name=="workbench"){part(m,{-.28f,.69f,0},{.32f,.055f,.24f},{.48f,.39f,.22f});part(m,{-.28f,.725f,0},{.34f,.018f,.25f},{.20f,.06f,.04f});}
 if(p.name=="candle_stand"){for(int i=-1;i<=1;i++){part(m,{i*.17f,.85f,0},{.075f,.23f,.075f},{.83f,.72f,.47f});part(m,{i*.17f,1.01f+.025f*sinf(timeNow*9+i),0},{.045f,.09f,.045f},{1,.65f,.15f},0,2);}}
 if(p.name=="portrait_frame"){part(m,{0,0,.12f},{.65f,.85f,.025f},{.12f,.18f,.16f});part(m,{0,.14f,.145f},{.22f,.27f,.025f},{.52f,.39f,.27f});part(m,{0,-.18f,.145f},{.43f,.32f,.025f},{.20f,.12f,.09f});}
}
void decor(){Mat m=ident();if(room==0){part(m,{0,.012f,0},{4.1f,.024f,2.5f},{.25f,.065f,.055f});for(float x:{-1.95f,1.95f})part(m,{x,.028f,0},{.055f,.012f,2.4f},{.61f,.42f,.19f});for(float z:{-1.15f,1.15f})part(m,{0,.028f,z},{3.9f,.012f,.055f},{.61f,.42f,.19f});for(float x:{-1.65f,1.65f})for(float z:{-.88f,.88f}){part(m,{x,.031f,z},{.22f,.008f,.22f},{.52f,.30f,.12f});part(m,{x,.036f,z},{.12f,.008f,.12f},{.22f,.07f,.05f});}for(int i=-3;i<=3;i++){part(m,{i*.42f,.032f,0},{.19f,.008f,.19f},{.48f,.28f,.12f});part(m,{i*.42f,.037f,0},{.10f,.008f,.10f},{.24f,.07f,.05f});}for(float x:{-1.78f,1.78f})part(m,{x,.031f,0},{.025f,.008f,2.1f},{.46f,.27f,.12f});}else{for(int i=0;i<5;i++)part(m,{-5.5f+i*.35f,2.7f,-5.72f},{.18f,2.7f,.18f},{.22f,.25f,.25f});}}

void estateDecor(){
 Mat m=ident(); V3 walnut{.22f,.105f,.045f}, trim{.38f,.22f,.09f}, gold{.61f,.43f,.19f}, dark{.075f,.10f,.09f};
 auto B=[&](V3 p,V3 sz,V3 c){part(m,p,sz,c);};
 bool back=!overviewView()||viewMode==1, left=!overviewView()||viewMode==2;
 if(room==0){
 // Tall built-in bookcases, mounted flush against the rear wall.
 if(back){for(float x:{-2.65f,2.15f}){
 B({x,2.55f,-5.65f},{1.25f,2.7f,.22f},walnut);
 for(float dx:{-.62f,.62f})B({x+dx,2.55f,-5.43f},{.12f,2.8f,.40f},trim);
 for(int k=0;k<5;k++){float y=1.25f+k*.65f;B({x,y,-5.43f},{1.32f,.10f,.42f},trim);if(k<4)for(int j=0;j<7;j++){float h=.30f+.055f*((j+k)%4);V3 cs[]={{.25f,.055f,.035f},{.12f,.22f,.17f},{.31f,.23f,.09f},{.09f,.13f,.23f}};B({x-.49f+j*.16f,y+.05f+h/2,-5.36f},{.13f,h,.22f},cs[(j+k)%4]);B({x-.49f+j*.16f,y+.13f,-5.24f},{.10f,.022f,.012f},gold);}}
 }
 for(float x:{-5.65f,4.75f}){B({x,3.05f,-5.79f},{.18f,.65f,.14f},gold);B({x,3.28f,-5.55f},{.30f,.08f,.42f},gold);B({x,3.44f,-5.50f},{.11f,.25f,.11f},{.78f,.68f,.46f});part(m,{x,3.61f,-5.50f},{.065f,.12f,.065f},{1,.61f,.16f},0,2);}}
 if(left){B({-6.79f,2.85f,-.8f},{.12f,2.5f,2.4f},walnut);B({-6.70f,2.85f,-.8f},{.08f,2.22f,2.12f},{.09f,.17f,.24f});for(float z:{-1.85f,-.8f,.25f})B({-6.63f,2.85f,z},{.10f,2.25f,.07f},trim);B({-6.63f,2.85f,-.8f},{.10f,.08f,2.2f},trim);for(float z:{-2.02f,.42f})for(int i=0;i<5;i++)B({-6.49f+.035f*(i%2),2.85f,z+i*.065f},{.16f,2.65f,.09f},{.24f,.045f,.055f});}
 // Inlaid carpet medallion and border, kept flush to floor.
 for(int i=0;i<16;i++){float a=i*PI/8;Mat r=mul(translate({0,.043f,0}),rotateY(a));part(r,{0,0,.56f},{.045f,.008f,.35f},gold);part(r,{0,0,.75f},{.13f,.008f,.07f},gold);}
 }else{
 V3 iron{.19f,.23f,.24f}, rust{.34f,.17f,.075f};
 if(back){for(float y:{2.8f,3.65f}){B({0,y,-5.65f},{12,.16f,.18f},iron);for(int i=-5;i<=5;i+=2)B({(float)i,y,-5.65f},{.12f,.26f,.27f},rust);}for(float x:{-5.8f,5.8f})B({x,2.3f,-5.65f},{.20f,4.3f,.22f},iron);}
 if(left){for(float y:{2.9f,3.5f})B({-6.65f,y,0},{.20f,.20f,11},iron);}
 }
}
void estateDetails(Prop&p,Mat m){
 V3 brass{.62f,.43f,.18f}, wood{.24f,.115f,.055f}, leather{.20f,.045f,.035f};
 if(p.name=="chair"){part(m,{0,.06f,0},{.52f,.09f,.48f},leather);}
 if(p.name=="reading_table"||p.name=="workbench"){part(m,{0,.45f,.38f},{.70f,.18f,.035f},wood);part(m,{0,.45f,.41f},{.13f,.045f,.045f},brass);}
 if(p.name=="coffin"||p.name=="storage_chest"){for(float x:{-.43f,.43f})part(m,{x,.36f,0},{.055f,.035f,.65f},brass);part(m,{0,.15f,.37f},{.14f,.17f,.05f},brass);}
 if(p.name=="grandfather_clock"){part(m,{0,.66f,.26f},{.36f,.36f,.035f},brass);part(m,{0,.66f,.29f},{.29f,.29f,.02f},{.73f,.65f,.46f});part(m,{0,.72f,.31f},{.025f,.13f,.012f},wood);part(m,{.05f,.66f,.32f},{.12f,.025f,.012f},wood);}
}
float walkPhase=0,walkAmount=0;
void drawTraveler(){if(!third&&viewMode==3&&active<0)return;Mat m=mul(translate(player),rotateY(-yaw));V3 coat{.19f,.24f,.20f},pants{.13f,.15f,.18f},skin{.64f,.45f,.32f},boot{.075f,.055f,.04f};float swing=sinf(walkPhase)*walkAmount*.38f;part(m,{0,1.16f,0},{.19f,.12f,.20f},skin);part(m,{0,.94f,-.145f},{.035f,.42f,.018f},{.38f,.32f,.22f});part(m,{0,.72f,-.155f},{.09f,.065f,.025f},{.65f,.48f,.22f});part(m,{0,.92f,0},{.43f,.55f,.27f},coat);part(m,{0,1.31f,0},{.25f,.29f,.25f},skin);part(m,{0,1.46f,0},{.28f,.10f,.28f},{.12f,.075f,.045f});part(m,{0,.68f,0},{.43f,.08f,.29f},boot);part(m,{0,.98f,.18f},{.32f,.38f,.18f},{.29f,.19f,.10f});for(int i:{-1,1}){Mat leg=mul(mul(m,translate({i*.12f,.65f,0})),rotateX(i*swing));part(leg,{0,-.27f,0},{.19f,.54f,.20f},pants);part(leg,{0,-.58f,-.045f},{.20f,.13f,.31f},boot);Mat arm=mul(mul(m,translate({i*.29f,1.14f,0})),rotateX(-i*swing));part(arm,{0,-.19f,0},{.15f,.38f,.17f},coat);part(arm,{0,-.42f,0},{.13f,.13f,.14f},skin);part(m,{i*.065f,1.34f,-.13f},{.035f,.025f,.012f},boot);}}

int main(){char exePath[MAX_PATH]{};GetModuleFileNameA(nullptr,exePath,MAX_PATH);std::string folder=exePath;size_t slash=folder.find_last_of("\\/");if(slash!=std::string::npos){folder.resize(slash);_chdir(folder.c_str());}if(!glfwInit())return -1;glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);GLFWwindow*w=glfwCreateWindow(WIDTH,HEIGHT,"The Hollow House - Estate V9",nullptr,nullptr);if(!w){glfwTerminate();return -1;}glfwMakeContextCurrent(w);glfwSwapInterval(1);if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){glfwTerminate();return -1;}glfwSetMouseButtonCallback(w,mouse);
world=program(vs,fs);uiProgram=program(uvs,ufs);setupWorld();cube=makeCube();glGenVertexArrays(1,&uiVAO);glGenBuffers(1,&uiVBO);glBindVertexArray(uiVAO);glBindBuffer(GL_ARRAY_BUFFER,uiVBO);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)0);glEnableVertexAttribArray(0);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(2*sizeof(float)));glEnableVertexAttribArray(1);glEnable(GL_DEPTH_TEST);
double before=glfwGetTime();while(!glfwWindowShouldClose(w)){double now=glfwGetTime();float dt=(float)(now-before);before=now;dt=std::min(dt,.05f);V3 oldPlayer=player;update(w,dt);float moved=sqrtf(dot(player-oldPlayer,player-oldPlayer));walkAmount+=( (moved>.001f?1.0f:0.0f)-walkAmount)*std::min(1.0f,dt*12);walkPhase+=moved*9;glfwGetFramebufferSize(w,&winW,&winH);glViewport(0,0,winW,winH);glClearColor(horror?.025f:.07f,horror?.035f:.075f,horror?.045f:.095f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
V3 cam=cameraPos(),target=cameraTarget();
if(winW<=0||winH<=0){glfwPollEvents();continue;}
bool overview=overviewView();
if(horror&&!overview){cam.x+=sinf(horrorTime*17)*.045f;cam.y+=sinf(horrorTime*23)*.025f;}
V3 up=overview&&viewMode==0?V3{0,0,-1}:V3{0,1,0};
int bottom=overview?int(winH*.035f):0, sceneHeight=overview?std::max(1,int(winH*.84f)):winH;
glViewport(0,bottom,winW,sceneHeight);
float aspect=(float)winW/sceneHeight;
Mat proj=overview?overviewProjection(cam,target,up,aspect):perspective(PI/3,aspect,.1f,60);
Mat view=lookAt(cam,target,up);
glUseProgram(world);glUniform1f(glGetUniformLocation(world,"overview"),overview?1.0f:0.0f);uniformMat(world,"view",view);uniformMat(world,"projection",proj);uniformVec(world,"cameraPos",cam);uniformVec(world,"sunDir",{-.3f,-1,-.2f});uniformVec(world,"sunColor",{.38f,.42f,.48f});uniformVec(world,"pointPos",{0,3.9f,-1.5f});uniformVec(world,"pointColor",horror?V3{.6f,.12f,.15f}:V3{1.15f,.83f,.55f});uniformVec(world,"spotPos",cam);uniformVec(world,"spotDir",norm(target-cam));glUniform1f(glGetUniformLocation(world,"horror"),horror?1.0f:0.0f);glUniform1f(glGetUniformLocation(world,"flicker"),horror?.55f+.45f*fabsf(sinf(horrorTime*13)):1);glUniform1i(glGetUniformLocation(world,"image"),0);
glUniform1f(glGetUniformLocation(world,"roomStyle"),(float)room);glUniform1f(glGetUniformLocation(world,"surface"),0.0f);drawRoom();decor();estateDecor();
if(true){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);glUniform1f(glGetUniformLocation(world,"surface"),4.0f);for(const auto& p:props[room]){if(p.name=="portrait_frame"||p.name=="wall_clock")continue;drawCube({p.p.x,.008f,p.p.z},{p.size*1.45f,.006f,p.size*1.15f});}drawCube({player.x,.009f,player.z},{.8f,.006f,.65f});glDepthMask(GL_TRUE);glDisable(GL_BLEND);glUniform1f(glGetUniformLocation(world,"surface"),0.0f);}
for(int i=0;i<(int)props[room].size();i++){Prop&p=props[room][i];bool interacting=active>=0&&inspect[room][active].prop==i;Mat pm=modelMatrix(p,inspectTime,interacting);drawMesh(models[p.name],pm);details(p,pm);estateDetails(p,pm);}drawTraveler();glViewport(0,0,winW,winH);glDisable(GL_DEPTH_TEST);drawUI();glEnable(GL_DEPTH_TEST);glfwSwapBuffers(w);glfwPollEvents();}
for(auto p:models){glDeleteVertexArrays(1,&p.second.vao);glDeleteBuffers(1,&p.second.vbo);glDeleteTextures(1,&p.second.texture);}glfwDestroyWindow(w);glfwTerminate();return 0;}





