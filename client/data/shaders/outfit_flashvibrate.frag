// Vibração (no estilo dos addons borrados do Machamp e do Scyther): o corpo vibra tão rápido que vira uma sombra
// esticada na diagonal (DIR). Cada faixa da sprite estica um comprimento diferente (listras longas com as pontas
// afinando), o borrão é escuro, quase sem cor e com bordas de fumaça, e só o miolo guarda um pouco da cor original.
// Nada fica nítido: em Pokémon com áreas grandes de cor forte (ex.: Shiny Torterra) as partes nítidas deixavam
// reconhecer o corpo.
// Vertex: outfit_outline_ultra.frag (sprite isolada com margem, DrawQueueItemOutfitWithShader).
// Lista no servidor em data/scripts/creaturescripts/outfitshaders.lua; registro em modules/game_shaders.
uniform mat4 u_Color;
uniform sampler2D u_Tex0;
uniform float u_Time;
uniform mat3 u_TextureMatrix;
varying vec2 v_TexCoord;
varying vec2 v_TexCoord2;
varying vec2 v_Position;

#define SAMPLES 20        // amostras do borrão em cada pixel
#define DIR vec2(0.7071, 0.7071)  // direção do borrão (na tela, y para baixo): diagonal como o addon do Scyther;
                                  // vec2(1.0, 0.0) deixa na horizontal como o do Machamp
#define SMEAR_MIN 4.0     // quanto uma faixa estica para cada lado (pixels da sprite), no mínimo
#define SMEAR_MAX 13.0    // e no máximo
#define BAND 2.5          // largura das faixas que esticam juntas
#define SHAKE 1.2         // tremor do vulto inteiro
#define SHADOW vec3(0.07, 0.07, 0.075)  // cor da sombra (preto neutro)
#define CORE_COLOR 0.35   // quanto da cor original aparece no miolo
#define SOLID 1.35        // ganho da opacidade: miolo cheio, pontas translúcidas
#define MAX_ALPHA 0.88

float hash(float n) {
    return fract(sin(n * 127.1) * 43758.5453);
}

float hash2(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(float x) {
    float i = floor(x);
    float f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(hash(i), hash(i + 1.0), f);
}

// cor do outfit com a camada de cores (template ao lado da sprite), deslocada por shift (em uv)
vec4 outfitBase(vec2 px, vec2 shift) {
    vec2 baseUv = (floor((v_TexCoord + shift) / px) + 0.5) * px;
    vec2 tplUv = (floor((v_TexCoord2 + shift) / px) + 0.5) * px;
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

void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]);
    vec2 p = v_TexCoord / px;
    float t = u_Time;

    // tremor do vulto inteiro (rápido, ao longo da direção do borrão)
    float frame = floor(t * 30.0);
    vec2 perp = vec2(-DIR.y, DIR.x);
    vec2 shake = DIR * (hash(frame) - 0.5) * 2.0 * SHAKE + perp * (hash(frame + 17.0) - 0.5) * 0.6;

    // cada faixa (atravessada à direção) estica um comprimento diferente, mudando rápido, e fica um pouco deslocada
    float band = floor((dot(p, perp) + dot(shake, perp)) / BAND);
    float smear = mix(SMEAR_MIN, SMEAR_MAX, noise(band * 0.7 + t * 9.0));
    float bias = (noise(band * 1.3 + t * 13.0 + 5.0) - 0.5) * smear * 0.6;
    // ponto de partida das amostras por pixel e por quadro, para o borrão não ficar em degraus
    float dither = hash2(p + frame);

    vec3 sumColor = vec3(0.0);
    float sumAlpha = 0.0;
    float sumWeight = 0.0;
    for (int k = 0; k < SAMPLES; k++) {
        float s = (float(k) + dither) / float(SAMPLES) * 2.0 - 1.0;   // -1..1
        float w = 1.0 - abs(s) * 0.7;                                   // o meio pesa mais: pontas afinando
        vec2 off = shake + DIR * (s * smear + bias);
        vec4 c = outfitBase(px, -off * px);
        float a = step(0.1, c.a);
        sumColor += c.rgb * a * w;
        sumAlpha += a * w;
        sumWeight += w;
    }

    if (sumAlpha <= 0.0)
        discard;
    float coverage = sumAlpha / sumWeight;
    vec3 avg = sumColor / sumAlpha;
    // sombra escura quase sem cor; o miolo (onde o corpo se sobrepõe mais) guarda um pouco da cor original
    vec3 col = SHADOW + avg * 0.12;
    col = mix(col, avg * 0.75, smoothstep(0.75, 1.0, coverage) * CORE_COLOR);
    // bordas de fumaça: a opacidade varia com um ruído que corre ao longo das listras
    float smoke = 0.75 + 0.25 * noise(dot(p, DIR) * 0.35 - t * 12.0 + band * 3.1);
    float alpha = clamp(coverage * SOLID, 0.0, 1.0) * smoke * MAX_ALPHA;

    if (alpha < 0.03)
        discard;
    gl_FragColor = vec4(min(col, vec3(1.0)), alpha);
}
