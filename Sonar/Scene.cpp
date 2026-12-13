// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <new>

namespace nature {
constexpr int W=240,H=135;
constexpr float tau=6.283185307f;
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
static uint32_t hash(uint32_t n) {
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; return n^(n>>16);
}
bool Scene::begin(int w,int h) {
    if (w< W/2 || w>2*W || h<H/2 || h>2*H) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; clock_=0; theme_=config::InitialTheme%3; paused_=false;
    mode_=config::InitialMode%3;
    update(0);
    return true;
}
void Scene::update(uint32_t dt) {
    if (!paused_) {
        clock_=(clock_+dt%240000)%240000;
    }
    draw(clock_*.001f,mode_);
}
void Scene::add(int x,int y,int r,int g,int b) {
    if (unsigned(x)>=W || unsigned(y)>=H) return;
    auto& c=pixels_[y*W+x];
    c=rgb((c>>11)*8+r,((c>>5)&63)*4+g,(c&31)*8+b);
}
void Scene::glow(int x,int y,int radius,int r,int g,int b) {
    int rr=radius*radius;
    for (int j=-radius;j<=radius;j++) for (int i=-radius;i<=radius;i++) {
        int f=rr-i*i-j*j;
        if (f<=0) continue;
        int a=f*256/rr;
        a=a*a/256;
        add(x+i,y+j,r*a/256,g*a/256,b*a/256);
    }
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}

// Tiny panel lettering adapted from ESP32-EnterpriseD.
static void label(uint16_t* buf,int x,int y,const char* s,uint16_t c,int scale=1) {
    static const uint16_t glyphs[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        027575,065656,074447,065556,074647,074644,074557,055755,072227,011157,
        055655,044447,057755,057775,075557,075744,075573,075765,074717,072222,
        055557,055552,055775,055255,055222,071247
    };
    for (;*s;s++,x+=4*scale) {
        int n=*s>='0' && *s<='9'?*s-'0':*s>='A' && *s<='Z'?*s-'A'+10:-1;
        if (n<0) continue;
        for (int j=0;j<5*scale;j++) for (int i=0;i<3*scale;i++)
            if (glyphs[n] & (1<<(14-3*(j/scale)-i/scale))) buf[(y+j)*W+x+i]=c;
    }
}

void Scene::draw(float t,int mode) {
    auto phosphor=[this](int v) {
        return theme_==0?rgb(v/5,v,v*3/5):theme_==1?rgb(v/6,v*4/5,v):rgb(v,v*2/3,v/9);
    };
    const int cx=68,cy=67;
    float angle=t*tau/4,cs=cosf(angle),sn=sinf(angle);
    int sweep=int(t*32)%60;
    std::fill_n(pixels_.get(),W*H,rgb(2,10,14));
    // The dot product rejects the rear half. The perpendicular component
    // produces a wedge with a narrow leading edge and a fading tail.
    for (int y=-65;y<=65;y++) for (int x=-65;x<=65;x++) {
        int d2=x*x+y*y;
        if (d2>65*65) continue;
        float d=sqrtf(float(d2));
        int l=14+int(hash((x+68)*271+y+90)%11);
        if (d>60) l=d>63?68:9;
        else {
            if (int(d)%15==0 || x==0 || y==0 || abs(x)==abs(y)) l+=31;
            if (abs(int(d)-sweep)==0) l+=28;
            float dot=x*cs+y*sn,cross=x*sn-y*cs;
            if (dot>0 && cross>=0 && cross<dot)
                l+=int(145*(1-cross/dot)*(1-cross/dot));
            if (dot>0 && fabsf(cross)<.85f) l=255;
        }
        pixels_[(cy+y)*W+cx+x]=phosphor(l);
    }
    for (int k=0;k<72;k++) {
        float a=k*tau/72;
        for (int r=k%6?59:55;r<=62;r++)
            pixels_[(cy+int(r*sinf(a)))*W+cx+int(r*cosf(a))]=phosphor(169);
    }
    for (int i=0;i<26;i++) {
        float a=i*2.39f+.18f*sinf(t*.7854f+i);
        float r=13+(hash(i+8)%39)+3*cosf(i+t*1.57f);
        r=(r+float(i/9)*61)/(1<<mode);
        if (r>54) continue;
        int x=cx+int(r*cosf(a)),y=cy+int(r*sinf(a));
        float lag=fmodf(angle-a+tau*5,tau);
        int l=int(210/(1+lag*2))+33;
        glow(x,y,7,theme_==2?l/2:0,l/2,theme_==1?l/2:0);
        glow(x,y,3,l,l,l/2);
        if (lag<1.6f) for (int j=0;j<40;j++) {
            float u=j*tau/40;
            int s=4+int(lag*5);
            pixels_[(y+int(s*sinf(u)))*W+x+int(s*cosf(u))]=phosphor(l+36);
        }
    }
    glow(cx,cy,4,125,255,170);
    auto bar=[&](int y,int v){std::fill_n(pixels_.get()+W*y+139,96,phosphor(v));};
    auto text=[&](int x,int y,const char* s,int size=1){label(pixels_.get(),x,y,s,phosphor(212),size);};
    text(141,6,"SONAR",2); text(220,9,"SIM");
    bar(20,103); text(141,25,"RANGE");
    text(180,23,mode==0?"250 M":mode==1?"500 M":"1000 M",2);
    text(141,40,"RETURN");
    text(141,81,"DEPTH HISTORY");
    int last=0;
    for (int i=0;i<94;i++) {
        int x=140+i;
        for (int j=0;j<30;j++) if (i%10==0 || j%10==0) {
            pixels_[(48+j)*W+x]=phosphor(38);
            pixels_[(90+j)*W+x]=phosphor(38);
        }
        int v=int(3*sinf(i*.44f+t*4)+2*cosf(i*2.1f+t));
        v+=int(11*sinf(i*2.8f)*std::max(0.f,1-fabsf(i-45-21*sn)/17));
        for (int j=std::min(v,last);j<=std::max(v,last);j++) pixels_[(62+j)*W+x]=phosphor(j==v?255:125);
        last=v;
        int h=int(13+5*sinf(i*.10f+t*1.57f)+3*sinf(i*.19f+t*.785f));
        for (int j=h;j<30;j++) pixels_[(90+j)*W+x]=phosphor(j==h?226:78-2*(j-h));
    }
    bar(123,86); text(141,127,"CH 01"); text(207,127,"ACTIVE");
}
}  // namespace nature
