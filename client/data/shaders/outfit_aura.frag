// Aura parametrizada: chama que sobe do corpo, com faiscas e o personagem tingido. A cor e o jeito da chama vem do
// client (DrawQueueItemOutfitWithShader le o nome "outfit_aura#MEIO#PONTAS/pulsacao,intensidade,pontas,velocidade,tom"):
//   u_AuraColor.rgb = cor do meio da chama, u_AuraColor.a = quanto o personagem pega o tom da aura
//   u_AuraOuter.rgb = cor das pontas
//   u_AuraParams = (velocidade da pulsacao, intensidade da pulsacao, finura das linguas de fogo, velocidade da chama)
// O miolo colado no corpo, as faiscas e o tom do personagem saem da cor do meio. Vertex em outfit_outline_ultra.frag.
// O client desenha a sprite isolada numa celula com margem transparente (DrawQueueItemOutfitWithShader), entao tudo e
// medido em pixels da sprite: a diagonal da u_TextureMatrix e um pixel (o y ja vem com o sinal de "para baixo").
uniform mat4 u_Color;
uniform sampler2D u_Tex0;
uniform float u_Time;
uniform mat3 u_TextureMatrix;
varying vec2 v_TexCoord;
varying vec2 v_TexCoord2;
varying vec2 v_TexCoord3;
varying vec2 v_Position;

uniform vec4 u_AuraColor;
uniform vec4 u_AuraOuter;
uniform vec4 u_AuraParams;

const float AURA_ALPHA = 0.76;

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

void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]); // um pixel; px.y aponta para baixo na tela
    vec2 uv = v_TexCoord;
    // posicao em pixels (y cresce para baixo na tela), para o ruido e as faiscas
    vec2 p = vec2(uv.x / px.x, uv.y / px.y);
    float t = u_Time;

    vec3 MID = u_AuraColor.rgb;
    vec3 OUTER = u_AuraOuter.rgb;
    vec3 CORE = mix(MID, vec3(1.0), 0.78);  // quase branco colado no corpo
    vec3 SPARK = mix(MID, vec3(1.0), 0.65);
    float gray = dot(MID, vec3(0.3333));
    vec3 TINT = vec3(1.0) + (MID - vec3(gray)) * 0.6; // o personagem puxa para a cor da aura
    float TINT_AMOUNT = u_AuraColor.a;
    float FLICKER_SPEED = u_AuraParams.x;
    float FLICKER_DEPTH = u_AuraParams.y;
    float TONGUE_FREQ = u_AuraParams.z;
    float FLAME_SPEED = u_AuraParams.w;

    // cores do outfit (template ao lado da sprite), como no shader padrao. A copia da sprite tem filtro linear (bom
    // para a aura); o personagem e lido no centro do texel para continuar nitido quando o mapa esta em resolucao maior
    vec2 baseUv = (floor(uv / px) + 0.5) * px;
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

    // brilho em volta: aneis de 8 direcoes
    float near = 0.0;
    float wide = 0.0;
    for (int k = 0; k < 8; k++) {
        float ang = float(k) * 0.785398;
        vec2 dir = vec2(cos(ang), sin(ang)) * px;
        near += alphaAt(uv + dir * 1.5);
        wide += alphaAt(uv + dir * 3.5) * 0.6 + alphaAt(uv + dir * 6.0) * 0.4;
    }
    near /= 8.0;
    wide /= 8.0;

    // chama: o ponto pega a silhueta que esta abaixo dele (a chama sobe), balancando para os lados com o ruido
    float flame = 0.0;
    // alcance maximo ~18 px, abaixo da margem da celula (28 px): a chama some antes da borda e nao forma um quadrado
    for (int i = 1; i <= 14; i++) {
        float d = float(i) * 1.3;
        float wob = (noise(vec2(p.x * 0.22, p.y * 0.12 + t * 2.4 + float(i) * 0.37)) - 0.5) * (1.0 + d * 0.45);
        float s = alphaAt(uv + vec2(wob * px.x, d * px.y));
        float fade = 1.0 - float(i) / 15.0;
        flame = max(flame, s * fade * fade);
    }
    // linguas de fogo: o ruido subindo recorta a chama em pontas
    float tongues = noise(vec2(p.x * 0.3 * TONGUE_FREQ, p.y * 0.1 + t * 3.2 * FLAME_SPEED));
    tongues = tongues * 0.6 + noise(vec2(p.x * 0.7 * TONGUE_FREQ + 13.0, p.y * 0.25 + t * 4.5 * FLAME_SPEED)) * 0.4;
    flame *= smoothstep(0.35, 0.85, tongues + flame * 0.45);

    float flicker = (1.0 - FLICKER_DEPTH) + FLICKER_DEPTH * sin(t * FLICKER_SPEED + p.y * 0.4);
    float aura = max(wide * 0.7, flame) * flicker;

    // faiscas: pontinhos subindo onde ha aura por perto
    vec2 sp = vec2(p.x, p.y + t * 16.0);
    vec2 cell = floor(sp / 5.0);
    float h = hash(cell);
    vec2 f = fract(sp / 5.0) - 0.5 - (vec2(hash(cell + 3.1), hash(cell + 7.7)) - 0.5) * 0.5;
    float spark = h > 0.9 ? smoothstep(0.2, 0.0, length(f)) : 0.0;
    spark *= (0.5 + 0.5 * sin(t * 12.0 + h * 40.0)) * smoothstep(0.02, 0.2, wide + flame);

    if (base.a > 0.1) {
        // o personagem: contorno da cor do miolo por dentro da borda e o tom da aura (TINT) por cima
        float edge = clamp(1.0 - near, 0.0, 1.0);
        float lum = dot(base.rgb, vec3(0.299, 0.587, 0.114));
        base.rgb = mix(base.rgb, base.rgb * TINT, TINT_AMOUNT * (0.85 + 0.15 * flicker));
        base.rgb += CORE * edge * 0.55 * flicker;
        base.rgb += MID * smoothstep(0.6, 1.0, lum) * 0.08;
        base.rgb += SPARK * spark * 0.6;
        gl_FragColor = vec4(min(base.rgb, vec3(1.0)), base.a);
        return;
    }

    // fora do personagem: chama em camadas (OUTER nas pontas, MID no meio, CORE so colado no corpo, anel de 1,5 px)
    vec3 col = mix(OUTER, MID, smoothstep(0.2, 0.6, aura));
    col = mix(col, CORE, smoothstep(0.15, 0.55, near));
    float alpha = smoothstep(0.06, 0.5, aura) * AURA_ALPHA + smoothstep(0.15, 0.55, near) * 0.25;
    col = mix(col, SPARK, spark);
    alpha = max(alpha, spark * 0.9);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(col, alpha);
}
