#define NOMINMAX
#include <windows.h>
#include <direct.h>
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
uniform vec3 cameraPos,sunDir,sunColor,pointPos,pointColor,spotPos,spotDir;uniform float horror,flicker;
vec3 lightTerm(vec3 L,vec3 lc,float power,vec3 base,vec3 n,vec3 v){float d=max(dot(n,L),0);float s=pow(max(dot(v,reflect(-L,n)),0),20);return base*(.12+d*power)*lc+lc*s*.17;}
void main(){vec3 base=texture(image,uv).rgb,n=normalize(wn),v=normalize(cameraPos-wp);
vec3 sun=lightTerm(normalize(-sunDir),sunColor,.38,base,n,v);
vec3 delta=pointPos-wp;float fade=1/(1+.05*length(delta)+.016*dot(delta,delta));
vec3 lamp=lightTerm(normalize(delta),pointColor,.8,base,n,v)*fade;
vec3 toLamp=normalize(spotPos-wp);float cone=smoothstep(.78,.91,dot(normalize(-spotDir),toLamp));
vec3 spot=lightTerm(toLamp,vec3(.72,.82,1),1,base,n,v)*cone/(1+.025*length(spotPos-wp));
color=vec4((sun+lamp+spot)*mix(1,.7+.3*flicker,horror),1);})GLSL";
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
int room=0,viewMode=3;bool third=false,horror=false;V3 player{0,0,3.6f};float yaw=0,pitch=0,timeNow=0,horrorTime=0,inspectTime=0;int active=-1;V3 savedCamera{};
GLuint world=0,uiProgram=0,uiVAO=0,uiVBO=0;int winW=WIDTH,winH=HEIGHT;bool previousKey[GLFW_KEY_LAST+1]{};
bool tap(GLFWwindow*w,int k){bool d=glfwGetKey(w,k)==GLFW_PRESS,v=d&&!previousKey[k];previousKey[k]=d;return v;}
float clamp(float x,float a,float b){return std::max(a,std::min(x,b));}
V3 forward(){return norm({sinf(yaw)*cosf(pitch),sinf(pitch),-cosf(yaw)*cosf(pitch)});}
void uniformMat(GLuint p,const char*n,Mat m){glUniformMatrix4fv(glGetUniformLocation(p,n),1,GL_FALSE,m.a);}
void uniformVec(GLuint p,const char*n,V3 v){glUniform3f(glGetUniformLocation(p,n),v.x,v.y,v.z);}

