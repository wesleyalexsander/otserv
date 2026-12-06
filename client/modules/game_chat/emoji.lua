-- Emojis do chat, desenhados pelo client a partir da fonte colorida data/fonts/twemoji.ttf (Twemoji Mozilla, COLR,
-- CC-BY 4.0; src/framework/graphics/emojifont.cpp).
-- Na mensagem o emoji vai como código (":sorriso:"), mas o jogo nunca mostra o código: o campo de digitação, as linhas
-- do chat (text-emoji) e a fala em cima dos personagens desenham o emoji no lugar dele. Quem usa um client sem isso
-- vê o código.

EMOJI_PICKER_SIZE = 20 -- no seletor (no texto o tamanho vem da fonte: a altura da linha menos 2 px)

function emojiImage(codepoints, size)
  return '/emoji/' .. codepoints .. '@' .. size
end

-- categorias do seletor, na ordem da coluna da esquerda; cada emoji é {código, codepoints em hex}.
-- Um emoji novo é só uma linha (se a fonte tiver o desenho). Os códigos não mudam depois de publicados (mensagens
-- antigas e atalhos usam eles).
EMOJI_CATEGORIES = {
  { name = 'Rostos', emojis = {
    {'sorriso', '1f600'}, {'sorrisao', '1f603'}, {'alegre', '1f604'}, {'radiante', '1f601'}, {'gargalhada', '1f606'},
    {'suado', '1f605'}, {'rolando', '1f923'}, {'risada', '1f602'}, {'sorrisinho', '1f642'}, {'decabeca', '1f643'},
    {'derretendo', '1fae0'}, {'piscada', '1f609'}, {'feliz', '1f60a'}, {'anjo', '1f607'}, {'amoroso', '1f970'},
    {'apaixonado', '1f60d'}, {'estrelado', '1f929'}, {'beijo', '1f618'}, {'beijinho', '1f617'}, {'relaxado', '263a'},
    {'beijotimido', '1f61a'}, {'beijosorriso', '1f619'}, {'delicia', '1f60b'}, {'lingua', '1f61b'},
    {'piscalingua', '1f61c'}, {'maluco', '1f92a'}, {'linguafechada', '1f61d'}, {'dinheiro', '1f911'},
    {'abraco', '1f917'}, {'ops', '1f92d'}, {'segredo', '1f92b'}, {'pensando', '1f914'}, {'ziper', '1f910'},
    {'desconfiado', '1f928'}, {'neutro', '1f610'}, {'sememocao', '1f611'}, {'semboca', '1f636'}, {'ironico', '1f60f'},
    {'revirando', '1f644'}, {'careta', '1f62c'}, {'mentiroso', '1f925'}, {'aliviado', '1f60c'},
    {'pensativo', '1f614'}, {'sonolento', '1f62a'}, {'babando', '1f924'}, {'sono', '1f634'}, {'mascara', '1f637'},
    {'febre', '1f912'}, {'machucado', '1f915'}, {'enjoado', '1f922'}, {'vomitando', '1f92e'}, {'espirro', '1f927'},
    {'calor', '1f975'}, {'frio', '1f976'}, {'tonto', '1f974'}, {'atordoado', '1f635'}, {'explodindo', '1f92f'},
    {'cowboy', '1f920'}, {'festa', '1f973'}, {'legal', '1f60e'}, {'nerd', '1f913'}, {'monoculo', '1f9d0'},
    {'confuso', '1f615'}, {'preocupado', '1f61f'}, {'tristinho', '1f641'}, {'surpreso', '1f62e'},
    {'espantado', '1f62f'}, {'chocado', '1f632'}, {'vergonha', '1f633'}, {'suplicante', '1f97a'}, {'medo', '1f628'},
    {'ansioso', '1f630'}, {'triste', '1f622'}, {'chorando', '1f62d'}, {'assustado', '1f631'}, {'aflito', '1f616'},
    {'perseverante', '1f623'}, {'decepcionado', '1f61e'}, {'cansado', '1f629'}, {'exausto', '1f62b'},
    {'bocejo', '1f971'}, {'bufando', '1f624'}, {'bravo', '1f620'}, {'raiva', '1f621'}, {'xingando', '1f92c'},
    {'diabinho', '1f608'}, {'demonio', '1f47f'}, {'caveira', '1f480'}, {'palhaco', '1f921'}, {'ogro', '1f479'},
    {'alien', '1f47d'}, {'robo', '1f916'}, {'fantasma', '1f47b'}, {'coco', '1f4a9'},
  }},
  { name = 'Pessoas e gestos', emojis = {
    {'tchau', '1f44b'}, {'maoaberta', '1f590'}, {'mao', '270b'}, {'vulcano', '1f596'}, {'ok', '1f44c'},
    {'pinca', '1f90f'}, {'paz', '270c'}, {'dedoscruzados', '1f91e'}, {'teamo', '1f91f'}, {'rock', '1f918'},
    {'meliga', '1f919'}, {'esquerda', '1f448'}, {'direita', '1f449'}, {'cima', '1f446'}, {'baixo', '1f447'},
    {'apontando', '261d'}, {'joinha', '1f44d'}, {'deslike', '1f44e'}, {'punho', '270a'}, {'soco', '1f44a'},
    {'palmas', '1f44f'}, {'maoslevantadas', '1f64c'}, {'maosabertas', '1f450'}, {'maos', '1f64f'},
    {'apertodemao', '1f91d'}, {'escrevendo', '270d'}, {'forca', '1f4aa'}, {'olhos', '1f440'}, {'olho', '1f441'},
    {'boca', '1f444'}, {'cerebro', '1f9e0'}, {'bebe', '1f476'}, {'menino', '1f466'}, {'menina', '1f467'},
    {'homem', '1f468'}, {'mulher', '1f469'}, {'idoso', '1f474'}, {'idosa', '1f475'}, {'policial', '1f46e'},
    {'ninja', '1f977'}, {'principe', '1f934'}, {'princesa', '1f478'}, {'mago', '1f9d9'}, {'fada', '1f9da'},
    {'vampiro', '1f9db'}, {'zumbi', '1f9df'}, {'sereia', '1f9dc'}, {'heroi', '1f9b8'}, {'dancando', '1f483'},
    {'correndo', '1f3c3'},
  }},
  { name = 'Animais e natureza', emojis = {
    {'macaco', '1f435'}, {'cachorro', '1f436'}, {'lobo', '1f43a'}, {'raposa', '1f98a'}, {'gato', '1f431'},
    {'leao', '1f981'}, {'tigre', '1f42f'}, {'cavalo', '1f434'}, {'unicornio', '1f984'}, {'vaca', '1f42e'},
    {'porco', '1f437'}, {'rato', '1f42d'}, {'hamster', '1f439'}, {'coelho', '1f430'}, {'urso', '1f43b'},
    {'coala', '1f428'}, {'panda', '1f43c'}, {'sapo', '1f438'}, {'galinha', '1f414'}, {'pintinho', '1f424'},
    {'passaro', '1f426'}, {'pinguim', '1f427'}, {'aguia', '1f985'}, {'coruja', '1f989'}, {'morcego', '1f987'},
    {'cobra', '1f40d'}, {'dragao', '1f409'}, {'dinossauro', '1f996'}, {'tartaruga', '1f422'}, {'peixe', '1f41f'},
    {'baleia', '1f433'}, {'golfinho', '1f42c'}, {'polvo', '1f419'}, {'tubarao', '1f988'}, {'borboleta', '1f98b'},
    {'abelha', '1f41d'}, {'joaninha', '1f41e'}, {'aranha', '1f577'}, {'flor', '1f338'}, {'rosa', '1f339'},
    {'girassol', '1f33b'}, {'arvore', '1f333'}, {'palmeira', '1f334'}, {'cacto', '1f335'}, {'trevo', '1f340'},
    {'folha', '1f341'}, {'cogumelo', '1f344'},
  }},
  { name = 'Comidas e bebidas', emojis = {
    {'uva', '1f347'}, {'melancia', '1f349'}, {'laranja', '1f34a'}, {'limao', '1f34b'}, {'banana', '1f34c'},
    {'abacaxi', '1f34d'}, {'manga', '1f96d'}, {'maca', '1f34e'}, {'pera', '1f350'}, {'pessego', '1f351'},
    {'cereja', '1f352'}, {'morango', '1f353'}, {'kiwi', '1f95d'}, {'tomate', '1f345'}, {'coco_fruta', '1f965'},
    {'abacate', '1f951'}, {'berinjela', '1f346'}, {'batata', '1f954'}, {'cenoura', '1f955'}, {'milho', '1f33d'},
    {'pimenta', '1f336'}, {'brocolis', '1f966'}, {'pao', '1f35e'}, {'queijo', '1f9c0'}, {'carne', '1f356'},
    {'frango', '1f357'}, {'bacon', '1f953'}, {'hamburguer', '1f354'}, {'batatafrita', '1f35f'}, {'pizza', '1f355'},
    {'cachorroquente', '1f32d'}, {'taco', '1f32e'}, {'ovofrito', '1f373'}, {'ovo', '1f95a'}, {'pipoca', '1f37f'},
    {'sushi', '1f363'}, {'sorvete', '1f366'}, {'rosquinha', '1f369'}, {'biscoito', '1f36a'}, {'bolo', '1f382'},
    {'torta', '1f370'}, {'chocolate', '1f36b'}, {'doce', '1f36c'}, {'pirulito', '1f36d'}, {'mel', '1f36f'},
    {'cafe', '2615'}, {'cha', '1f375'}, {'cerveja', '1f37a'}, {'brinde', '1f942'}, {'vinho', '1f377'},
    {'suco', '1f9c3'},
  }},
  { name = 'Viagem e lugares', emojis = {
    {'globo', '1f30d'}, {'mapa', '1f5fa'}, {'montanha', '26f0'}, {'vulcao', '1f30b'}, {'praia', '1f3d6'},
    {'ilha', '1f3dd'}, {'deserto', '1f3dc'}, {'casa', '1f3e0'}, {'castelo', '1f3f0'}, {'igreja', '26ea'},
    {'tenda', '26fa'}, {'carro', '1f697'}, {'onibus', '1f68c'}, {'ambulancia', '1f691'}, {'bicicleta', '1f6b2'},
    {'moto', '1f3cd'}, {'trem', '1f686'}, {'aviao', '2708'}, {'foguete', '1f680'}, {'navio', '1f6a2'},
    {'barco', '26f5'}, {'ancora', '2693'}, {'sol', '2600'}, {'lua', '1f319'}, {'luacheia', '1f315'},
    {'estrela', '2b50'}, {'estrelaguia', '1f31f'}, {'nuvem', '2601'}, {'chuva', '1f327'}, {'tempestade', '26c8'},
    {'arcoiris', '1f308'}, {'neve', '2744'}, {'boneconeve', '26c4'}, {'raio', '26a1'}, {'gota', '1f4a7'},
    {'onda', '1f30a'}, {'fogo', '1f525'}, {'tornado', '1f32a'}, {'cometa', '2604'},
  }},
  { name = 'Atividades', emojis = {
    {'abobora', '1f383'}, {'arvorenatal', '1f384'}, {'fogos', '1f386'}, {'brilho', '2728'}, {'balao', '1f388'},
    {'confete', '1f389'}, {'presente', '1f381'}, {'laco', '1f380'}, {'ingresso', '1f39f'}, {'trofeu', '1f3c6'},
    {'medalha', '1f3c5'}, {'ouro', '1f947'}, {'prata', '1f948'}, {'bronze', '1f949'}, {'futebol', '26bd'},
    {'basquete', '1f3c0'}, {'volei', '1f3d0'}, {'futebolamericano', '1f3c8'}, {'tenis', '1f3be'},
    {'boliche', '1f3b3'}, {'pingpong', '1f3d3'}, {'boxe', '1f94a'}, {'artesmarciais', '1f94b'}, {'alvo', '1f3af'},
    {'videogame', '1f3ae'}, {'dado', '1f3b2'}, {'quebracabeca', '1f9e9'}, {'xadrez', '265f'}, {'cartas', '1f0cf'},
    {'arte', '1f3a8'}, {'musica', '1f3b5'}, {'microfone', '1f3a4'}, {'violao', '1f3b8'}, {'piano', '1f3b9'},
    {'tambor', '1f941'}, {'filme', '1f3ac'}, {'pescar', '1f3a3'},
  }},
  { name = 'Objetos', emojis = {
    {'oculos', '1f453'}, {'oculosescuros', '1f576'}, {'camiseta', '1f455'}, {'vestido', '1f457'}, {'coroa', '1f451'},
    {'cartola', '1f3a9'}, {'bone', '1f9e2'}, {'mochila', '1f392'}, {'bolsa', '1f45c'}, {'tenisapato', '1f45f'},
    {'anel', '1f48d'}, {'joia', '1f48e'}, {'celular', '1f4f1'}, {'computador', '1f4bb'}, {'teclado', '2328'},
    {'camera', '1f4f7'}, {'tv', '1f4fa'}, {'lampada', '1f4a1'}, {'lanterna', '1f526'}, {'vela', '1f56f'},
    {'livro', '1f4d6'}, {'livros', '1f4da'}, {'carta', '2709'}, {'lapis', '270f'}, {'tesoura', '2702'},
    {'cadeado', '1f512'}, {'chave', '1f511'}, {'martelo', '1f528'}, {'machado', '1fa93'}, {'picareta', '26cf'},
    {'espada', '1f5e1'}, {'espadas', '2694'}, {'arco', '1f3f9'}, {'escudo', '1f6e1'}, {'bomba', '1f4a3'},
    {'pocao', '1f9ea'}, {'cristal', '1f52e'}, {'moeda', '1fa99'}, {'saco', '1f4b0'}, {'nota', '1f4b5'},
    {'relogio', '231a'}, {'ampulheta', '23f3'}, {'sino', '1f514'}, {'ima', '1f9f2'},
  }},
  { name = 'Símbolos', emojis = {
    {'caixaeletronico', '1f3e7'}, {'coracao', '2764'}, {'coracaolaranja', '1f9e1'}, {'coracaoamarelo', '1f49b'},
    {'coracaoverde', '1f49a'}, {'coracaoazul', '1f499'}, {'coracaoroxo', '1f49c'}, {'coracaopreto', '1f5a4'},
    {'coracaobranco', '1f90d'}, {'coracaopartido', '1f494'}, {'coracaobrilhando', '1f496'}, {'coracoes', '1f495'},
    {'100', '1f4af'}, {'certo', '2705'}, {'errado', '274c'}, {'visto', '2714'}, {'proibido', '1f6ab'},
    {'alerta', '26a0'}, {'interrogacao', '2753'}, {'exclamacao', '2757'}, {'mais', '2795'}, {'menos', '2796'},
    {'infinito', '267e'}, {'reciclar', '267b'}, {'zzz', '1f4a4'}, {'explosao', '1f4a5'}, {'tontura', '1f4ab'},
    {'respingo', '1f4a6'}, {'fala', '1f4ac'}, {'pensamento', '1f4ad'}, {'novo', '1f195'}, {'gratis', '1f193'},
    {'top', '1f51d'}, {'okbotao', '1f197'}, {'sos', '1f198'}, {'play', '25b6'}, {'pausa', '23f8'},
    {'setacima', '2b06'}, {'setabaixo', '2b07'}, {'setadireita', '27a1'}, {'setaesquerda', '2b05'},
    {'vermelho', '1f534'}, {'verde', '1f7e2'}, {'azul', '1f535'}, {'amarelo', '1f7e8'},
  }},
  { name = 'Bandeiras', emojis = {
    {'quadriculada', '1f3c1'}, {'bandeirabranca', '1f3f3'}, {'bandeirapreta', '1f3f4'},
    {'pirata', '1f3f4-200d-2620-fe0f'}, {'orgulho', '1f3f3-fe0f-200d-1f308'}, {'triangular', '1f6a9'},
    {'brasil', '1f1e7-1f1f7'}, {'portugal', '1f1f5-1f1f9'}, {'angola', '1f1e6-1f1f4'}, {'mocambique', '1f1f2-1f1ff'},
    {'argentina', '1f1e6-1f1f7'}, {'chile', '1f1e8-1f1f1'}, {'uruguai', '1f1fa-1f1fe'}, {'paraguai', '1f1f5-1f1fe'},
    {'colombia', '1f1e8-1f1f4'}, {'peru', '1f1f5-1f1ea'}, {'venezuela', '1f1fb-1f1ea'}, {'mexico', '1f1f2-1f1fd'},
    {'eua', '1f1fa-1f1f8'}, {'canada', '1f1e8-1f1e6'}, {'espanha', '1f1ea-1f1f8'}, {'franca', '1f1eb-1f1f7'},
    {'alemanha', '1f1e9-1f1ea'}, {'italia', '1f1ee-1f1f9'}, {'reinounido', '1f1ec-1f1e7'}, {'japao', '1f1ef-1f1f5'},
    {'coreia', '1f1f0-1f1f7'}, {'china', '1f1e8-1f1f3'},
  }},
}

