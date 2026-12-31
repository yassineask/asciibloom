// ASCII Bloom | A garden made of type
#include <algorithm>
#include <cmath>
#include <cstdio>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string_view>
#include <vector>
#include "settings.h"
using namespace std;
constexpr int W=1080,H=1920,B=1920;
constexpr float pi=3.14159265f,tau=2*pi;
float t;
float sat(float a){return clamp(a,0.f,1.f);}
float S(float a,float b,float x=t){float k=sat((x-a)/(b-a));return k*k*(3-2*k);}
float sq(float x){return x*x;}
float hash01(unsigned n){n^=n>>16;n*=0x7feb352d;n^=n>>15;n*=0x846ca68b;n^=n>>16;return (n>>8)*(1.f/16777216);}
struct V{
    float x,y,z;
    V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
    V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
    V operator*(float a)const{return {x*a,y*a,z*a};}
    V& operator+=(V a){return *this=*this+a;}
    V rot(float a)const{return {x*cos(a)-y*sin(a),x*sin(a)+y*cos(a),z};}
    V tilt(float a)const{return {x,y*cos(a)-z*sin(a),y*sin(a)+z*cos(a)};}
};
template<class T>T mix(T a,T b,float k){return a+(b-a)*k;}
using RGB=V;
RGB gold{352,198,63},ivory{364,307,206},pink{360,46,119},aqua{63,278,230};
RGB heat(float f){return mix(gold,ivory,sat(f));}
V frame[H*W];
float depth[W*B/4];
unsigned char glyphs[41][95][1681],out[H*W*3];
vector<unsigned char> code;
void glyph(float x,float y,RGB c,char ch,int n){
    n=clamp(n,6,40);
    x-=n*.5f;y-=n*.5f;
    int a=floor(x),b=floor(y);
    if(a<0||a+n>=W||b<0||b+n>=B)return;
    float u=x-a,v=y-b;
    const auto m=glyphs[n][ch-32];
    for(int j=0;j<n;++j){
        V *p=frame+(b+j)*W+a;
        for(int i=0;i<n;++i){
            int q=m[j*n+i];if(q<6)continue;
            V l=c*(q/255.f);
            p[i]+=l*((1-u)*(1-v));p[i+1]+=l*(u*(1-v));
            p[i+W]+=l*((1-u)*v);p[i+W+1]+=l*(u*v);
        }
    }
}
struct Dot{V p,c;char ch;float size,rad;};
vector<Dot> dots;
float zoom,anchor,roll,tilt,wind,drift;
V screen(V p){
    p.y-=510;
    p=p.rot(roll)*zoom;
    p.x+=540+drift;p.y+=anchor;
    return p;
}
void dot(V p,RGB c,char ch,float size=11,float rad=3.6){
    if(p.x<1||p.x>=W-1||p.y<1||p.y>=B-1)return;
    dots.push_back({p,c,ch,size,rad});
    int x=p.x*.5f,y=p.y*.5f,r=round(rad*.48f);
    for(int j=max(0,y-r);j<=min(B/2-1,y+r);++j)
        for(int i=max(0,x-r);i<=min(W/2-1,x+r);++i){
            float &z=depth[j*(W/2)+i];
            z=max(z,p.z);
        }
}
void ink(V p,RGB c,char ch,float size=11,float rad=3.6){
    dot(screen(p),c,ch,size*zoom,rad*zoom);
}
void expose(bool mask=false){
    if(mask){
        for(int j=0;j<B;j++)for(int i=0;i<W;i++)
            if(depth[(j/2)*(W/2)+i/2]>-9000)
                frame[j*W+i]=frame[j*W+i]*.06;
    }
    for(auto &d:dots){
        auto [p,c,ch,n,r]=d;
        float dz=depth[int(p.y*.5f)*(W/2)+int(p.x*.5f)]-p.z;
        float k=S(2.9*r,.35*r,dz);
        if(k>.02)glyph(p.x,p.y,c*(k*.74f),ch,round(n));
    }
    dots.clear();
}
void star(V p,float l,RGB c,float light=1){
    if(l<1||p.x<0||p.x>W||p.y<0||p.y>B)return;
    int x=p.x,y=p.y;
    for(int j=max(0,int(y-l));j<=min(B-1,int(y+l));j++)
        for(int i=max(0,int(x-l));i<=min(W-1,int(x+l));i++){
            float a=abs(i-p.x),b=abs(j-p.y);
            float q=(a+b+2.7*a*b)/l;
            frame[j*W+i]+=c*(light*sq(sat(1-q))*(1.8f-0.6f*sat(q)));
        }
}
char mark(int seed,const string_view s){return s[int(hash01(seed)*s.size())];}
V bow{0,1022,-240};
// Rosa | petals open from the outside in
struct Rose {
    V center;
    float radius, lean, facing, start;
    int seed, shade;
};
Rose roses[]={
    {{0,510,80},226,-.08,.66,.22,73,0},
    {{-239,375,-95},154,-.55,.86,3.48,31,1},
    {{221,353,-96},162,.57,.89,3.88,45,2},
    {{-14,225,-171},140,.10,.81,4.37,78,0},
    {{290,602,-70},143,.81,.70,4.86,65,0},
    {{-281,621,-84},151,-.74,.77,5.16,27,2},
    {{28,733,-56},127,.31,.62,5.76,39,1}
};
V sway(V p){
    float w=(1022-p.y)/650;
    return p+V{wind*w+5*sin(t*1.92f+p.x*.012f)*w,4*cos(t*1.74f+p.x*.013f)*w,0};
}
RGB silk(int shade,float light){
    RGB shadow[]={ {66,1,24},{88,14,17},{49,5,62} };
    RGB body[]={ {310,24,99},{326,78,63},{252,32,157} };
    RGB edge[]={ {397,169,205},{403,214,155},{395,158,241} };
    return mix(mix(shadow[shade],body[shade],S(.05,.72,light)),
               edge[shade],S(.54,1.03,light));
}
void bloom(Rose r){
    float age=t-r.start;
    float grow=r.seed==73?1.f:S(-.52,1.0,age);
    if(grow<.08)return;
    V base=sway(r.center);
    float radius=r.radius*grow*(1+.019*sin(2.8*t+r.seed));
    float face=r.facing+tilt+.062*cos(1.63*t+r.seed);
    float angle=r.lean+.075*sin(1.68*t+r.seed);
    for(int layer=0;layer<6;layer++){
        int count=8-layer;
        float k=layer/5.f;
        float opening=S(.29*layer,2.51+.21*layer,age);
        float length=(1-.81*k)*(.93+.09*opening);
        float curl=(1-opening)*1.09+.44*k;
        for(int petal=0;petal<count;petal++){
            int id=r.seed*991+layer*151+petal*7;
            float phase=petal*tau/count+layer*2.4+r.seed;
            phase+=.16*hash01(id)+.19*opening+.069*sin(t*1.5+layer);
            float spread=pi/count*(1.29+.18*hash01(id+1));
            float tip=length*(.93+.11*hash01(id+2));
            float lift=.06*hash01(id+3)+.024*sin(t*3.1+id);
            int rows=max(4,int(r.radius*(.85-.59*k)/5));
            for(int j=0;j<=rows;j++){
                float u=float(j)/rows;
                float rim=S(.69,1,u);
                float w=spread*(.49+.51*sqrt(1-sq(u-1)));
                int cols=max(4,int(2*w*r.radius*tip*(.22+.78*u)/5.7));
                for(int i=0;i<=cols;i++){
                    float v=2.f*i/cols-1;
                    float a=phase+w*v+.24*u+.3*k*u;
                    float folds=sin(6*v+id)+.48*sin(13*v+id);
                    float h=u*(1-.22*sq(v)*sq(v));
                    float reach=tip*(.16+.84*h);
                    float arch=curl*(.13+1.08*h);
                    float rho=reach*cos(arch)+.04*sin(pi*h);
                    float z=reach*sin(arch)+.23*k-.17;
                    z+=.32*h+.13*sin(pi*h)-.19*rim*h*(1-k);
                    z+=h*(lift+.14*v+.09*v*v+.034*folds*rim);
                    V point={rho*cos(a),rho*sin(a),z};
                    point=point.tilt(face).rot(angle);
                    int key=id*387+i*331+j*71;
                    float shine=.5+.5*cos(a+2.2f);
                    float wave=exp(-sq((age-1.1-1.6*h-.5*k)/.32));
                    float light=-.09+.64*u+.16*shine+.19*rim+.048*folds;
                    light+=.16*wave+.06*sin(a*3+2*t)+.07*v;
                    RGB dye=silk(r.seed==73?HERO_SHADE:r.shade,light);
                    if(j==rows)dye=mix(dye,RGB{415,242,221},.43);
                    char ch=mark(key,j==rows?"*+x%o#":".:;~+*ox=ac%$");
                    float power=(.60+.36*hash01(key+9))*grow*grow;
                    ink(base+point*radius,dye*power,ch,9.8,3.7);
                }
            }
        }
    }
}
// Foliage follows the curve of each stem
void leaf(V base,float angle,float length,float grow,int id){
    if(grow<.05)return;
    int steps=int(length/5);
    for(int j=0;j<steps;j++){
        float u=float(j)/steps;
        float width=.19*length*pow(sin(pi*u),.83f);
        int n=int(width/5);
        for(int i=-n;i<=n;i++){
            float v=float(i)/(n+1);
            float x=width*v+length*.11*sin(u*pi+0.f);
            V p=V{x,-u*length+abs(v)*11,6*abs(v)+u*40}.rot(angle);
            float hue=.4+.39*u-.23*v+.1*sin(u*36-abs(v)*5);
            RGB c=mix(RGB{4,28,31},RGB{24,190,135},sat(hue));
            if(i==0||abs(i)==n)c=RGB{102,206,127};
            ink(base+p*grow,c*((.26+.3*hash01(j*61+i+id))*grow*grow),mark(i+71*j,"/<>:+=x%"));
        }
    }
}
void sprig(V end,int seed,float grow,bool pearls){
    if(grow<.05)return;
    V p=mix(bow,sway(end),grow);
    int steps=int((bow.y-end.y)/4);
    for(int j=0;j<steps;j++){
        float u=float(j)/steps;
        V pos=mix(bow,p,u);
        pos.x+=sin(pi*u)*end.x*.16;
        for(int i=-1;i<=1;i++)
            ink(pos+V{i*4.f,0,0},RGB{44,139,98}*((.46-i*.18)*grow),mark(j*73+i,":|=+"));
        if(j%18==seed%18&&u>.43)
            leaf(pos,(j%36<18?-.93:.89)+p.x*.0013,103+66*hash01(seed+j),grow,j);
    }
    if(!pearls||grow<.47)return;
    for(int k=0;k<16;k++){
        float a=seed+k*2.4;
        V offset=V{0,-65*sqrtf(hash01(seed+k)),0}.rot(a)*grow;
        for(int i=0;i<12;i++)
            ink(p+offset*(i/12.f),RGB{103,143,81},'.',9,1);
        RGB c=heat(hash01(seed+k))*(.58+.59*sq(sin(t*2+k+seed)));
        for(int j=0;j<5;j++)
            ink(p+offset+V{0,-6,0}.rot(j*tau/5),c*grow,mark(k+j,"+.%x"),10,2);
        ink(p+offset+V{0,0,4},ivory*grow,'*',13);
    }
}
// Little five-petalled flowers among the roses
void blossom(V p,float size,float age,int seed){
    float open=S(.0,1.3,age);
    if(open<.05)return;
    p=sway(p);
    float spin=.13*sin(2*t+seed)+seed;
    int steps=int(size/5);
    for(int i=0;i<5;i++){
        float a=spin+i*tau/5;
        for(int j=0;j<steps;j++){
            float u=float(j)/steps;
            int n=int(.43*steps*sqrtf(1-sq(2*u-1)));
            for(int m=-n;m<=n;m++){
                float v=m*1.f/(n+1);
                V offset=V{m*4.7f,-size*u,9*v*v+4*sin(5*u)}.rot(a);
                RGB c=mix(RGB{141,38,57},RGB{332,267,207},S(.09,.87,u));
                if(seed%3==0)c=mix(RGB{42,20,131},RGB{173,166,344},S(.09,.87,u));
                ink(p+offset.tilt(.54*sin(seed+1.f))*open,c*((.65+.23*v)*open*open),mark(j*37+m,"x+o@*%"));
            }
        }
    }
    for(int i=0;i<24;i++)
        ink(p+V{0,2.8f*sqrtf(i),18}.rot(i*2.4),heat(hash01(i))*open*open,'*',10);
}
void garden(){
    for(int j=0;j<152;j++){
        V p=mix(sway(roses[0].center),bow,j/151.f);
        for(int k=-2;k<=2;k++)ink(p+V{4.f*k,0,-83},RGB{40,136,89}*(.64-.15*k),mark(j+k,"!|:x"));
    }
    for(int i=0;i<24;i++){
        float a=i*tau/24;
        float x=381*sin(a),y=510-329*cos(a);
        V end={x,y,-340};
        float grow=S(2.86+.065*i,4.81+.065*i);
        sprig(end,100+i,grow,i%2);
        if(i%3!=1)
            leaf(mix(bow,sway(end),grow),a-.2,92+28*hash01(i),grow,i);
    }
    for(int i=0;i<7;i++){
        Rose r=roses[i];
        if(i)sprig(r.center,43*i,S(r.start-1.52,r.start-.16),false);
    }
    for(int i=0;i<23;i++){
        float a=i*tau/23;
        V p={388*sin(a),505-347*cos(a),-189+110*hash01(317*i)};
        blossom(p,29+32*hash01(i),t-5-2.21*hash01(i+20),i);
    }
    for(auto rose:roses)bloom(rose);
}
void ribbon(){
    for(int i=-11;i<=11;i++){
        float f=i/11.f;
        float grow=S(3.8,5.75);
        for(int j=0;j<46*grow;j++){
            float u=j/45.f;
            V p={f*(46+57*u),1017+u*(201+20*sin(i*21.f)),-251+4*cos(i*31.f)};
            RGB c=mix(RGB{25,75,53},RGB{115,169,80},hash01(i+422));
            ink(p,c,mark(i+j*43,"!|/:x"),11);
        }
    }
    // A satin loop and a fluttering tail on each side
    for(int side:{-1,1}){
        float s=side;
        float tie=S(6.41,7.7);
        for(int j=0;j<=93*tie;j++){
            float u=j/93.f;
            float a=u*tau;
            for(int i=-6;i<=6;i++){
                float v=i/6.f;
                float x=90*(1-cos(a))+10*v*cos(a);
                float y=-47*sin(a)*(1-.6*cos(a))-.23*x;
                float z=23*sin(a)+10*v;
                float h=.48+.35*sin(a*2+.4)+.17*cos(4*v+a);
                RGB c=mix(RGB{120,42,16},ivory,h);
                if(abs(i)==6)c=ivory;
                V p={s*(x+6*v),1022+y+v*26+4*sin(a+t*2),z+225};
                ink(p,c*.69,mark(i+j*47,"+=xX%/*"),11);
            }
        }
        for(int j=0;j<=54*S(7.15,8.57);j++){
            float u=j/54.f;
            for(int i=-7;i<=7;i++){
                float v=i/7.f;
                float x=159*u+21*sin(6*u+1.5*t+s)*u;
                float y=1015+244*u-28*sq(u)*(1-abs(v));
                V p={s*(x+v*29),y-15*v,193+24*sin(7*u)};
                float h=.51+.31*sin(10*u+v+t+s)+.16*cos(4*v);
                RGB c=mix(RGB{134,51,20},ivory,h);
                ink(p,(abs(i)==7?ivory:c)*.81,mark(i+731*j,"+xX%/=:"));
            }
        }
    }
    float knot=S(6.14,6.86);
    if(knot>.1){
        for(int i=-8;i<=8;i++)
            for(int j=-7;j<=7;j++){
                float x=i/8.f,y=-j/7.f;
                float m=powf(x*x+y*y-1,3)-x*x*y*y*y;
                if(m<0)ink({i*4.7f*knot,1018+j*4.8f*knot,289},
                    silk(0,.52-.17*y+.21*sin(i*.6f))*(knot*.79),mark(i*41+j,"x@#*"));
            }
    }
}
// End garden



#include "wings.h"
#include "finish.h"
