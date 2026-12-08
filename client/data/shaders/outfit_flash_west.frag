// Raios do Flash (raios amarelos e laranja, rastro vermelho alaranjado): raios saltando do corpo, rastro de velocidade listrado atras de quem anda e faiscas soltas.
// Mesmo desenho do outfit_flash, com outras cores. Uma variante por direcao (esta: olhando para o oeste); o
// game_creatureforms troca conforme a criatura vira.
// Vertex: outfit_outline_ultra.frag (sprite isolada com margem, DrawQueueItemOutfitWithShader).
// Lista no servidor em data/scripts/creaturescripts/outfitshaders.lua; registro em modules/game_shaders.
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

#define C_CORE vec3(1.0, 0.98, 0.85)
#define C_MID vec3(1.0, 0.85, 0.1)
#define C_OUTER vec3(1.0, 0.45, 0.05)
#define C_TRAIL_DARK vec3(0.85, 0.12, 0.05)
#define C_TRAIL_LIGHT vec3(1.0, 0.45, 0.05)
#define FRONT vec2(-1.0, 0.0)

void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]);
    vec2 uv = v_TexCoord;
    vec2 p = uv / px;
    float t = u_Time;
    vec4 base = outfitBase(px);
    float near = ring(uv, px, 1.0);
    float wide = ring(uv, px, 3.0) * 0.5 + ring(uv, px, 7.0) * 0.5;

    // rastro de velocidade: copias da silhueta deslocadas para tras (FRONT = para onde a criatura olha, em pixels
    // da tela com y para baixo, como px), cortadas em listras na direcao do movimento
    vec2 front = FRONT;
    float trail = 0.0;
    for (int i = 1; i <= 9; i++) {
        float d = float(i) * 2.4;
        float fade = 1.0 - float(i) / 10.0;
        trail = max(trail, alphaAt(uv + front * d * px) * fade * fade);
    }
    float along = dot(p, front);
    float across = dot(p, vec2(-front.y, front.x));
    float streaks = smoothstep(0.35, 0.7, noise(vec2(along * 0.04 - t * 6.0, across * 0.9)));
    trail *= 0.35 + 0.65 * streaks;

    // raios: o desenho muda 15 vezes por segundo; dois raios grossos e um fino saindo do corpo
    float frame = floor(t * 15.0);
    float flicker = 0.55 + 0.45 * hash(vec2(frame, 7.0));
    float zone = smoothstep(0.02, 0.3, wide);
    float b1 = bolt(p, 0.11, frame * 3.1, 0.028);
    float b2 = bolt(p.yx + 13.0, 0.085, frame * 4.7, 0.024);
    float b3 = bolt(p * vec2(1.0, 0.6), 0.2, frame * 6.3 + 2.0, 0.02);
    float core = max(max(b1, b2), b3 * 0.8);
    float halo = max(max(bolt(p, 0.11, frame * 3.1, 0.085), bolt(p.yx + 13.0, 0.085, frame * 4.7, 0.075)),
                     bolt(p * vec2(1.0, 0.6), 0.2, frame * 6.3 + 2.0, 0.05) * 0.7);

    // faiscas soltas
    vec2 sp = vec2(p.x + t * 25.0, p.y);
    vec2 cell = floor(sp / 4.0);
    float h = hash(cell + frame);
    float spark = h > 0.93 ? smoothstep(0.35, 0.0, length(fract(sp / 4.0) - 0.5)) : 0.0;
    spark *= zone;

    vec3 WHITE = C_CORE;
    vec3 YELLOW = C_MID;
    vec3 ORANGE = C_OUTER;

    if (base.a > 0.1) {
        vec3 col = base.rgb * 1.05;
        col += YELLOW * clamp(1.0 - near, 0.0, 1.0) * 0.6 * flicker;
        // raios passando por cima do corpo
        col = mix(col, WHITE, core * 0.75 * flicker);
        col += ORANGE * halo * 0.25 * flicker;
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    vec3 col = mix(ORANGE, YELLOW, halo);
    col = mix(col, WHITE, core);
    float bolts = max(core, halo * 0.6) * zone * flicker;
    float alpha = max(bolts, spark * 0.9);
    // rastro: vermelho alaranjado translucido
    vec3 trailCol = mix(C_TRAIL_DARK, C_TRAIL_LIGHT, streaks);
    float trailA = smoothstep(0.05, 0.5, trail) * 0.5;
    col = mix(trailCol, col, clamp(alpha / max(alpha + trailA, 0.001), 0.0, 1.0));
    alpha = max(alpha, trailA);
    alpha = max(alpha, smoothstep(0.15, 0.6, ring(uv, px, 1.8)) * 0.35 * flicker);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(col, min(alpha, 1.0));
}
