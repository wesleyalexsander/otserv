-- Mercador: vende esferas e itens do Domador (preços em POKEMON.shop), no Mercado das cidades da Região Pokémon
-- (tools/mapgen/pokemon_region.py). Quem cura é a Enfermeira Joy.
-- usa as funcoes de esfera do Domador (carrega se o NPC subir antes dos scripts);
-- a criatura que esta fora e curada direto no summon e o ciclo do servidor grava a vida na esfera
if not Pokemon then
	dofile("data/scripts/lib/pokemon_data.lua")
	dofile("data/scripts/lib/pokemon.lua")
end

local keywordHandler = KeywordHandler:new()
local npcHandler = NpcHandler:new(keywordHandler)
NpcSystem.parseParameters(npcHandler)

function onCreatureAppear(cid)              npcHandler:onCreatureAppear(cid)            end
function onCreatureDisappear(cid)           npcHandler:onCreatureDisappear(cid)         end
function onCreatureSay(cid, type, msg)      npcHandler:onCreatureSay(cid, type, msg)    end
function onThink()                          npcHandler:onThink()                        end

npcHandler:setMessage(MESSAGE_GREET, "Olá, |PLAYERNAME|! Esferas e poções? Diga {trade} para ver o que tenho.")
npcHandler:setMessage(MESSAGE_FAREWELL, "Boa caçada!")

local shopModule = ShopModule:new()
npcHandler:addModule(shopModule)
for _, offer in ipairs(POKEMON.shop) do
	local ball = POKEMON.balls[offer.id]
	local info = POKEMON.items[offer.id]
	local name = (ball and ball.name or info and info.name or ItemType(offer.id):getName()):lower()
	shopModule:addBuyableItem({ name }, offer.id, offer.price, 1, name)
end

npcHandler:addModule(FocusModule:new())
