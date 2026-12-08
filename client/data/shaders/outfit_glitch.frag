// Glitch: canais de cor separados, faixas que pulam para os lados em rajadas e linhas de varredura.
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
    // rajadas: em ~1/3 do tempo as faixas de 3 px pulam
    float burst = step(0.66, hash(vec2(floor(t * 6.0), 1.0)));
    float slice = hash(vec2(floor(p.y / 3.0), floor(t * 12.0)));
    float shift = burst * (slice - 0.5) * 6.0 * step(0.55, slice);
    float split = 1.0 + burst * 1.5;
    vec2 uvS = uv + vec2(shift * px.x, 0.0);

    vec4 base = outfitBase(px);
    vec4 c = texture2D(u_Tex0, (floor(uvS / px) + 0.5) * px);
    vec4 r = texture2D(u_Tex0, (floor((uvS - vec2(split * px.x, 0.0)) / px) + 0.5) * px);
    vec4 b = texture2D(u_Tex0, (floor((uvS + vec2(split * px.x, 0.0)) / px) + 0.5) * px);
    if (shift == 0.0 && base.a > 0.1)
        c = base;

    float scan = 0.88 + 0.12 * step(0.5, fract(p.y * 0.5));
    vec3 col = vec3(r.r * r.a, c.g, b.b * b.a);
    if (c.a > 0.1)
        col = mix(c.rgb, col, 0.6);
    float alpha = max(c.a, max(r.a * 0.75, b.a * 0.75));
    if (alpha < 0.1)
        discard;
    gl_FragColor = vec4(min(col * scan, vec3(1.0)), alpha);
}
