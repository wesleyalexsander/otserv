// Ouro: o corpo vira ouro polido (tons pela luminosidade), um brilho passa na diagonal e um halo quente em volta.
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
void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]);
    vec2 uv = v_TexCoord;
    vec2 p = uv / px;
    float t = u_Time;
    vec4 base = outfitBase(px);
    float near = ring(uv, px, 1.0);
    float glow = ring(uv, px, 2.5) * 0.6 + ring(uv, px, 4.5) * 0.4;

    if (base.a > 0.1) {
        float lum = pow(luma(base.rgb), 0.8);
        vec3 dark = vec3(0.36, 0.19, 0.03);
        vec3 mid = vec3(0.95, 0.68, 0.16);
        vec3 light = vec3(1.0, 0.96, 0.66);
        vec3 gold = lum < 0.5 ? mix(dark, mid, lum * 2.0) : mix(mid, light, (lum - 0.5) * 2.0);
        vec3 col = mix(base.rgb, gold, 0.88);
        float d = (p.x + p.y * 0.5) - (mod(t * 90.0, 320.0) - 60.0);
        col += vec3(1.0, 0.95, 0.75) * smoothstep(7.0, 0.0, abs(d)) * 0.55;
        col += light * clamp(1.0 - near, 0.0, 1.0) * 0.22;
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    float alpha = smoothstep(0.04, 0.6, glow) * 0.42 * (0.8 + 0.2 * sin(t * 3.0));
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(1.0, 0.78, 0.25, alpha);
}
