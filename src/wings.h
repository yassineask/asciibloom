// Two threads of light tied to the knot.
V heart(float u){
    V a={0,1022,0},b={457,714,0},c={606,286,0},d={419,139,0};
    if(u>.64){
        a=d;b={292,26,0};c={111,38,0};d={0,181,0};
        u=(u-.64)/.36;
    }else u/=.64;
    float v=1-u;
    return a*(v*v*v)+b*(3*v*v*u)+c*(3*v*u*u)+d*(u*u*u);
}
V flight(float f){
    // time, x, y, half-span
    static const float path[][4]={
        {-1,160,360,240},{0,286,316,184},{.45,315,301,176},
        {1.20,588,148,117},{1.93,950,316,80},{2.85,1150,763,97},
        {3.67,906,1032,86},{4.69,282,1143,73},{5.57,109,781,76},
        {6.5,365,982,67},{7.15,538,1037,76},{7.92,706,1148,85},
        {8.68,540,1022,70},{12,540,181,65},
        {12.72,718,137,79},{13.52,868,244,87},{14.28,843,222,85},
        {15.0,849,215,85},{16,843,222,86}
    };
    if(f>=8.68&&f<=12){
        float u=(f-8.68)/3.32;
        V p=heart(u);
        return {540+p.x,p.y,64+6*cos(u*tau)};
    }
    // After reaching the bouquet, keep the butterfly gently hovering.
    if(f>=16){
        float u=f-16;
        return {843+17*sin(u*.92f),222+11*sin(u*1.31f),86+3*sin(u*1.7f)};
    }
    int i=1;
    while(f>path[i+1][0])i++;
    auto pt=[](int k){return V{path[k][1],path[k][2],path[k][3]};};
    float u=(f-path[i][0])/(path[i+1][0]-path[i][0]);
    V a=pt(i),b=pt(i+1);
    V m=(pt(i+1)-pt(i-1))*.39,n=(pt(i+2)-pt(i))*.39;
    return mix(a,b,u*u*(3-2*u))+m*(u*sq(1-u))-n*(sq(u)*(1-u));
}
void butterfly(){
    V b=flight(t);
    float size=b.z;
    float a=.54*cos(t*2.12)+.16*sin(3.58*t);
    float beat=13*t+1.12*sin(2.6*t);
    float flap=.71-.52*cos(beat);
    b.z=2600;
    // Hide the distant glow behind the wings
    for(int j=max(0,int(b.y-1.4*size));j<min(B,int(b.y+1.4*size));j++)
        for(int i=max(0,int(b.x-1.4*size));i<min(W,int(b.x+1.4*size));i++){
            float d=(sq(b.x-i)+sq(b.y-j))/sq(size);
            frame[j*W+i]=frame[j*W+i]*(.29+.71*S(.12,1.5,d));
        }
    for(int side:{-1,1}){
        float s=side;
        auto wing=[&](float x,float y,RGB c,char ch,float z=0.f){
            float f=flap+.17*y+.085*s;
            V p=V{x*s*cos(f),y+.15f*x*sin(f),x*sin(f)}.rot(a);
            p=b+p*size;
            p.z+=z;
            dot(p,c*((.38+.54*cos(f))*(.065+.91*min(1.f,x*2.1f))*(.51+.36*S(68,185,size))),ch,max(7.f,size*.068f),max(1.6f,size*.021f));
        };
        // Radial cells bounded by fine veins
        for(int part=0;part<2;part++){
            int count=part?26:33;
            for(int j=0;j<=count;j++){
                float u=j*1.f/count;
                float theta=part?.10+u*1.24:-1.14+u*1.26;
                float r=part?.49+.29*sin(u*pi)+.06*sq(sin(u*4*pi)):
                    .54+.78*powf(max(0.f,sin(pi*powf(u,.70))),.71);
                if(part)r+=.28*exp(-sq((u-.82)/.06));
                if(!part)r+=.04*sin(7*pi*u);
                for(int i=1;i<=32;i++){
                    float v=i/32.f;
                    float x=cos(theta)*r*v,y=sin(theta)*r*v;
                    float vein=fabs(sin(u*6*pi+.66*v));
                    float cell=.4+.6*sat(vein*2);
                    RGB c=mix(RGB{17,49,120},RGB{32,307,283},S(.11,.59,v));
                    if(part)c=mix(RGB{53,18,103},RGB{90,211,309},S(.01,.59,v));
                    c=c*(cell*(.3+.7*sin(pi*v)));
                    if(i>=25)c=RGB{21,24,64};
                    if(i==32||j==0||j==count)c=heat(.26+.6*u)*1.5;
                    if((i==27||i==28)&&vein>.79)c=ivory;
                    if(i==22&&vein>.7)c=RGB{147,316,298};
                    wing(x,y,c,mark(j*113+i,"/x+*o#=:"));
                }
            }
        }
        for(int i=0;i<17;i++){
            float u=i/16.f;
            wing(.19*u*u+.018,-.19-.35*u,ivory,i==16?'o':'.',44);
        }
    }
    for(int i=0;i<22;i++){
        V p=b+V{0,(i-10)*size*.022f,0}.rot(a);
        p.z+=96;
        dot(p,heat(i*.038),i<4?'@':'x',max(8.f,size*.083f),2);
    }
    expose();
}
void background(){
    for(int i=0;i<365;i++){
        float u=hash01(i+87),v=hash01(i+2277);
        float x=1080*u+sin(2*t+i*.7f)*15;
        float y=fmodf(1550*v+1650-t*(8+48*hash01(i+113)),1550)-50;
        float q=powf(.5+.5*sin(2.03*t+float(i)),3);
        RGB c=i%3?heat(v):pink;
        if(i%13==0)star({x,y,0},5+17*q,c,q*.68);
        else glyph(x,y,c*(.16+.6*q),mark(i,".+.:*"),8+int(9*v));
    }
    // Tumbling petals behind the bouquet
    for(int i=0;i<FALLING_PETALS;i++){
        float f=hash01(i+185);
        float phase=hash01(i+44)*tau+t*(1+f);
        float x=1120*hash01(i+33)+96*sin(phase*.66);
        float y=fmodf(hash01(i+223)*1660+t*(86+77*f),1660)-120;
        for(int j=-6;j<=6;j++)for(int k=-5;k<=5;k++){
            float u=j/6.f,v=k/5.f;
            if(sq(u)+sq(v)>.99+.22*v)continue;
            V p=V{u*cos(phase)+.3f*v*v,v,0}.rot(phase*.81+1.f)*float(13+27*f);
            RGB c=silk(i%3,.46+.24*u+.21*v)*S(1325,1220,y);
            glyph(x+p.x,y+p.y,c*((.07+.26*f)*(.8+.2*cos(phase))),mark(k+43*j,".:*+x"),7+9*f);
        }
    }
}
void magic(){
    // A small shower of pollen as the two threads meet
    for(int i=0;i<145;i++){
        float a=2.4*i,age=t-12-.13*hash01(i*93);
        if(age<0||age>1.46)continue;
        float r=(1-exp(-2.9*age))*(65+136*hash01(i*73));
        V p={540+cos(a)*r,180+sin(a)*r+117*age*age,0};
        glyph(p.x,p.y,heat(hash01(99+i))*S(1.46,.22,age),mark(i,".+*"),12);
        if(i%15==0)star(p,20*S(1.25,0,age),ivory);
    }
    for(int i=0;i<450;i++){
        float age=i/510.f,life=(1-age/.9f)*S(.16,1.05)*S(14.15,12.37);
        V p=flight(t-age);
        float spread=5+age*68;
        p.x+=spread*(hash01(i+5)-.5);
        p.y+=spread*(hash01(i+703)-.5)+age*age*104;
        RGB c=i%3?heat(hash01(i+11)):aqua;
        glyph(p.x,p.y,c*(life*.86),mark(i,"*+.:."),7+8*life);
        if(i%47==3)star(p,19*life,c,.95);
    }
    if(t>8.68){
        for(int side:{-1,1})for(int i=0;i<=354;i++){
            float u=i/354.f;
            float age=t-(8.68+3.32*u);
            float f=S(-.02,.04,age)*(.54+.46*S(13.66,12.22,t+u*.05));
            if(f==0)continue;
            V p=heart(u);
            p.x=540+p.x*side;
            float twinkle=.6+.4*cos(u*75-8*t);
            RGB c=heat(twinkle);
            glyph(p.x,p.y,c*(f*.69),mark(i,".*+."),12);
            if(i%31==3)star(p,8+25*twinkle,c,f);
            float a=hash01(i+9)*tau;
            p+=V{0,44*hash01(i+90),0}.rot(a+t*.87);
            glyph(p.x,p.y,c*(twinkle*f),mark(i,"+.:*"),11);
        }
    }
    for(int i=0;i<97;i++){
        float a=i*2.4;
        float start=2.09+hash01(i+77)*2.1;
        float radius=sqrt(hash01(i+348))*400;
        V p=screen(sway(V{radius*sin(a),511+radius*cos(a),0}));
        float k=powf(sat(sin(3.1*t+i*13.1f)),14)*S(start,start+2);
        star(p,k*(14+23*hash01(i+13)),ivory,1.36);
    }
    butterfly();
}