GLuint texture(const std::string&path){std::ifstream f(path);std::string kind;int w,h,maxv;if(!(f>>kind>>w>>h>>maxv)||kind!="P3"||w<1||h<1){unsigned char d[]={150,130,110};GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,d);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);return t;}
std::vector<unsigned char> data((size_t)w*h*3);for(auto&c:data){int q=0;f>>q;c=(unsigned char)clamp((float)q,0,255);}
GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,data.data());glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);return t;}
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
Mat modelMatrix(Prop&p,float t){float extra=p.anim==1?t:(p.anim==2?sinf(t*2)*.15f:0);return mul(mul(translate(p.p),rotateY(p.yaw+extra)),scale({p.size,p.size,p.size}));}
void setupWorld(){
const char* names[]={"traveler","bookcase","reading_table","chair","coffin","candle_stand","portrait_frame","globe","grandfather_clock","boiler","workbench","gear_stand","pipe_stack","storage_chest","armor_stand","cauldron","wall_clock"};
for(auto n:names)models[n]=loadOBJ(std::string("Assets/Models/")+n+".obj",std::string("Assets/Textures/")+n+".ppm");
add(0,"bookcase",{-4.5f,1.2f,-4.7f},0,1.25f,1);add(0,"reading_table",{-1.5f,.8f,-2.8f},.4f,1.15f,2);add(0,"chair",{1.2f,.65f,-4.4f},-.3f,1.05f);add(0,"coffin",{4.5f,.7f,-4.4f},.2f,1.2f);add(0,"candle_stand",{-4.6f,.8f,1.4f},0,1.15f);add(0,"portrait_frame",{-.5f,2.6f,-5.55f},0,1.1f);add(0,"globe",{3.1f,.9f,1.8f},.3f,1.1f);add(0,"grandfather_clock",{5.2f,1.5f,2.6f},0,1.1f);
add(1,"boiler",{-4.5f,1.4f,-4.5f},0,1.2f,2);add(1,"workbench",{-1.6f,.85f,-4.5f},0,1.25f);add(1,"gear_stand",{2,1.2f,-4.2f},0,1.2f,1);add(1,"pipe_stack",{5,1.6f,-4.4f},0,1.1f);add(1,"storage_chest",{-4.5f,.8f,1.3f},.2f,1.15f);add(1,"armor_stand",{-.8f,1.1f,1.7f},0,1.2f);add(1,"cauldron",{2.6f,.85f,1.6f},0,1.15f,2);add(1,"wall_clock",{5.2f,2.8f,1.7f},0,1,1);
inspect[0]={{0,3,.52f,{0,2.2f,2.7f},{0,1.3f,0}},{1,2.7f,.58f,{0,1.8f,2.5f},{0,.8f,0}}};
inspect[1]={{0,2.6f,.55f,{0,2,2.5f},{0,1.2f,0}},{2,2.5f,.62f,{0,1.7f,2.1f},{0,.8f,0}}};
}
V3 cameraPos(){V3 d=forward();if(active>=0&&inspectTime<2.2f){auto q=inspect[room][active];V3 end=props[room][q.prop].p+q.cameraOffset;float t=clamp(inspectTime/1.2f,0,1);t=t*t*(3-2*t);return savedCamera*(1-t)+end*t;}if(viewMode==0)return{player.x,15,player.z+.01f};if(viewMode==1)return{player.x,2.2f,12};if(viewMode==2)return{12,2.2f,player.z};if(third)return player-d*3.2f+V3{0,1.6f,0};return player+V3{0,1.55f,0};}
V3 cameraTarget(){if(active>=0&&inspectTime<2.2f){auto q=inspect[room][active];return props[room][q.prop].p+q.targetOffset;}if(viewMode==0)return{player.x,0,player.z};if(viewMode==1)return{player.x,1.4f,0};if(viewMode==2)return{0,1.4f,player.z};if(third)return player+V3{0,1.1f,0};return cameraPos()+forward();}
void startInspect(){V3 d=forward();int best=-1;float bestAim=-1;for(int i=0;i<(int)inspect[room].size();i++){auto q=inspect[room][i];V3 delta=props[room][q.prop].p-(player+V3{0,1.4f,0});float len=sqrtf(dot(delta,delta)),aim=dot(norm(delta),d);if(len<q.range&&aim>q.angle&&aim>bestAim){best=i;bestAim=aim;}}if(best>=0){active=best;inspectTime=0;savedCamera=cameraPos();}}
void update(GLFWwindow*w,float dt){timeNow+=dt;if(tap(w,GLFW_KEY_TAB)){room=1-room;player={0,0,3.6f};active=-1;}if(tap(w,GLFW_KEY_V))third=!third;if(tap(w,GLFW_KEY_H)){horror=!horror;horrorTime=0;}if(tap(w,GLFW_KEY_1))viewMode=0;if(tap(w,GLFW_KEY_2))viewMode=1;if(tap(w,GLFW_KEY_3))viewMode=2;if(tap(w,GLFW_KEY_4))viewMode=3;
if(active>=0){inspectTime+=dt;if(inspectTime>5){active=-1;inspectTime=0;}return;}
if(glfwGetKey(w,GLFW_KEY_LEFT)==GLFW_PRESS)yaw-=1.6f*dt;if(glfwGetKey(w,GLFW_KEY_RIGHT)==GLFW_PRESS)yaw+=1.6f*dt;if(glfwGetKey(w,GLFW_KEY_UP)==GLFW_PRESS)pitch=clamp(pitch+dt,-.8f,.8f);if(glfwGetKey(w,GLFW_KEY_DOWN)==GLFW_PRESS)pitch=clamp(pitch-dt,-.8f,.8f);
V3 f={sinf(yaw),0,-cosf(yaw)},r={cosf(yaw),0,sinf(yaw)},step{};float speed=3*dt;if(glfwGetKey(w,GLFW_KEY_W)==GLFW_PRESS)step=step+f*speed;if(glfwGetKey(w,GLFW_KEY_S)==GLFW_PRESS)step=step-f*speed;if(glfwGetKey(w,GLFW_KEY_D)==GLFW_PRESS)step=step+r*speed;if(glfwGetKey(w,GLFW_KEY_A)==GLFW_PRESS)step=step-r*speed;player.x=clamp(player.x+step.x,-6.1f,6.1f);player.z=clamp(player.z+step.z,-5.1f,5.1f);if(tap(w,GLFW_KEY_E))startInspect();if(horror)horrorTime+=dt;}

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
void mouse(GLFWwindow*w,int button,int action,int){if(button!=GLFW_MOUSE_BUTTON_LEFT||action!=GLFW_PRESS)return;double x,y;glfwGetCursorPos(w,&x,&y);float nx=(float)x/winW,ny=1-(float)y/winH;for(auto b:buttons)if(nx>=b.l&&nx<=b.r&&ny>.91f)viewMode=b.mode;}
void drawUI(){ui.clear();rect(-1,.9f,1,1,.035f,.045f,.065f);for(auto b:buttons){float c=viewMode==b.mode?.48f:.18f;rect(b.l*2-1,.92f,b.r*2-1,.99f,.2f+c,.22f+c,.26f+c);text(b.l*2-.96f,.97f,.0031f,b.name);}
text(-.97f,.86f,.0042f,room==0?"HAUNTED LIBRARY":"OLD BOILER ROOM",.82f,.82f,.77f);text(-.97f,.80f,.0031f,"WASD MOVE  ARROWS LOOK  E INSPECT  TAB ROOM  V CAMERA  H HORROR",.75f,.78f,.82f);
if(active>=0)text(-.34f,-.86f,.003f,"INSPECTING OBJECT - WAIT A MOMENT",1,.76f,.48f);else if(horror)text(-.13f,-.86f,.004f,"HORROR MODE",.95f,.25f,.24f);
glUseProgram(uiProgram);glBindVertexArray(uiVAO);glBindBuffer(GL_ARRAY_BUFFER,uiVBO);glBufferData(GL_ARRAY_BUFFER,ui.size()*sizeof(float),ui.data(),GL_DYNAMIC_DRAW);glDrawArrays(GL_TRIANGLES,0,(GLsizei)(ui.size()/5));}
void drawRoom(){drawCube({0,-.18f,0},{14,.18f,12});drawCube({0,4.8f,0},{14,.15f,12});drawCube({0,2.25f,-6},{14,4.8f,.3f});drawCube({0,2.25f,6},{14,4.8f,.3f});drawCube({-7,2.25f,0},{.3f,4.8f,12});drawCube({7,2.25f,0},{.3f,4.8f,12});for(int i=0;i<4;i++)drawCube({-4.5f+i*3,4.3f,0},{.12f,.16f,.12f});}
void drawTraveler(){if(!third&&viewMode==3&&active<0)return;Mat m=mul(mul(translate(player+V3{0,.33f,0}),rotateY(yaw)),scale({.72f,.9f,.72f}));drawMesh(models["traveler"],m);}

