// Y-up world. All camera distances are in map cells.
cbuffer Camera : register(b0, space1)
{
    float4 eye;       // w: time
    float4 rightAxis; // w: horizontal tangent
    float4 upAxis;    // w: vertical tangent
    float4 forwardAxis;
    float4 focus;     // w: night mix
    float4 clipZ;
};

struct Input
{
    float3 pos : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float3 tint : TEXCOORD2;
    float material : TEXCOORD3;
};

struct Varying
{
    float4 pos : SV_Position;
    float3 tint : TEXCOORD0;
    float3 shadow : TEXCOORD1;
    float4 extra : TEXCOORD2;
    float3 normal : TEXCOORD3;
};

static const float3 sun = float3(-.48, .8, .36);

float3 lightSpace(float3 p)
{
    float3 offset = p - floor(focus.xyz);
    return float3(dot(offset, float3(.6,0,.8)) / 30,
                  dot(offset, float3(.64,.6,-.48)) / 30,
                  .5 - dot(offset,sun) / 140);
}

float4 VSDepth(Input v) : SV_Position
{
    return float4(lightSpace(v.pos),1);
}

void PSDepth() {}

Varying VSMain(Input v)
{
    Varying o;
    float3 delta = v.pos - eye.xyz;
    float depth = dot(delta,forwardAxis.xyz);
    o.pos = float4(dot(delta,rightAxis.xyz)/rightAxis.w, dot(delta,upAxis.xyz)/upAxis.w,
                   clipZ.x * depth - clipZ.y, depth);
    o.tint = v.tint;
    o.shadow = lightSpace(v.pos + v.normal * .016);
    o.extra = float4(v.material, focus.w, depth, eye.w);
    o.normal = v.normal;
    // Screen-space controls and HUD share the vertex stream, bypassing the camera.
    if (v.material >= 4) o.pos = float4(v.pos, 1);
    return o;
}

Texture2D<float> shadowMap : register(t0, space2);
SamplerState shadowSampler : register(s0, space2);

float visibility(float3 p)
{
    float2 uv = float2(.5 + p.x*.5, .5 - p.y*.5);
    float total = 0;
    [unroll] for (int y=-1; y<=1; ++y)
    [unroll] for (int x=-1; x<=1; ++x)
    {
        float z = shadowMap.SampleLevel(shadowSampler, uv + float2(x,y)/2048, 0);
        total += p.z - .00038 <= z;
    }
    return lerp(total/9, 1, smoothstep(.87,1,max(abs(p.x),abs(p.y))));
}

float4 PSMain(Varying i) : SV_Target
{
    float kind = round(i.extra.x);
    if (kind >= 4) return float4(i.tint, 1);
    float night = i.extra.y;
    float3 fog = lerp(float3(.72,.87,1),float3(.10,.17,.32),night);
    float light = max(0,dot(sun,i.normal));
    float sky = .5+.5*i.normal.y;
    float3 ambient = lerp(float3(.49,.47,.55),float3(.64,.69,.77),sky);
    float3 diffuse = visibility(i.shadow) * light * float3(.58,.48,.33);
    float3 lit = lerp(ambient + diffuse, float3(.30,.43,.68)*(.72+.48*sky)+diffuse*.22,night);
    float3 c = i.tint * lit;
    if (kind == 1) c = i.tint; // lanterns and markers
    if (kind == 3) c = lerp(c, float3(1,.68,.25), night);
    if (kind == 2)
    {
        float wave = sin(140*i.shadow.x + 33*i.shadow.y + 4*sin(i.shadow.y*63) + i.extra.w*1.7);
        c += .13 * smoothstep(.88,1,wave) * (1-.75*night);
    }
    return float4(lerp(c, fog, smoothstep(13,69,i.extra.z)), 1);
}
