#pragma once
#include "Scene.h"
#include "Graphics/RiverHud.h"

namespace preview
{
// Logical, square UI pixels. Both hit testing and drawing use these bounds.
struct Overlay
{
    float w, h;
    explicit Overlay(float aspect) : w(std::max(610.f,720*aspect)), h(w/aspect) {}

    bool helpButton(float u, float v) const
    {
        return u*w>=16 && u*w<=183 && v*h>=h-55 && v*h<=h-16;
    }
    bool compass(float u, float v) const
    {
        return std::hypot((1-u)*w-56,v*h-56)<44;
    }
    void draw(Mesh &m, float yaw, bool help, const std::string &message) const
    {
        auto point = [&](float x,float y){ return Vec{2*x/w-1,1-2*y/h,0}; };
        auto triangle = [&](Vec a, Vec b, Vec c, unsigned color)
        {
            for (auto p : {a,b,c}) m.push_back({p,{},rgb(color),4});
        };
        auto rect = [&](float x,float y,float width,float height,unsigned color)
        {
            Vec a = point(x,y), b = point(x+width,y), c = point(x+width,y+height), d = point(x,y+height);
            triangle(a,b,c,color);
            triangle(c,d,a,color);
        };
        auto text = [&](float x,float y,std::string_view s,unsigned color)
        {
            for (char ch : s)
            {
                auto index = RiverHud::alphabet.find(ch);
                const auto &glyph = RiverHud::glyphs[index==std::string_view::npos ? 0 : index];
                for (int i=0;i<7;++i) for (int j=0;j<5;++j)
                    if (glyph[i] & (16>>j)) rect(x+j*2,y+i*2,2,2,color);
                x+=12;
            }
        };
        constexpr unsigned brass = 0xfec269, ivory = 0xfff3ce, teal = 0x163339, shade = 0x402120;
        auto plate = [&](float x,float y,float width,float height)
        {
            rect(x-2,y+2,width+4,height,shade);
            rect(x,y,width,height,brass);
            rect(x+2,y+2,width-4,height-4,teal);
            rect(x+4,y+4,width-8,1,0x597475);
            for (float edge : {x+5,x+width-8})
                rect(edge,y+height*.5f-1,3,3,brass);
        };
        plate(16,h-55,167,39);
        text(34,h-42,"H",brass);
        text(58,h-42,"CONTROLS",ivory);
        if (!message.empty() && !help)
        {
            float width = message.size()*12.f+32;
            plate(w/2-width/2,18,width,40);
            text(w/2-width/2+17,31,message,ivory);
        }
        auto polar = [&](float t,float r){ return point(w-56+std::sin(t)*r,56-std::cos(t)*r); };
        auto mid = point(w-56,56);
        for (float r : {39.f,37.f,34.f,29.f,28.f})
            for (int i=0;i<48;++i)
                triangle(mid,polar(i*pi/24,r),polar((i+1)*pi/24,r),
                         r==39 ? shade : r==37 || r==29 ? brass : teal);
        for (int i=0;i<8;++i)
        {
            float a = -yaw+i*pi/4;
            triangle(polar(a,30),polar(a-.08f,24),polar(a+.08f,24),brass);
        }
        for (int i : {0,1})
        {
            float angle = -yaw+i*pi;
            triangle(polar(angle,24),polar(angle+pi/2,8),mid,i ? ivory : 0xff603e);
            triangle(polar(angle,24),polar(angle-pi/2,8),mid,i ? 0xc8b98f : 0xc43128);
        }
        if (!help) return;
        float x = w/2-274, y = h/2-193;
        plate(x,y,548,386);
        text(x+28,y+26,"EMBERVALE  /  CAMERA PREVIEW",brass);
        const char *lines[]{
            "RIGHT DRAG    ORBIT AND TILT",
            "WHEEL         ZOOM",
            "WASD          PAN THE CAMERA",
            "Q / E         TURN LEFT / RIGHT",
            "SPACE         FOLLOW TRAVELLER",
            "LEFT CLICK    WALK OR INSPECT",
            "COMPASS       FACE NORTH",
            "1  2  3       BANK / BRIDGE / HALL",
            "4  5  6       FORGE / QUARRY / SPAWN",
            "7  8  9       WOODS / ASHFANG / DESK",
            "N             DAY / NIGHT",
            "H OR ESC      CLOSE CONTROLS"
        };
        y+=64;
        for (auto line : lines)
        {
            text(x+28,y,line,ivory);
            y+=25;
        }
    }
};
}
