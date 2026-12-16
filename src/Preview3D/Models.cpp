#include "Scene.h"
#include <algorithm>
#include <array>
#include <random>

namespace preview
{
namespace
{
constexpr Vec X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr unsigned oak = 0x844329, dark = 0x542d26, brass = 0xffb931, cream = 0xffdc9d;

struct Builder
{
    Mesh &m;
    Vec origin{};
    float angle{};
    std::mt19937 generator{8421};

    float random() { return float(generator() >> 8) / 16777216.f; }
    Vec transform(Vec p) const
    {
        float c = std::cos(angle), s = std::sin(angle);
        return origin + Vec{c*p.x + s*p.z,p.y,c*p.z - s*p.x};
    }

    void tri(Vec a, Vec b, Vec c, Vec color, float material = 0)
    {
        a = transform(a);
        b = transform(b);
        c = transform(c);
        Vec n = (b-a).cross(c-a).unit();
        for (auto p : {a,b,c}) m.push_back({p,n,color,material});
    }
    void quad(Vec a, Vec b, Vec c, Vec d, Vec color, float material = 0)
    {
        tri(a,b,c,color,material);
        tri(a,c,d,color,material);
    }
    void block(Vec p, Vec u, Vec v, Vec w, Vec color, float mat = 0)
    {
        for (int i=0; i<3; ++i)
        {
            quad(p+w-u-v,p+w+u-v,p+w+u+v,p+w-u+v,color,mat);
            quad(p-w+u-v,p-w-u-v,p-w-u+v,p-w+u+v,color,mat);
            Vec tmp = u;
            u = v;
            v = w;
            w = tmp;
        }
    }
    void box(Vec p, Vec size, unsigned color, float mat = 0)
    {
        block(p,X*(size.x*.5f),Y*(size.y*.5f),Z*(size.z*.5f),rgb(color),mat);
    }
    void beam(Vec a, Vec b, float width, unsigned color)
    {
        Vec d = (b-a).unit(), u = d.cross(std::abs(d.z)>.95f ? X : Z).unit();
        block((a+b)*.5f,u*(width*.5f),d.cross(u)*(width*.5f),(b-a)*.5f,rgb(color));
    }
    // Tapered rings make trunks, clothing, coins, roof finials and lanterns.
    void cone(Vec a, Vec b, float bottom, float top, unsigned color, int count = 8, float mat = 0)
    {
        Vec axis = (b-a).unit(), u = axis.cross(std::abs(axis.z)>.95f ? X : Z).unit();
        Vec v = axis.cross(u);
        Vec last = u;
        for (int i=1; i<=count; ++i)
        {
            float t = i*2*pi/count;
            Vec next = u*std::cos(t) + v*std::sin(t);
            Vec p = a+last*bottom, q = a+next*bottom, r = b+next*top, s = b+last*top;
            if (bottom) tri(a,q,p,rgb(color),mat);
            if (top) tri(b,s,r,rgb(color),mat);
            if (bottom) tri(p,q,r,rgb(color),mat);
            if (top) tri(r,s,p,rgb(color),mat);
            last = next;
        }
    }
    void gem(Vec p, Vec radii, unsigned tint, float irregular = .09f)
    {
        // Offset hexagons linked by alternating faces.
        auto point = [&](float t, float h)
        {
            float r = .87f + irregular*(random()*2-1);
            return p + Vec{std::cos(t)*r*radii.x,(h+irregular*(random()-.5f))*radii.y,
                           std::sin(t)*r*radii.z};
        };
        Vec a = point(0,-.45f), b = point(pi/6,.42f);
        Vec first = a, second = b;
        for (int i=1; i<=6; ++i)
        {
            Vec c = i==6 ? first : point(i*pi/3,-.45f);
            Vec d = i==6 ? second : point(i*pi/3+pi/6,.42f);
            Vec color = rgb(tint)*(.94f+.1f*random());
            tri(a,b,c,color);
            tri(c,b,d,color);
            tri(p+Y*radii.y,d,b,color*1.06f);
            tri(p-Y*radii.y,a,c,color*.87f);
            a = c;
            b = d;
        }
    }
    void flowers(Vec p, unsigned color, float radius)
    {
        gem(p,{radius,.16f,radius},0x57953a);
        for (int i=0;i<5;++i)
        {
            Vec q = p+Vec{(random()-.5f)*radius*1.5f,.1f+random()*.09f,(random()-.5f)*radius};
            gem(q,{.08f,.07f,.08f},color);
            box(q+Y*.06f,{.048f,.028f,.048f},brass);
        }
    }
};
}

void environment(Mesh &mesh, const Snapshot &map)
{
    Builder b{mesh};
    auto type = [&](int x,int z)
    {
        return x<0 || z<0 || x>=map.width || z>=map.height ? 'G' : map.terrainRows[z][x];
    };
    auto corner = [&](int x,int z)
    {
        int wet = 0;
        for (int i : {-1,0}) for (int j : {-1,0}) wet += type(x+i,z+j)=='W';
        float offset = wet && wet<4 ? .16f : 0;
        return Vec{x + offset*std::sin(x*37.f+z*15.f),0,z+offset*std::sin(x*9.f-z*23.f)};
    };
    // A shared vertex at each cell corner keeps adjacent shorelines watertight.
    // Blend grass and earth through the surrounding tile centres.
    auto earth = [&](Vec p)
    {
        int x = int(std::floor(p.x-.5f)), z = int(std::floor(p.z-.5f));
        float u = p.x-x-.5f, v = p.z-z-.5f;
        auto weight = [&](int i,int j){ return type(i,j)=='D' ? 1.f : 0.f; };
        float d = std::lerp(std::lerp(weight(x,z),weight(x+1,z),u),
                           std::lerp(weight(x,z+1),weight(x+1,z+1),u),v);
        float variation = .08f*std::sin(p.x*.72f+p.z*.87f)+.035f*b.random();
        Vec grass = rgb(0x91b849) * (.96f+variation);
        d = std::clamp((d-.24f)*1.85f+.072f*(b.random()-.5f),0.f,1.f);
        return grass*(1-d)+rgb(0xe9ab72)*d;
    };
    for (int z=-12; z<map.height+12; ++z) for (int x=-12; x<map.width+12; ++x)
    {
        Vec p = center(x,z);
        char tile = type(x,z);
        Vec corners[]{corner(x,z),corner(x,z+1),corner(x+1,z+1),corner(x+1,z)};
        char neighbor[]{type(x-1,z),type(x,z+1),type(x+1,z),type(x,z-1)};
        bool bridge = tile=='S' && (neighbor[1]=='W' || neighbor[3]=='W');
        for (int i=0; i<4; ++i)
        {
            Vec a = corners[i], c = corners[(i+1)%4];
            if (tile=='W')
            {
                float tint = neighbor[i]=='W' ? b.random()*.18f+.85f : 1.23f;
                b.tri(p-Y*.21f,a-Y*.21f,c-Y*.21f,rgb(0x1bafdf)*tint,2);
                continue;
            }
            if (neighbor[i]=='W')
            {
                b.quad(a,c,c-Y*.25f,a-Y*.25f,rgb(0x977157));
                if (bridge)
                {
                    Vec rail = (a+c)*.5f;
                    b.box(rail+Y*.21f,{1.03f,.42f,.25f},0xc5ab92);
                    b.box(rail+Y*.44f,{1.03f,.1f,.29f},0xffe3b7);
                    if (x%4==2)
                    {
                        b.box(rail+Y*.36f,{.44f,.78f,.44f},0xe1c09e);
                        b.box(rail+Y*.78f,{.54f,.13f,.54f},cream);
                        b.gem(rail+Y*1.04f,{.22f,.24f,.22f},0xffedc9);
                    }
                }
                else
                {
                    b.gem((a+c)*.5f,{.53f,.16f+b.random()*.24f,.53f},0x948993,.17f);
                    if (b.random()<.27f) b.flowers((a+c)*.5f+Y*.27f,0xffdd51,.3f);
                }
            }
            if (tile=='S') b.tri(p,a,c,rgb(0xb3907a));
            else
            {
                b.tri(p,a,c,{});
                float factor = .97f+.06f*b.random();
                for (auto j = mesh.size()-3; j<mesh.size(); ++j)
                    mesh[j].tint = earth(mesh[j].pos)*factor;
            }
        }
        if (tile=='S')
        {
            for (int i : {-1,1}) for (int j : {-1,1})
            {
                Vec q = p+Vec{i*.25f,.002f,j*.25f};
                Vec u = X*.244f, v = Z*.244f;
                b.quad(q-u-v,q-u+v,q+u+v,q+u-v,rgb(0xe5c2a2)*(.9f+b.random()*.15f));
            }
        }
        if (tile=='D' && b.random()<.3f)
        {
            Vec q = p+Vec{b.random()*.6f-.3f,0,b.random()*.6f-.3f};
            b.gem(q,{.22f,.035f,.15f},0xe0b68b);
            b.gem(q+X*.24f,{.09f,.026f,.08f},0xffd599);
        }
        if (tile!='G') continue;
        Vec q = p+Vec{b.random()-.5f,0,b.random()-.5f};
        if (b.random()<.52f)
        {
            for (int i=-2; i<=2; ++i)
            {
                Vec r = q+X*(i*.047f)+Z*(b.random()*.15f);
                b.tri(r-X*.05f,r+X*.05f,r+Y*(.1f+b.random()*.2f)+X*(i*.07f),
                      rgb(i%2 ? 0xc3d93f : 0x80b536));
            }
        }
        if (b.random()<.041f)
            b.flowers(p+Y*.08f,b.random()<.5f ? 0xff5539 : 0xfff4c3,.27f);
    }
    // Put decorative floors in the terrain batch. Only solid walls and
    // actors should intercept a player click on the bank runner.
    for (const auto &h : map.buildings)
    {
        Builder b{mesh,Vec{float(h.x),0,float(h.y)}};
        const float d = float(h.height), door = h.doorOffset+.5f;
        bool bank = h.id.find("countinghouse")!=std::string::npos;
        if (bank)
        {
            // The runner decorates the existing flat navigation surface.
            // Use small offsets from the stone to avoid coplanar faces.
            for (int j=0; j<2*(h.height-2); ++j)
                for (int i=1; i<h.width-1; ++i)
                    b.box({i+.5f,.009f,1.25f+j*.5f},{.99f,.01f,.49f},
                          (i+j)%3 ? 0xba7946 : 0xcd8c53);
            b.box({door,.018f,d*.5f},{2.15f,.006f,d-2},brass);
            b.box({door,.023f,d*.5f},{2,.005f,d-2.14f},0x255786);
            for (float i : {-1.f,1.f})
            {
                b.box({door+i*.88f,.028f,d*.5f},{.041f,.004f,d-2.36f},brass);
                for (int j=0;j<6;++j)
                    b.block({door+i*.64f,.031f,1.74f+j*.5f},{.1f,0,.1f},Y*.002f,
                            {-.1f,0,.1f},rgb(0xffcc71));
            }
        }
    }
    // Distant hills outside the playable ground plane.
    for (int i=0; i<130; ++i)
    {
        float t = i*2*pi/130;
        Vec d{std::cos(t),0,std::sin(t)};
        b.gem(Vec{50,-3,50}+d*(72/std::max(std::abs(d.x),std::abs(d.z))),
              {18,6+b.random()*14,18},i%2 ? 0x80b764 : 0x638498);
    }
}

void house(Mesh &mesh, const Building &h, bool upper)
{
    Builder b{mesh,Vec{float(h.x),0,float(h.y)}};
    float w = float(h.width), d = float(h.height), door = h.doorOffset+.5f;
    bool bank = h.id.find("countinghouse")!=std::string::npos;
    unsigned roof = bank ? 0x21628b : h.x%3==0 ? 0xbb4533 : 0xd66836;
    unsigned trim = bank ? brass : 0xffbf6a;
    if (!upper)
    {
        for (int i=0; i<h.width; ++i) for (int j=0; j<h.height; ++j)
            if (h.IsWall(i+h.x,j+h.y))
                b.box({i+.5f,.19f,j+.5f},{.99f,.38f,.99f},0xc59e85);
        return;
    }
    const float eave = 3.05f, mid = d*.5f;
    auto wall = [&](float x,float z,float width,float depth)
    {
        b.box({x,1.7f,z},{width,2.68f,depth},0xffd498);
        for (float y : {.55f,2.55f,2.99f})
            b.box({x,y,z},{width+.12f,.15f,depth+.12f},oak);
    };
    for (float x : {.5f,w-.5f}) wall(x,mid,.72f,d-.27f);
    wall(w*.5f,.5f,w-.23f,.72f);
    wall((door-.54f)*.5f,d-.5f,door-.54f,.72f);
    wall((door+.54f+w)*.5f,d-.5f,w-door-.54f,.72f);
    b.box({door,2.53f,d-.5f},{1.09f,1.05f,.72f},oak);
    for (float x : {.2f,w-.2f,door-.65f,door+.65f})
        for (float z : {.21f,d-.21f})
            b.box({x,1.68f,z},{.36f,2.62f,.36f},oak);
    for (float side : {-1.f,1.f})
    {
        float x = side < 0 ? .07f : w-.07f;
        b.tri({x,eave,0},{x,eave,d},{x,eave+mid*.8f,mid},rgb(cream));
        b.beam({x,3,mid},{x,eave+mid*.8f,mid},.19f,oak);
        for (int j=1;j<d-1;++j)
        {
            b.box({x,1.65f,j+.5f},{.15f,1.38f,.73f},dark);
            b.box({x+side*.08f,1.65f,j+.5f},{.06f,1.16f,.52f},0x49738a,3);
            b.box({x+side*.12f,1.65f,j+.5f},{.06f,1.19f,.076f},oak);
        }
        // Each course overhangs the one below it.
        int rows = int(mid*2)+1;
        for (int j=0; j<rows; ++j)
        {
            float step = (mid+.29f)/rows, z = (j+.5f)*step;
            for (int k=0; k<h.width+1; ++k)
            {
                Vec p{float(k),eave+(mid-z)*.80f,mid+side*z};
                b.block(p,X*.5f,{0,.071f,side*.042f},{0,-step*.4f*side,step*.5f},
                        rgb(roof)*(.86f+.22f*b.random()));
            }
        }
        for (float g : {-.43f,w+.43f})
            b.beam({g,eave+mid*.8f,mid},{g,eave-.25f,mid+side*(mid+.3f)},.17f,dark);
        for (float z : {d+.11f,.05f})
            b.beam({door+side*.48f,2.57f,z},{door+side*1.18f,3.03f,z},.15f,oak);
    }
    b.box({w*.5f,eave+mid*.8f+.07f,mid},{w+1.08f,.19f,.18f},bank ? brass : dark);
    b.box({1.35f,4.65f,mid+.32f},{.68f,2.3f,.72f},0xb79487);
    b.box({1.35f,5.84f,mid+.32f},{.84f,.25f,.88f},0xe7c8ab);

    // Projecting front gable, glazed casements and flower boxes.
    float gable = bank ? 1.8f : 1.35f;
    b.tri({door-gable,2.74f,d+.2f},{door+gable,2.74f,d+.2f},
          {door,2.74f+gable,d+.2f},rgb(cream));
    b.box({door,2.78f,d+.25f},{gable*2,.16f,.17f},oak);
    for (float s : {-1.f,1.f})
    {
        b.beam({door,2.74f+gable,d+.26f},{door+gable*s,2.74f,d+.26f},.19f,oak);
        b.block({door+s*gable*.5f,2.85f+gable*.5f,d-.59f},
                {.5f*gable,-s*.5f*gable,0},{s*.074f,.074f,0},Z*.95f,rgb(roof)*1.08f);
        float x = door+s*.56f;
        for (int j=0;j<6;++j)
            b.box({x,.2f+j*.33f,d-.05f},{.21f,.319f,.29f},0xe2c29c);
        float u = s<0 ? (door-.65f)*.5f : (w+door+.65f)*.5f;
        if (std::abs(u-door) < 1.5f) continue;
        b.box({u,1.59f,d-.08f},{1.3f,1.52f,.15f},dark);
        b.box({u,1.59f,d},{1.09f,1.31f,.08f},0x3c5566,3);
        b.box({u,1.59f,d+.05f},{.09f,1.31f,.09f},oak);
        b.box({u,1.65f,d+.05f},{1.1f,.09f,.09f},oak);
        b.box({u,.91f,d+.09f},{1.38f,.28f,.53f},0x965434);
        for (float i : {-.43f,0.f,.43f})
            b.flowers({u+i,1.1f,d+.17f},bank ? 0xfff6dc : 0xff4824,.33f);
        float a = door+s*1.11f;
        if (bank)
        {
            b.box({a,1.75f,d+.12f},{.62f,1.53f,.08f},brass);
            b.box({a,1.77f,d+.17f},{.55f,1.36f,.05f},0x2345aa);
            b.box({a,2.52f,d+.16f},{.8f,.09f,.09f},trim);
            b.cone({a,1.76f,d+.21f},{a,1.76f,d+.25f},.18f,.18f,brass,6);
        }
        else
        {
            b.box({a,2.11f,d+.18f},{.28f,.5f,.25f},dark);
            b.box({a,2.11f,d+.23f},{.24f,.35f,.28f},0xffd565,1);
        }
    }
    if (bank)
    {
        // A pair of dormers leaves the main gable and counter easy to spot
        // at the shallowest camera angle.
        for (float side : {-1.f,1.f})
        {
            float x = door+side*2.89f;
            Vec window{x,4.02f,d-.52f};
            b.box(window-Z*.5f,{1.04f,1.27f,1.04f},cream);
            b.box(window+Z*.04f,{.75f,1,.09f},oak);
            b.box(window+Z*.1f,{.55f,.84f,.06f},0x47627c,3);
            b.box(window+Z*.14f,{.074f,.9f,.04f},oak);
            b.box(window+Z*.14f,{.63f,.081f,.04f},oak);
            b.box(window+Vec{0,-.44f,.22f},{1,.19f,.29f},oak);
            for (int j : {-1,0,1}) b.flowers(window+Vec{j*.3f,-.3f,.19f},0xfffceb,.229f);
            Vec peak = window+Vec{0,1.17f,.06f};
            b.tri(window+Vec{-.55f,.56f,.06f},window+Vec{.55f,.56f,.06f},peak,rgb(cream));
            for (float s : {-1.f,1.f})
            {
                b.block(peak+Vec{s*.36f,-.36f,-.99f},{.36f,-s*.36f,0},{s*.062f,.062f,0},
                        Z*1.22f,rgb(0x256285));
                b.beam(peak+Z*.23f,peak+Vec{s*.7f,-.72f,.23f},.115f,oak);
            }
            b.cone(peak+Z*.19f,peak+Vec{0,.29f,.19f},.116f,.02f,brass);
            Vec lamp{x+side*.96f,1.8f,d+.23f};
            b.box(lamp,{.25f,.4f,.25f},0xffce5d,1);
            b.box(lamp-Y*.215f,{.3f,.063f,.3f},dark);
            b.cone(lamp+Y*.19f,lamp+Y*.37f,.27f,.06f,dark,4);
            b.beam(lamp+Y*.37f,lamp+Y*.37f-Z*.42f,.074f,dark);
            for (float s : {-1.f,1.f})
                b.box(lamp+Vec{s*.12f,0,.12f},{.034f,.43f,.034f},dark);
        }
        Vec sign{door,2.92f,d+.36f};
        b.cone(sign,sign+Z*.17f,.69f,.69f,brass,18);
        b.cone(sign+Z*.17f,sign+Z*.19f,.61f,.61f,0x77361d,18);
        for (int i : {-1,1}) for (int j=0;j<(i==1 ? 5 : 3);++j)
        {
            Vec p = sign+Vec{i*.2f,-.31f+.13f*j,.29f};
            b.cone(p,p+Y*.107f,.2f,.2f,0xffba15,12);
            b.cone(p+Y*.09f,p+Y*.11f,.2f,.2f,0xffed88,12);
        }
    }
}

void character(Mesh &mesh, Vec p, float angle, float step, unsigned shirt, int style, Outfit outfit)
{
    Builder b{mesh,p,angle};
    unsigned skin = style==2 ? 0xbb7750 : 0xffb576;
    unsigned hair = style==1 ? 0x8f4027 : style==3 ? 0xe7c49c : 0x362637;
    float bob = std::abs(std::sin(step))*.055f;
    for (float s : {-1.f,1.f})
    {
        float sweep = std::sin(step)*s*.235f;
        Vec foot{s*.108f,.135f+std::max(0.f,sweep*.6f),sweep};
        b.cone(foot,{s*.115f,.66f+bob,0},.082f,.11f,0x493446);
        b.box(foot+Vec{0,-.056f,.036f},{.175f,.15f,.255f},dark);
        b.cone(foot,foot+Y*.16f,.102f,.116f,oak);
    }
    b.origin.y += bob;
    b.cone({0,.49f,0},{0,.8f,0},style==1 ? .33f : .255f,.186f,shirt);
    b.cone({0,.71f,0},{0,1.07f,0},.18f,.247f,shirt);
    b.cone({0,.68f,0},{0,.77f,0},.232f,.225f,dark);
    b.box({0,.73f,.222f},{.116f,.09f,.028f},brass);
    b.gem({0,1.31f,.022f},{.266f,.305f,.268f},skin,.01f);
    b.gem({0,1.465f,-.025f},{.317f,.237f,.323f},hair);
    for (float s : {-1.f,1.f})
    {
        b.gem({s*.208f,1.37f,-.047f},{.117f,.175f,.201f},hair);
        b.box({s*.092f,1.311f,.225f},{.037f,.064f,.028f},0x342234);
        Vec hand{s*.323f,.67f,-s*.232f*std::sin(step)};
        // Pose three is the contact phase in the shared game presentations.
        // These joint offsets affect only the model, never action timing.
        constexpr float swings[] = {.38f,-.44f,-.93f,1.57f,1.91f,1.65f,1.14f,.69f};
        float swing = .72f;
        if (s<0 && outfit.pose>=0)
        {
            swing = swings[std::min(7,outfit.pose)];
            hand = {-.34f,1.03f+.32f*std::cos(swing),.21f+.24f*std::sin(swing)};
        }
        if (s>0 && outfit.shield)
        {
            hand = {.34f,.81f,.18f};
            Vec front = hand+Vec{.13f,0,.082f};
            b.cone(hand,front,.319f,.31f,oak,10);
            b.cone(front,front+(front-hand)*.13f,.29f,.266f,brass,10);
            b.cone(front+(front-hand)*.13f,front+(front-hand)*.19f,.22f,.22f,0x674027,10);
        }
        if (s<0 && outfit.held!=ItemType::NONE)
        {
            const auto item = outfit.held;
            const bool pick = item==ItemType::BRONZE_PICKAXE || item==ItemType::LOANED_PICKAXE ||
                item==ItemType::STEEL_PICKAXE || item==ItemType::IRON_PICKAXE;
            const bool sword = item==ItemType::BRONZE_SWORD || item==ItemType::DEVELOPER_GODSWORD;
            Vec axis{0,std::cos(swing),std::sin(swing)};
            Vec edge{0,-axis.z,axis.y};
            Vec tip = hand+axis*.56f;
            unsigned metal = item==ItemType::BRONZE_AXE || item==ItemType::BRONZE_PICKAXE ||
                item==ItemType::BRONZE_SWORD ? 0xd5894d : 0xabc7d4;
            b.beam(hand-axis*.15f,tip,.062f,oak);
            if (pick)
            {
                for (float dir : {-1.f,1.f})
                    b.cone(tip,tip+edge*(dir*.265f)-axis*.08f,.084f,.019f,metal,5);
            }
            else if (sword)
            {
                b.beam(hand+axis*.12f-edge*.147f,hand+axis*.12f+edge*.147f,.047f,brass);
                b.cone(hand+axis*.14f,tip+axis*.26f,.088f,.008f,metal,4);
            }
            else b.cone(tip-edge*.055f,tip+edge*.183f,.065f,.148f,metal,5);
        }
        Vec shoulder{s*.225f,1,0}, elbow = (shoulder+hand)*.5f;
        b.cone(elbow,shoulder,.114f,.102f,shirt);
        b.cone(hand,elbow,.069f,.085f,skin);
        b.cone(hand,hand+(elbow-hand)*.51f,.08f,.089f,oak);
        b.gem(hand,{.086f,.108f,.09f},skin);
    }
    b.cone({0,1,0},{0,1.131f,0},.24f,.21f,style==0 ? 0xda3026 : cream);
    b.beam({.159f,1.077f,-.178f},{-.18f,.718f,-.188f},.071f,oak);
    b.box({-.123f,.638f,-.2f},{.31f,.27f,.161f},0x884525);
    b.box({-.123f,.694f,-.286f},{.315f,.143f,.054f},0xb56727);
    b.box({-.123f,.628f,-.32f},{.061f,.078f,.023f},brass);
    if (!style)
    {
        b.beam({0,1.079f,-.18f},{-.33f,1.057f,-.32f},.127f,0xd32a20);
        b.beam({-.33f,1.057f,-.32f},{-.56f,.935f,-.45f},.112f,0xfa4932);
    }
}

void cutawayTrunk(Mesh &mesh, Vec p)
{
    Builder b{mesh,p};
    b.cone(Y*.44f,Y*1.13f,.233f,.155f,0x77412b);
    b.gem(Y*1.16f,{.39f,.22f,.35f},0x78a734);
    b.gem({.22f,1,.08f},{.25f,.17f,.26f},0x9bc637);
}

void drop(Mesh &mesh, Vec p)
{
    Builder b{mesh,p};
    b.cone(Y*.018f,Y*.27f,.18f,.14f,0xb97134);
    b.cone(Y*.27f,Y*.34f,.11f,.16f,0xf4c474);
    b.cone(Y*.23f,Y*.27f,.156f,.145f,brass);
}

void creature(Mesh &mesh, Vec p, float yaw, bool practice)
{
    Builder b{mesh,p,yaw};
    if (practice)
    {
        b.gem(Y*.48f,{.52f,.52f,.48f},0x62953c);
        for (float side : {-1.f,1.f})
        {
            b.gem({side*.16f,.5f,.385f},{.074f,.105f,.075f},dark);
            b.gem({side*.22f,.11f,.13f},{.18f,.12f,.23f},0x375542);
            b.cone(Y*.89f,{side*.36f,1.22f,.12f},.16f,0,0xaad638,5);
        }
        return;
    }
    for (float s : {-1.f,1.f})
    {
        for (float z : {-.31f,.26f})
        {
            Vec paw{s*.245f,.115f,z};
            b.cone(paw,paw+Y*.36f,.102f,.147f,0x83331d);
            b.gem(paw+Z*.05f,{.159f,.142f,.188f},0x52252b);
        }
    }
    b.cone({0,.4f,-.3f},{.15f,.9f,-.86f},.17f,.052f,0xb14524);
    b.gem({0,.47f,0},{.5f,.44f,.61f},0x933d32);
    b.gem({0,.68f,.38f},{.48f,.42f,.45f},0xd86128);
    for (float s : {-1.f,1.f})
    {
        b.cone({s*.23f,.89f,.32f},{s*.4f,1.26f,.25f},.19f,0,dark,4);
        b.gem({s*.156f,.751f,.711f},{.115f,.108f,.066f},0x3e2430);
        b.box({s*.156f,.751f,.768f},{.098f,.055f,.026f},brass,1);
        b.gem({s*.102f,.565f,.789f},{.173f,.13f,.127f},0xffc17a);
        b.cone({s*.155f,.5f,.838f},{s*.142f,.369f,.851f},.051f,0,cream,5);
    }
    b.gem({0,.63f,.88f},{.115f,.081f,.089f},0x3c2430);
    for (float s : {-1.f,1.f})
    {
        b.cone({s*.293f,.534f,.42f},{s*.55f,.376f,.27f},.157f,0,0xf49643,5);
    }
}

void prop(Mesh &mesh, const Placement &item, bool crown)
{
    auto p = center(item.position.GetX(),item.position.GetY());
    Builder b{mesh,p};
    auto &id = item.definitionId;
    int seed = item.position.GetX()*107 + item.position.GetY()*11;
    b.generator.seed(seed);
    if (id.ends_with("_tree"))
    {
        float h = 3.2f+b.random()*1.4f;
        bool willow = id.find("willow")!=std::string::npos;
        unsigned color = willow ? 0x55973c : seed%4 ? 0x89b523 : 0xf6b421;
        if (!crown)
        {
            b.gem({.23f,.15f,.18f},{.27f,.25f,.23f},0x689335);
            b.cone({},Y*.46f,.38f,.228f,oak);
            b.cone(Y*.46f,Y*.47f,.205f,.205f,0xe2ad65);
            return;
        }
        b.cone(Y*.44f,Y*h*.75f,.238f,.113f,0x77412b);
        for (int i=0;i<5;++i)
        {
            Vec q{.864f*std::sin(i*1.26f),h*.6f+b.random()*.59f,.864f*std::cos(i*1.26f)};
            b.beam(Y*h*.32f,q,.16f,oak);
            b.gem(q,{1.06f,willow?1.42f:1.03f,1.12f},color,.21f);
        }
        b.gem(Y*(h-.29f),{1.4f,1.44f,1.45f},willow ? 0x80b336 : seed%4 ? 0xa8ce34 : 0xffcd29,.22f);
    }
    else if (id.ends_with("_rock"))
    {
        b.gem({0,.27f,0},{.66f,.66f,.63f},0x686379,.18f);
        for (int i=-1;i<=1;++i)
            b.gem({i*.24f,.65f,.1f},{.2f,.25f,.18f},id.find("copper")!=std::string::npos ?
                  0xd97944 : id.find("coal")!=std::string::npos ? 0x332b42 : 0xacb6c8);
    }
    else if (item.kind==StarterWorldExport::PlacementKind::NpcSpawn)
    {
        int style = id=="npc.elia_reed" ? 1 : seed%3+1;
        character(mesh,p,-.65f,0,style==1 ? 0xb63936 : style==2 ? 0x206a83 : 0x765693,style);
    }
    else if (item.kind==StarterWorldExport::PlacementKind::MonsterSpawn)
    {
        creature(mesh,p,0,false);
    }
    else if (id=="station.furnace")
    {
        b.cone({},Y*1.26f,.56f,.39f,0x736073);
        b.box({0,.49f,.44f},{.45f,.57f,.199f},0xff9529,1);
    }
    else
    {
        b.box({0,.41f,0},{.91f,.82f,.81f},oak);
        b.box({0,.86f,0},{1,.14f,.96f},0xc0803f);
        b.box({0,.7f,.41f},{.91f,.073f,.03f},brass);
        if (id=="station.bank")
        {
            for (int i=0;i<4;++i)
            {
                Vec coin{.264f,.939f+i*.056f,-.164f};
                b.cone(coin,coin+Y*.046f,.127f,.127f,brass,12);
            }
            b.box({-.16f,.96f,.132f},{.51f,.054f,.376f},0x962e29);
            b.box({-.16f,1,.132f},{.479f,.035f,.341f},cream);
            b.box({-.16f,1.02f,.132f},{.02f,.008f,.341f},oak);
        }
    }
}

void marker(Mesh &mesh, Vec p, unsigned color)
{
    Builder b{mesh,p+Y*.052f};
    for (int i=0; i<32; ++i)
    {
        Vec a{std::cos(i*pi/16),0,std::sin(i*pi/16)};
        Vec c{std::cos((i+1)*pi/16),0,std::sin((i+1)*pi/16)};
        b.quad(a*.42f,a*.48f,c*.48f,c*.42f,rgb(color),1);
    }
}
}
