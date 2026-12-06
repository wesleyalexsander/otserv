// Vertex do outfit_ultra (fragment em outfit_ultra.frag): o client ja desenha a sprite isolada numa
// celula com margem transparente (DrawQueueItemOutfitWithShader), entao o retangulo nao precisa ser esticado para a
// aura caber. v_Position e a posicao em relacao ao centro da criatura (u_Center), para as particulas e as chamas.
attribute vec2 a_Vertex;
attribute vec2 a_TexCoord;
uniform mat3 u_TextureMatrix;
uniform mat3 u_TransformMatrix;
uniform mat3 u_ProjectionMatrix;
uniform vec2 u_Offset;
uniform vec2 u_Center;
varying vec2 v_TexCoord;
varying vec2 v_TexCoord2;
varying vec2 v_TexCoord3;
varying vec2 v_Position;

void main()
{
    gl_Position = vec4((u_ProjectionMatrix * u_TransformMatrix * vec3(a_Vertex.xy, 1.0)).xy, 1.0, 1.0);
    v_Position = a_Vertex.xy - u_Center;
    v_TexCoord = (u_TextureMatrix * vec3(a_TexCoord, 1.0)).xy;
    v_TexCoord2 = (u_TextureMatrix * vec3(a_TexCoord + u_Offset, 1.0)).xy;
    v_TexCoord3 = v_TexCoord;
}
