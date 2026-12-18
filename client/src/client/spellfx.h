#ifndef SPELLFX_H
#define SPELLFX_H

#include "declarations.h"
#include "position.h"
#include <framework/graphics/declarations.h>
#include <framework/util/color.h>
#include <functional>

class LightView;

// FX dos golpes desenhados em C++, sem sprite: raio elétrico, trovão, chamas, jato d'água, jato genérico, feixe de
// energia, feixe de gelo, esfera, terremoto, anéis psíquicos, impacto, garra, mordida, projétil, chuva, explosão em
// volta, cone, aura e cura; os genéricos mudam pelo material (tipo Pokémon do golpe). O servidor manda pelo opcode do Domador (action "fx",
// modules/game_tamer) e o Lua chama g_spellFx.add. Cada FX é uma função do tempo desde o início (sem estado por quadro):
// o desenho só depende de t e da semente, então dá para desenhar em qualquer FPS.
struct SpellFx {
    enum Kind {
        Bolt, Thunder, Stream, Flame, Water, Beam, IceBeam, Orb, Quake, Psychic,
        Impact, Slash, Bite, Projectile, Rain, Nova, Gust, Aura, Heal, Status, Hit, Meteor, Surf, Mega,
        // golpes com FX feito só para eles
        Custom, // FX próprio do golpe (fxmoves/registry.inc), achado pelo nome
        Tackle, Lick, KarateChop, WingAttack, Absorb, LeechLife, MudSlap, RockThrow, Bubbles, PoisonSting, Peck, RazorLeaf, DarkBite, Confusion, GustTornado, QuickAttack, Scratch, ThunderShock, VineWhip, Ember
    };
    // do que é feito o golpe (tipo Pokémon): define como cada pedaço parece e como cai
    enum Material {
        Normal, Fire, Water_, Electric, Grass, Ice, Fighting, Poison, Ground, Flying, Psychic_, Bug, Rock, Ghost,
        Dragon, Dark, Steel, Fairy
    };

    Kind kind;
    Material material;
    Position from, to;
    Color color;     // cor principal (brilho)
    Color color2;    // núcleo (jato, esfera) ou clarão final (psíquico)
    int size;        // jato: 2+ abre em cone (onda); esfera: raio da explosão; terremoto: raio em sqms
    uint32_t seed;
    ticks_t start;
    int duration;
    int travel;      // esfera: tempo de voo até o alvo (ms)
    uint32_t fromCreature; // criatura que soltou (o FX anda junto); 0 = fica no sqm
    uint32_t toCreature;   // alvo (o FX segue ele); 0 = o fim fica no mesmo deslocamento a partir de quem soltou
    int custom = -1;       // Custom: posição no registro de FX por golpe
};

//@bindsingleton g_spellFx
class SpellFxManager {
public:
    void terminate();

    // kind: bolt, thunder, stream, flame, water, beam, icebeam, orb, quake, psychic, impact, slash, bite, projectile,
    // rain, nova, gust, aura, heal, status (tique de queimadura/veneno...), hit (acerto pequeno), meteor (chuva de
    // meteoros), surf (onda em anel), mega (Mega Evolução: treinador -> Pokémon), tackle. Devolve false se o kind não
    // existir.
    // fromCreature/toCreature: ids das criaturas que o FX acompanha (0 = preso ao sqm). material: tipo Pokémon do golpe
    // (fire, water, rock...; vazio = normal)
    bool add(const std::string& kind, const Position& from, const Position& to, const Color& color, const Color& color2, int size,
             uint32_t fromCreature, uint32_t toCreature, const std::string& material);
    void clear() { m_effects.clear(); }

    // FX do andar (MapView::drawFloor, depois dos mísseis); toScreen devolve o canto do sqm no mapa. Com lightView, os
    // FX também iluminam em volta (aparece à noite e em cavernas)
    void drawFloor(int floor, const std::function<Point(const Position&)>& toScreen, LightView* lightView);

    // tremor da tela (terremoto perto da câmera), em pixels do mapa: MapView::calcFramebufferSource soma no recorte
    Point getShake(const Position& camera);

private:
    TexturePtr getTexture();

    std::vector<SpellFx> m_effects;
    TexturePtr m_texture;
    uint32_t m_counter = 0;
};

extern SpellFxManager g_spellFx;

#endif