int main(){char exePath[MAX_PATH]{};GetModuleFileNameA(nullptr,exePath,MAX_PATH);std::string folder=exePath;size_t slash=folder.find_last_of("\\/");if(slash!=std::string::npos){folder.resize(slash);_chdir(folder.c_str());}if(!glfwInit())return -1;glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);GLFWwindow*w=glfwCreateWindow(WIDTH,HEIGHT,"The Hollow House - 3D World Navigation",nullptr,nullptr);if(!w){glfwTerminate();return -1;}glfwMakeContextCurrent(w);glfwSwapInterval(1);if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){glfwTerminate();return -1;}glfwSetMouseButtonCallback(w,mouse);
world=program(vs,fs);uiProgram=program(uvs,ufs);setupWorld();cube=makeCube();glGenVertexArrays(1,&uiVAO);glGenBuffers(1,&uiVBO);glBindVertexArray(uiVAO);glBindBuffer(GL_ARRAY_BUFFER,uiVBO);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)0);glEnableVertexAttribArray(0);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(2*sizeof(float)));glEnableVertexAttribArray(1);glEnable(GL_DEPTH_TEST);
double before=glfwGetTime();while(!glfwWindowShouldClose(w)){double now=glfwGetTime();float dt=(float)(now-before);before=now;dt=std::min(dt,.05f);update(w,dt);glfwGetFramebufferSize(w,&winW,&winH);glViewport(0,0,winW,winH);glClearColor(horror?.025f:.07f,horror?.035f:.075f,horror?.045f:.095f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
V3 cam=cameraPos(),target=cameraTarget();if(horror){cam.x+=sinf(horrorTime*17)*.045f;cam.y+=sinf(horrorTime*23)*.025f;}Mat proj=perspective(PI/3,(float)winW/(float)winH,.1f,60),view=lookAt(cam,target,viewMode==0?V3{0,0,-1}:V3{0,1,0});
glUseProgram(world);uniformMat(world,"view",view);uniformMat(world,"projection",proj);uniformVec(world,"cameraPos",cam);uniformVec(world,"sunDir",{-.3f,-1,-.2f});uniformVec(world,"sunColor",{.38f,.42f,.48f});uniformVec(world,"pointPos",{sinf(timeNow*.6f)*3,3.9f,cosf(timeNow*.6f)*2});uniformVec(world,"pointColor",horror?V3{.6f,.12f,.15f}:V3{.6f,.5f,.35f});uniformVec(world,"spotPos",cam);uniformVec(world,"spotDir",norm(target-cam));glUniform1f(glGetUniformLocation(world,"horror"),horror?1.0f:0.0f);glUniform1f(glGetUniformLocation(world,"flicker"),horror?.55f+.45f*fabsf(sinf(horrorTime*13)):1);glUniform1i(glGetUniformLocation(world,"image"),0);
drawRoom();for(int i=0;i<(int)props[room].size();i++){Prop&p=props[room][i];float anim=0;if(active>=0&&inspect[room][active].prop==i)anim=inspectTime*1.8f;if(horror)anim=timeNow*.22f;drawMesh(models[p.name],modelMatrix(p,anim));}drawTraveler();glDisable(GL_DEPTH_TEST);drawUI();glEnable(GL_DEPTH_TEST);glfwSwapBuffers(w);glfwPollEvents();}
for(auto p:models){glDeleteVertexArrays(1,&p.second.vao);glDeleteBuffers(1,&p.second.vbo);glDeleteTextures(1,&p.second.texture);}glfwDestroyWindow(w);glfwTerminate();return 0;}





