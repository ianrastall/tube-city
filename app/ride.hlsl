cbuffer Camera : register(b0)
{
    row_major float4x4 viewProjection;
    float4 eyeTime;
    float4 skyRight;
    float4 skyUp;
    float4 skyForward;
};

struct SceneInput
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
    uint surface : TEXCOORD1;
};

struct ScenePixel
{
    float4 screen : SV_Position;
    float3 world : POSITION;
    float3 normal : NORMAL;
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
    nointerpolation uint surface : TEXCOORD1;
};

struct SkyPixel
{
    float4 screen : SV_Position;
    float2 screenRay : TEXCOORD0;
};

static const float3 sun = float3(-0.61, 0.16, 0.78);
static const float3 horizon = float3(0.41, 0.24, 0.24);

float randomCell(float2 cell)
{
    return frac(sin(dot(cell, float2(127.1, 311.7))) * 43758.5453);
}

float noise(float2 p)
{
    float2 cell = floor(p);
    float2 t = frac(p);
    t = t * t * (3.0 - 2.0 * t);
    return lerp(lerp(randomCell(cell), randomCell(cell + float2(1, 0)), t.x),
                lerp(randomCell(cell + float2(0, 1)), randomCell(cell + 1), t.x), t.y);
}

float3 display(float3 radiance)
{
    return sqrt(saturate(radiance));
}

float3 sky(float3 ray)
{
    float elevation = max(0, ray.y);
    float sunward = saturate(dot(ray, sun));
    float3 high = float3(0.024, 0.069, 0.142);
    float3 low = lerp(float3(0.24, 0.24, 0.32), horizon, pow(sunward, 5));
    float3 light = lerp(low, high, saturate(pow(elevation, .57) * 1.55));
    light += float3(0.53, 0.20, 0.072) * pow(sunward, 44);
    light += float3(0.80, 0.42, 0.17) * smoothstep(.9991, .9993, sunward);
    float2 layer = ray.xz / max(.065, ray.y + .12) * float2(3.9, 8.5);
    float veil = smoothstep(.47, .72, noise(layer) * .68 + .32 * noise(layer * 2.9));
    light += lerp(float3(.032, .032, .052), float3(.17, .093, .062), sunward)
        * veil * smoothstep(.015, .17, elevation) * (1 - smoothstep(.28, .66, elevation));
    return light;
}

SkyPixel skyVS(uint vertex : SV_VertexID)
{
    SkyPixel output;
    float2 p = float2((vertex << 1) & 2, vertex & 2);
    output.screenRay = p * 2 - 1;
    output.screen = float4(output.screenRay, 1, 1);
    return output;
}

float4 skyPS(SkyPixel input) : SV_Target
{
    float3 ray = normalize(skyForward.xyz + input.screenRay.x * skyRight.xyz + input.screenRay.y * skyUp.xyz);
    return float4(display(sky(ray)), 1);
}

ScenePixel sceneVS(SceneInput input)
{
    ScenePixel output;
    output.screen = mul(float4(input.position, 1), viewProjection);
    output.world = input.position;
    output.normal = input.normal;
    output.color = input.color;
    output.uv = input.uv;
    output.surface = input.surface;
    return output;
}

float4 scenePS(ScenePixel input) : SV_Target
{
    float3 direction = input.world - eyeTime.xyz;
    float distanceToEye = length(direction);
    float3 ray = direction / max(distanceToEye, .001);
    float3 normal = normalize(input.normal);
    float3 paint = input.color.rgb;
    float sunLit = saturate(dot(normal, sun));
    float skyLit = saturate(normal.y * .5 + .5);
    float3 incident = float3(.10, .145, .22) + skyLit * float3(.16, .21, .28)
        + sunLit * float3(.64, .43, .30);
    float specular = pow(saturate(dot(normal, normalize(sun - ray))), 22);
    float3 light = paint * incident + specular * float3(.18, .14, .12);
    float alpha = 1;
    if (input.surface == 1)
    {
        float2 grid = input.uv / float2(2.38, 3.45);
        float2 cell = floor(grid);
        float2 facadeSeed = floor((input.world.xz - input.uv.x * normal.zx) * .07);
        float2 window = abs(frac(grid) - .5);
        float2 edge = max(fwidth(grid), .002);
        float2 opening = 1 - smoothstep(float2(.34, .28) - edge, float2(.34, .28) + edge, window);
        float mullion = smoothstep(.018, .018 + edge.x, window.x);
        float mask = opening.x * opening.y * mullion;
        float lit = step(.48, randomCell(cell + facadeSeed * 7));
        float shade = noise(cell * .28 + facadeSeed);
        float band = smoothstep(.46, .49, window.y);
        float room = randomCell(cell + float2(5, 23) + facadeSeed * 11);
        float3 roomLight = lerp(float3(.72, .32, .115), float3(.49, .66, .79), step(.84, room));
        float3 glass = paint * float3(.16, .28, .46) + (shade * .045) + lit * roomLight * (.65 + .35 * room);
        light = lerp(light * (1 - .20 * band), glass, mask * (1 - smoothstep(.35, 1.25, max(edge.x, edge.y))));
    }
    else if (input.surface == 2)
    {
        light = paint * 1.28;
    }
    else if (input.surface == 3)
    {
        float grazing = pow(saturate(1 - abs(dot(normal, ray))), 3.7);
        float reflectSun = pow(saturate(dot(reflect(ray, normal), sun)), 21);
        light = paint * .23 + reflectSun * float3(.58, .32, .13);
        alpha = input.color.a * (.19 + 1.03 * grazing + reflectSun * 1.5);
        alpha *= 1 - smoothstep(170, 410, distanceToEye);
    }
    else if (input.surface == 4)
    {
        float wave = sin(input.world.x * .24 + input.world.z * .13 + eyeTime.w * .73)
            * sin(input.world.z * .67 - eyeTime.w * .93);
        float glint = pow(saturate(dot(reflect(ray, normalize(float3(wave * .075, 1, wave * .12))), sun)), 15);
        light = light * (.55 + .1 * wave) + glint * float3(.42, .27, .15);
    }
    else if (input.surface == 5)
    {
        float2 block = abs(frac(input.uv / float2(18, 26)) - .5);
        float road = smoothstep(.43, .49, max(block.x, block.y));
        light *= .75 + noise(input.world.xz / 12.0) * .33 - road * .29;
    }
    float fog = 1 - exp(-max(distanceToEye - 15, 0) * .0041);
    float3 haze = lerp(float3(.19, .19, .24), horizon, pow(saturate(dot(ray, sun)), 4)) * .82;
    return float4(display(lerp(light, haze, fog)), alpha);
}
