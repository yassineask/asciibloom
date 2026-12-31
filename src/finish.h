#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

void halo(V *im,int w,int h,int level){
    if(level>=7)return;
    int a=w/2,b=h/2;
    vector<V> sub(a*b);
    for(int y=0;y<b;y++)for(int x=0;x<a;x++){
        V *p=im+2*y*w+2*x;
        sub[y*a+x]=(p[0]+p[1]+p[w]+p[w+1])*.25;
    }
    halo(sub.data(),a,b,level+1);
    float gains[]={.32,.93,.86,.97,1.14,1.27,1.6};
    for(int y=0;y<h;y++){
        int j=max(0,(y-1)/2),k=min(b-1,(y+1)/2);
        float v=y%2?.25:.75;
        for(int x=0;x<w;x++){
            int i=max(0,(x-1)/2),l=min(a-1,(x+1)/2);
            float u=x%2?.25:.75;
            V c=mix(mix(sub[j*a+i],sub[j*a+l],u),mix(sub[k*a+i],sub[k*a+l],u),v);
            im[y*w+x]+=c*gains[level];
        }
    }
}

unsigned char tone(float v){
    if(v<178)return max(0,int(v));
    return 255-77*77/(v-101);
}

// Blend one pixel of the title over the finished image.
void titlePixel(int x,int y,float r,float g,float b,float a){
    if(x<0||x>=W||y<0||y>=H||a<=0)return;
    int p=3*(y*W+x);
    float k=min(.98f,a);
    out[p]   = (unsigned char)(out[p]   *(1-k)+r*k);
    out[p+1] = (unsigned char)(out[p+1] *(1-k)+g*k);
    out[p+2] = (unsigned char)(out[p+2] *(1-k)+b*k);
}

// Draw a large bitmap-font line with a soft golden glow.
void titleLine(const char *s,float scale,int top,float fade){
    constexpr int n=40;
    int length=int(strlen(s));
    float advance=n*scale;
    float left=(W-length*advance)*.5f;

    for(int c=0;c<length;c++){
        unsigned char ch=(unsigned char)s[c];
        if(ch<32||ch>126)continue;
        const unsigned char *mask=glyphs[n][ch-32];

        for(int sy=0;sy<n;sy++)for(int sx=0;sx<n;sx++){
            float coverage=mask[sy*n+sx]/255.f;
            if(coverage<.035f)continue;

            int x0=int(left+(c*n+sx)*scale);
            int x1=max(x0+1,int(left+(c*n+sx+1)*scale));
            int y0=top+int(sy*scale);
            int y1=max(y0+1,top+int((sy+1)*scale));
            float a=fade*coverage;

            // Two subtle glow layers around the gold lettering.
            for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
                titlePixel(x-5,y,255,157,55,a*.10f);
                titlePixel(x+5,y,255,157,55,a*.10f);
                titlePixel(x,y-5,255,157,55,a*.10f);
                titlePixel(x,y+5,255,157,55,a*.10f);
                titlePixel(x-2,y-2,255,190,91,a*.12f);
                titlePixel(x+2,y+2,255,190,91,a*.12f);
                // Metallic gold gradient with a moving polished highlight.
                float vertical=sy/float(n-1);
                float shine=powf(max(0.f,cosf((x*.0105f-t*1.35f)*tau)),24.f);
                float warm=.5f+.5f*sinf(x*.071f+y*.043f+t*1.8f);
                float r=205+48*(1-vertical)+2*warm+45*shine;
                float g=125+82*(1-vertical)+12*warm+58*shine;
                float b=25+34*(1-vertical)+8*warm+55*shine;
                titlePixel(x,y,r,g,b,a*.98f);
            }
        }
    }
}

