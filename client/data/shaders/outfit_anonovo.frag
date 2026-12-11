// Ano Novo: fogos de artifício estourando em volta (12 raios com rastro, caindo e apagando) e purpurina dourada.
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

#define GOLD vec3(1.0, 0.82, 0.3)
#define GOLD_LIGHT vec3(1.0, 0.96, 0.7)

vec3 fireColor(float h) {
    if (h < 0.17) return vec3(1.0, 0.85, 0.3);
    if (h < 0.33) return vec3(1.0, 0.35, 0.65);
    if (h < 0.5) return vec3(0.3, 0.9, 1.0);
    if (h < 0.67) return vec3(0.45, 1.0, 0.4);
    if (h < 0.83) return vec3(0.75, 0.45, 1.0);
    return vec3(1.0, 1.0, 1.0);
}

// fogo de artifício: cada célula estoura de tempos em tempos (cada uma no seu ritmo); 12 raios saindo do centro com a
// ponta forte e rastro fraco, caindo um pouco e apagando no fim. xyz = cor, w = intensidade
vec4 burstAt(vec2 p, float size, float seed, float t) {
    vec2 cell = floor(p / size);
    float tt = t / 1.6 + hash(cell + seed);
    float slot = floor(tt);
    float prog = fract(tt);
    float sh = hash(cell + slot * 1.37 + seed);
    if (sh < 0.45)
        return vec4(0.0);
    vec2 center = (cell + 0.5) * size + (vec2(hash(cell + slot + 2.1), hash(cell + slot + 6.7)) - 0.5) * size * 0.4;
    vec2 d = p - center;
    d.y -= prog * prog * 3.0;
    float r = (1.0 - (1.0 - prog) * (1.0 - prog)) * size * 0.32;
    float k = floor(atan(d.y, d.x) / 0.5236 + 0.5);
    vec2 dir = vec2(cos(k * 0.5236), sin(k * 0.5236));
    float along = dot(d, dir);
    float side = abs(d.x * dir.y - d.y * dir.x);
    float head = (abs(along - r) < 0.8 && side < 0.7) ? 1.0 : 0.0;
    float trail = (along < r && along > r - 3.5 && side < 0.6) ? 0.45 : 0.0;
    float fade = 1.0 - smoothstep(0.6, 1.0, prog);
    return vec4(fireColor(fract(sh * 5.7)), max(head, trail) * fade * step(0.05, prog));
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
    // os fogos vão um pouco mais longe que as outras partículas
    float zone = smoothstep(0.0, 0.45, ring(uv, px, 4.0) * 0.3 + ring(uv, px, 8.0) * 0.35 + ring(uv, px, 12.0) * 0.35);

    vec4 f1 = burstAt(p, 22.0, 0.0, t);
    vec4 f2 = burstAt(p + vec2(11.0, 7.0), 26.0, 7.0, t * 0.9);
    vec4 fire = f1.w >= f2.w ? f1 : f2;
    // purpurina dourada
    float glitter = hash(floor(p) + floor(t * 10.0)) > 0.97 ? 1.0 : 0.0;

    if (base.a > 0.1) {
        vec3 col = base.rgb + GOLD * clamp(1.0 - near, 0.0, 1.0) * 0.55;
        col = mix(col, GOLD_LIGHT, glitter * 0.8);
        col = mix(col, fire.rgb, fire.w * 0.7);
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    vec3 col = GOLD;
    float alpha = smoothstep(0.05, 0.6, glow) * 0.3;
    addLayer(col, alpha, GOLD_LIGHT, glitter * smoothstep(0.1, 0.4, glow) * 0.9);
    addLayer(col, alpha, fire.rgb, fire.w * zone);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(col, alpha);
}
