// Cromado: prata espelhada com faixas de reflexo que descem devagar e um contorno frio.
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
        float bands = 0.5 + 0.5 * sin(p.y * 0.35 - p.x * 0.12 + t * 2.2 + lum * 6.0);
        vec3 silver = mix(vec3(0.22, 0.25, 0.32), vec3(0.95, 0.97, 1.0), clamp(lum * 0.75 + bands * 0.45, 0.0, 1.0));
        silver += vec3(0.75, 0.85, 1.0) * pow(bands, 12.0) * 0.5;
        vec3 col = mix(base.rgb, silver, 0.9);
        col += vec3(0.7, 0.85, 1.0) * clamp(1.0 - near, 0.0, 1.0) * 0.3;
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    float alpha = smoothstep(0.05, 0.5, ring(uv, px, 2.0)) * 0.3;
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(0.75, 0.88, 1.0, alpha);
}