// Tiny moving glints that sit on the lettering, like polished gold dust.
void titleGlints(const char *s,float scale,int top,unsigned seed){
    constexpr int n=40;
    int length=int(strlen(s));
    float advance=n*scale;
    float left=(W-length*advance)*.5f;
    for(int i=0;i<18;i++){
        int c=(i*7+int(t*.55f))%length;
        unsigned char ch=(unsigned char)s[c];
        if(ch<32||ch>126)continue;
        const unsigned char *mask=glyphs[n][ch-32];
        int sx=0,sy=0;
        bool found=false;
        for(int attempt=0;attempt<80;attempt++){
            unsigned h=seed+i*997+attempt*131;
            int tx=int(hash01(h)*n),ty=int(hash01(h+71)*n);
            if(mask[ty*n+tx]>165){sx=tx;sy=ty;found=true;break;}
        }
        if(!found)continue;
        float pulse=.25f+.75f*(.5f+.5f*sinf(t*2.7f+i*2.17f));
        int x=int(left+(c*n+sx+.5f)*scale);
        int y=top+int((sy+.5f)*scale);
        titlePixel(x,y,255,250,225,pulse);
        titlePixel(x-5,y,255,220,143,pulse*.8f);
        titlePixel(x+5,y,255,220,143,pulse*.8f);
        titlePixel(x,y-5,255,220,143,pulse*.8f);
        titlePixel(x,y+5,255,220,143,pulse*.8f);
        titlePixel(x-2,y-2,255,255,238,pulse*.9f);
        titlePixel(x+2,y+2,255,255,238,pulse*.9f);
    }
}
void finish(){
    halo(frame,W,B,0);
    int count=code.size()/(3*W);
    float scroll=(count-545)*(.9*S(0,15)+.06*S(0,4)+.04*S(6,11));
    int offset=int(scroll);
    for(int y=0;y<H;y++){
        float edge=S(B,B-98,y);
        float k=CODE_LIGHT*S(B+9,B+64,y)*S(H,H-105,y);
        for(int x=0;x<W;x++){
            int i=y*W+x;
            V c={3,2,6};
            if(y<B)c+=frame[i]*(edge*FLOWER_LIGHT);
            else{
                auto p=code.data()+3*((offset+y-B)*W+x);
                auto q=p+3*W;
                c+=mix(V{float(p[0]),float(p[1]),float(p[2])},V{float(q[0]),float(q[1]),float(q[2])},scroll-offset)*(k*S(W,W-107,x));
                if(y==B&&x>=43&&x<W-43)c+=V{43,28,41};
            }
            out[3*i]=tone(c.x);out[3*i+1]=tone(c.y);out[3*i+2]=tone(c.z);
        }
    }

    // The greeting fades in, then stays visible and keeps sparkling to the end.
    float reveal=S(11.7f,14.55f,t);
    if(reveal>.001f){
        titleLine("Happy New Year",1.55f,1480,reveal);
        titleLine("MSFE",2.0f,1585,reveal);
        titleGlints("Happy New Year",1.55f,1480,731);
        titleGlints("MSFE",2.0f,1585,1947);
    }
}

int main(int argc,char **argv){
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    ifstream f("atlas.raw",ios::binary);
    for(int n=6;n<=40;n++)for(int j=0;j<95;j++)f.read((char*)glyphs[n][j],n*n);
    ifstream cf("code.raw",ios::binary);
    code.assign(istreambuf_iterator<char>(cf),{});
    if(!f || code.size()<545*3*W || code.size()%(3*W)!=0) {
        cerr<<"Missing or incomplete assets. Extract the full ZIP again."<<endl;
        return 1;
    }
    for(int i=argc>1?atoi(argv[1]):0;i<(argc>2?atoi(argv[2]):2400);i+=argc>3?atoi(argv[3]):1){
        // Two time samples soften fast motion.
        static unsigned char first[sizeof(out)];
        for(int sample=0;sample<2;sample++){
        t=(i+.32f*sample)/60.f;
        fill(frame,frame+W*H,V{});fill(depth,depth+W*B/4,-9999.f);
        zoom=3.03-.61*S(0,3.34)-1.47*S(2.67,6.31)+.024*S(8.1,13.5);
        anchor=991-228*S(0,2.84)-202*S(2.82,6.31);
        roll=.28*S(5.43,0)+.022*sin(1.46*t);
        tilt=.57*S(4.09,0);
        wind=11*sin(1.66*t);
        drift=13*sin(t*1.74)-47*S(2.5,0);
        background(); garden(); ribbon(); expose(true); magic(); finish();
        if(!sample)memcpy(first,out,sizeof(out));
        else for(int j=0;j<sizeof(out);j++)out[j]=(int(out[j])+first[j]+1)/2;
        }
        fwrite(out,1,sizeof(out),stdout);
        if(i%60==0)cerr<<"Frame "<<i<<" / 2400"<<endl;
    }
}
