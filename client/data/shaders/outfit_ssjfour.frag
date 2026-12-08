// Super Saiyajin 4 (Dragon Ball): corpo puxado para o vermelho e chama dourada com pontas vermelhas.
// Vertex: outfit_outline_ultra.frag (sprite isolada com margem, DrawQueueItemOutfitWithShader). Lista no
// servidor em data/scripts/creaturescripts/outfitshaders.lua; registro em modules/game_shaders.
uniform mat4 u_Color;
uniform sampler2D u_Tex0;
uniform float u_Time;
uniform mat3 u_TextureMatrix;
varying vec2 v_TexCoord;
varying vec2 v_TexCoord2;
varying vec2 v_Position;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

float alphaAt(vec2 uv) {
    return smoothstep(0.1, 0.5, texture2D(u_Tex0, uv).a);
}

// media da silhueta num anel de raio r (em pixels da sprite)
float ring(vec2 uv, vec2 px, float r) {
    float s = 0.0;
    for (int k = 0; k < 8; k++) {
        float a = float(k) * 0.785398;
        s += alphaAt(uv + vec2(cos(a), sin(a)) * px * r);
    }
    return s / 8.0;
}

// cor do outfit com a camada de cores (template ao lado da sprite), lida no centro do texel para ficar nitida
vec4 outfitBase(vec2 px) {
    vec2 baseUv = (floor(v_TexCoord / px) + 0.5) * px;
    vec2 tplUv = (floor(v_TexCoord2 / px) + 0.5) * px;
    vec4 base = texture2D(u_Tex0, baseUv);
    vec4 tpl = texture2D(u_Tex0, tplUv);
    if (tpl.r > 0.9) {
        base *= tpl.g > 0.9 ? u_Color[0] : u_Color[1];
    } else if (tpl.g > 0.9) {
        base *= u_Color[2];
    } else if (tpl.b > 0.9) {
        base *= u_Color[3];
    }
    return base;
}

float luma(vec3 c) {
    return dot(c, vec3(0.299, 0.587, 0.114));
}
float flameAt(vec2 uv, vec2 px, vec2 p, float t, float speed, float gap, float freq) {
    float flame = 0.0;
    for (int i = 1; i <= 12; i++) {
        float d = float(i) * gap;
        float wob = (noise(vec2(p.x * 0.22 * freq, p.y * 0.12 + t * 2.4 * speed + float(i) * 0.37)) - 0.5) * (1.0 + d * 0.45);
        float s = alphaAt(uv + vec2(wob * px.x, d * px.y));
        float fade = 1.0 - float(i) / 13.0;
        flame = max(flame, s * fade * fade);
    }
    return flame;
}

// raio: linha fina onde o ruido passa pelo meio (0.5); seed muda o desenho
float bolt(vec2 p, float scale, float seed, float width) {
    float n = noise(p * scale + seed) * 0.7 + noise(p * scale * 2.3 + seed * 1.7) * 0.3;
    return smoothstep(width, 0.0, abs(n - 0.5));
}

#define GLOW_ONLY 0
#define BOLTS 0
#define SILVER 0
#define SPARKS 1.0
#define FLAME_SPEED 1.1
#define TONGUE 1.2
#define FLICKER 0.14
#define AURA_ALPHA 0.76
#define GLOW_REACH 6.0
#define TINT_AMT 0.5
#define C_TINT vec3(1.35, 0.75, 0.7)
#define C_BOLT vec3(0.7, 0.9, 1.0)
#define C_CORE vec3(1.0, 0.92, 0.7)
#define C_MID vec3(1.0, 0.62, 0.15)
#define C_OUTER vec3(0.85, 0.12, 0.08)

void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]);
    vec2 uv = v_TexCoord;
    vec2 p = uv / px;
    float t = u_Time;
    vec4 base = outfitBase(px);
    float near = ring(uv, px, 1.0);
    float edge = clamp(1.0 - near, 0.0, 1.0);
    float wide = ring(uv, px, 3.0) * 0.5 + ring(uv, px, GLOW_REACH) * 0.5;

#if GLOW_ONLY
    // energia concentrada: brilho largo pulsando, sem chama
    float pulse = 0.65 + 0.35 * sin(t * 5.0);
    float aura = wide * pulse;
#else
    float flame = flameAt(uv, px, p, t, FLAME_SPEED, 1.3, TONGUE);
    float tongues = noise(vec2(p.x * 0.3 * TONGUE, p.y * 0.1 + t * 3.2 * FLAME_SPEED)) * 0.6
                  + noise(vec2(p.x * 0.7 * TONGUE + 13.0, p.y * 0.25 + t * 4.5 * FLAME_SPEED)) * 0.4;
    flame *= smoothstep(0.35, 0.85, tongues + flame * 0.45);
    float flicker = (1.0 - FLICKER) + FLICKER * sin(t * 10.0 + p.y * 0.4);
    float aura = max(wide * 0.7, flame) * flicker;
#endif

    // faiscas subindo
    vec2 sp = vec2(p.x, p.y + t * 16.0);
    vec2 cell = floor(sp / 5.0);
    float h = hash(cell);
    vec2 f = fract(sp / 5.0) - 0.5 - (vec2(hash(cell + 3.1), hash(cell + 7.7)) - 0.5) * 0.5;
    float spark = h > 0.9 ? smoothstep(0.2, 0.0, length(f)) : 0.0;
    spark *= (0.5 + 0.5 * sin(t * 12.0 + h * 40.0)) * smoothstep(0.02, 0.2, aura) * SPARKS;

#if BOLTS
    // raios em rajadas curtas (metade dos quadros)
    float frame = floor(t * 14.0);
    float on = step(0.5, hash(vec2(frame, 9.0)));
    float zone = smoothstep(0.02, 0.3, wide);
    float b = max(bolt(p, 0.13, frame * 2.7, 0.03), bolt(p.yx + 17.0, 0.1, frame * 4.3, 0.025)) * on;
    float halo = max(bolt(p, 0.13, frame * 2.7, 0.08), bolt(p.yx + 17.0, 0.1, frame * 4.3, 0.07)) * on;
#else
    float zone = 0.0;
    float b = 0.0;
    float halo = 0.0;
#endif

    if (base.a > 0.1) {
        float lum = luma(base.rgb);
#if SILVER
        vec3 col = mix(base.rgb, mix(vec3(0.3, 0.33, 0.42), vec3(0.95, 0.97, 1.0), lum), 0.75);
#else
        vec3 col = mix(base.rgb, base.rgb * C_TINT, TINT_AMT);
#endif
        col += C_CORE * edge * 0.55;
        col += C_MID * smoothstep(0.6, 1.0, lum) * 0.08;
        col = mix(col, C_BOLT, b * zone * 0.7);
        col += C_CORE * spark * 0.5;
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    vec3 col = mix(C_OUTER, C_MID, smoothstep(0.2, 0.6, aura));
    col = mix(col, C_CORE, smoothstep(0.15, 0.55, near));
    float alpha = smoothstep(0.06, 0.5, aura) * AURA_ALPHA + smoothstep(0.15, 0.55, near) * 0.25;
    col = mix(col, C_CORE, spark);
    alpha = max(alpha, spark * 0.9);
    col = mix(col, C_BOLT, b);
    alpha = max(alpha, max(b, halo * 0.5) * zone);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(col, min(alpha, 1.0));
}