-- o mesmo emoji pode estar em mais de uma categoria (estrela, raio, fogo...): o código aponta para um só
EMOJIS = {}
EMOJI_BY_CODE = {}
for _, category in ipairs(EMOJI_CATEGORIES) do
  for i, entry in ipairs(category.emojis) do
    local emoji = EMOJI_BY_CODE[entry[1]] or { code = entry[1], file = entry[2] }
    if not EMOJI_BY_CODE[emoji.code] then
      EMOJI_BY_CODE[emoji.code] = emoji
      table.insert(EMOJIS, emoji)
    end
    category.emojis[i] = emoji
  end
end

-- o client troca ":código:" pelo emoji em todo texto com text-emoji (campo, linhas do chat) e na fala em cima dos
-- personagens; para o Lua o texto continua com os códigos
function registerEmojis()
  if not g_emojis then return end
  for _, emoji in ipairs(EMOJIS) do
    g_emojis.register(emoji.code, emoji.file)
  end
end

-- atalhos digitados que viram emoji ao enviar (só quando estão soltos, entre espaços)
local SHORTCUTS = {
  [':)'] = 'sorriso', [':-)'] = 'sorriso', [':D'] = 'risada', ['xD'] = 'rolando', ['XD'] = 'rolando',
  [';)'] = 'piscada', [':('] = 'triste', [":'("] = 'chorando', [':P'] = 'lingua', [':p'] = 'lingua',
  [':O'] = 'surpreso', [':o'] = 'surpreso', ['<3'] = 'coracao', ['</3'] = 'coracaopartido', ['B)'] = 'legal',
}

