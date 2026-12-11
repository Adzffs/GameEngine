#include "RiverCrossingScene.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace
{
    using Ink = Uint32;
    constexpr int W = 320, H = 180;
    Ink Mix(Ink a, Ink b, double t)
    {
        t = std::clamp(t, 0., 1.);
        Ink c = 0;
        for (int n : {0,8,16})
            c |= static_cast<Ink>(((a>>n)&255)*(1-t) + ((b>>n)&255)*t)<<n;
        return c;
    }
    unsigned Hash(unsigned n)
    {
        n ^= n >> 16; n *= 0x7feb352du; n ^= n >> 15; n *= 0x846ca68bu;
        return n ^ (n >> 16);
    }

    struct Panorama
    {
        std::array<Ink, W*H> pixels{};
        void Dot(int x,int y,Ink c)
        {
            if(x>=0 && x<W && y>=0 && y<H) pixels[y*W+x]=0xff000000u|c;
        }
        void Box(int x,int y,int w,int h,Ink c)
        {
            for(int j=0;j<h;++j) for(int i=0;i<w;++i) Dot(x+i,y+j,c);
        }
        void Fir(int x,int y,int h,Ink c)
        {
            Box(x-1,y-h,2,h,c);
            for(int j=0;j<h-2;++j)
            {
                const int radius=j/5-(j%7)/3;
                for(int i=-radius;i<=radius;++i)
                    Dot(x+i,y-h+j+std::abs(i)/2,c);
            }
        }
        void House(int x,int y,int width,int height)
        {
            Box(x,y,width,height,0x493443);
            Box(x+1,y+1,width-2,height-1,0x995347);
            Box(x+width*2/3,y+1,width/3,height-1,0x633e46);
            for(int i=-2;i<width+2;++i)
            {
                const int roof=(width/2+2-std::abs(i-width/2))/2;
                Box(x+i,y-roof,1,roof+1,i<width/2?0xb95b42:0x773e45);
                Dot(x+i,y-roof,0xff9257);
            }
            for(int i=2;i<width-1;i+=5) Box(x+i,y+3,2,3,0xffd079);
        }

        Panorama()
        {
            for(int y=0;y<H;++y) for(int x=0;x<W;++x)
            {
                const double distance=std::hypot(x-112.,y-68.);
                const auto sky=Mix(0x13273c,0xba727d,std::pow(y/76.,1.38));
                const auto river=Mix(0x634e5a,0x113c4a,(y-102.)/27.);
                if(y<102)
                {
                    Dot(x,y,distance<12.5 ? 0xffedb2 : Mix(sky,0xffb45f,
                        std::pow(std::max(0.,1.-distance/62.),2.2)));
                    if(y<51 && Hash(y*W+x)%213==0) Dot(x,y,0xb3aaa7);
                }
                else Dot(x,y,Mix(river,0x082530,(y-134.)/40.));
            }
            for(int i=0;i<32;++i)
            {
                const int x=Hash(80+i)%W, y=40+Hash(45+i)%25;
                if(std::abs(x-112)>35) Box(x,y,3+Hash(i)%15,1,0xad737d);
            }
            for(int layer=0;layer<3;++layer)
                for(int x=0;x<W;++x)
                {
                    const int y=static_cast<int>(72+9*layer+5*std::sin(x*.12+layer)+
                        4*std::cos(x*.07-layer)+Hash(x/2+layer)%3);
                    const Ink c=layer==0?0x925a71:layer==1?0x61465f:0x36344a;
                    Box(x,y,1,102-y,c);
                    if(layer==2 && x%3==0) Fir(x,y+5,5+Hash(x)%9,c);
                }
            for(int y=103;y<147;++y)
            {
                const int x=108+static_cast<int>(Hash(y)%15)-7;
                Box(x-6,y,8+Hash(2*y)%13,1,Mix(0xefad68,0x1d414a,(y-102.)/27.));
                Box(Hash(y+53)%155,y,3+Hash(y)%14,1,0x2a5060);
            }
            House(36,94,14,10);
            House(105,96,16,7);
            House(137,91,19,14);
            House(145,96,16,10);
            Box(130,70,11,34,0x433043);
            Box(130,71,5,32,0x74454a);
            for(int j=0;j<=12;++j) Box(135-j/2,58+j,1+2*(j/2),1,0x382d43);
            Box(135,51,1,9,0x382d43);
            Box(136,51,7,2,0xe6854d);
            Box(133,75,2,4,0xffd880);
            Box(132,94,2,3,0xffd880);

            // Stonework around a single arch and a timber parapet.
            for(int x=63;x<145;++x)
            {
                const int d=std::abs(x-103);
                const int road=102+d/18;
                const int arch=105+std::min(17,d*d/62);
                Box(x,road,1,arch-road,0x523948);
                Box(x,road,1,2,0xe09661);
                Dot(x,arch-1,0x302938);
                Dot(x,road-4,0x5b3b40);
                Dot(x,road-7,0x5b3b40);
                if(x%7==0) Box(x,road-8,1,9,0x513744);
            }
            for(int side : {74,132})
            {
                Box(side,88,1,17,0x432e37);
                Box(side-1,87,3,4,0xfbc06f);
                Box(side-1,86,3,1,0x513744);
            }
            for(int x=0;x<78;x+=3)
                Fir(x,106+Hash(x)%8,8+Hash(x+16)%21,0x183846);
            for(int x : {2,13,23,33,42,48,74,148,154,164,311,317})
                Fir(x,134,25+Hash(x)%45,0x102b37);
            Fir(2,131,98,0x102936);
            for(int x=0;x<W;++x)
            {
                const int top=static_cast<int>(140+5*std::cos(x*.046)+3*std::sin(x*.079)+Hash(x)%2);
                Box(x,top,1,H-top,0x081b23);
                const auto grass=Mix(0x204436,0x9d9848,1.-std::abs(x-65)/58.);
                for(int j=0;j<9;++j) Dot(x,top+j,Mix(grass,0x081b23,j/8.));
                const int blades=Hash(x+320)%5;
                Box(x,top-blades,1,blades,grass);
                if(Hash(x)%13==0) Dot(x,top-blades-1,0xe0a14e);
            }
        }
    };
}

RiverCrossingScene::RiverCrossingScene(SDL_Renderer *renderer)
{
    const Panorama scene;
    texture.reset(SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,W,H));
    if(!texture || !SDL_UpdateTexture(texture.get(),nullptr,scene.pixels.data(),W*sizeof(Ink)))
        throw std::runtime_error(SDL_GetError());
    SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST);
}

void RiverCrossingScene::Draw(SDL_Renderer *renderer, Uint64 now) const
{
    SDL_RenderTexture(renderer,texture.get(),nullptr,nullptr);
    for(int i=0;i<31;++i)
    {
        const float t=now*.001f+i*2.4f;
        const bool water=i<10;
        SDL_FRect spark{(water?337.f:45.f)+Hash(i+11)%(water?150:580)+std::sin(t)*6,
            (water?438.f:390.f)+Hash(i+60)%(water?76:250)+std::cos(t)*(water?1:7),
            water?12.f:3.f,water?2.f:3.f};
        SDL_SetRenderDrawColor(renderer,255,217,125,static_cast<Uint8>(105+90*std::sin(t*1.2f)));
        SDL_RenderFillRect(renderer,&spark);
    }
}
