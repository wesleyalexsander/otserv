// Cristal: o corpo vira cristal lapidado (tons de ciano-gelo pela luminosidade, facetas com brilhos diferentes e
// arestas claras), um feixe de prisma passa na diagonal com borda de arco-íris, halo ciano em volta e estrelinhas
// piscando nas partes claras. Mesma base do outfit_gold.frag (outfitBase, ring, glintAt).
// Vertex: outfit_outline_ultra.frag. Lista no servidor em data/scripts/creaturescripts/outfitshaders.lua; registro
// em modules/game_shaders.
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
// ponto de brilho: estrelinha de 4 raios que acende e apaga; uma por célula (size pixels), só se o centro dela cair
// numa parte clara do corpo. p em pixels inteiros da sprite (centro do pixel); shift desloca a grade das células
float glintAt(vec2 p, vec2 shift, vec2 px, float size, float seed, float t) {
    vec2 q = p + shift;
    vec2 cell = floor(q / size);
    float h = hash(cell + seed);
    if (h < 0.45)
        return 0.0;
    // centro no meio da célula, num pixel inteiro, com um desvio pequeno
    vec2 c = floor((cell + 0.5) * size + (vec2(hash(cell + seed + 2.3), hash(cell + seed + 5.9)) - 0.5) * size * 0.3) + 0.5;
    vec4 tex = texture2D(u_Tex0, (c - shift) * px);
    if (tex.a < 0.5 || luma(tex.rgb) < 0.3)
        return 0.0;
    // pisca rápido: aceso só numa fração do ciclo, cada um no seu tempo
    float b = pow(max(sin(t * (1.6 + h * 1.4) + h * 60.0), 0.0), 4.0);
    if (b < 0.02)
        return 0.0;
    vec2 d = q - c;
    float len = 1.5 + 3.5 * b;
    float ray = 0.0;
    if (abs(d.y) < 0.5)
        ray = max(ray, 1.0 - abs(d.x) / (len + 0.5));
    if (abs(d.x) < 0.5)
        ray = max(ray, 1.0 - abs(d.y) / (len + 0.5));
    // miolo de 3x3 com as pontas da diagonal mais fracas
    float core = (abs(d.x) < 0.5 && abs(d.y) < 0.5) ? 1.0 : (abs(d.x) < 1.5 && abs(d.y) < 1.5 ? 0.35 * b : 0.0);
    // halo claro em volta do ponto, para destacar do ouro claro
    float halo = smoothstep(4.0, 0.0, length(d)) * 0.55;
    return clamp(max(max(ray, core), halo), 0.0, 1.0) * b;
}

// célula da lapidação (pixels inteiros da sprite): cada faceta tem um brilho; as bordas entre facetas ficam claras
vec2 facetOf(vec2 p, float size) {
    vec2 cell = floor(p / size);
    float best = 1e9;
    float second = 1e9;
    vec2 id = cell;
    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++) {
            vec2 c = cell + vec2(float(x), float(y));
            vec2 center = (c + 0.05 + 0.9 * vec2(hash(c + 3.1), hash(c + 8.7))) * size;
            float d = length(p - center);
            if (d < best) {
                second = best;
                best = d;
                id = c;
            } else if (d < second) {
                second = d;
            }
        }
    }
    return vec2(hash(id + 1.7), second - best);
}

vec3 prismColor(float h) {
    return clamp(abs(mod(h * 6.0 + vec3(0.0, 4.0, 2.0), 6.0) - 3.0) - 1.0, 0.0, 1.0);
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
    vec2 pc = floor(p) + 0.5;
    float glint = max(glintAt(pc, vec2(0.0), px, 9.0, 3.0, t), glintAt(pc, vec2(4.0, 5.0), px, 11.0, 23.0, t * 0.9));
    vec3 glintColor = vec3(0.92, 1.0, 1.0);

    if (base.a > 0.1) {
        float lum = pow(luma(base.rgb), 0.85);
        vec3 dark = vec3(0.05, 0.22, 0.34);
        vec3 mid = vec3(0.38, 0.80, 0.92);
        vec3 light = vec3(0.90, 0.99, 1.0);
        vec3 crystal = lum < 0.5 ? mix(dark, mid, lum * 2.0) : mix(mid, light, (lum - 0.5) * 2.0);
        // lapidação: cada faceta um pouco mais clara ou escura (o brilho muda devagar) e aresta clara
        // grade inclinada e esticada (sem isso as facetas lembravam azulejos), células grandes e centros soltos
        vec2 q = vec2(pc.x + pc.y * 0.45, pc.y * 1.15 - pc.x * 0.3);
        vec2 facet = facetOf(q, 13.0);
        float shade = (facet.x - 0.5) * 0.38 * (0.75 + 0.25 * sin(t * 1.3 + facet.x * 12.0));
        crystal += shade;
        crystal = mix(crystal, light, smoothstep(1.4, 0.0, facet.y) * 0.35);
        vec3 col = mix(base.rgb, crystal, 0.9);
        // feixe de prisma na diagonal: miolo branco e borda em arco-íris
        float d = (p.x + p.y * 0.5) - (mod(t * 80.0, 320.0) - 60.0);
        float beam = smoothstep(7.0, 0.0, abs(d));
        col = mix(col, prismColor(d * 0.05 + t * 0.2) * 0.6 + 0.5, smoothstep(10.0, 4.0, abs(d)) * (1.0 - beam) * 0.35);
        col += vec3(0.85, 0.97, 1.0) * beam * 0.55;
        col += light * clamp(1.0 - near, 0.0, 1.0) * 0.25;
        col = mix(col, glintColor, glint);
        gl_FragColor = vec4(min(col, vec3(1.0)), base.a);
        return;
    }
    float alpha = smoothstep(0.04, 0.6, glow) * 0.42 * (0.8 + 0.2 * sin(t * 3.0));
    vec3 col = mix(vec3(0.45, 0.88, 1.0), glintColor, glint);
    alpha = max(alpha, glint);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(col, alpha);
}