local NPC_COLOR = '#1f9ffe'
local LINK_COLOR = '#5cc8ff'
local LINK_PATTERN = '%[([^%[%]#]+)#(%d+)%]'

function convertEmojiShortcuts(message)
  if message:find('^[/!]') then
    return message -- comandos e talkactions vão como foram digitados
  end
  local words = {}
  for word in (message .. ' '):gmatch('(.-) ') do
    local code = SHORTCUTS[word]
    table.insert(words, code and (':' .. code .. ':') or word)
  end
  return table.concat(words, ' ')
end

-- quantos caracteres (não bytes) tem um texto em UTF-8: é a posição que o getTextPos do label usa
local function charCount(text)
  local _, continuation = text:gsub('[\128-\191]', '')
  return #text - continuation
end

-- próximo emoji conhecido a partir de pos (":xxx:" que não é emoji não conta)
local function findEmoji(text, pos)
  while true do
    local first, last, code = text:find(':([%w_]+):', pos)
    if not first then return nil end
    local emoji = EMOJI_BY_CODE[code:lower()]
    if emoji then return first, last, emoji end
    pos = last -- o ':' do fim pode abrir o próximo código
  end
end

-- escreve a linha no label: "[Nome#código]" vira link de item e, no chat com NPC, "{palavra}" fica em destaque; os
-- emojis o próprio label desenha (text-emoji), e cada um ocupa um caractere na contagem das posições dos links
function renderChatLine(label, text, color, npcHighlight)
  label:setTextEmoji(true)
  local parts, links = {}, {}
  local display = ''
  local function push(str, c, shown)
    if str == '' then return end
    table.insert(parts, str)
    table.insert(parts, c)
    display = display .. (shown or str)
  end

  local pos = 1
  while pos <= #text do
    local first, last, kind, a, b = nil, nil, nil, nil, nil
    local lf, ll, name, key = text:find(LINK_PATTERN, pos)
    if lf then first, last, kind, a, b = lf, ll, 'link', name, key end
    local ef, el, emoji = findEmoji(text, pos)
    if ef and (not first or ef < first) then first, last, kind, a = ef, el, 'emoji', emoji end
    if npcHighlight then
      local nf, nl, word = text:find('{([^}]+)}', pos)
      if nf and (not first or nf < first) then first, last, kind, a = nf, nl, 'npc', word end
    end
    if not first then
      push(text:sub(pos), color)
      break
    end
    push(text:sub(pos, first - 1), color)
    if kind == 'link' then
      local start = charCount(display)
      push('[' .. a .. ']', LINK_COLOR)
      table.insert(links, {first = start, last = charCount(display), key = tonumber(b)})
    elseif kind == 'emoji' then
      push(':' .. a.code .. ':', color, '?')
    else
      push(a, NPC_COLOR)
    end
    pos = last + 1
  end

  if #parts > 2 then
    label:setColoredText(parts)
  else
    label:setText(parts[1] or '')
  end
  label:setColor(color)

  if modules.game_containers and modules.game_containers.bindItemLinks then
    modules.game_containers.bindItemLinks(label, links)
  end
