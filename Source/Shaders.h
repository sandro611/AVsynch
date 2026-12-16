#pragma once

#include <juce_core/juce_core.h>

namespace VisualShaders
{
inline juce::String getVertexShader()
{
    return R"GLSL(
#version 150
in vec2 a_pos;
out vec2 v_uv;
void main()
{
    v_uv = a_pos * 0.5 + 0.5;
    gl_Position = vec4(a_pos, 0.0, 1.0);
}
)GLSL";
}

inline juce::String getSceneFragmentShader()
{
    const char* chunk1 = R"GLSL(
#version 150
in vec2 v_uv;
out vec4 fragColor;

uniform vec2 u_resolution;
uniform float u_time;
uniform float u_rms;
uniform float u_peak;
uniform float u_bass;
uniform float u_mid;
uniform float u_high;
uniform float u_beat;
uniform float u_reactSens;
uniform vec3  u_sceneRot;

uniform sampler2D u_audioTex;
uniform sampler2D u_userImageTex;
uniform float u_hasImage;
uniform vec2 u_imageRes;

uniform vec3 u_laser;
uniform vec3 u_bezier;
uniform vec3 u_geometry;
uniform vec3 u_clouds;
uniform vec3 u_image;
uniform vec3 u_wireframe;
uniform vec3 u_thunder;
uniform vec3 u_fire;
uniform vec3 u_ripple;

uniform float u_laserContrast;
uniform float u_laserColor;
uniform float u_bezierContrast;
uniform vec4  u_cloudsX; // sharpness, colorMix, layers, contrast
uniform float u_fireContrast;

uniform vec4  u_imageX;  // contrast, saturation, blur, edgeGlow
uniform vec2  u_imageX2; // invert, tint

uniform float u_laserHue;
uniform float u_bezierHue;
uniform float u_geometryHue;
uniform float u_cloudsHue;
uniform float u_wireframeHue;
uniform float u_thunderHue;
uniform float u_fireHue;

vec3 hueRotate(vec3 col, float angle)
{
    const vec3 k = vec3(0.57735, 0.57735, 0.57735);
    float cosA = cos(angle);
    return col * cosA + cross(k, col) * sin(angle) + k * dot(k, col) * (1.0 - cosA);
}

vec3 adjustContrast(vec3 c, float k)
{
    return clamp((c - 0.5) * k + 0.5, 0.0, 1.0);
}

float hash11(float p)
{
    p = fract(p * 0.1031);
    p *= p + 33.33;
    p *= p + p;
    return fract(p);
}

float hash21(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float noise2(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbm(vec2 p)
{
    float v = 0.0;
    float a = 0.5;
    mat2 rot = mat2(0.8, 0.6, -0.6, 0.8);
    for (int i = 0; i < 5; ++i)
    {
        v += a * noise2(p);
        p = rot * p * 2.03;
        a *= 0.5;
    }
    return v;
}

float specAt(float x) { return texture(u_audioTex, vec2(clamp(x, 0.0, 1.0), 0.25)).r; }
float waveAt(float x) { return texture(u_audioTex, vec2(clamp(x, 0.0, 1.0), 0.75)).r * 2.0 - 1.0; }

float sdSegment(vec2 p, vec2 a, vec2 b)
{
    vec2 pa = p - a, ba = b - a;
    float h = clamp(dot(pa, ba) / max(dot(ba, ba), 1e-5), 0.0, 1.0);
    return length(pa - ba * h);
}

mat2 rot2(float a)
{
    float c = cos(a), s = sin(a);
    return mat2(c, -s, s, c);
}
)GLSL";

    const char* chunk2 = R"GLSL(
vec3 renderClouds(vec2 p)
{
    if (u_clouds.x <= 0.001) return vec3(0.0);
    float t = u_time * (0.18 * u_clouds.z + 0.05);
    vec2 q = p * (1.5 + u_clouds.y * 2.5);

    float layers = clamp(u_cloudsX.z, 1.0, 5.0);
    float acc = 0.0;
    float weight = 1.0;
    float norm = 0.0;
    for (int i = 0; i < 5; ++i)
    {
        if (float(i) >= layers) break;
        float fi = float(i);
        vec2 off = vec2(t * (1.0 + fi * 0.2), t * 0.4 * (1.0 - fi * 0.1));
        acc += fbm(q * (1.0 + fi * 0.9) + off) * weight;
        norm += weight;
        weight *= 0.55;
    }
    acc /= max(norm, 1e-4);

    float sharp = mix(1.2, 6.0, u_cloudsX.x);
    float cloud = smoothstep(0.30 - u_clouds.y * 0.15, 0.88, acc * sharp);
    cloud = adjustContrast(vec3(cloud), u_cloudsX.w).x;

    vec3 cDark = vec3(0.04, 0.08, 0.18);
    vec3 cCool = vec3(0.18, 0.55, 0.95);
    vec3 cWarm = vec3(0.95, 0.28, 0.72);
    vec3 cGlow = mix(cCool, cWarm, clamp(u_mid + u_cloudsX.y - 0.5, 0.0, 1.0));
    vec3 col = mix(cDark, cGlow, cloud) * (0.45 + (u_bass * 1.25 + u_beat * 0.5) * u_reactSens);
    col = hueRotate(col, u_cloudsHue * 6.28318);
    return col * u_clouds.x;
}

vec3 renderFire(vec2 uv)
{
    if (u_fire.x <= 0.001) return vec3(0.0);
    float h = max(0.15, u_fire.y + u_bass * 0.45 * u_reactSens + u_rms * 0.25 * u_reactSens);
    vec2 fp = vec2(uv.x * 5.0, uv.y / h);
    float t = u_time * (2.2 + u_fire.z * 2.5);
    float turb = fbm(fp * (1.2 + u_fire.z) - vec2(0.0, t));
    float turb2 = fbm(fp * 2.4 - vec2(sin(t * 0.4), t * 1.4));
    float shape = (1.0 - uv.y / h) + (turb * 0.55 + turb2 * 0.35 - 0.42);
    float flame = smoothstep(0.08, 0.62, shape) * smoothstep(1.05, 0.15, uv.y / h);

    vec3 fireCol = mix(vec3(0.95, 0.18, 0.02), vec3(1.0, 0.72, 0.12), smoothstep(0.2, 0.75, flame));
    fireCol = mix(fireCol, vec3(1.0, 0.98, 0.85), smoothstep(0.75, 1.0, flame));
    fireCol = adjustContrast(fireCol, u_fireContrast);
    fireCol = hueRotate(fireCol, u_fireHue * 6.28318);
    return fireCol * flame * (0.8 + (u_rms * 1.3 + u_beat * 0.4) * u_reactSens) * u_fire.x;
}

vec3 renderWireframe(vec2 p, out float wireDepth)
{
    wireDepth = 0.85;
    if (u_wireframe.x <= 0.001) return vec3(0.0);

    float tilt = 0.25 + u_wireframe.z * 0.65;
    if (p.y > tilt - 0.02) return vec3(0.0);

    float horizonY = max(0.03, tilt - p.y);
    float z = 0.45 / horizonY;
    float x = p.x * z;
    float zScroll = z + u_time * (1.5 + u_bass * 2.5 * u_reactSens);

    float spec = specAt(clamp(abs(p.x) * 0.55, 0.0, 0.95));
    float disp = spec * (0.35 + u_rms * 0.6 * u_reactSens);
    float gridScale = 1.6 + u_wireframe.y * 5.0;

    vec2 g = vec2(x, zScroll + disp * 0.4) * gridScale;
    vec2 fw = max(fwidth(g), vec2(0.015));
    vec2 gridDist = abs(fract(g - 0.5) - 0.5) / fw;
    float line = 1.0 - min(min(gridDist.x, gridDist.y), 1.0);

    float fade = exp(-z * 0.14) * smoothstep(0.02, 0.22, horizonY);
    wireDepth = clamp(z * 0.08, 0.05, 0.95);
    vec3 wCol = mix(vec3(0.05, 0.92, 0.98), vec3(1.0, 0.18, 0.78), clamp(spec + u_beat * 0.35 * u_reactSens, 0.0, 1.0));
    wCol = hueRotate(wCol, u_wireframeHue * 6.28318);
    return wCol * line * fade * (0.8 + spec * 1.5) * u_wireframe.x;
}
)GLSL";

    const char* chunk3 = R"GLSL(
// NEW Geometry: audio-reactive 3D wireframe sphere (lat/long lines on a rotating sphere)
vec3 renderGeometry(vec2 p, out float geoDepth)
{
    geoDepth = 0.5;
    if (u_geometry.x <= 0.001) return vec3(0.0);

    // Sphere radius pulses with bass
    float radius = 0.55 + u_bass * 0.12 * u_reactSens + u_beat * 0.08 * u_reactSens;

    // Rotate the view
    vec2 rp = rot2(u_time * u_geometry.z + u_sceneRot.z) * p;
    vec3 dir = normalize(vec3(rp, 1.0));

    // Latitude + longitude lines on a sphere
    float detail = clamp(u_geometry.y, 4.0, 24.0);
    float lat = asin(clamp(dir.y, -1.0, 1.0)) / 3.14159;
    float lon = atan(dir.y, dir.x) / 6.28318;

    // Audio displacement per vertex
    float disp = (u_mid * 0.10 + u_bass * 0.08 + u_high * 0.05) * u_reactSens;

    float latLines = abs(fract(lat * detail + 0.5) - 0.5) / max(fwidth(lat * detail), 0.01);
    float lonLines = abs(fract(lon * detail + 0.5) - 0.5) / max(fwidth(lon * detail), 0.01);
    float line = 1.0 - min(min(latLines, lonLines), 1.0);

    // Rim glow based on view angle
    float rim = pow(1.0 - abs(dir.z), 2.0);

    vec3 baseCol = mix(vec3(0.15, 0.85, 1.0), vec3(1.0, 0.35, 0.85), clamp(u_mid + u_beat * 0.3, 0.0, 1.0));
    vec3 col = baseCol * (line * 0.9 + rim * 0.6) * (0.7 + disp * 2.0);

    // Depth for DOF: nearer (z high) is closer
    geoDepth = clamp(0.5 - dir.z * 0.4, 0.0, 1.0);
    col = hueRotate(col, u_geometryHue * 6.28318);
    return col * u_geometry.x * 0.55 * smoothstep(radius + 0.4, radius, length(p));
}

vec3 renderLaser(vec2 p)
{
    if (u_laser.x <= 0.001) return vec3(0.0);

    vec3 acc = vec3(0.0);
    float t = u_time * u_laser.y;
    for (int i = 0; i < 6; ++i)
    {
        float fi = float(i);
        float side = (mod(fi, 2.0) < 0.5) ? -1.0 : 1.0;
        vec2 origin = vec2(side * (0.7 + 0.2 * fi * 0.15), 0.92);
        float sweep = sin(t * (1.1 + fi * 0.23) + fi * 1.4) * (0.35 + u_laser.z * 0.95);
        vec2 dir = normalize(vec2(-side * 0.55 + sweep, -1.0));
        vec2 rel = p - origin;
        float proj = max(0.0, dot(rel, dir));
        float dist = length(rel - dir * proj);

        float spec = specAt(fi / 6.0 + 0.05);
        float width = 0.003 + 0.006 * (u_high * u_reactSens + u_beat * 0.5 * u_reactSens);
        float beam = (width / (dist + 0.0025)) * exp(-proj * 0.45);

        vec3 lCol = mix(vec3(0.1, 1.0, 0.65), vec3(0.95, 0.15, 0.95), fract(fi * 0.37 + u_high));
        lCol = hueRotate(lCol, u_laserColor * 6.28318);
        acc += lCol * beam * (0.28 + spec * 1.15 + u_beat * 0.6 * u_reactSens);
    }
    acc = adjustContrast(acc, u_laserContrast);
    acc = hueRotate(acc, u_laserHue * 6.28318);
    return acc * u_laser.x * 0.42;
}

vec3 renderBezier(vec2 uv, vec2 p)
{
    if (u_bezier.x <= 0.001) return vec3(0.0);

    vec3 acc = vec3(0.0);
    int numCurves = int(clamp(u_bezier.z, 1.0, 6.0));
    float thick = 0.003 + u_bezier.y * 0.015;

    for (int cIdx = 0; cIdx < numCurves; ++cIdx)
    {
        float fc = float(cIdx);
        float t = clamp(uv.x, 0.0, 1.0);
        float omt = 1.0 - t;

        float p0 = sin(u_time * 0.7 + fc) * 0.22;
        float p1 = (waveAt(0.2) * 0.55 + u_bass * 0.45 * u_reactSens) * ((mod(fc, 2.0) < 0.5) ? 1.0 : -1.0);
        float p2 = (waveAt(0.75) * 0.55 - u_mid * 0.45 * u_reactSens) * ((mod(fc, 2.0) < 0.5) ? -1.0 : 1.0);
        float p3 = cos(u_time * 0.8 + fc * 1.7) * 0.22;

        float curveY = omt*omt*omt*p0 + 3.0*omt*omt*t*p1 + 3.0*omt*t*t*p2 + t*t*t*p3;
        float waveDetail = waveAt(t) * (0.18 + u_rms * 0.35 * u_reactSens) * (1.0 - fc * 0.12);
        float targetY = curveY + waveDetail * cos(fc * 0.8 + u_time * 0.4);

        float d = abs(p.y - targetY);
        float glow = thick / (d + thick * 0.45);
        vec3 col = mix(vec3(0.12, 0.95, 1.0), vec3(1.0, 0.45, 0.18), fc / max(float(numCurves - 1), 1.0));
        acc += col * glow * 0.35;
    }
    acc = adjustContrast(acc, u_bezierContrast);
    acc = hueRotate(acc, u_bezierHue * 6.28318);
    return acc * u_bezier.x;
}

vec3 renderThunder(vec2 p)
{
    if (u_thunder.x <= 0.001) return vec3(0.0);

    float energy = max(u_beat, u_peak * 0.9) * u_reactSens;
    float trigger = smoothstep(u_thunder.z, u_thunder.z + 0.18, energy);
    if (trigger <= 0.01) return vec3(0.0);

    vec3 acc = vec3(0.0);
    int bolts = int(clamp(u_thunder.y, 1.0, 5.0));
    float flashTick = floor(u_time * 18.0);

    for (int b = 0; b < bolts; ++b)
    {
        float fb = float(b);
        float seed = flashTick + fb * 13.7;
        float startX = (hash11(seed) - 0.5) * 1.4;
        vec2 prevPt = vec2(startX, 1.0);

        float minDist = 10.0;
        for (int seg = 1; seg <= 9; ++seg)
        {
            float fs = float(seg) / 9.0;
            float jitter = (hash11(seed + fs * 31.1) - 0.5) * 0.42;
            vec2 nextPt = vec2(startX + jitter, 1.0 - fs * 2.0);
            minDist = min(minDist, sdSegment(p, prevPt, nextPt));
            prevPt = nextPt;
        }
        float bolt = 0.006 / (minDist + 0.003);
        acc += vec3(0.62, 0.82, 1.0) * bolt * 0.45;
    }
    acc += vec3(0.18, 0.25, 0.45) * trigger * 0.45;
    acc = hueRotate(acc, u_thunderHue * 6.28318);
    return acc * trigger * u_thunder.x;
}
)GLSL";

    const char* chunk4 = R"GLSL(
