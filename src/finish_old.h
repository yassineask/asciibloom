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

// Draw a large end-card message with the project's existing font atlas.
void greetingLine(const char *message,int top,float scale,float alpha){
    float units=0;
    for(const char *c=message;*c;c++) units += (*c==' '?18.f:35.f);
    float x=(W-units*scale)*.5f;
    for(const char *c=message;*c;c++){
        if(*c==' '){x+=18.f*scale;continue;}
        unsigned char ch=(unsigned char)*c;
        if(ch<32||ch>126){x+=35.f*scale;continue;}
        const unsigned char *mask=glyphs[40][ch-32];
        int width=int(40*scale),height=int(40*scale),left=int(x);
        for(int dy=0;dy<height;dy++){
            int py=top+dy,sy=min(39,int(dy/scale));
            if(py<0||py>=H)continue;
            for(int dx=0;dx<width;dx++){
                int px=left+dx;
                if(px<0||px>=W)continue;
                float a=alpha*(mask[sy*40+min(39,int(dx/scale))]/255.f);
                if(a<=.015f)continue;
                int k=3*(py*W+px);
                const float col[3]={255.f,190.f,78.f};
                for(int q=0;q<3;q++)
                    out[k+q]=(unsigned char)min(255.f,out[k+q]*(1.f-a)+col[q]*a);
            }
        }
        x+=35.f*scale;
    }
}
void finish(){
    halo(frame,W,B,0);
    int count=code.size()/(3*W);
    float scroll=(count-545)*(.9*t/15+.06*S(0,4)+.04*S(6,11));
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
    
    // Fade the greeting in during the final 2.5 seconds.
    float greetingFade=S(12.0f,14.5f,t);
    if(greetingFade>.001f){
        greetingLine("Happy New Year",1430,1.45f,greetingFade);
        greetingLine("Amal",1535,1.75f,greetingFade);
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
    for(int i=argc>1?atoi(argv[1]):0;i<(argc>2?atoi(argv[2]):900);i+=argc>3?atoi(argv[3]):1){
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
        if(i%60==0)cerr<<"Frame "<<i<<" / 900"<<endl;
    }
}