end

-- ---------------------------------------------------------------- seletor

-- coluna de categorias à esquerda (o ícone é o primeiro emoji de cada uma) e a grade com todos os emojis; é criado
-- uma vez (são centenas de imagens) e só aparece/some
local PICKER_COLUMNS = 8
local PICKER_ROW = 30 -- cell-size + cell-spacing da grade
local PICKER_VISIBLE_ROWS = 10 -- linhas que cabem na altura da grade (298 px)

local picker = nil
local pickerClosedAt = 0

local function hidePicker()
  if picker and picker:isVisible() then
    picker:hide()
    pickerClosedAt = g_clock.millis()
  end
end

local function insertEmoji(code)
  local edit = consoleTextEdit
  if not edit then return end
  if not isChatEnabled() then
    enableChat(true)
  end
  edit:focus()
  edit:appendText(':' .. code .. ': ')
end

-- destaca na coluna da esquerda a categoria da linha que está no topo da grade
local function updateCategory()
  if not picker then return end
  local row = math.floor((picker.scroll:getValue() + PICKER_ROW / 2) / PICKER_ROW)
  local current = 1
  for i, category in ipairs(EMOJI_CATEGORIES) do
    if category.firstRow <= row then
      current = i
    end
  end
  -- no fim da rolagem as últimas categorias não chegam ao topo: vale a última visível
  if picker.scroll:getValue() >= picker.scroll:getMaximum() then
    current = picker.selectedCategory or current
  end
  for i, button in ipairs(picker.categoryButtons) do
    button:setOn(i == current)
  end