void main()
{
    float aspect = u_resolution.x / max(u_resolution.y, 1.0);
    vec2 uv = v_uv;
    vec2 p = (uv - 0.5) * vec2(aspect, 1.0) * 2.0;

    // 3D scene rotation: apply to p (x,y) — z-rot only for 2D
    vec2 rp = rot2(u_sceneRot.z * 6.28318) * p;
    rp.x += u_sceneRot.x * 0.4 * sin(u_time * 0.3);
    rp.y += u_sceneRot.y * 0.4 * cos(u_time * 0.25);
    p = mix(p, rp, 0.8);

    if (u_ripple.x > 0.001)
    {
        float rDist = length(p);
        float freq = 10.0 + u_ripple.y * 36.0;
        float spd = u_time * (3.5 * u_ripple.z + 1.0);
        float wave = sin(rDist * freq - spd);
        float amp = u_ripple.x * 0.025 * (0.25 + (u_beat * 1.15 + u_bass * 0.65) * u_reactSens) * exp(-rDist * 0.65);
        vec2 dir = (rDist > 1e-4) ? (p / rDist) : vec2(0.0);
        uv += dir * wave * amp;
        p  += dir * wave * amp * 2.0;
    }

    vec3 col = vec3(0.015, 0.02, 0.04);
    float depth = 0.90;

    if (u_hasImage > 0.5 && u_image.x > 0.001)
    {
        float imgAspect = u_imageRes.x / max(u_imageRes.y, 1.0);
        vec2 imgUV = uv - 0.5;
        if (aspect > imgAspect)
            imgUV.y *= imgAspect / aspect;
        else
            imgUV.x *= aspect / imgAspect;

        float zoom = u_image.y * (1.0 + (u_bass * 0.14 + u_beat * 0.08) * u_reactSens);
        imgUV /= max(zoom, 0.1);

        if (u_image.z > 0.001)
        {
            float w = waveAt(uv.x) * 0.06 * u_image.z;
            float sp = specAt(uv.y) * 0.05 * u_image.z;
            imgUV += vec2(sp, w);
        }

        imgUV += 0.5;
        if (imgUV.x >= 0.0 && imgUV.x <= 1.0 && imgUV.y >= 0.0 && imgUV.y <= 1.0)
        {
            vec4 tex = texture(u_userImageTex, imgUV);
            vec3 c = tex.rgb;

            // Photo adjustments
            float contrast = u_imageX.x;
            float saturation = u_imageX.y;
            float blur = u_imageX.z;
            float edgeGlow = u_imageX.w;
            float invert = u_imageX2.x;
            float tint = u_imageX2.y;

            // Simple blur via 4-tap
            if (blur > 0.001)
            {
                vec2 t = 1.0 / max(u_imageRes, vec2(1.0)) * blur * 6.0;
                vec3 b = c;
                b += texture(u_userImageTex, imgUV + vec2(t.x, 0.0)).rgb;
                b += texture(u_userImageTex, imgUV - vec2(t.x, 0.0)).rgb;
                b += texture(u_userImageTex, imgUV + vec2(0.0, t.y)).rgb;
                b += texture(u_userImageTex, imgUV - vec2(0.0, t.y)).rgb;
                c = b / 5.0;
            }

            // Contrast
            c = adjustContrast(c, contrast);

            // Saturation
            float lum = dot(c, vec3(0.299, 0.587, 0.114));
            c = mix(vec3(lum), c, saturation);

            // Invert
            c = mix(c, 1.0 - c, invert);

            // Tint
            c = mix(c, c * vec3(1.2, 0.8, 0.6) + vec3(0.1, 0.0, 0.1), tint);

            // Edge glow: luminance gradient magnitude
            if (edgeGlow > 0.001)
            {
                vec2 e = 1.0 / max(u_imageRes, vec2(1.0));
                float lC = dot(c, vec3(0.299, 0.587, 0.114));
                float lR = dot(texture(u_userImageTex, imgUV + vec2(e.x, 0.0)).rgb, vec3(0.299, 0.587, 0.114));
                float lU = dot(texture(u_userImageTex, imgUV + vec2(0.0, e.y)).rgb, vec3(0.299, 0.587, 0.114));
                float edge = clamp(abs(lC - lR) + abs(lC - lU), 0.0, 1.0);
                c += vec3(0.2, 0.8, 1.0) * edge * edgeGlow;
            }

            col = mix(col, c, clamp(u_image.x, 0.0, 1.0) * tex.a);
            float lumOut = dot(c, vec3(0.299, 0.587, 0.114));
            depth = mix(depth, 1.0 - lumOut * 0.65, clamp(u_image.x, 0.0, 1.0));
        }
    }

    col += renderClouds(p);
    col += renderFire(uv);

    float wireDepth = 0.85;
    vec3 wireCol = renderWireframe(p, wireDepth);
    if (length(wireCol) > 0.02)
    {
        col += wireCol;
        depth = min(depth, wireDepth);
    }

    float geoDepth = 0.5;
    vec3 geoCol = renderGeometry(p, geoDepth);
    if (length(geoCol) > 0.04)
    {
        col += geoCol;
        depth = min(depth, geoDepth);
    }

    col += renderLaser(p);
    col += renderBezier(uv, p);
    col += renderThunder(p);

    fragColor = vec4(col, clamp(depth, 0.0, 1.0));
}
)GLSL";

    return juce::String(chunk1) + chunk2 + chunk3 + chunk4;
}

