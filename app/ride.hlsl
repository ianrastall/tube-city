cbuffer Camera : register(b0)
{
    row_major float4x4 viewProjection;
    float4 eyeTime;
    float4 skyRight;
    float4 skyUp;
    float4 skyForward;
    float4 sunFog;
    float4 ambientWindows;
    float4 keyLight;
    float4 districtHaze;
    float4 skyLayers;
    float4 laneReflection;
};

Texture2DArray<float4> districtSkies : register(t0);
Texture2D<float4> rideHud : register(t1);
SamplerState skySampler : register(s0);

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

float3 sampleSkyLayer(float2 uv, float layer)
{
    float3 color = districtSkies.SampleLevel(skySampler, float3(uv, layer), 0).rgb;
    float seam = min(uv.x, 1 - uv.x);
    if (seam < .038)
    {
        float3 mirror = districtSkies.SampleLevel(skySampler, float3(1 - uv.x, uv.y, layer), 0).rgb;
        color = lerp(color, mirror, .5 * (1 - smoothstep(0, .038, seam)));
    }
    return color;
}

float3 sky(float3 ray)
{
    if (skyLayers.w == 0)
    {
        return lerp(districtHaze.rgb, ambientWindows.rgb * .29, sqrt(saturate(ray.y)));
    }
    float2 uv = float2(frac(atan2(ray.x, ray.z) * .15915494 + .5),
        saturate(.55 - asin(clamp(ray.y, -.9999, .9999)) * .31830989));
    float3 color = sampleSkyLayer(uv, skyLayers.x);
    if (skyLayers.z > .001)
    {
        color = lerp(color, sampleSkyLayer(uv, skyLayers.y), skyLayers.z);
    }
    return color * keyLight.w;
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

float4 hudPS(SkyPixel input) : SV_Target
{
    return rideHud.SampleLevel(skySampler, input.screenRay * float2(.5, -.5) + .5, 0);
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
    float3 sun = normalize(sunFog.xyz);
    float3 paint = input.color.rgb;
    float sunLit = saturate(dot(normal, sun));
    float skyLit = saturate(normal.y * .5 + .5);
    float3 incident = ambientWindows.rgb * (.63 + .54 * skyLit) + sunLit * keyLight.rgb;
    float specular = pow(saturate(dot(normal, normalize(sun - ray))), 22);
    float3 light = paint * incident + specular * keyLight.rgb * .21;
    float alpha = 1;
    if (input.surface == 1 || input.surface == 6 || input.surface == 7)
    {
        bool curtain = input.surface == 6;
        bool brick = input.surface == 7;
        float2 grid = input.uv / (curtain ? float2(1.58, 3.65) : (brick ? float2(2.75, 3.25) : float2(2.38, 3.45)));
        float2 cell = floor(grid);
        float2 facadeSeed = floor(float2(dot(input.world.xz, normal.xz),
            dot(input.world.xz, float2(-normal.z, normal.x)) - input.uv.x) * .11 + .015);
        float2 window = abs(frac(grid) - .5);
        float2 edge = max(fwidth(grid), .002);
        float2 pane = curtain ? float2(.455, .425) : float2(.34, .28);
        float2 opening = 1 - smoothstep(pane - edge, pane + edge, window);
        float mullion = smoothstep(.018, .018 + edge.x, window.x);
        float mask = opening.x * opening.y * mullion;
        float lit = step(1 - ambientWindows.w, randomCell(cell + facadeSeed * 7));
        float shade = noise(cell * .28 + facadeSeed);
        float band = smoothstep(.46, .49, window.y);
        float sill = smoothstep(.026, .045, abs(window.y - pane.y - .035));
        float room = randomCell(cell + float2(5, 23) + facadeSeed * 11);
        float blinds = lerp(1, .38 + .62 * smoothstep(.09, .20, frac(grid.y)), step(.58, room));
        float3 roomLight = lerp(float3(.82, .42, .17), float3(.38, .66, .88), step(.79, room));
        float3 reflected = lerp(districtHaze.rgb, ambientWindows.rgb, skyLit) * (.30 + .24 * shade);
        float3 glass = paint * .16 + reflected + lit * roomLight * (.55 + .40 * room) * blinds;
        float mortar = smoothstep(.44, .5, abs(frac(input.uv.y * 2.4) - .5));
        light *= (.84 + .28 * shade) * (.65 + .35 * sill) * (1 - .23 * band - (brick ? .14 * mortar : 0));
        light = lerp(light, glass, mask * (1 - smoothstep(.35, 1.25, max(edge.x, edge.y))));
    }
    else if (input.surface == 2)
    {
        light = paint * 1.28;
    }
    else if (input.surface == 3 || input.surface == 11)
    {
        bool tube = input.surface == 11;
        float grazing = pow(saturate(1 - abs(dot(normal, ray))), 3.2);
        float3 reflected = normalize(reflect(ray, normal));
        float glint = pow(saturate(dot(reflected, sun)), 32);
        float2 panel = abs(input.uv - .5);
        float seam = smoothstep(.471, .496, max(panel.x, panel.y));
        float edgeGlint = smoothstep(.448, .47, panel.y) * (1 - smoothstep(.48, .495, panel.y));
        float reflectionFade = (1 - smoothstep(80, 165, distanceToEye)) * grazing;
        float localTint = tube ? laneReflection.w * (1 - smoothstep(50, 180, distanceToEye)) : 0;
        paint = lerp(paint, laneReflection.rgb, localTint);
        light = paint * ((tube ? .56 : .35) + .27 * seam) + keyLight.rgb * (.52 * glint + .19 * edgeGlint);
        if (reflectionFade > .06 && skyLayers.w < 1.5)
        {
            light += sky(reflected) * reflectionFade * (tube ? .42 : .57);
        }
        alpha = tube ? input.color.a
            : saturate(input.color.a * (.54 + .73 * grazing + .57 * seam + .65 * glint))
                * (1 - smoothstep(170, 410, distanceToEye));
    }
    else if (input.surface == 4)
    {
        float wave = sin(input.world.x * .24 + input.world.z * .13 + eyeTime.w * .73)
            * sin(input.world.z * .67 - eyeTime.w * .93);
        float ripples = sin(input.world.z * .88 + sin(input.world.x * .27) + eyeTime.w * .8);
        float3 reflection = reflect(ray, normalize(float3(wave * .045, 1, ripples * .037)));
        float glint = pow(saturate(dot(reflection, sun)), 21);
        float fresnel = pow(saturate(1 - abs(ray.y)), 3);
        float3 reflectionColor = skyLayers.w < 1.5 ? sky(reflection) : districtHaze.rgb;
        light = light * (.35 + .12 * wave) + glint * keyLight.rgb * .34
            + reflectionColor * (.19 + .43 * fresnel);
    }
    else if (input.surface == 5)
    {
        float2 block = abs(frac(input.world.xz / float2(31, 47)) - .5);
        float road = smoothstep(.42, .48, max(block.x, block.y));
        float stripe = smoothstep(.493, .5, block.x) * step(.50, frac(input.world.z * .16));
        light *= .85 + noise(input.world.xz / 18.0) * .31 - road * .44;
        light += stripe * districtHaze.rgb * (1 - smoothstep(65, 135, distanceToEye)) * .22;
    }
    else if (input.surface == 8)
    {
        light = paint * 1.28;
    }
    else if (input.surface == 9)
    {
        light = lerp(paint, float3(.95, .94, .88), .24) * .92;
        alpha = input.color.a;
    }
    else if (input.surface == 10)
    {
        float panel = smoothstep(.472, .497, max(abs(input.uv.x - .5), abs(input.uv.y - .5)));
        light = paint * (.72 + .17 * skyLit - .21 * panel);
    }
    float fog = 1 - exp(-max(distanceToEye - 15, 0) * sunFog.w);
    if (input.surface == 8)
    {
        fog *= .30;
    }
    float3 haze = districtHaze.rgb * (.77 + .23 * pow(saturate(dot(ray, sun)), 4));
    if (input.surface == 10)
    {
        haze = float3(.69, .72, .71);
    }
    return float4(display(lerp(light, haze, fog)), alpha);
}