end

local function createPicker()
  picker = g_ui.createWidget('ChatEmojiPicker', rootWidget)
  picker:setId('chatEmojiPicker')
  -- escondido antes de ligar o onFocusChange: o widget novo ganha foco, e escondê-lo depois agendaria um "fechar"
  picker:hide()
  picker.categoryButtons = {}
  local index = 0
  for i, category in ipairs(EMOJI_CATEGORIES) do
    category.firstRow = math.floor(index / PICKER_COLUMNS)
    local button = g_ui.createWidget('ChatEmojiCategory', picker.categories)
    button.image:setImageSource(emojiImage(category.emojis[1].file, EMOJI_PICKER_SIZE))
    button:setTooltip(category.name)
    button.onClick = function()
      -- o setValue dispara o onValueChange (que limpa a escolha): a categoria clicada é marcada depois dele
      picker.scroll:setValue(category.firstRow * PICKER_ROW)
      picker.selectedCategory = i
      updateCategory()
    end
    table.insert(picker.categoryButtons, button)

    for _, emoji in ipairs(category.emojis) do
      local cell = g_ui.createWidget('ChatEmojiCell', picker.grid)
      cell.image:setImageSource(emojiImage(emoji.file, EMOJI_PICKER_SIZE))
      cell:setTooltip(':' .. emoji.code .. ':')
      cell.onClick = function()
        hidePicker()
        insertEmoji(emoji.code)
      end
      index = index + 1
    end
    -- cada categoria começa numa linha nova da grade
    while index % PICKER_COLUMNS ~= 0 do
      g_ui.createWidget('UIWidget', picker.grid):setPhantom(true)
      index = index + 1
    end
  end
  -- linhas vazias no fim: sem elas a rolagem acaba antes de a última categoria chegar ao topo
  local last = EMOJI_CATEGORIES[#EMOJI_CATEGORIES]
  local missing = (last.firstRow + PICKER_VISIBLE_ROWS) * PICKER_COLUMNS - index
  for _ = 1, missing do
    g_ui.createWidget('UIWidget', picker.grid):setPhantom(true)
  end
  picker.scroll.onValueChange = function()
    picker.selectedCategory = nil
    updateCategory()
  end
  picker.onFocusChange = function(self, focused)
    if not focused then
      addEvent(hidePicker)
    end
  end
  picker.onEscape = hidePicker
end

function toggleEmojiPicker()
  if picker and picker:isVisible() then
    hidePicker()
    return
  end
  -- o clique no botão tira o foco do seletor (que fecha) antes do onClick: não reabrir logo em seguida
  if g_clock.millis() - pickerClosedAt < 250 then
    return
  end
  if not picker then
    createPicker()
  end
  -- abre acima do botão, alinhado à direita dele
  local button = consolePanel:getChildById('emojiButton')
  local bpos = button:getPosition()
  local x = math.max(4, bpos.x + button:getWidth() - picker:getWidth())
  local y = bpos.y - picker:getHeight() - 6
  if y < 4 then
    y = bpos.y + button:getHeight() + 6
  end
  picker:setPosition({x = x, y = y})
  picker:show()
  picker:raise()
  picker:focus()
  updateCategory()
end

function closeEmojiPicker()
  hidePicker()
end

function destroyEmojiPicker()
  if picker then
    picker:destroy()
    picker = nil
  end
end
