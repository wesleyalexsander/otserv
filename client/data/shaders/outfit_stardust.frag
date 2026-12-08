// Poeira estelar: mantem as cores e espalha estrelinhas piscando no corpo e em volta, com brilho rosado.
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
float starAt(vec2 p, float size, float seed, float t) {
    vec2 cell = floor(p / size);
    float h = hash(cell + seed);
    if (h < 0.8)
        return 0.0;
    vec2 f = fract(p / size) - 0.5 - (vec2(hash(cell + 3.1), hash(cell + 7.7)) - 0.5) * 0.4;
    float rays = smoothstep(0.08, 0.0, abs(f.x)) * smoothstep(0.4, 0.0, abs(f.y))
               + smoothstep(0.08, 0.0, abs(f.y)) * smoothstep(0.4, 0.0, abs(f.x));
    float core = smoothstep(0.18, 0.0, length(f));
    return clamp(rays + core, 0.0, 1.0) * pow(0.5 + 0.5 * sin(t * 2.6 + h * 60.0), 4.0);
}

void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]);
    vec2 uv = v_TexCoord;
    vec2 p = uv / px;
    float t = u_Time;
    vec4 base = outfitBase(px);
    float near = ring(uv, px, 1.0);
    float glow = ring(uv, px, 3.0) * 0.6 + ring(uv, px, 6.0) * 0.4;
    float stars = max(starAt(p, 9.0, 0.0, t), starAt(p + vec2(4.0, 2.0), 7.0, 11.0, t * 1.3));
    vec3 starColor = mix(vec3(1.0, 0.85, 0.95), vec3(1.0, 1.0, 0.8), hash(floor(p / 9.0)));

    if (base.a > 0.1) {
        vec3 col = base.rgb * 1.08;
        col += vec3(1.0, 0.75, 0.9) * clamp(1.0 - near, 0.0, 1.0) * 0.35;
        col = mix(col, starColor, stars * 0.85);
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    float around = smoothstep(0.02, 0.25, glow);
    float alpha = max(smoothstep(0.05, 0.6, glow) * 0.25, stars * around);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(mix(vec3(1.0, 0.6, 0.85), starColor, stars), alpha);
}
