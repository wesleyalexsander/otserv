-- Curandeira Lia: cura as criaturas do Domador e vende esferas e itens (precos em POKEMON.shop).
-- Para colocar no mapa: /s Curandeira Lia (conta god) ou adicione no spawn pelo editor de mapa.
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

npcHandler:setMessage(MESSAGE_GREET, "Olá, |PLAYERNAME|! Quer que eu {cure} suas criaturas? Também tenho esferas para {trade}.")
npcHandler:setMessage(MESSAGE_FAREWELL, "Cuide bem delas!")

local shopModule = ShopModule:new()
npcHandler:addModule(shopModule)
for _, offer in ipairs(POKEMON.shop) do
	local ball = POKEMON.balls[offer.id]
	local info = POKEMON.items[offer.id]
	local name = (ball and ball.name or info and info.name or ItemType(offer.id):getName()):lower()
	shopModule:addBuyableItem({ name }, offer.id, offer.price, 1, name)
end

local function heal(cid, message, keywords, parameters, node)
	if not npcHandler:isFocused(cid) then
		return false
	end
	local player = Player(cid)
	local count = 0
	for _, ball in ipairs(Pokemon.listBalls(player)) do
		local data = Pokemon.read(ball)
		if data then
			data.hp = 1
			Pokemon.write(ball, data)
			count = count + 1
		end
	end
	for _, summon in ipairs(player:getSummons()) do
		summon:addHealth(summon:getMaxHealth())
	end
	if count == 0 then
		npcHandler:say("Você não trouxe nenhuma criatura.", cid)
	else
		player:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
		npcHandler:say("Pronto! Suas criaturas estão totalmente recuperadas.", cid)
	end
	return true
end

keywordHandler:addKeyword({ "cure" }, heal)
keywordHandler:addKeyword({ "curar" }, heal)
keywordHandler:addKeyword({ "heal" }, heal)

npcHandler:addModule(FocusModule:new())
