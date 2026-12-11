// Dia dos Namorados: corações subindo e pulsando e brilho rosa no ritmo de uma batida de coração.
// Vertex: outfit_outline_ultra.frag (sprite isolada com margem, DrawQueueItemOutfitWithShader).
// Lista no servidor em data/scripts/creaturescripts/outfitshaders.lua; registro em modules/game_shaders.
// Partículas desenhadas em pixels inteiros da sprite, para combinar com o pixel art.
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

// partícula numa grade que anda com velocidade vel (pixels por segundo); cada coluna tem um atraso próprio e a
// partícula balança sway pixels na horizontal. Devolve xy = posição do pixel em relação ao centro da partícula,
// z = sorteio da célula (decide se tem partícula) e w = outro sorteio (tamanho, cor, fase)
vec4 cellOf(vec2 p, float size, vec2 vel, float sway, float seed, float t) {
    vec2 q = p - vel * t;
    q.y += hash(vec2(floor(q.x / size), seed)) * 97.0;
    vec2 cell = floor(q / size);
    float h = hash(cell + seed);
    float h2 = hash(cell + seed + 9.1);
    vec2 jitter = (vec2(hash(cell + seed + 1.7), hash(cell + seed + 4.3)) - 0.5) * size * 0.4;
    vec2 f = q - (cell + 0.5) * size - jitter;
    f.x -= sin(t * 2.0 + h2 * 40.0) * sway;
    return vec4(f, h, h2);
}

// área em volta do corpo onde aparecem as partículas: 1 perto do corpo e caindo aos poucos até 0 longe dele, para as
// partículas sumirem esmaecendo em vez de cortadas
float zoneAt(vec2 uv, vec2 px) {
    float r = ring(uv, px, 3.0) * 0.35 + ring(uv, px, 6.0) * 0.35 + ring(uv, px, 10.0) * 0.3;
    return smoothstep(0.0, 0.45, r);
}

// põe uma camada (partícula) de cor c e opacidade a por cima do que já tem fora do corpo
void addLayer(inout vec3 col, inout float alpha, vec3 c, float a) {
    if (a > 0.01) {
        col = mix(col, c, a >= alpha ? 1.0 : a);
        alpha = max(alpha, a);
    }
}

#define RED vec3(0.95, 0.15, 0.3)
#define PINK vec3(1.0, 0.5, 0.72)
#define PINK_LIGHT vec3(1.0, 0.82, 0.9)

// coração subindo e pulsando; devolve a cor (com um brilho no lado de cima) e a cobertura
vec4 heartAt(vec4 h, float t) {
    if (h.z < 0.78)
        return vec4(0.0);
    float s = (2.4 + h.w * 1.6) * (1.0 + 0.1 * sin(t * 6.0 + h.w * 20.0));
    float x = h.x / s;
    float y = -h.y / s + 0.25;
    float a = x * x + y * y - 1.0;
    if (a * a * a - x * x * y * y * y > 0.0)
        return vec4(0.0);
    vec3 c = h.w < 0.5 ? RED : PINK;
    if (x < -0.25 && y > 0.35 && length(vec2(x + 0.5, y - 0.55)) < 0.3)
        c = PINK_LIGHT;
    return vec4(c, 1.0);
}

void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]);
    vec2 uv = v_TexCoord;
    vec2 p = floor(uv / px) + 0.5;
    float t = u_Time;
    vec4 base = outfitBase(px);
    float near = ring(uv, px, 1.0);
    float glow = ring(uv, px, 2.5) * 0.6 + ring(uv, px, 5.0) * 0.4;
    float zone = zoneAt(uv, px);

    vec4 heart = heartAt(cellOf(p, 13.0, vec2(0.0, -7.0), 1.8, 6.0, t), t);
    // batida de coração: duas pulsadas seguidas
    float beat = 0.6 + 0.4 * pow(abs(sin(t * 2.6)), 6.0);

    if (base.a > 0.1) {
        vec3 col = mix(base.rgb, PINK, 0.12);
        col += PINK * clamp(1.0 - near, 0.0, 1.0) * 0.6 * beat;
        col = mix(col, heart.rgb, heart.a * 0.85);
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    vec3 col = PINK;
    float alpha = smoothstep(0.05, 0.6, glow) * 0.45 * beat;
    addLayer(col, alpha, heart.rgb, heart.a * zone);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(col, alpha);
}
