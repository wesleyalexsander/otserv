// Chakra da Kyuubi (Naruto): corpo aceso em laranja e um manto de chakra borbulhando em volta.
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

void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]);
    vec2 uv = v_TexCoord;
    vec2 p = uv / px;
    float t = u_Time;
    vec4 base = outfitBase(px);
    float near = ring(uv, px, 1.0);
    float wide = ring(uv, px, 3.0) * 0.6 + ring(uv, px, 5.5) * 0.4;
    float flame = flameAt(uv, px, p, t, 1.2, 1.2, 0.8);
    float tongues = noise(vec2(p.x * 0.25, p.y * 0.1 + t * 3.0));
    flame *= smoothstep(0.3, 0.8, tongues + flame * 0.5);
    float chakra = max(wide * 0.8, flame) * (0.85 + 0.15 * sin(t * 7.0));

    // bolhas subindo no manto
    vec2 bp = vec2(p.x, p.y + t * 10.0);
    vec2 cell = floor(bp / 6.0);
    float h = hash(cell);
    vec2 f = fract(bp / 6.0) - 0.5;
    float bubble = h > 0.82 ? smoothstep(0.32, 0.22, length(f)) - smoothstep(0.22, 0.12, length(f)) * 0.6 : 0.0;
    bubble *= smoothstep(0.05, 0.3, chakra);

    vec3 CORE = vec3(1.0, 0.86, 0.35);
    vec3 MID = vec3(1.0, 0.5, 0.08);
    vec3 OUTER = vec3(0.75, 0.12, 0.02);

    if (base.a > 0.1) {
        float edge = clamp(1.0 - near, 0.0, 1.0);
        vec3 col = mix(base.rgb, base.rgb * vec3(1.35, 0.95, 0.5), 0.6);
        col += CORE * edge * 0.6;
        col += MID * 0.08;
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    vec3 col = mix(OUTER, MID, smoothstep(0.15, 0.6, chakra));
    col = mix(col, CORE, smoothstep(0.2, 0.6, near));
    col = mix(col, vec3(1.0, 0.9, 0.6), bubble);
    float alpha = smoothstep(0.05, 0.5, chakra) * 0.78 + smoothstep(0.2, 0.6, near) * 0.2;
    alpha = max(alpha, bubble * 0.9);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(col, alpha);
}
