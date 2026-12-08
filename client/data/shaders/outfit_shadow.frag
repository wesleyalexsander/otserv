// Sombra: corpo escuro em tons de roxo, borda acesa por dentro e fumaca escura subindo em volta.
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

    if (base.a > 0.1) {
        float lum = luma(base.rgb);
        vec3 col = mix(vec3(0.05, 0.02, 0.09), vec3(0.42, 0.24, 0.6), lum * 0.9);
        float pulse = 0.75 + 0.25 * sin(t * 2.5);
        col += vec3(0.75, 0.35, 1.0) * clamp(1.0 - near, 0.0, 1.0) * 0.6 * pulse;
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    // fumaca: a silhueta logo abaixo do ponto, balancando com o ruido (sobe)
    float smoke = 0.0;
    for (int i = 1; i <= 10; i++) {
        float d = float(i) * 1.4;
        float wob = (noise(vec2(p.x * 0.18, p.y * 0.1 + t * 1.6 + float(i) * 0.31)) - 0.5) * (1.0 + d * 0.5);
        float fade = 1.0 - float(i) / 11.0;
        smoke = max(smoke, alphaAt(uv + vec2(wob * px.x, d * px.y)) * fade);
    }
    smoke *= smoothstep(0.25, 0.75, noise(vec2(p.x * 0.25, p.y * 0.12 + t * 2.0)) + smoke * 0.3);
    float alpha = max(smoothstep(0.05, 0.7, smoke) * 0.7, smoothstep(0.1, 0.6, ring(uv, px, 2.0)) * 0.45);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(mix(vec3(0.08, 0.02, 0.14), vec3(0.32, 0.1, 0.45), smoke), alpha);
}