inline juce::String getPostFragmentShader()
{
    const char* postChunk1 = R"GLSL(
#version 150
in vec2 v_uv;
out vec4 fragColor;

uniform sampler2D u_sceneTex;
uniform sampler2D u_audioTex;
uniform sampler2D u_prevFrameTex;
uniform vec2 u_resolution;
uniform float u_time;

uniform float u_rms;
uniform float u_bass;
uniform float u_mid;
uniform float u_high;
uniform float u_beat;
uniform float u_reactSens;

uniform float u_brightness;
uniform float u_hueShift;
uniform float u_contrast;
uniform float u_saturation;

uniform vec3 u_dof;
uniform vec3 u_lightLeaks;
uniform vec3 u_solarize;
uniform vec3 u_heatMap;
uniform vec3 u_grains;
uniform vec2 u_trails;

uniform float u_lightLeaksHue;
uniform float u_grainsHue;
uniform float u_heatMapHue;

float hash21(vec2 p)
{
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

vec3 hueRotate(vec3 col, float angle)
{
    const vec3 k = vec3(0.57735, 0.57735, 0.57735);
    float cosA = cos(angle);
    return col * cosA + cross(k, col) * sin(angle) + k * dot(k, col) * (1.0 - cosA);
}

vec3 adjustContrast(vec3 c, float k)
{
    return clamp((c - 0.5) * k + 0.5, 0.0, 1.0);
}

vec3 heatPalette(float t, float pal)
{
    t = clamp(t, 0.0, 1.0);
    vec3 a = mix(vec3(0.02, 0.0, 0.10), vec3(0.0, 0.05, 0.15), pal);
    vec3 b = mix(vec3(0.55, 0.05, 0.55), vec3(0.05, 0.55, 0.85), pal);
    vec3 c = mix(vec3(0.95, 0.25, 0.05), vec3(0.20, 0.95, 0.45), pal);
    vec3 d = mix(vec3(1.00, 0.88, 0.18), vec3(1.00, 0.95, 0.55), pal);
    vec3 e = vec3(1.00, 1.00, 0.98);

    if (t < 0.25) return mix(a, b, t * 4.0);
    if (t < 0.50) return mix(b, c, (t - 0.25) * 4.0);
    if (t < 0.75) return mix(c, d, (t - 0.50) * 4.0);
    return mix(d, e, (t - 0.75) * 4.0);
}
)GLSL";

    const char* postChunk2 = R"GLSL(
void main()
{
    vec4 baseSample = texture(u_sceneTex, v_uv);
    vec3 col = baseSample.rgb;

    if (u_dof.x > 0.005)
    {
        float depth = baseSample.a;
        float focal = clamp(u_dof.y + u_bass * 0.15 * u_reactSens, 0.0, 1.0);
        float coc = abs(depth - focal) * u_dof.z * u_dof.x;
        float radiusPx = clamp(coc * 22.0, 0.0, 22.0);

        if (radiusPx > 0.35)
        {
            vec2 texel = 1.0 / max(u_resolution, vec2(1.0));
            vec3 acc = col;
            float wSum = 1.0;
            float goldenAngle = 2.39996323;
            for (int i = 1; i <= 16; ++i)
            {
                float r = sqrt(float(i) / 16.0) * radiusPx;
                float a = float(i) * goldenAngle;
                vec2 offset = vec2(cos(a), sin(a)) * r * texel;
                vec4 tap = texture(u_sceneTex, clamp(v_uv + offset, 0.001, 0.999));
                acc += tap.rgb;
                wSum += 1.0;
            }
            col = acc / wSum;
        }
    }

    if (u_lightLeaks.x > 0.001)
    {
        float t = u_time * (0.45 * u_lightLeaks.z + 0.1);
        vec2 c1 = vec2(0.15 + 0.2 * sin(t), 0.85 + 0.15 * cos(t * 0.8));
        vec2 c2 = vec2(0.88 + 0.12 * cos(t * 0.7), 0.15 + 0.2 * sin(t * 1.1));
        float l1 = exp(-length(v_uv - c1) * 2.4);
        float l2 = exp(-length(v_uv - c2) * 2.8);

        vec3 warm = vec3(1.0, 0.42, 0.12);
        vec3 cool = vec3(0.22, 0.55, 1.0);
        vec3 leak1 = mix(cool, warm, u_lightLeaks.y);
        vec3 leak2 = mix(vec3(0.95, 0.15, 0.65), vec3(1.0, 0.78, 0.25), u_lightLeaks.y);
        vec3 leakCol = leak1 * l1 + leak2 * l2;
        leakCol = hueRotate(leakCol, u_lightLeaksHue * 6.28318);
        col += leakCol * (0.35 + u_bass * 0.8 * u_reactSens + u_mid * 0.5 * u_reactSens) * u_lightLeaks.x;
    }

    if (u_solarize.x > 0.001)
    {
        vec3 cNorm = clamp(col, 0.0, 1.0);
        float lum = dot(cNorm, vec3(0.299, 0.587, 0.114));
        float invMask = smoothstep(u_solarize.y - 0.12, u_solarize.y + 0.12, lum);
        vec3 sol = mix(cNorm, 1.0 - cNorm, invMask);
        sol = hueRotate(sol, (u_solarize.z * 6.28318) + u_high * 1.8 * u_reactSens);
        col = mix(col, sol, clamp(u_solarize.x, 0.0, 1.0));
    }

    if (u_heatMap.x > 0.001)
    {
        float lum = dot(col, vec3(0.299, 0.587, 0.114));
        float fftBoost = texture(u_audioTex, vec2(v_uv.x, 0.25)).r * 0.25 * u_reactSens;
        float heatVal = clamp((lum + fftBoost * (1.0 - v_uv.y)) * u_heatMap.y, 0.0, 1.0);
        vec3 thermal = heatPalette(heatVal, u_heatMap.z);
        thermal = hueRotate(thermal, u_heatMapHue * 6.28318);
        col = mix(col, thermal, clamp(u_heatMap.x, 0.0, 1.0));
    }

    if (u_grains.x > 0.001)
    {
        float gScale = 1.0 + u_grains.y * 2.5;
        float gTime = floor(u_time * (18.0 + u_grains.z * 28.0));
        vec2 gCoord = floor(v_uv * u_resolution / gScale);
        float n = hash21(gCoord + gTime * 0.137);
        float film = (n - 0.5) * (0.14 + u_rms * 0.22 * u_reactSens);
        float sparkle = step(0.992 - u_beat * 0.015 * u_reactSens, n) * (0.6 + (u_high * 1.2 + u_beat * 0.9) * u_reactSens);
        vec3 grainCol = vec3(film + sparkle);
        grainCol = hueRotate(grainCol, u_grainsHue * 6.28318);
        col += grainCol * u_grains.x;
    }

    if (u_trails.x > 0.001)
    {
        vec3 prev = texture(u_prevFrameTex, v_uv).rgb;
        float decay = clamp(u_trails.y, 0.0, 0.99);
        vec3 trail = max(col, prev * decay);
        col = mix(col, trail, clamp(u_trails.x, 0.0, 1.0));
    }

    if (u_hueShift > 0.001)
        col = hueRotate(col, u_hueShift * 6.2831853);

    col *= u_brightness;
    col = adjustContrast(col, u_contrast);

    float lum = dot(col, vec3(0.299, 0.587, 0.114));
    col = mix(vec3(lum), col, u_saturation);

    col = col / (1.0 + col * 0.35);

    fragColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}
)GLSL";

    return juce::String(postChunk1) + postChunk2;
}
}
