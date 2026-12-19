// Evolução: a criatura vira uma silhueta branca brilhando, com um halo azulado pulsando em volta (a animação de
// evoluir do servidor alterna a forma antiga e a nova por baixo dela: Pokemon.evolveAnimated em lib/pokemon.lua).
// Vertex: outfit_outline_ultra.frag (sprite isolada com margem). Registro em modules/game_shaders; não é um shader
// que o jogador escolhe (fica fora da lista do outfitshaders.lua).
uniform mat4 u_Color;
uniform sampler2D u_Tex0;
uniform float u_Time;
uniform mat3 u_TextureMatrix;
varying vec2 v_TexCoord;
varying vec2 v_TexCoord2;
varying vec2 v_Position;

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

void main()
{
    vec2 px = vec2(u_TextureMatrix[0][0], u_TextureMatrix[1][1]);
    vec2 uv = v_TexCoord;
    float t = u_Time;
    float pulse = 0.5 + 0.5 * sin(t * 9.0);
    vec4 base = texture2D(u_Tex0, uv);

    if (base.a > 0.1) {
        // corpo todo branco, com um leve azul no pulso mais fraco
        vec3 col = mix(vec3(0.82, 0.93, 1.0), vec3(1.0), pulse);
        gl_FragColor = vec4(col, base.a);
        return;
    }
    float glow = ring(uv, px, 2.0) * 0.5 + ring(uv, px, 4.5) * 0.3 + ring(uv, px, 7.5) * 0.2;
    float alpha = smoothstep(0.03, 0.6, glow) * (0.55 + 0.35 * pulse);
    if (alpha < 0.02)
        discard;
    gl_FragColor = vec4(mix(vec3(0.6, 0.85, 1.0), vec3(1.0), pulse * 0.5), alpha);
}
