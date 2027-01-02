# Free City — Xbox 360 (RGH)

> Antes **Cidade Livre**; renomeado para **Free City** na v0.9.1
> (28/12/2026). Save/config (`cidade-livre-save.txt`/`-config.txt`),
> Title ID `434C5631` e protocolo v7 inalterados por compatibilidade.

Port nativo, em C++17, do jogo HTML/Three.js `cidade-livre_0_tetn.html` para
Xbox 360 com RGH, gerando um `default.xex` com o [xexkit](xexkit/) (sem o XDK
da Microsoft). É um título homebrew: **só roda em console desbloqueado
(RGH/JTAG) ou em emulador**, não em Xbox 360 original.

> **Estado:** **v1.1.3** (28/12/2026) — atualizador: handshake
> restrito a secp256r1+SHA-256 (a v1.1.1 validou o certificado no
> Xbox real mas falhou a assinatura do ServerKeyExchange, código
> 27, com o perfil largo X25519/P-384/SHA-384 negociável; varredura
> do XEX provou 0 VMX em todo o caminho TLS) e item AUTOTESTE TLS
> no menu inicial (SHA-256 + hash estilo SKE + ECDSA P-256 com
> vetores conhecidos, sem rede). Workers/hash/unzip do atualizador
> também escalares. Quem está na 1.1.1 instala a 1.1.3 na mão uma
> vez. Antes, **v1.1.1** — correção do atualizador
> no Xbox: a v1.1.0 falhava no console com "assinatura do
> certificado invalida (codigo 52)" porque o GCC auto-vetorizava
> o EC P-256 do BearSSL com AltiVec padrão, que o VMX128 do Xenon
> não executa com a mesma semântica; BearSSL/atualizador agora
> compilam escalares (`-mno-altivec -fno-tree-vectorize -O2`,
> ver Makefile). Erros do atualizador mostram etapa+host+código.
> Quem está na 1.1.0 instala a 1.1.1 na mão uma vez; depois ela
> encontra a próxima release sozinha. Base v1.1.0 — atualização pelo GitHub:
> ao abrir, o jogo procura a release estável mais nova do
> repositório público em segundo plano e oferece atualizar
> (menu inicial > PROCURAR ATUALIZACAO p/ procurar na mão); só
> baixa com aceite, confere tamanho+SHA-256 (digest da API),
> Xbox instala com backup `default.xex.bak`, Android baixa o APK
> e abre o instalador. HTTPS no Xbox via BearSSL embutido
> (`src/bearssl/`, `src/upd_xbox.cpp`); no Android, ajudante Java
> (`android/java/`). Sem mudança de gameplay/protocolo/save.
> Pacote `free-city-v1.1.3-xbox.zip` + `FreeCity-1.1.3.apk`
> (versionCode 1103). Rollback: v1.1.1 (e v1.1.0/v1.0).
>
> Antes, **v1.0 estável** (28/12/2026) — lançamento oficial do
> que foi testado e aprovado na v0.9.1 (balanceamento de combate +
> rename para Free City), sem mudança de gameplay. Novidade só no
> Android: controles touch refeitos no estilo do controle do Xbox
> 360 (dois analógicos virtuais, ABXY colorido em losango, LB/RB,
> LT/RT, D-pad, Back/Start; LB segurado + RT/LT = assistência,
> sem botão ASSIST; controle Bluetooth esconde o touch). Dano de bala inimiga ×0,62
> (explosão/queda/atropelamento cheios); limite de atiradores
> simultâneos (2 até 2 estrelas, 3 com 3–4, 4 com 5; campanha 3–4);
> rajada+pausa e pente finito com recarga visível/audível
> dessincronizada (jeep/heli/banco/subsolo/patrulha idem); precisão
> menor longe e contra jogador em movimento; polícia 2+estrelas
> (máx. 7) chegando aos poucos pela rua; spawn justo (mín. 34 m,
> nunca colado atrás nem pop-in na frente); roda de assistência
> LB segurado + RT/LT (kit médico +50 vida até 5/$90, placa de
> colete +50 até 3/$140, pacote de munição até 3/$70; uso com
> canal vulnerável, drops, HUD `+KIT xN`, save `assistencia`).
> APK Android **1.0** par (versionCode 1000, mesma assinatura e
> package). Protocolo v7 intacto.
> Pacote `free-city-v1.0-xbox.zip` + `FreeCity-1.0.apk`.
> Rollback: v0.9.1.
## Novidades v1.2.31

Otimização após a foto do aeroporto a 12 FPS no Android e cores lavadas: todos os 41 modelos mantidos, com LOD/culling mais cedo sob carga, triângulos minúsculos longe descartados, transformação dos modelos sem trigonometria repetida, vegetação e pós-processo mais leves (bloom e chão Poly Haven só no modo Completo) e cortes adaptativos mais rápidos. Paleta corrigida com mais saturação e contraste, ACES com menos exposição, menos névoa e vinheta mais leve.

Logo, ícone e arte da capa: Balbino.

### Screenshots v1.2.31

![Aeroporto otimizado — captura do host (PC)](screenshots/v1.2.31-aeroporto-host.svg)

## Novidades v1.2.30

Todos os **41 modelos** do pacote `cidade-livre-modelos` entraram no jogo, sem exceção: veículos (moto, bicicleta, barco, jetski, helicóptero, tanque, trem locomotiva/vagão), armas (RPG, minigun, faca, granada, molotov, C4, fumígena) e mundo (casas, interiores, postes, semáforo, banco, lixeira, caçamba, palmeira, cachorro, gato, pombo, tubarão, esgoto, bueiro, metrô vagão/estação, terminal, torre, hangar, avião pequeno, pista e biruta). Geometria e cores dos GLBs exatas, sem decimação, só escala uniforme e animação por parte (rodas, guidão, rotor, portas, pernas, asas, cauda). LOD declarado: modelo completo até 150 m (modelos grandes até 260 m); além disso vale o fog/silhueta existente. Onde não havia sistema, foi criado: trem de superfície na borda rural, animais ambiente na praça, sala modelo na casa, terminal/torre/biruta no aeroporto e casas sobrado/praia no mundo.

Logo, ícone e arte da capa: Balbino.

### Screenshots v1.2.30

![Modelos novos — captura do host (PC)](screenshots/v1.2.30-modelos-host.svg)

## Novidades v1.2.29

Gráficos novos em **OPÇÕES > GRÁFICOS** (Desligado/Leve/Completo, padrão Leve): procedural noise, normal mapping e roughness aproximados, ambient occlusion, sombras direcionais suaves, subsurface scattering aproximado, reflexo planar e caustics na água, fresnel rim light, neblina volumétrica, emissive bloom e ACES filmic tone mapping. Como o renderer é por software (sem shaders/GPU no Xbox 360/Android), várias técnicas são aproximações por cor e profundidade; sob carga, bloom/caustics cedem sozinhos para manter o FPS.

Visual sem mudar gameplay: luz direcional com sombras suaves, ambiente azul do entardecer, lanterna quente do jogador, névoa leve entre árvores, chão procedural com pedras, galhos e poças com reflexo, vegetação em camadas (grama, arbustos e pinheiros balançando com o vento), paleta low-poly verde/azul/roxo, céu com vinheta, bloom e correção de cor.

Textura do chão: **Poly Haven — forest_ground_04** (diffuse/normal/roughness, CC0), reduzida e quantizada para o Xbox 360: https://polyhaven.com/a/forest_ground_04

Logo, ícone e arte da capa: Balbino.

### Screenshots v1.2.29

![Antes/depois dos gráficos — captura do host (PC)](screenshots/v1.2.29-graficos-antes-depois-host.svg)

## Novidades v1.2.28

### Screenshots v1.2.28

> Capturas do **host (PC)**, não do Xbox 360 nem do Android.

![Rádio com músicas do jogador no HUD do carro — captura do host (PC)](screenshots/v1.2.28-radio-host.svg)

*Rádio MINHAS MÚSICAS no carro (host/PC).*

- **Rádio Android em pasta pública (correção):** não precisa mais de `Android/data` (muitos aparelhos bloqueiam o acesso). Coloque `01.wav` até `99.wav` em **`Download/FreeCity/musicas/`** ou em **`Music/FreeCity/`**, visíveis no gerenciador de arquivos.
- **Como usar no Android:** 1) abra o jogo uma vez — ele cria as pastas e pede **permissão de áudio**; aceite. 2) copie os WAVs numerados (`01.wav`, `02.wav`...) para `Download/FreeCity/musicas/` (ou `Music/FreeCity/`). 3) entre num carro e aperte o botão **RADIO**. Se as duas pastas tiverem a mesma faixa, a de Download vence.
- Por dentro, o jogo lê as pastas públicas direto e também sincroniza as faixas para uma cópia interna de reserva (o Android atual bloqueia caminho direto em alguns aparelhos). Sem permissão de áudio, o rádio fica sem músicas e o jogo segue normal.
- **Xbox igual:** `FreeCity/musicas/` ao lado do `default.xex`. Conversor `tools/preparar-musicas.bat` atualizado com o caminho novo. Save, Title ID `434C5631` e protocolo v7 inalterados.

Logo, ícone e arte da capa: Balbino.

## Novidades v1.2.27

### Screenshots v1.2.27

> Capturas do **host (PC)**, não do Xbox 360 nem do Android.

![Rádio com músicas do jogador no HUD do carro — captura do host (PC)](screenshots/v1.2.27-radio-host.svg)

*Rádio MINHAS MÚSICAS no carro (host/PC).*

- **Rádio novo, só com músicas do jogador:** as estações sintetizadas (Funk/Rock/Sertanejo/Notícias) foram removidas. O rádio toca os WAVs da pasta `musicas/` — `01.wav` até `99.wav` (PCM 16 bits ou IMA ADPCM, mono/estéreo, 8–48 kHz), transplantado da fonte v1.2.17-radio.
- **Onde colocar:** Xbox 360 = pasta `musicas/` ao lado do `default.xex` (`FreeCity/musicas/01.wav`...); Android = `Android/data/com.cidadelivre.game/files/musicas/` (a pasta é criada ao abrir o jogo).
- **Controles:** D-pad esquerda/direita no carro/helicóptero (Android: botão touch RADIO) troca de faixa, com DESLIGADO no ciclo. Aceita lacunas na numeração (ex.: `01.wav` e `03.wav` sem `02.wav`), salva a última faixa, avança sozinho no fim da música e pausa ao sair do veículo ou abrir menu/mapa.
- **Conversor:** `tools/preparar-musicas.bat` (com `ffmpeg.exe` na pasta das suas músicas) converte MP3/M4A/OGG/FLAC/WMA/WAV para `musicas/01.wav`..`99.wav` em IMA ADPCM estéreo 48 kHz (~2,9 MB/min), com limite de 99 e aviso de erro por arquivo. Também vai no pacote Xbox, em `FreeCity/tools/`.
- Sem nenhuma música na pasta, o jogo segue normal e o rádio avisa "SEM MUSICAS". Save ganha só a linha tolerante `radiomusica` (faixa salva); Title ID e protocolo v7 inalterados.

Logo, ícone e arte da capa: Balbino.

## Novidades v1.2.26

### Screenshots v1.2.26

> Capturas do **host (PC)**, não do Xbox 360 nem do Android.

![Menu inicial novo com logo FREE CITY e painel preto/verde — captura do host (PC)](screenshots/v1.2.26-menu-inicial-host.svg)

*Menu inicial novo (host/PC).*

![Menu de pausa novo — captura do host (PC)](screenshots/v1.2.26-menu-pausa-host.svg)

*Menu de pausa novo (host/PC).*

![Menu do celular novo — captura do host (PC)](screenshots/v1.2.26-menu-celular-host.svg)

*Menu do celular novo (host/PC).*

![Mapa grande no estilo novo — captura do host (PC)](screenshots/v1.2.26-menu-mapa-host.svg)

*Mapa grande no estilo novo (host/PC).*

![Submenu MULTIPLAYER — captura do host (PC)](screenshots/v1.2.26-menu-multiplayer-host.svg)

*Submenu MULTIPLAYER (host/PC).*

![Loja de roupas no mapa — captura do host (PC)](screenshots/v1.2.26-loja-roupas-host.svg)

*Loja de roupas (host/PC).*

- **Menus redesenhados no estilo das referências do Arthur:** painel preto com borda verde fina, logo FREE CITY da capa no topo do menu inicial, seleção verde-escura com seta e barra lateral, grupos JOGAR/ONLINE/SISTEMA à direita, separadores e rodapé de controles com marcadores verdes.
- **Aplicado a todos os menus, em tela cheia:** inicial, LAN/online, pausa, opções, mapa grande, novidades, ajuda/controles, créditos, carregamento, lojas, oficina, cassino/negócios/sobrevivência, trabalhos, personagem, estatísticas, desenvolvedor e atualização ocupam a tela toda. Só o **celular** continua em painel menor.
- **Fonte Oswald (estilo GTA):** títulos e itens em Oswald Medium suave em alta resolução, sem fonte pixelada, consistente em todos os menus e legível em TV e Android.
- **Menu inicial enxuto:** INICIAR JOGO, MULTIPLAYER, NOVIDADES, PROCURAR ATUALIZAÇÃO e CRÉDITOS (AUTOTESTE TLS saiu; CRÉDITOS saiu da pausa). Dentro de MULTIPLAYER ficam LAN (mesmo Wi-Fi), ONLINE SEM ABRIR PORTAS e ONLINE NORMAL.
- **Pausa enxuta e loja de roupas:** pausa sem PERSONAGEM, NOVIDADES e CRÉDITOS; as opções de roupa (camisa/calça/boné, comprar/vestir) ficam na **loja de roupas no mapa** (ícone de camiseta no mapa/minimapa, RB na porta, 2 lojas).
- **Texto velho corrigido:** os menus não dizem mais "APK 1.1.3"; agora mostram a versão atual.
- Sem mudança de save, config, Title ID ou protocolo multiplayer (v7).

Arte da capa: Balbino.

## Novidades v1.2.25

### Screenshots v1.2.25

> Capturas do **host (PC)**, não do Xbox 360 nem do Android.

![Agua do mar azul no pier leste, sem fundo branco — captura do host (PC)](screenshots/v1.2.25-agua-pier-host.svg)

*Agua do mar azul no pier leste, sem fundo branco (host/PC).*

![Aeroporto com avioes guardados — captura do host (PC)](screenshots/v1.2.25-aeroporto-host.svg)

*Aeroporto com avioes guardados (host/PC).*

- **Água do mar restaurada:** a v1.2.24 pulava faixas inteiras do anel de água perto do aeroporto/norte e o fundo branco aparecia no lugar da água (foto do Arthur). Agora a água é desenhada em tiles de 48 m cobrindo todo o mar (leste, sul, oeste e cantos do norte), com cristas de onda perto da câmera.
- **Avião só dentro do aeroporto:** removidos o avião pilotável, a pista e os ícones do pier/porto. Aviões acessíveis só no hangar/pátio do aeroporto; aeronaves passando no céu continuam ambiente, não acessíveis.
- **Ícone do app Android:** logo FREE CITY da capa (arte da capa: Balbino) em todos os tamanhos (mipmap mdpi–xxxhdpi, normal e redondo).
- **Avião no mar não anda como carro:** pousar/cair na água danifica, perde tração, afunda e ejeta o jogador nadando; não decola da água.

Arte da capa: Balbino.

## Novidades v1.2.24

### Screenshots v1.2.24

> Capturas do **host (PC)**, não do Xbox 360 nem do Android.

![Aeroporto local com pista e hangar — captura do host (PC)](screenshots/v1.2.24-aeroporto-host.svg)

*Aeroporto local com pista e hangar (host/PC).*

![Mapa grande legivel — captura do host (PC)](screenshots/v1.2.24-mapa-host.svg)

*Mapa grande legivel (host/PC).*

![Minimapa maior e contador de FPS — captura do host (PC)](screenshots/v1.2.24-minimapa-fps-host.svg)

*Minimapa maior e contador de FPS (host/PC).*

![Carro na zona rural — captura do host (PC)](screenshots/v1.2.24-rural-carro-host.svg)

*Carro na zona rural (host/PC).*

![Hangar com avioes guardados — captura do host (PC)](screenshots/v1.2.24-hangar-host.svg)

*Hangar com avioes guardados (host/PC).*

![Animacao de entrar no veiculo — captura do host (PC)](screenshots/v1.2.24-entrar-host.svg)

*Animacao de entrar no veiculo (host/PC).*

- **Rural e mar sem parede invisível:** carro entra na zona rural e no mar; nas colinas ele acompanha a altura/inclinação do terreno (não entra mais dentro da colina); asfalto não mistura mais com textura rural na borda norte. No mar o carro perde tração, afunda e ejeta o jogador nadando. Tubarão não entra mais na ponta do pier/praia.
- **Aeroporto local (leste):** pista grande (224 m) para decolar, hangar com 2 aviões guardados + 1 no pátio, cerca visível com portão e brechas (entrada furtiva possível, agachado/à noite). Sem autorização: seguranças notam a invasão e põem o jogador para fora — polícia não procura nem prende por isso.
- **Mapa grande e minimapa legíveis:** maiores, ícones/textos maiores e mais contraste sem cobrir o HUD; analógico do mapa corrigido (cima sobe, baixo desce; direito para cima aproxima).
- **Contador de FPS** como opção no menu (OPÇÕES), salvo na config.
- **Animações:** carregar armas (pente por arma, barra RECARREGANDO, HUD mostra pente/munição) e entrar/sair de veículos (porta abre, personagem senta/levanta; pular do carro em movimento continua imediato).
- **Dono furioso:** ao roubar veículo ocupado, o dono persegue e tenta reaver o carro; se ficar muito longe, desiste e some.
- **Spawn sem sobreposição:** veículos não nascem mais um dentro do outro (checagem de área contra ativos e estacionados).
- **Novidades leves:** neblina (chuva forte/mar/amanhecer) afetando visibilidade e direção, eventos de rua novos (carteira perdida, corrida relâmpago) com recompensa, e **modo foto** (pausa > X: câmera livre, HUD oculto, B volta).
- **Desempenho:** otimizações sem baixar resolução/qualidade (ícones do mapa com menos retângulos, sem água/areia sob rural/aeroporto, atalho de terreno plano na cidade). Medição no host (PC), não é FPS do Xbox/Android.

## Novidades v1.2.23

### Screenshots v1.2.23

> Capturas do **host (PC)**, não do Xbox 360 nem do Android. Servem para mostrar o conteúdo da versão; desempenho e visual final dependem do teste no aparelho.

![Salão do Cassino Royale — captura do host (PC)](screenshots/v1.2.23-cassino-host.svg)

*Salão do Cassino Royale (host/PC).*

![Zona rural ao norte — captura do host (PC)](screenshots/v1.2.23-rural-host.svg)

*Zona rural ao norte, com estrada tortuosa e relevo (host/PC).*

![Avião no porto — captura do host (PC)](screenshots/v1.2.23-aviao-host.svg)

*Avião na pista do porto (host/PC).*

![Arma acompanhando a mão — captura do host (PC)](screenshots/v1.2.23-arma-mao-host.svg)

*Arma acompanhando a mão do personagem (host/PC).*

- **Botão MIRAR do outro lado no Android:** saiu da direita e foi para a esquerda, embaixo do botão ARMAS. O polegar direito fica livre para ATIRAR e arrastar a câmera mirando.
- **Arma acompanhando a mão:** a arma do jogador (e do outro jogador no online) agora ancora no pulso direito animado do personagem — mirando, andando, agachado e nos interiores. Antes ela era desenhada numa posição fixa a 0,85 m à frente do corpo, flutuando longe da mão ao mirar.
- **Fuzil comum na loja de armas:** o modelo Bullpup que sobrava no pacote virou arma de verdade — vitrine própria na loja (14 vitrines reespaçadas na parede), $1100, automático, dano/alcance entre a submetralhadora e a sniper, pacote de 60 munições por $90. Save antigo carrega igual (arma nova anexada no fim da lista); no online com versão antiga o outro jogador vê pistola no lugar do fuzil.
**Vida na cidade (lista do Arthur):**
- **Rádio no carro:** D-pad esquerda/direita troca a estação dentro do carro (Android: botão RADIO) — Funk 98.5, Rock 101.3, Sertanejo 104.7, Notícias 90.1 e desligado. Toca só com o motor ligado; a estação fica salva.
- **Salão do Cassino Royale** (ícone $ no mapa): RB na porta entra no salão e RB em cada mesa/máquina joga — **blackjack** $100/$500 (pedir/parar, banca para no 17, natural 3:2), **pôquer** de 5 cartas com troca $100/$500, **caça-níqueis** $50/$200/$1000 nas paredes e **roleta de dados** $100 (baixo/sete/alto/par/ímpar/duplo), só com dinheiro do jogo. Jogadores das mesas usam terno; o crupiê de cada mesa é o modelo exato enviado pelo Arthur (`crupie_colete_vermelho_sem_avental.glb`, 1116 triângulos, sem decimação — só escala uniforme para 1,85 m): colete vermelho sem avental, camisa branca de manga longa, gravata borboleta e crachá. Ganhos/perdas acumulados ficam salvos.
- **Negócios compráveis (4):** Lanchonete Centro ($4000), Loja de Roupas ($6500), Bar do Porto ($9000) e Academia ($12000). Cada um rende exatamente **$5 por segundo**, guardado até **$5000** no caixa; recolher zera o contador e ele volta a subir (sem melhoria que mude a taxa). Ícone de caixa no mapa.
- **Mundo bem mais longe, sem pop-in perto:** civis nascem a 70–125 m, rivais/policiais a 85–140 m, trânsito a 85–155 m (antes 18–45/44–68/32–80 m) e só somem muito longe. Prédios/árvores/objetos/carros/NPCs são desenhados bem mais longe e o fog abriu (235 m; 205 m na saída escolhida do Xbox). Limite honesto: no Xbox 360 o rasterizador é por software — longe o carro vira silhueta depois de ~195 m e a árvore detalhada troca pela leve depois de ~60 m, mas nada nasce nem some perto do jogador. Sob carga quem cede é partícula/sombra, não o corte de distância. FPS no console ainda precisa do teste do Arthur.
- **Android até 1440p:** Start → OPÇÕES → RESOLUÇÃO tem 854×480 (padrão seguro), 1280×720, 1600×900, 1920×1080 e 2560×1440, escolha salva no config. Xbox continua igual (máximo 1280×720).
- **Bicicletas:** 4 espalhadas (casa, praça, loja de veículos e cassino). Y entra, RT pedala, sem combustível nem motor; empina puxando o analógico como nas motos.
- **Avião no porto:** pista asfaltada ao lado do pier leste, avião estacionado nela (ícone no mapa) usando o modelo `aviao_monomotor` do pacote de aeronaves enviado pelo Arthur — geometria/cores exatas do GLB (196 triângulos, sem decimação), só escala uniforme 1,6×, com a hélice girando conforme motor/velocidade (animação do pacote reproduzida por código em volta do centro da hélice). Y entra, RT acelera pela pista e, acima de ~65 km/h, puxar o analógico esquerdo para baixo decola; empurrar para cima desce. Sem velocidade ele afunda (stall) e pouso duro danifica. Combustível e dano como nos carros; no online com versão antiga o outro jogador vê um hatch no lugar.
- **Aeronaves no céu:** de tempos em tempos (35–70 s) uma aeronave do pacote cruza o céu a 70–115 m de altura — os 4 aviões e 4 helicópteros do pacote, modelos exatos (196–312 triângulos cada, no máximo 3 ao mesmo tempo, hélice/rotores girando) para não pesar no FPS.
- **Sobrevivência — ondas infinitas:** RB na praça inicia/cancela. Modo tiro: rivais avançam de perto (pistola/SMG/escopeta/faca) e policiais (da onda 2 em diante, cada vez mais) mantêm distância, usam cobertura e atiram de longe (cassetete de perto, sem prisão). No máximo **6 inimigos vivos por vez no solo e 8 em LAN** (nascimento espaçado) para não derrubar o FPS no Xbox 360; o total por onda cresce e as ondas não acabam — só cancelando na praça ou morrendo/sendo preso. Cada abate dá pontos (policial vale mais), fechar a onda dá bônus de pontos e recompensa em dinheiro cada vez maior; HUD mostra onda/inimigos/pontos e o recorde de onda fica salvo. Em LAN quem inicia/comanda é o host e os inimigos são sincronizados pelo protocolo v7 (convidado também recebe a recompensa da onda).
- **Objetivos principais (escopo real):** menus de início/pausa organizados em grupos (JOGAR/ONLINE/SISTEMA e JOGO/SISTEMA/SAIR) com barra de destaque; sombras simplificadas deslocadas conforme a hora do sol; 2 empregos novos (PIZZA cronometrada e TURISTA, reaproveitando entrega/táxi, total 10); vida na cidade ambiente — NPCs entrando/saindo de estabelecimentos, gente esperando ônibus, vendedores ambulantes com barraca, pedestres atravessando na faixa e trânsito parando no semáforo vermelho (ciclo por eixo nos cruzamentos com poste); eventos aleatórios de bairro e veículos estacionados já existiam. Cidade detalhada/iluminação/NPCs animados/garagem-personalização já existiam das versões anteriores e foram mantidos sem mudar características de prédios/NPCs.
- **Zona rural e relevo (mapa maior ao norte):** estrada tortuosa saindo da cidade para o norte, subindo ladeiras até uma fazenda com vacas e cavalos pastando, vegetação densa e montanhas ao fundo. Física de altura vale para jogador/veículo (a altura do terreno entra no chão). Limite honesto: o núcleo urbano continua plano de propósito — inclinar as ruas da grade quebraria prédios/spawns/save; o relevo forte fica na zona rural e nas ladeiras da estrada. Ilhas/porto ao sul inalterados.
- **Tecnologias de renderização (verificado/medido no host):** LOD automático por distância/tier (já existia, ampliado nesta versão); frustum culling por esfera em blocos/prédios/objetos/árvores (já existia; contador novo no hostcheck); occlusion culling novo na CPU para objetos atrás de prédio do mesmo quarteirão (o depth buffer já cortava o pixel); texture atlas nas fachadas/decalques de rua (já existia no desenho por atlas de decalques); streaming de cenário por distância (spawn/despawn do diretor + tiles da zona rural só no alcance); sombras simplificadas (blob deslocado pelo sol, sem shadow map — inviável no raster por software); pool de objetos fixo sem alocação por frame (NPCs/veículos/partículas em arrays fixos reciclados). Medição no host em 928×520 na cena central fica no hostcheck (`draw928_ms`); não é FPS do Xbox.
- Save antigo carrega igual (linhas novas tolerantes); sem mudança de Title ID `434C5631` ou protocolo multiplayer v7. Rollback: v1.2.22.

## Novidades v1.2.22

- Correção visual dos carros: removida a camada procedural de espelhos, faróis, lanternas, grade, para-choques, maçanetas, placa, saias, aerofólio, rack e antena que a v1.2.21 desenhava por cima dos 12 modelos low-poly. Os modelos já trazem esse acabamento; agora aparece um modelo só, sem parecer dois carros sobrepostos.
- Blindagem da oficina continua visível, mas mais fina e rente à lataria. Cone de farol à noite, chama do nitro, sirene, placa de táxi e arma do jeep continuam.
- Sem mudança de save/config, Title ID `434C5631` ou protocolo multiplayer v7. Rollback: v1.2.21.

## Novidades v1.2.21

- **Oficina de tuning** (ícone de chave no mapa/minimapa; entre de veículo no vão da oficina e aperte RB — no Android, botão RB touch): **cor** com 24 pinturas (18 normais $150 + 6 especiais $350, prévia ao vivo com esq/dir), **rodas** em 4 estilos que mudam o aro no carro (originais $100, esportivas douradas $250, cromadas $400, pretas foscas $550), **motor** nível 1/2/3 ($400/$800/$1400, +velocidade e aceleração), **freios** nível 1/2/3 ($250/$500/$900), **blindagem** nível 1/2/3 ($350/$650/$1100, +45 de vida por nível, menos dano/amassado e placas visíveis na lataria) e **nitro** (instalar $600, recarregar $150; segure **B** no veículo — no Android, botão B touch — com chama azul no escape e barra + % no HUD). Preços podem variar um pouco por bairro, como antes. Reparo continua na oficina.
- O tuning **fica salvo junto do carro quando ele é guardado na garagem da casa** (cor, rodas, motor, freios, blindagem, nitro e carga). Save antigo carrega igual (níveis antigos 0–2 continuam valendo; o nível 3 usa os mesmos bits). Protocolo multiplayer v7, save/config e Title ID inalterados.
- **Gráficos mais modelados** (estilo low-poly mantido, prédios e NPCs sem mudança de características): carros com espelhos, grade, para-choques, maçanetas, placa, faróis/lanternas de dia, saias laterais, antena, aerofólio nos esportivos (ou motor nível 3) e rack de teto em SUV/van/picape/jeep; pintura com luz do sol direcional e brilho especular; sombra de contato sob o veículo; céu em 3 tons com horizonte luminoso; poste com suporte diagonal, aba da luminária e caixa de inspeção; caçamba com rodas/alças, banco com ripas, floreira com borda/pés e bomba de gasolina com mangueira/bico/base.
- **Árvores e armas da versão de teste na principal:** tiradas da fonte primária `free-city-v1.2.17-modelos` (header `src/models_quaternius.h`, sem os carros daquele header): 45 árvores Quaternius CC0 (25 vivas — birch/pinheiro/comum — e 20 secas, 1 em 12 seca) de perto, com o mesmo corte da teste (dentro de ~22% da distância de detalhe das árvores; longe volta a árvore leve procedural e a palmeira do porto/ilhas continua procedural, pois o pacote não tem palmeira); armas Quaternius CC0 — pistola, submetralhadora, escopeta, sniper, revólver, fuzil fantasma (AssaultRifle) e escopeta de assalto (ShotgunShort) — na mão, nos NPCs e nas vitrines; armas sem equivalente (RPG, minigun, faca, arremessáveis) seguem no desenho de caixas e a pistola dourada usa o mesh da pistola com tinta dourada. Diferença declarada (LOD da própria teste): a conversão da versão de teste já decimava os meshes (~104 triângulos/árvore, ~260/arma, cor por face) — é esse mesh da teste que entrou, não o GLB cru; o Bullpup está no header mas sem slot de arma no jogo, igual à teste, e não é usado.
- **Controles mobile melhorados** (extraídos da referência v1.2.17-mobile, sem usar ela de base): botões touch por modo — a pé (ATIRAR/MIRAR/PULAR/CORRER/ENTRAR/USAR/BAIXAR/GUARDAR), carro/moto (ACELERAR/FREIO-RÉ à direita, FREIO MÃO acima do acelerador, NITRO, SAIR à direita, TIRO/USAR, BUZINA), helicóptero (SOBE/DESCE/TIRO/FOGUETE/SAIR) e menu/mapa (setas à esquerda, A OK/B VOLTAR/X/Y, LT/LB/RT/RB) — com nome da ação e a letra do botão Xbox embaixo; ENTRAR só aparece com veículo/porta perto; toque escolhe o botão mais próximo; mirar arrastando o dedo que segura ATIRAR/MIRAR; segurar ARMAS (à esquerda) e arrastar escolhe na roda de armas; câmera arrastando o lado direito; analógico à esquerda; celular (CEL/CIMA + BAIXO) embaixo do minimapa.
- **Desempenho:** nada de resolução maior nem desenho mais longe (o erro da v1.2.14 não se repete). Os detalhes novos são caixas/quads baratos só perto da câmera (carro <95 m, objetos de rua <55 m), as árvores/armas da teste são meshes pequenos (~104/~260 triângulos) com corte de distância nas árvores, e o brilho da pintura é conta por triângulo visível do carro, sem custo por pixel. FPS no Xbox/celular ainda precisa do teste do Arthur; rollback é a v1.2.20.

## Novidades v1.2.20

- Loja de veículos fora da praça: salão de esquina no quarteirão a leste da praça antiga (216,24), com vidro para as duas ruas, entrada ao sul e os carros dentro, em plataformas com nome e preço. Aberta das 7h às 19h; encoste num carro e aperte RB para comprar.
- Preços: hatch popular $1200 (mais barato), SUV $5900 (um pouco menos) e esportivo $6500 (mais caro). O carro comprado vai para a garagem da casa, que é onde ele fica salvo; tire com RB na garagem ou peça entrega pelo celular.
- Indicador **SALVANDO...** no canto inferior direito toda vez que o jogo salva (falha mostra NAO SALVOU!). Antes o jogo salvava de tempos em tempos sem o jogador saber quando.
- Ao sair e voltar, o nascimento é sempre na casa. Salva só progresso, carros comprados (garagem), armas, inventário e dinheiro; a posição onde saiu não é mais salva (save antigo com posição é ignorado nesse ponto, o resto carrega igual).
- Todos os carros agora são os 12 modelos low-poly do pacote `lowpoly_cars_free` (Cosmo, licença CC0 1.0): rally=hatch, coupe=sedã/táxi, italia/fenyr/lamb=esportivo, mobil=clássico, kamaro=hot rod, van=van/caminhão/ônibus/van da polícia, police=viatura, armor=SUV/blindado, jeep=jeep/picape, ghini/lamb=conversível. Modelos procedurais de carro removidos; motos, barco e jetski continuam. Rodas são desenho simples girando/esterçando (a roda original tinha 320 triângulos cada, pesado para o render por software); longe (>135 m) o carro vira silhueta simples na cor da pintura.
- Colisões e freio de mão ajustados (referência: pacote ArcadePhysics enviado pelo Arthur): colisão carro-carro pela caixa orientada (antes círculo deixava frente/traseira atravessarem), impulso só na direção do impacto, carro dirigido colide como cápsula frente/trás e desliza ao longo da parede em vez de grudar; freio de mão com mais aderência lateral (~1,85 contra 1,05), giro com teto e direção menos exagerada — derrapa, mas sem rodar tanto.
- Opções novas em Start → OPCOES, salvas no config: **SAVE AUTOMATICO** (ligado/desligado; desligado, para o save de tempos em tempos — eventos, casa e sair continuam salvando) e **SALVAR AO ENTRAR NA CASA** (ligado/desligado). Padrão: os dois ligados.

## Novidades v1.2.17

- Corrigido o bug do NPC flash: NPC preso não é mais teleportado pelo watchdog (snap para a linha da rua / passo lateral instantâneo); ele sai andando em direção à rua. Trava de velocidade humana no deslocamento por atualização cobre também empurrão de colisão, aliado atrasado e atropelamento, e a interpolação online/LAN não arrasta mais o NPC pelo mapa quando a posição salta.
- Mais carros andando nas ruas: teto de tráfego no chão de 14 para 22 (centro/mercado até o mesmo teto), reposição mais rápida e rua já cheia ao abrir. Mesmos modelos de sempre, nenhum modelo novo. Chuva/efeitos e altura/velocidade continuam reduzindo o tráfego para segurar o desempenho.

## Novidades v1.2.16

- Modelo 3D novo (o personagem do arquivo enviado pelo Arthur) em todos os NPCs e no jogador, com textura por região (pele, camisa, calça, tênis, boné) nas cores de cada personagem/uniforme.
- Animações do pacote Universal Animation Library (Quaternius, CC0): parado, conversando, andando, correndo, agachado, mirando, soco, dirigindo, nadando, rolando e caído.
- A geometria do modelo não foi alterada (só escala/orientação e textura). O FBX não tinha esqueleto nem UV: juntas e pesos foram estimados do modelo parado, então poses extremas podem deformar um pouco.
- Perto (até 60 m) é sempre o modelo exato; longe volta o personagem simples anterior para segurar o desempenho no Xbox 360.

## Novidades v1.2.15

- Removidas todas as novidades da v1.1.3 pra cá.
- Metrô com trem passando, esgoto novo e território mais difícil, exatamente como tinham sido feitos nas versões anteriores.

## Novidades v1.2.0 — cidade do Downtown City MegaKit

Prédios e ruas no visual do pacote **Downtown City MegaKit**
(Quaternius, CC0). Os modelos originais têm de 18 mil a 45 mil
triângulos por prédio, pesado demais para o rasterizador em
software; por isso cada fachada foi "fotografada" dos próprios
modelos e vira textura de 8 bits em poucos quads.

- 7 estilos por bairro (tijolo, colunas escuras, tijolo e pedra,
  calcário, arcos, vidro e aço, quinas), com térreo com loja,
  cornija saliente, quinas e janelas acesas à noite.
- Ruas: setas, STOP, ONLY, SLOW, ciclista, bueiros, ralos,
  balizadores, canteiros nas árvores e ar-condicionado.
- Faixas de parada movidas para o lado de quem chega (antes
  ficavam no lado contrário ao do trânsito).
- **OPÇÕES → FACHADAS HD** volta ao desenho antigo se pesar.
  Com elas ligadas, o filtro de nitidez do blit fica desligado.
- Texturas refeitas com `python3 tools/bake_facades.py <pasta do
  kit>`; capturas no PC com `host/shot-city.cpp`.
- O FPS no console ainda não foi medido com esta versão.

## Convenção de release (atualizador)

Para o atualizador do jogo encontrar as próximas versões, cada
release estável no GitHub deve seguir:

- Tag `vX.Y.Z` (ex.: `v1.2.0`), **não** marcada como pre-release
  (releases de arquivo histórico continuam pre-release e são
  ignoradas pelo atualizador, que só olha `/releases/latest`).
- Assets exatamente com estes nomes:
  - `free-city-vX.Y.Z-xbox.zip` — dentro, `FreeCity/default.xex`
    (o atualizador extrai esse arquivo do zip);
  - `FreeCity-X.Y.Z.apk` — APK par, mesma assinatura.
- Notas da release em português, curtas: são o texto que aparece
  na tela de atualização do jogo.

## Créditos

**Cidade Livre — um jogo de 1616Arth, feito com Caju.** 🍊 A logo do
caju (fruta laranja/amarela com folha verde, desenhada no código)
aparece na tela inicial ao lado de "UM JOGO DE 1616Arth - FEITO COM
CAJU", e a tela completa de créditos está no menu de pausa
(**Start → CREDITOS**).

## Novidades v0.9.0 — candidata final

Limpeza para usuário final sobre a v0.7.3, sem feature nova e sem
mudar protocolo/save/config:

- **Menus de jogador**: NOVIDADES (resumo sem jargão) e AJUDA E
  CONTROLES no pause; OPCOES com nomes claros (RESOLUCAO, SAIDA
  PARA TV AUTOMATICA/NATIVA/CLASSICA, DESEMPENHO - ... agrupado,
  CHUVA FLUIDA), dicas em linguagem simples e rodapé "se algo
  travar, desligue um desempenho". Menu inicial sem diagnósticos
  de rede (socket/TX/RX fora; IP, NAT e estado da sala ficam).
  Modo dev continua secreto e fora de qualquer texto de jogador.
- **Sem contador de FPS**: removido o contador do topo e o
  alternar segurando Back (segurar não faz nada; toque abre o
  mapa). Versão discreta `v0.9.0` no canto inferior esquerdo
  (jogo, mapa, pause e tela inicial).
- **Objetivo sem spam**: linha da campanha/trabalho/contrato/
  tomada/evento só perto o bastante para ativar/agir; mensagem
  de chegada da campanha no raio do RB (7 m). Objetivo continua
  no mapa/minimapa; **seta (tela e borda do minimapa) só quando
  selecionado no mapa grande** com X perto dele (X de novo
  desliga; objetivo mudou, seleção cai). Marcador pessoal igual.
- **VOLTAR AO INICIO consertado**: causa era o A do pause ser
  consumido no mesmo frame pelo menu inicial, reentrando no
  jogo. Guarda de 2 frames + seleção do menu zerada; testado o
  caminho completo no host (pause → A → tela inicial → A joga).
- **Tutorial de primeira vez** ampliado (9 passos curtos no HUD,
  avança fazendo ou por tempo): mover, câmera, carro, mapa e
  selecionar objetivo, objetivo/RB, celular, mira, cobertura/
  armas, Start/ajuda. Quem já fez o tutorial antigo não repete.
- **Pacote de jogador**: README reescrito (instalar no RGH,
  controles, online/LAN/relay, opções recomendadas, problemas
  comuns, créditos 1616Arth + Caju); relay com README de jogador
  atualizado. Distribuição continua decisão do Arthur.

## Novidades v0.7.3 — resolução dinâmica na chuva

Arthur pediu em 28/12/2026: "Quando chove ainda está caindo
FPS. Então, para resolver, assim que começar a chuva diminui a
resolução em transição (sem o player percebe) adicione um
efeito borrado de chuva pra disfarçar. Quando for estiando a
resolução sobe conforme a chuva for sumindo".

- **Escala gradual ligada à intensidade**: alvo
  `1 − 0,30 × intensidade` — chuva (0,65) ≈ **80%** da
  escolhida (720p → 1030×584; 520p → ~746×416), tempestade
  (1,0) = **70%**, que é o piso (720p → 896×504; 520p →
  650×368). Ajuste fino pelo tempo de quadro médio com
  histerese: pesado (>32 ms) desce até 5% a mais, leve
  (<23 ms, chuva não máxima) devolve até 4%. Nunca acima da
  escolhida; seco volta a exatamente a escolhida.
- **Transição imperceptível**: no máximo **4%/s descendo e
  3%/s subindo**, em passos de 8 linhas de altura (~1,5%),
  somado à transição de clima que já leva 18 s. A superfície
  de saída para a TV **não troca** no meio: só o render
  interno encolhe e o scaler/cópia estica como já fazia.
- **Vidro molhado**: gotas escorrendo na tela (halo macio +
  núcleo + brilho) e vinheta úmida fina nas bordas,
  proporcionais à intensidade, gravadas na lista do desenho
  dividido. Sem blur de tela cheia e sem textura; custo
  medido no host ≈ **0,22 ms** a 896×504 (tempestade). A
  chuva 3D continua com a densidade adaptativa de antes —
  a escala não corta gotas de novo.
- **HUD/menus**: o HUD escala com a resolução interna
  (tamanho relativo igual, só mais macio na chuva, disfarçado
  pelo vidro); **menu, mapa grande e lobby voltam a 100%**
  na hora para leitura e, ao fechar, a escala de gameplay
  retoma de onde estava. LOD/detalhe seguem a resolução
  **escolhida** (sem pop-in novo ao escalar).
- **Toggle**: Start → OPCOES → **RESOL. DINAMICA CHUVA**,
  ligado por padrão, escolha salva no config
  (`resol_dinamica_chuva=`). Desligado: resolução fixa e sem
  vidro molhado, idêntico à v0.7.2. No celular não tem efeito
  (APK 0.6.1 continua par, protocolo v7).
- **Contador** (segurar Back): já mostrava a resolução
  interna; agora acrescenta `CHUVA%` com a escala atual
  quando abaixo de 100%.

Verificação (PC, não é prova de console): suíte host completa
exit 0 com check novo `v073` (seco 100%, chuva 80,5%
1030×584, tempestade 896×504 no piso, 520p tempestade
650×368, passo máximo 0,00067/quadro, menu 100%, retorno ao
seco, toggle desligado idêntico, config padrão/roundtrip,
gotas e custo do vidro), imagens host seco/chuva/tempestade
conferidas e ThreadSanitizer limpo com cópia+desenho ligados.

### Roteiro de teste no Xbox

1. Contador ligado (segurar Back), 520p: anote FPS/R+B no
   seco; quando chover, veja a resolução interna descer
   devagar e o `CHUVA%` — tente perceber a transição.
2. Repita em 720p (menu, salva): seco vs chuva vs
   tempestade vs estiando, mesma rua.
3. Pause/mapa na chuva: texto tem que estar nítido (100%).
4. Desligue RESOL. DINAMICA CHUVA nas OPCOES na mesma chuva
   e compare FPS/R — é o antes/depois direto.
5. Se notar salto, borrão demais ou HUD ilegível, foto do
   contador dizendo a resolução e o CHUVA%.

## Novidades v0.7.2 — tudo ligado, padrão 520p KERNEL

Promoção do conjunto medido na build de teste (Arthur aprovou em
28/12/2026: "Promove tudo pra versão principal com KERNEL" e
"Deixe tudo ativo por padrão já em 720p", depois corrigido para
"Melhor manter 520p padrão e a opção de 720p no menu"):

- **Todos os 11 toggles de desempenho ligados por padrão** em
  Start → OPCOES: COPIA 2O NUCLEO, DESENHO 3O NUCLEO, VETOR 4PX,
  PERTO>LONGE, LIMPAR ZB DCBZ, GRAVAR RAPIDO, CENA RAPIDA, SPAN
  RAPIDO, COPIA DIRETA, DETALHE P/ RESOL. e LONGE BARATO.
- **Flags cell como padrão**: jogo e runtime compilados com
  `-mcpu=cell -mtune=cell -funroll-loops`.
- **Padrão 928×520 + saída KERNEL+ESCOLHIDA**: superfície na
  resolução escolhida e scaler do console esticando para a TV.
  **1280×720 continua como opção no menu** para imagem mais
  nítida — foi esse caminho que mediu **24 FPS R41+B11** em
  720p na build de teste. Selecionar 720p (ou KERNEL/NATIVA, ou
  qualquer toggle) salva na config na hora: fechar e reabrir o
  jogo volta na escolha, sem desfazer para o padrão 520p
  (coberto por check de config roundtrip no host). A saída
  NATIVA (1920×1080) mediu **19 FPS R36+B38** na mesma build:
  continua disponível, mas custa FPS. A KERNEL 640×480
  pixelada também segue no menu.
- **Config antiga**: resolução e saída salvas são respeitadas —
  quem salvou 720p ou NATIVA continua nelas. Os toggles são promovidos uma única vez
  na primeira abertura (marcador `padrao_v072=1` no config),
  porque config antiga gravava os EXP desligados como padrão
  automático, sem escolha do jogador; depois do marcador,
  desligar qualquer toggle fica salvo e é respeitado.
- Save e config normais (`cidade-livre-save.txt` /
  `cidade-livre-config.txt`); save da v0.7.1 carrega. Gameplay e
  cidade da v0.7.1 intactos, sem texturas, protocolo v7, APK
  v0.6.1 continua par. A build de teste e os arquivos `-teste`
  ficam intactos e descartáveis; a v0.7.1 é o rollback.

## Novidades v0.7.1 — cidade e modelos (etapa 3)

Só visual, **sem texturas** (cor sólida, como o Arthur pediu) e
sem mexer em gameplay/protocolo/save: protocolo LAN **v7
intacto**, APK v0.6.1 continua par, save da v0.7.0 carrega
igual. Todo detalhe novo respeita as distâncias de LOD que já
existiam (prédio/janela/vitrine/faixa/sombra e os toggles,
incl. DETALHE P/ RESOL.) p/ não voltar o pop-in corrigido na
v0.4.12: platibanda/antena no alcance do prédio, faixa/pilastra
no das janelas, marquise/letreiro/sacada só de perto, linha de
borda no alcance das faixas da rua.

### Bairros com cara própria
- **Fachada, telhado e vidro por distrito** (custo zero de
  triângulo): Centro quente neutro, Norte esverdeado, Porto Sul
  cinza-azulado com telhado escuro, Vila Oeste terrosa com
  telha, Leste Rico claro com vidro azul/reflexo, Ilhas
  areia/verde-água. Persiana clara em algumas janelas (de dia
  não é mais painel amarelo) e janela do LOD distante menor
  (menos painel gigante e menos fill, compensando o detalhe).
- **Prédio**: platibanda no topo, base escura do térreo, faixa
  separando o térreo, pilastra central em 1/3, **antena** com
  luz vermelha piscando à noite nos altos, **caixa d'água** nos
  baixos, marquise **listrada**, **letreiro vertical** na
  esquina, **sacada** (Centro/Leste) e **ar-condicionado**
  esparsos de perto. Casa ganhou chaminé e caminho de pedra.
- **Rua**: linha de borda separando asfalto da calçada, linha
  de parada antes da faixa, tampa de bueiro, junta do piso da
  calçada, base do poste, **banner do bairro** (Centro/Leste) e
  **semáforo** alternando nos cruzamentos; luz do poste branca
  no Porto/Leste e quente no resto.
- **Praça**: portal de entrada pelo sul, banners nos cantos,
  mesas de jogo com tabuleiro, fonte com anel de piso, canteiro
  de flores, bacia alta e jatos animados. Floreiras com flores,
  banco com braços e caçamba com faixa. **Píer**: juntas das
  tábuas, vigas de borda, amarras, caixas/barris, pneus
  pendurados, boia salva-vidas e lâmpada da ponta acesa à
  noite. **Palmeira** no Porto Sul/Ilhas, copa dupla e tom
  variado nas outras árvores.
- **Modelos**: NPC civil de bermuda/regata/saia, faixa na
  camisa, mochila, boné e óculos escuros (só de perto; o
  personagem do jogador não muda). Carro com vinco das portas,
  placa dianteira, antena barbatana e teto dois tons em parte
  dos civis (só de perto, como o resto do detalhe do carro).

### Custo medido (host, mesmas cenas antes/depois)

Cenas fixas determinísticas do teste host (`HOSTPERF v071`,
dia limpo, fx=0, saída escolhida; tris = triângulos
rasterizados/quadro, cmds = comandos gravados p/ o desenho
dividido, px = pixels tocados). Antes = v0.7.0, depois =
v0.7.1:

| Cena 520p | tris antes→depois | cmds | px |
|---|---|---|---|
| Centro | 2526→2671 (+6%) | 2538→2683 | +5% |
| Praça | 1282→1602 (+25%) | 1294→1614 | +5% |
| Píer | 937→1162 (+24%) | 937→1162 | +3% |
| Porto Sul | 1235→1391 (+13%) | 1235→1391 | +0% |
| Leste Rico | 1163→1268 (+9%) | 1169→1274 | −1% |
| Vila Oeste | 1606→1755 (+9%) | 1606→1755 | +2% |
| Norte | 1264→1486 (+18%) | 1264→1486 | +2% |
| Praça c/ NPC+carros | 6174→6571 (+6%) | 6182→6579 | +5% |

Em 720p o desenho é parecido (Centro 2448→2563 tris, Praça
1193→1489, Píer 928→1141, atores 6071→6451; px +3–6%).
Praça/píer sobem mais em % porque a cena era aberta e vazia —
em número absoluto continuam abaixo da cena do Centro. Tempo
de desenho no host: +1–13% por cena (ruído de medição de
±10% entre rodadas; Centro 520p praticamente igual). No Xbox
quem manda é o contador: comparar na mesma cena com as
referências da v0.6.2 (520p 20 FPS R47+B42, 720p 15 FPS
R61+B55) e com a v0.7.0. Se o R subir demais numa cena, os
primeiros cortes são os gates novos (platibanda, linha de
borda, detalhe da praça/píer) — sem tocar no LOD das janelas.

Verificação: suíte host exit 0 (incl. `HOSTCHECK v071` com as
8 cenas em 520p/720p e fotos antes/depois conferidas),
ThreadSanitizer limpo (0 races, desenho dividido ligado),
changelog no jogo atualizado.

## Novidades v0.7.0 — gameplay e missões (etapa 2)

Conteúdo jogável novo, tudo local (protocolo LAN **v7 intacto**,
APK v0.6.1 continua par; nenhum APK novo). Save antigo carrega
normal: linhas novas tolerantes (`territorio`, `contratos`,
`stats`, `roupa`); a campanha ativa continua exclusiva —
tomada de território e contrato não coexistem com campanha/
trabalho/corrida, e evento de rua é opcional e expira sozinho.

### Guerra de facções por território
- Cada um dos 6 bairros tem um **ponto de bandeira** (ícone de
  bandeira no minimapa/mapa, nome com o seu % atual) e 3 mastros
  que mudam da cor da facção para teal/dourado conforme o seu
  controle (0–100%, salvo).
- **RB na bandeira** (a pé ou de veículo devagar) inicia a
  tomada: segure o círculo de 16 m — progresso sobe dentro sem
  rival no círculo, pausa com rival dentro, decai fora; cada
  defensor derrubado dá +4%. Ondas de defensores da facção
  (mais e mais fortes conforme o controle dela), limite 210 s.
  Segurar D-pad baixo cancela; morrer falha.
- Vitória: **+$450–1200**, controle **+34%**, conflito do bairro
  cai e reputação sobe. Entrar no bairro mostra "SEU n%".
- Efeitos permanentes: **desconto de até −15%** nos preços do
  bairro conforme o controle; bairro **dominado (≥67%)** nunca
  fecha loja por guerra, rende **$70 a cada ~3 min** e tem
  menos rivais nas ruas. Guerra de facções num bairro seu
  (≥34%) faz a facção retomar 8%.

### Trabalhos novos (8 no total, Start → TRABALHOS)
- **EXPRESSO** (base $210): coleta + 3 entregas encadeadas,
  +55 s por entrega, bônus por tempo e +$50 sem bater.
- **SOCORRO** (base $180): buscar o ferido sentado, levar à
  porta do hospital e parar; batida piora o estado dele
  (bônus proporcional ao estado + tempo).
- **LEVAR CARRO** (base $190): dirigir o carro azul quebrado
  até a oficina mais próxima e parar na baia; bônus pela
  condição do carro + tempo. O carro fica na oficina.
- Nível 1–10, sequência e desbloqueio NV5 como os outros
  (SUV laranja, van branca, picape azul na garagem).

### Eventos aleatórios de rua
A cada ~1 min pode surgir um evento perto de você (marcador +
linha no HUD; some sozinho se ignorar):
- **Assalto**: elimine o ladrão e salve a vítima: **+$220**.
- **Carro fumacando**: **RB perto a pé apaga o fogo**: **+$180**
  e o carro volta a andar.
- **Pacote perdido**: **RB perto pega**: **+$150–320** e chance
  de munição da arma atual.

### Corrida
- **3º circuito "VOLTA DO PORTO"** (prêmios $700/$300/$150;
  cidade $500, norte $550), rotação entre os 3 a cada largada,
  recorde salvo por circuito e **posição ao vivo (1º/2º/3º)**
  no HUD durante a prova.

### Contratos pós-campanha (celular, D-pad cima)
Depois de fechar os 30 objetivos, o celular ganha
**CONTRATO n/6**: 6 missões sequenciais (contato, limpeza do
porto, entrega blindada, defesa da praça, caçada ao chefe,
a cidade é sua), recompensas **$800–3000**, progresso salvo.
Segurar D-pad baixo cancela; morrer falha sem perder o estágio.

### Personagem, oficina e estatísticas
- **Start → PERSONAGEM**: camisa (8 cores, $60), calça (6,
  $50) e boné (5, $40, incluindo sem boné). Esquerda/direita
  troca a prévia, peça sua veste na hora, **A compra/veste**;
  posse e roupa salvas. No online a roupa é local (o outro
  jogador vê o padrão).
- **Oficina**: pinturas de 12 para **18** com nome da cor;
  6 especiais (dourado, prata, neon azul/verde, rosa neon,
  uva) custam **$350** (normais $150, antes do desconto do
  bairro).
- **Start → ESTATISTICAS**: tempo jogado, dinheiro ganho,
  campanha/contratos, trabalhos, corridas, território,
  eliminações, mortes/prisões, pacotes e, por bairro,
  controle/reputação/conflito.

### Roteiro curto de teste no Xbox
1. Vá à bandeira do CENTRO (mapa grande, categoria trabalhos),
   **RB**, segure o círculo e derrube os defensores; confira
   bandeiras mudando de cor, "SEU 34%" ao reentrar no bairro e
   preço menor numa loja do centro.
2. Start → TRABALHOS: faça um EXPRESSO, um SOCORRO e um
   LEVAR CARRO até o fim (e cancele um segurando D-pad baixo).
3. Ande/dirija livre por ~1 min até surgir evento de rua;
   resolva um assalto, um carro fumacando (RB a pé) e um
   pacote (RB).
4. Corrida: largue 3 vezes p/ ver os 3 circuitos, confira a
   posição ao vivo e o recorde do VOLTA DO PORTO.
5. Com a campanha fechada: celular → CONTRATO, faça o 1 e o 2;
   cancele um segurando D-pad baixo e retome pelo celular.
6. Start → PERSONAGEM: compre uma camisa e um boné, saia e
   veja o personagem; Start → ESTATISTICAS confira os números;
   oficina: pinte com uma cor especial ($350).
7. Feche e reabra o jogo: território, contratos, roupa e
   estatísticas têm que continuar salvos. Online com o APK
   v0.6.1 tem que conectar igual (protocolo v7).

## Novidades v0.6.5 — desempenho (etapa 1)

Arthur decidiu fazer as etapas nesta ordem: desempenho,
gameplay/missões, cidade/modelos. A v0.6.5 ataca só desempenho,
sem depender da medição da v0.6.4 (que segue não testada no
console, igual à v0.6.3). Seis opções novas em **Start →
OPCOES** (menu agora tem 13 linhas e rola; as da v0.6.4
continuam), escolha salva no config. Nenhuma thread nova:
principal + cópia + desenho + áudio, como antes.

**Ligadas por padrão — imagem idêntica no host (diff 0 de
pixels e de profundidade, cena de chuva 520p, dividido e
direto):**

- **GRAVAR RAPIDO**: no desenho dividido, cada metade varria a
  lista inteira de primitivas (~11 mil) e pagava bbox/clamp até
  nas que caíam fora da sua faixa. Agora o triângulo gravado
  guarda a faixa de linhas e o replay pula direto o que está
  fora; o custo p/ repartir as faixas vira conta inteira (sem
  divisão float por primitiva). No host, os triângulos que
  chegam ao raster caíram de 2482 p/ 1285 na cena seca (a outra
  metade não é mais visitada à toa), mesmos pixels.
- **CENA RAPIDA**: projeção e trigonometria compartilhadas —
  quad projeta 4 cantos (não 6), caixa projeta 8 cantos uma vez
  (não por face), veículo calcula sin/cos do yaw/pitch/roll uma
  vez por peça (não 12×), pedestre uma vez por personagem.
  Fora do frustum, volta o caminho antigo com clip completo.
- **SPAN RAPIDO**: span sem conversão int→float por pixel
  (contador float exato) e retângulo opaco escrito em pares de
  64 bits.

**Desligadas por padrão (EXP) — p/ medir uma de cada vez:**

- **COPIA DIRETA**: a cópia p/ TV na saída NATIVA 1920×1080 lia
  um plano de ~8 MB por quadro (um offset por pixel de destino)
  além de escrever ~8 MB na tela — ajuda a explicar o B42 e a
  briga por memória com o desenho. A direta decodifica o tile
  na hora com mapas x/y pequenos. Imagem idêntica no host
  (1080p e kernel 640×480, diff 0), mas no PC ela é mais lenta
  que o plano (2,4→3,3 ms): no Xenon, quem decide é o B e o FPS.
- **DETALHE P/ RESOL.**: achado da leitura do código — na saída
  NATIVA, o jogo desenhava com distâncias de detalhe de tela
  grande (fog 185 m, prédios/props/janelas longe) mesmo
  renderizando a 520p/720p; só a SAIDA ESCOLHIDA usava o
  detalhe da resolução. Ligando, a NATIVA usa o mesmo LOD da
  resolução de render (fog 150 m etc.). **Muda o longe**:
  pop-in/fog mais cedo. No host: comandos 5829→5366, prédios
  desenhados 195→144 na cena do check. É o maior lever
  provável de R — e o único que mexe na imagem, por isso EXP.
- **LONGE BARATO**: NPC civil/rival/corrupto a mais de 55 m e
  trânsito a mais de 70 m atualizam na metade do ritmo (dt
  dobrado; movimento médio igual, reação longe pode atrasar 1
  substep). Polícia, aliado, missão e campanha ficam no ritmo
  cheio. O stagger de muito longe (>95–130 m) já existia; isto
  fecha a faixa do meio.

Avaliado e **não** mexido: LOD adaptativo por FPS já existia
(nível 0–3 por EMA de trabalho, com histerese/cooldown — nas
referências R47/B42 ele já está no máximo, então não empilhou
outro sistema); alocações/printf no caminho quente não existem
em quantidade relevante; culling por objeto já era por
distância/frustum na travessia.

Bench do host (PC, não é promessa p/ o Xenon): cena de chuva
520p com os três ligados 4,71→3,75 ms/quadro; 720p 5,58→5,11.
Suíte host exit 0; ThreadSanitizer limpo (0 races) com desenho
dividido na suíte inteira e com cópia+direta nos 420 quadros
roteirizados.

### Como medir (mesma cena, contador segurando Back, 520p e 720p)

Referências: v0.6.2 cópia ligada **520p 20 FPS R47+B42**,
**720p 15 FPS R61+B55**. A v0.6.5 com padrões já junta desenho
dividido (v0.6.3) + os três novos ligados.

1. **Padrões** (EXP desligados) em 520p e 720p → compara com
   as referências. Foto do contador.
2. Desliga **só GRAVAR RAPIDO** → anota; religa. Repete com
   **CENA RAPIDA** e **SPAN RAPIDO** (isola o que cada um dá;
   imagem não pode mudar — se mudar, foto).
3. Liga **só COPIA DIRETA** → olha principalmente o **B** e o
   FPS. Desliga.
4. Liga **só DETALHE P/ RESOL.** → R/FPS e se o pop-in/fog
   incomoda dirigindo. Desliga.
5. Liga **só LONGE BARATO** → R/FPS e comportamento longe.
   Desliga.
6. Só então combina os vencedores (inclusive VETOR/PERTO>LONGE/
   DCBZ da v0.6.4, se quiser, um de cada vez). Estabilidade:
   dirigir, entrar/sair do carro, pausa/opções, Guide,
   online/LAN. Rachou/travou: foto e desliga o último toggle.

Protocolo v7 igual; APK 0.6.1 continua par. Rollbacks
v0.6.4/v0.6.3 intactos.

## Novidades v0.6.4 — opções restantes (2, 4, 5, 6), desligadas p/ medir

Arthur pediu as outras opções da proposta externa logo após a
v0.6.3. Todas em **Start → OPCOES** (menu compacto, 1 linha cada),
**desligadas por padrão**, escolha salva no config, p/ medir uma
de cada vez na mesma cena:

- **VETOR 4PX** (opção 2): pinta 4 pixels por vez com VMX/AltiVec
  (`lvx/vcmpgtfp/vsel/stvx` conferidos no assembly; VMX128 de
  verdade o compilador não gera). Só spans opacos, com cabeça/
  cauda escalares p/ alinhamento; alpha continua escalar. Imagem
  idêntica no host (diff 0). No PC a emulação escalar é mais
  lenta, como esperado — só o Xenon diz.
- **PERTO>LONGE** (opção 4): ordena triângulos opacos do perto
  p/ longe **dentro de trechos contíguos** (counting sort estável);
  transparência/labels/retângulos são barreiras e não mudam de
  lugar (ordenar global mudava 6343 px no host: sombra/vidro).
  Imagem idêntica no host (diff 0). Ganho esperado modesto:
  overdraw é baixo e o custo da ordenação é serial.
- **LIMPAR ZB DCBZ** (opção 6): zera o buffer de profundidade com
  `dcbzl`, que monta p/ a mesma palavra do `dcbz128` (doc da
  toolchain: zera linha de 128 bytes, exige alinhamento de 128;
  a linha do zb começa alinhada). Só blocos inteiros de 128 bytes
  dentro da linha, resto com memset. Imagem idêntica no host.
- **Flags cell** (opção 5): variante separada
  `cidade-livre-v0.6.4-cell-xbox.zip`, mesmo código com
  `-mcpu=cell -mtune=cell -funroll-loops`. A da v0.6.2 não foi
  medida ainda, então **não virou padrão**; é só p/ comparar.

### Como medir (mesma cena, contador segurando Back, 520p e 720p)

Referências: v0.6.2 cópia ligada **520p 20 FPS R47+B42**,
**720p 15 FPS R61+B55**; v0.6.3 desenho ligado é a nova base.

1. v0.6.4 tudo EXP desligado → deve repetir a v0.6.3.
2. Liga **só VETOR 4PX** → anota FPS/R. Desliga.
3. Liga **só PERTO>LONGE** → anota. Desliga.
4. Liga **só LIMPAR ZB DCBZ** → anota. Desliga.
5. v0.6.4-cell, tudo EXP desligado → diferença p/ o passo 1 são
   só as flags.
6. O que ganhar fica ligado (salva); o que perder ou rachar/
   travar, desliga. Foto do contador em cada passo ajuda.

Protocolo v7 igual; APK 0.6.1 continua par. Rollbacks v0.6.3/v0.6.2.

## Novidades v0.6.3 — desenho no 3º núcleo + cópia ligada por padrão

Arthur confirmou a cópia no console (720p **9→15 FPS** R61+B55,
520p **20 FPS** R47+B42, dirigir normal) e pediu as duas coisas:

- **COPIA 2O NUCLEO ligada por padrão** e a escolha salva no config
  (`copia_2o_nucleo=`; config antigo sem a chave = ligada). Desligar
  em Start → OPCOES persiste. Se a thread não responder, continua
  síncrono sem travar.
- **DESENHO 3O NUCLEO** (Start → OPCOES, **ligado por padrão**, salvo
  em `desenho_3o_nucleo=`): a cena é percorrida só no núcleo
  principal, mas as primitivas (triângulos, retângulos, textos/
  labels, linhas, chuva) são gravadas numa lista na ordem exata e
  reproduzidas em **duas faixas horizontais disjuntas** — principal
  em cima, thread no 3º núcleo (hardware thread 5; cópia na 2,
  áudio na 4) embaixo. O corte é automático pelo custo estimado
  p/ equilibrar os núcleos. Como a ordem dentro de cada faixa é a
  mesma e as faixas não se tocam, a imagem é **idêntica bit a bit**
  (fb e profundidade conferidos no host, diff 0, com chuva/labels/
  tracer). Fallback: thread não cria = desenho direto; lista cheia
  no meio do quadro = reproduz num núcleo só e continua; worker
  lento demais = desliga p/ os próximos quadros. HUD/menus depois,
  no principal. Protocolo v7 igual; APK 0.6.1 continua par.

### Como medir (mesma cena, contador segurando Back, 520p e 720p)

Referência v0.6.2 cópia ligada: **520p 20 FPS R47+B42**,
**720p 15 FPS R61+B55**.

1. v0.6.3, DESENHO **desligado** (cópia ligada) → deve repetir a
   referência.
2. v0.6.3, DESENHO **ligado** → diferença é o desenho dividido
   (o **R** deve cair; o B continua escondido pela cópia).
3. Estabilidade 10 min com os dois ligados: dirigir, entrar/sair
   de carro, pausa, Guide, sair pelo menu, online/LAN se der.
4. Se travar ou a imagem **rachar no meio** (faixa horizontal
   errada), foto da tela + contador, e desligue o DESENHO nas
   OPCOES (a escolha salva). Rollback: v0.6.2.

## Novidades v0.6.2 — cópia em outro núcleo (experimental) + desenho

Avaliação de proposta externa ("v3.25"): a imagem na resolução
escolhida até 1280×720 com o scaler do console esticando p/ a TV
**já existia** desde a v0.4.2/v0.4.9 (superfície forçada = resolução
do menu, scaler de hardware sem CPU). O que entrou de novo:

- **Start → OPCOES → COPIA 2O NUCLEO (EXP)**: desligada por padrão,
  só nesta sessão (reabrir volta desligada, não salva no config).
  Ligada, a cópia/conversão p/ a TV (o **B** do contador) roda em
  outro núcleo enquanto o próximo quadro é desenhado, com dois
  framebuffers e fila de 1 quadro. Custo: **1 quadro a mais de
  atraso no controle**. Se a thread não responder no handshake, o
  jogo continua no modo normal. Ganho máximo teórico = esconder o
  B (ex.: 520p R39+B9 → teto perto de R39), menos a contenção de
  memória entre núcleos; só o console confirma.
- **Desenho sem conversão float/int por linha**: as arestas do
  triângulo agora andam em ponto fixo 16.16 (conversão 1× por
  triângulo, não por linha) e a profundidade anda incremental.
  Imagem igual; spans/pixels idênticos no teste do PC.
- **Variante `cidade-livre-v0.6.2-cell-xbox.zip`** (separada, mesmo
  código): compilada com `-mcpu=cell -mtune=cell -funroll-loops`.
  Auditoria do código gerado: nenhum mnemônico novo vs. a normal,
  objeto maior pelo unroll. É só p/ comparar o contador; a normal
  é a oficial.

### Como medir uma coisa de cada vez (contador R/B, segurar Back)

Mesma cena, mesmo lugar, parado ou dirigindo o mesmo trecho, anote
FPS e R+B em cada passo:

1. **v0.6.1** (referência antiga), 520p e 720p.
2. **v0.6.2 normal, COPIA desligada** → diferença p/ a v0.6.1 é o
   desenho em ponto fixo (mexe no **R**).
3. **v0.6.2 normal, COPIA ligada** (mesma sessão, sem reabrir) →
   diferença é a cópia em outro núcleo (o **B** sai do caminho; o
   FPS sobe no máximo até o teto do R). Sinta também o atraso.
4. **v0.6.2-cell, COPIA desligada** → diferença p/ o passo 2 são
   só as flags cell/unroll.
5. Estabilidade: 10 min com a COPIA ligada (dirigir, entrar/sair
   de carro, pausa, Guide, sair do jogo pelo menu).

Não entraram nesta versão, com motivo: pintar 4 px com VMX128
(o compilador gera VMX/AltiVec comum, não VMX128; spans desalinhados
+ fog/alpha = trabalho médio e risco sem ganho provado), dividir o
desenho entre núcleos (o desenho usa estado global em todo lugar;
só depois que a thread da cópia provar no console), ordenar
quarteirões perto→longe (ganho modesto, risco visual com vidro/
transparência), `dcbz128` no buffer de profundidade (o assembler
da toolchain não conhece a instrução e a codificação não foi
confirmada; ganho de poucos %). Protocolo v7 igual; APK não muda.

## Novidades v0.6.1 — carro do convidado não some mais no host

Correção do bug reportado pelo Arthur no teste real (host no
celular, Xbox convidado, online sem abrir portas): ao descer do
carro, ele **sumia na tela do host**. Causa: ao entrar, o host
apagava a cópia dele e o carro só existia no estado do convidado;
ao descer, nada devolvia o carro ao mundo do host. Agora o host
reserva o slot enquanto o convidado dirige e **reativa o carro
estacionado onde ele desceu** (ou cria a cópia, se era carro local
do convidado), sincronizando para todos sem duplicar. Reentrar e
sair várias vezes, pular em movimento e sair da sala dirigindo
também deixam o carro no mundo. **Protocolo v7 sem mudança**:
v0.6.0 e v0.6.1 jogam juntas, mas atualizem os dois lados (XEX +
APK) para a correção valer nos dois sentidos.

## Novidades v0.6.0 — online de volta (sem portas / LAN / normal)

O online voltou, agora sobre a sincronização atual: **até 8
jogadores**, host autoritativo (NPCs, trânsito, clima, banco),
entrada/saída no meio da partida, campanha/trabalhos locais.
Menu inicial: **JOGAR SOZINHO / LAN (MESMO WI-FI) / ONLINE SEM
ABRIR PORTAS / ONLINE NORMAL / MUDANÇAS**. Todos na **v0.6.1**.

### 1) Online sem abrir portas (recomendado testar primeiro)

- **Hole punch**: host escolhe **CRIAR SALA (HOLE PUNCH)**. A tela
  mostra **IP público:porta + código** (detectado via STUN) e o
  tipo de NAT. O amigo escolhe **ENTRAR (IP DO HOST)**, digita
  esse IP:porta + código; a tela dele mostra o **IP público dele**.
  Ele passa esse IP ao host, que aperta **X na sala** e digita o
  IP:porta do amigo. Os dois lados furam o NAT um para o outro —
  ninguém configura roteador. Funciona melhor com NAT cone; com
  NAT simétrico/CGNAT pode falhar (a tela avisa o palpite de NAT).
- **Relay**: se o hole punch falhar, um **PC ligado** roda o relay
  da pasta `relay/` do pacote (`CidadeLivre-Relay.exe` no Windows
  ou `python3 cidade-livre-relay.py`). Host: **CRIAR VIA RELAY**;
  amigos: **ENTRAR VIA RELAY**; todos digitam o **IP do PC do
  relay** (porta `00000` = 27961) + **mesmo código**. O PC precisa
  ficar ligado com o relay aberto durante o jogo, e ser alcançável
  (IP público ou UDP 27961 aberta no roteador dele). **Não temos
  servidor público nosso** — o relay é de vocês.

### 2) LAN (mesmo Wi-Fi)

Como antes: **CRIAR SALA LAN** / **ENTRAR NA SALA LAN**, descoberta
automática, até 8, sem código.

### 3) Online normal (direto)

Host: **CRIAR SALA (UPNP + IP)** — o jogo tenta abrir **UDP 27960**
no roteador (UPnP, NAT-PMP e PCP) e mostra **IP público:porta +
código**. Amigo: **ENTRAR (IP:PORTA+CODIGO)**. Se o roteador não
responder (o do Arthur é mudo para UPnP), abra manualmente no
roteador: **UDP 27960 → IP local do Xbox** (a tela mostra o IP
local). NAT cone sem CGNAT: com a porta aberta, entra direto.

### Diagnóstico e roteiro de teste (duas redes reais)

A tela da sala mostra IP local/público, NAT, etapa do UPnP,
socket, TX/RX e último erro. Ordem sugerida: **1)** sem portas
(hole punch) com um amigo em outra rede — foto das duas telas se
não conectar (IP público, NAT, TX/RX dos dois lados); **2)** se
falhar, relay num PC ligado; **3)** normal com porta aberta
manual. Online entre redes reais **nunca foi confirmado** ainda —
é exatamente esse teste que falta. Código errado é rejeitado;
sala cheia (8/8) também.

## Novidades v0.5.0 — campanha de 30 objetivos

- **Campanha**: depois da história do farol (e
  disponível desde o início p/ testar), **30
  objetivos em sequência**, um aparecendo após
  completar o anterior. Progresso **salvo**,
  marcador no mapa/minimapa, linha discreta no
  HUD (número, nome, distância, contador/tempo)
  e **recompensa em dinheiro** em cada objetivo
  (reputação do bairro também sobe; a cada 5,
  vida/colete recuperam um pouco). Save antigo
  começa a campanha do início **sem apagar**
  progresso; LAN continua **protocolo v7**.
- **Como começa / exclusividade**: o próximo
  objetivo fica marcado com contato no ponto;
  **RB no marcador inicia a tentativa**. Objetivo
  ativo é **exclusivo**: nenhum trabalho, corrida,
  história ou assalto ao banco começa até ele
  terminar ou ser cancelado, e **todos os outros
  ícones somem do mapa/minimapa** e os marcadores
  de missão somem do mundo — só ficam o objetivo
  atual, os alvos dele e seu marcador pessoal.
  Ao completar/cancelar, ícones e marcadores
  voltam. Se um trabalho/corrida já estiver
  ativo, o RB recusa e explica.
- **Cancelar**: **segurar D-pad baixo** (~1 s)
  durante a tentativa, igual aos trabalhos.
  Cancelar não dá recompensa nem avança o
  estágio; o marcador volta ao ponto inicial.
- **Falha/retry**: **morrer ou ser preso durante
  o objetivo falha a tentativa**: você acorda
  **em casa** (com kit básico pistola+sub p/ não
  ficar desarmado), o estágio **não avança** e o
  objetivo continua marcado — é só voltar ao
  ponto e apertar RB p/ tentar de novo. Tempo
  esgotado, NPC defendido morto, veículo da
  missão destruído e ser visto no stealth também
  falham e resetam no ponto inicial. Sair do jogo
  no meio reinicia a tentativa daquele objetivo.
- **Setas e marcador pessoal**: seta discreta na
  tela e na borda do minimapa apontam p/ o
  objetivo atual com distância (**amarela** =
  objetivo, **vermelha** = alvo, **roxa** = seu
  marcador). No **mapa grande (Back)**, mova o
  cursor e aperte **X** p/ colocar seu marcador;
  **X de novo perto dele remove**. Ele aparece
  no minimapa/mapa grande, tem pilar roxo no
  mundo, seta/distância e **fica salvo**.
- **Perseguição/caçada**: o inimigo alvo aparece
  no mapa/minimapa com **ícone de alvo vermelho**
  (todos os alvos da caçada, não só o mais
  perto) e com seta — vale p/ trabalhos e p/
  objetivos equivalentes da campanha. Alvos da
  campanha também têm losango vermelho sobre a
  cabeça no mundo.
- **Jeep armado**: modelo aberto com gaiola,
  estepe e **metralhadora montada** (segurar
  **RB** dirigindo atira na direção da câmera).
  **Difícil de achar**: poucos escondidos pela
  cidade (estacionamentos/cantos), com reposição
  longe de você. Quando a **guerra de bairro**
  esquenta (evento guerra/conflito alto) ou na
  **campanha avançada**, **jeeps inimigos**
  atacam circulando e atirando com a montada.
  Jeep/blindado entram na garagem, oficina e
  entrega pelo celular como os outros veículos.
- **Blindado**: veículo pesado de HP alto; tiro
  comum quase não passa (dano ao motorista bem
  menor que em carro comum), explosão ainda
  machuca. Objetivo 24 é segurar um foco rival
  dentro dele sem sair.
- **Stealth (objetivo 20)**: seguir um NPC sem
  ser visto até ele encontrar a pessoa que deve
  ser assassinada. Detecção por **distância +
  cone de visão + linha de visão**, com medidor
  "VISTO %" no HUD: abaixado/em cobertura/telhado
  ajuda, carro atrapalha. Medidor cheio = visto,
  tentativa falha e reseta. Perder o rastro por
  muito tempo também falha. Depois do encontro,
  o marcador muda p/ o alvo.
- **Final e destroços**: plantar 3 cargas ao
  redor do **prédio da gangue rival** (objetivo
  29), fugir p/ longe e **detonar com RB**
  (objetivo 30). O prédio cai e os **destroços
  ficam permanentes** no local pelo resto do
  jogo, **salvos** — paredes baixas quebradas,
  lajes inclinadas, entulho e placa "DESTROCOS".
- **Dificuldade**: crescente, com teto de
  inimigos simultâneos nas ondas (FPS). Ondas
  avançadas têm **sniper** (tiro longo, lento e
  forte, de telhado/longe) e **RPG** (foguete de
  verdade) além de sub/escopeta. Loot de
  munição, cover (LB) e celular/aliados são suas
  ferramentas.

### Os 30 objetivos, em ordem

1. **Contato no Centro** — falar com o contato (RB).
2. **Item roubado** — roubar o pendrive de um NPC na Vila Oeste (RB perto dele), fugir dos guardas e devolver a outro NPC no Centro.
3. **Defender o informante** — proteger o NPC na praça contra 2 ondas da gangue rival.
4. **Entrega cronometrada** — pegar pacote no pier sul e entregar no posto leste antes do tempo.
5. **Primeira arena** — 3 ondas no estacionamento leste, carros como cobertura.
6. **Resgate no Oeste** — eliminar guardas, libertar o NPC e escoltá-lo até sua casa.
7. **Carga do porto** — pegar carga no pier e levar de barco à doca da Ilha da Vila.
8. **Telhados da cidade** — alcançar 3 telhados marcados (escada de incêndio/tirolesa/planador).
9. **Perseguição rival** — perseguir o carro vermelho e parar/destruir ele.
10. **Escolta da van** — proteger a van do Centro ao Porto Sul contra emboscadas.
11. **Subsolo hostil** — entrar no esgoto, eliminar os 4 rivais do subsolo e sair do outro lado.
12. **Overwatch de sniper** — do telhado marcado, proteger o informante na praça com a sniper.
13. **Checkpoints urbanos** — passar por 5 checkpoints dentro do tempo.
14. **Ilha do Contrabando** — ir de barco, pegar o item guardado e voltar ao pier sul.
15. **Arena de cobertura** — ondas de escopeta/sub no estacionamento oeste; cover e loot.
16. **Destruir veículos rivais** — destruir os 4 veículos vermelhos da gangue.
17. **Segurar a praça** — chamar aliado pelo celular (se não tiver) e segurar 3 ondas.
18. **Voo de helicóptero** — passar por 4 pontos aéreos e pousar no heliponto.
19. **Fuga do banco** — assaltar na porta do banco (RB) e despistar a polícia até zerar as estrelas.
20. **Seguir sem ser visto** — seguir o NPC até o encontro e assassinar a pessoa que ele encontrar.
21. **Jeep armado escondido** — achar o jeep no canto noroeste e levar p/ sua garagem (fica seu).
22. **Ninhos de sniper** — snipers em telhados + rivais no chão, 2 ondas.
23. **Jeeps inimigos** — defender o informante contra ondas com jeeps armados.
24. **Blindado no foco** — entrar no blindado e segurar o foco rival por 45 s sem sair dele.
25. **Ilhas com RPG** — limpar 2 ondas na Ilha do Contrabando com RPG e sniper.
26. **Comboio aliado** — escoltar 2 veículos aliados ao Porto Sul sob emboscada e jeep inimigo.
27. **Guerra total** — 4 ondas com sub, escopeta, sniper, RPG e jeep.
28. **Roubar explosivos** — pegar o caminhão de explosivos no porto e levar p/ perto do prédio rival.
29. **Plantar as cargas** — limpar os guardas e plantar 3 cargas ao redor do prédio rival.
30. **Detonar o prédio** — fugir p/ 85 m+ e detonar com RB; destroços permanentes.

## Novidades v0.4.15

- **Cover do jogador (toque LB)**: perto de muro
  baixo, carro, caixa/lixeira, plantador, banco ou
  parapeito, **toque rápido no LB** encosta e abaixa
  protegido (dica "TOQUE LB: COBERTURA" no HUD).
  Analógico anda ao longo da cobertura; **LT levanta
  e mira por cima** (RT atira), **soltar o LT abaixa
  de novo**. Toque LB de novo, pular ou correr para
  longe sai. Proteção real: tiro inimigo bate na
  cobertura quando você está abaixado atrás dela —
  tiro não atravessa mais carro nem plantador/banco.
- **LB toque x segurar**: **segurar LB continua a
  roda de armas** como sempre (abre após ~0,22 s;
  analógico direito escolhe, soltar equipa; solo o
  tempo desacelera só com a roda aberta). Toque
  rápido é só cobertura.
- **IA de cobertura inimiga**: ao tomar tiro ou
  entrar em combate, rivais/polícia procuram parede
  de prédio (encostam e espiam pela lateral) ou
  carro/muro baixo (abaixam atrás), alternando
  esconder e levantar para atirar em rajada. Se você
  flanquear e a cobertura ficar exposta, eles trocam
  de lugar ou avançam — ninguém fica escondido para
  sempre nem invencível. Vale na cidade e nas ilhas.
- **Loot de munição**: inimigo armado morto (rival,
  polícia, corrupto, guarda do banco, rival do
  subsolo e das ilhas) deixa uma **caixa de munição**
  verde/dourada no chão por 45 s. Passar por cima
  coleta a munição da arma dele (pistola +12, sub
  +30); se você não tem essa arma, converte para a
  arma atual. Mensagem "+N MUNICAO". Na LAN o loot é
  local (cada jogador coleta o seu); protocolo v7 e
  save inalterados.
- **Luneta da sniper limpa**: mirando com a sniper o
  corpo/arma do jogador não desenha mais dentro do
  círculo da luneta (tampava a visão no vídeo).
- **Celular (D-pad ↑ a pé)**: longe de pedestre,
  D-pad cima abre o menu do celular (perto de
  pedestre continua recrutando aliado por $100, e
  no veículo perto da corrida continua largando).
  Serviços pagos, eles vêm até você: **chamar
  aliado $250** (mais caro que pessoalmente porque
  ele vem ao seu encontro e passa a seguir/ajudar),
  **entregar veículo da garagem $150** (chega perto
  de você em ~6 s), **aliado traz munição $120**
  (entregador chega e entrega pacote da arma atual
  + pistola/sub). Sem dinheiro/garagem vazia/gangue
  cheia/sem aliado disponível: mensagem clara, sem
  cobrança. Cima/baixo escolhe, A liga, B fecha.
- **Porto sem arbitragem**: cada carga guarda porto
  de origem e preço pago (save compatível; carga de
  save antigo vende pela metade). Vender **no mesmo
  porto** é recompra a 60% do pago (prejuízo, nunca
  lucro); porto **perto** (<160 m) também não dá
  lucro; lucro cheio só em porto **distante**, com
  bônus de 25% bem longe (>260 m). Prompt do porto
  mostra o preço aqui e avisa do prejuízo; mensagem
  de venda mostra lucro/prejuízo.

## Novidades v0.4.14

- **Rivais das ilhas invencíveis — corrigido**: o NPC
  era desenhado na altura da ilha (até 4,6 m), mas a
  cápsula de tiro ficava em y≈0, então o tiro passava
  por baixo dele. Agora cápsula, origem do tiro do NPC
  e sombra usam a altura da ilha; rival de ilha toma
  dano e morre como o da cidade.
- **Mensagem ao chegar no objetivo**: ao entrar no
  raio do marcador (trabalhos, história do farol,
  checkpoint da corrida, porto de carga), aparece uma
  vez o que fazer ali — ex.: "OBJETIVO: PEGUE O
  PACOTE", "RB ENTREGA O REMEDIO AO VIGIA",
  "ELIMINE OS RIVAIS MARCADOS". Prompt da história
  também ficou específico por etapa. Sem spam por
  frame; HUD continua minimalista.

## Novidades v0.4.13

- **Fim do "SEM VAGA"**: ao entrar num carro
  estacionado com o pool de veículos cheio, o jogo
  recicla o veículo de trânsito ativo mais distante
  do jogador para liberar a vaga, em vez de recusar.
  Nunca recicla o carro do jogador, garagem, corrida,
  trabalho, réplica LAN nem viatura em perseguição.
  A mensagem só aparece (agora "ESSE CARRO NAO SAI
  AGORA. TENTE OUTRO.") se não houver nada reciclável.

## Novidades v0.4.12

Resposta ao feedback de áudio do tester na v0.4.11:

- **HUD agrupado**: minimapa no topo-direita e, logo
  abaixo, estrelas de procurado grandes (5 vagas), barra
  de vida grossa com número (verde/amarela/vermelha,
  pulsa com vida baixa), colete, dinheiro e arma/munição
  na mesma coluna. Relógio/bairro descem para baixo do
  conjunto. Velocidade/combustível/nitro seguem no
  canto inferior direito.
- **Dano visível**: flash vermelho em gradiente nas
  bordas (mais forte conforme o dano), arco vermelho
  indicando a direção de onde veio o tiro/golpe e
  vinheta pulsante com vida ≤ 30. Tracers duram mais
  (0,16 s) para o tiro ser legível em FPS baixo.
- **Dano "do nada" auditado**: os tiros inimigos já
  tinham alcance/linha de visão (38 m a pé, 55 m heli/
  patrulha), mas não registravam causa nem direção e o
  tracer sumia em 1 frame — parecia dano sem fonte.
  Agora toda fonte (tiro, melee, atropelamento,
  explosão, tubarão, patrulha, subsolo, banco) registra
  causa + direção no HUD.
- **NPCs olham para onde andam**: armado em movimento
  não encara mais o jogador andando de costas/de lado;
  só encara parado ou no instante do tiro/golpe.
- **Câmera mais perto e baixa**: a pé 9,5→7,8 m, carro
  13,5→11,5 m (ônibus/barco/heli também aproximam).
- **Menos pop-in**: os cortes de detalhe do modo 720p
  faziam janelas sumirem a ~20 m. Janelas, árvores,
  faixas, prédios, props e detalhe dos carros agora
  ficam bem mais longe; quem cede sob carga continua
  sendo partícula/sombra/fog.
- **Direção mais leve**: volante responde mais rápido e
  com mais ângulo em baixa/média velocidade (curva na
  cidade sem brigar), endurecendo só em alta; drift da
  v0.4.10 mantido.
- **Trânsito plausível**: teto de cruzeiro ~41 km/h
  (moto NPC ~36 km/h; antes a moto andava a ~52 km/h).
- **Personagem mais articulado**: balanço de
  quadril/ombros/cabeça na passada, joelho e cotovelo
  dobrando mais, inclinação maior ao correr — sem
  custo novo longe (mesmos segmentos, LOD igual).

## Novidades v0.4.11

- **Modelos dos carros refeitos**: silhuetas facetadas com
  capô e para-brisa inclinados, para-choques, colunas da
  cabine, saias laterais, arcos de roda, moldura de
  farol/lanterna, grade com filetes e rodas octogonais
  com calota e raios. Detalhes por modelo: estepe e
  quebra-mato no SUV, santo-antônio e frisos de caçamba
  na picape, xadrez no táxi, quebra-mato e holofote na
  viatura, faixa branca e rabo de peixe cromado no
  clássico, tomadas de ar e difusor no esportivo,
  escapamento vertical e faixa do baú no caminhão,
  colunas de janela e letreiro âmbar no ônibus, tanque,
  garfo e escape cromado na moto.
- **LOD por distância** para não pesar: detalhe completo
  só até ~48 m (ou no seu carro), silhueta inclinada até
  ~95 m e, longe disso, o mesmo modelo simples de antes.
  Drift, física, resolução e áudio iguais à v0.4.10.

## Novidades v0.4.10

- **Drift de verdade**: o carro não cola mais na pista.
  A velocidade é decomposta em frente/lateral e só a
  lateral é apagada pelos pneus; virando forte em
  velocidade ele perde aderência e derrapa (com fumaça),
  freio de mão (A) solta a traseira e contra-esterçar
  recupera. Chuva escorrega ainda mais.

## Capa (Aurora / Freestyle)

A pasta `art/` traz a capa oficial: `.asset` prontos do
Aurora (GC/BK/GL do Title ID 434C5631) e PNGs. Passo a
passo em `art/LEIA-ME-CAPA.md`.

## Novidades v0.4.9 — 520p, física e pausa silenciosa

- **Esgoto fora do caminho:** as duas entradas saíram do meio
  do cruzamento para calçadas de esquina. O esgoto continua
  no jogo, RB entra igual.
- **Resolução mínima 520p:** menu Start → OPCOES →
  RESOLUCAO agora vai de **928×520 (520p, mínima)** até
  **1280×720 (720p)**, que continua disponível. Com a saída
  "ESCOLHIDA 520P-720P", a superfície acompanha a resolução
  escolhida (vale ao reabrir); 520p tem ~48% menos pixels
  que 720p, caminho para os 25 FPS. Evite NATIVA TV: na foto
  da v0.4.7 ela custou B35 em 1920×1080.
- **Física dos carros:** direção mais difícil conforme o
  modelo (ônibus/caminhão/van bem pesados; esportivo e moto
  ágeis) e a velocidade (volante endurece, teto de curva em
  alta, mais deriva). Freio de mão continua soltando a
  traseira para drift.
- **Pausa silenciosa:** pausar (ou abrir mapa/menu) corta
  motor, sirene e qualquer som em andamento; ao voltar, o
  som retoma do jogo, sem sobra irritante.

## Novidades v0.4.8 — meta 25 FPS em 720p

- Arthur pediu tentar chegar a **25 FPS** mantendo o 720p
  (v0.4.3 marcou 19). Sem baixar resolução:
  - LOD 720p mais curto (janelas/árvores/faixas/prédios),
    janelas simplificam mais cedo, personagens e trânsito
    com menos detalhe/quantidade ao longe;
  - fog fecha em 150 m no 720p (era 185 m);
  - chão/água/meio-fio/becos desenhados mais perto;
  - blit com cache de cor convertida.
- No host a cena pesada caiu de ~2,06 para ~1,87 ms.
  **25 FPS não é promessa**: quem confirma é o contador no
  Xbox, mesmo trecho segurando Back, com FPS e R+B. Se o R
  ainda dominar, o próximo corte é detalhe; se o B dominar,
  é a cópia para a TV.

## Novidades v0.4.7 — sem texturas

- Arthur testou as texturas (v0.4.5 caiu para 9 FPS; v0.4.6
  encurtou o alcance) e mandou **remover**: ficou estranho e
  mal otimizado, com prédios e asfalto mudando de cor na
  transição perto/longe.
- A v0.4.7 volta exatamente ao visual de cor sólida da
  v0.4.4 (720p forçado, LOD curto, áudio refeito sem
  estouro), sem nenhum código de textura no XEX.
- Save/config e LAN v7 iguais. Instalação: substitua **só o
  `default.xex`** e confira FPS e áudio no mesmo trecho.

## Novidades v0.4.4 — áudio limpo + mais FPS

- **Teste do Arthur na v0.4.3:** subiu de 11 para **19 FPS**
  em 720p; ele pediu seguir otimizando e relatou o **áudio
  muito estourado há muitas versões**.
- **Causas do estouro:** clamp duro em 0.9, onda quadrada
  crua, ruído branco de banda cheia, ataque instantâneo de
  cada som e fila de áudio de só 4 frames (21 ms) — a
  19 FPS cada frame dura ~52 ms, a fila esvaziava e o som
  picotava.
- **Áudio refeito:** fila de 12 frames (64 ms), ataque macio
  de 4 ms, decaimento suave, ruído filtrado com corpo grave
  (tiro/explosão sem só chiado), quadrada macia, volume
  normalizado pelo número de vozes, limitador suave com teto
  ~0.82 (nunca corta no talo), low-pass mestre, eco estéreo
  discreto, motor com harmônicos e volume/frequência
  suavizados, e tabela de seno no lugar de `sinf` por
  amostra (também ajuda o FPS).
- **720p:** LOD de prédios/janelas/árvores/faixas/props e
  alcance de chão/ruas ainda mais curtos. Saída e render
  seguem 1280×720; save/config e LAN v7 iguais.
- Instalação: substitua **só o `default.xex`**. Teste o
  mesmo trecho dirigindo (FPS/R+B) e o áudio em tiro,
  batida, buzina, sirene e motor acelerando.

## Novidades v0.4.3 — 720p mais fluido (sem baixar)

- **Teste do Arthur na v0.4.2:** imagem perfeita em 720p,
  mas **11 FPS, R57+B24** dirigindo. Decisão dele: manter
  desse jeito e tentar aumentar a fluidez; só baixar se não
  for possível.
- **Blit direto 1:1:** antes o frame 1280×720 era
  pré-convertido para um buffer intermediário e depois
  copiado por um plano de gather — duas passadas de 921 mil
  pixels (B24). Agora converte e escreve direto no front
  buffer tiled, em ordem de endereço, numa passada só.
- **Render:** no modo 720p, LOD de janelas/árvores/faixas/
  prédios/props mais curto, fog em blocos de 32 px, sombras
  e atores mais perto, efeitos adaptativos entrando mais
  cedo e já começando em nível 2. Saída e render continuam
  **1280×720 fixos**; save/config e LAN v7 iguais.
- Instalação: substitua **só o `default.xex`**. Teste no
  mesmo trecho do vídeo, segurando Back: comparar FPS/R+B
  com os 11 FPS R57+B24 da v0.4.2. Se ainda ficar baixo, o
  próximo passo combinado é baixar (ex.: render interno
  menor com saída 720p filtrada, ou superfície 960×540).

## Novidades v0.4.2 — 720p forçado

- **Pedido do Arthur:** aumentar a resolução e tirar o
  aspecto pixelado, forçando **720p**.
- **Como funciona:** a superfície de saída e o render interno
  ficam **fixos em 1280×720**. Não é só subir o menu interno:
  a imagem final não passa mais pela superfície KERNEL
  640×480 (que entregava 640×360 esticado). O scaler de
  hardware do Xbox estica 1280×720 para a TV (ex.: 1080p) ou
  mostra 1:1 se o console estiver configurado em 720p.
  Config antiga migra sozinha para 720p na primeira abertura.
- **Custo honesto:** 1280×720 tem 4× os pixels da imagem final
  antiga (640×360), então o FPS cai em relação ao KERNEL —
  na v3.23 o render máximo já marcava 24 FPS ainda reduzindo
  para 640×360; agora o blit escreve 1280×720 de verdade.
  Sob carga quem cede são os efeitos distantes/chuva, nunca
  a resolução. Sharpen desligado na superfície grande para
  não criar halo/pixelado artificial; contraste mantido.
- **Fallback:** Start → OPCOES → SAIDA TV alterna
  KERNEL/NATIVA/**720P FORCADO** (vale ao reabrir). Se der
  tela preta ou imagem errada, **segure Back ao abrir** para
  voltar ao KERNEL. Só modo progressivo; interlaçado cai
  para KERNEL sozinho. Contador (segurar Back) deve mostrar
  `1280X720 ... 720P1280X720`.
- Save e LAN v7 iguais; pacote só com a versão normal.
  Instalação: substitua **só o `default.xex`**, mantendo save
  e config. Teste: foto da TV inteira + contador em rua seca
  e na chuva, para medir nitidez × FPS/R+B.

## Novidades v0.4.1 — câmera do banco

- **Bug relatado pelo Arthur no Xbox:** ao subir as escadas do
  banco, a câmera não acompanhava o jogador. Causa: o limite
  vertical da câmera dos interiores de um andar (`y <= 4,0`)
  também era aplicado ao banco de 3 andares, prendendo a
  câmera na altura do térreo.
- **Correção:** no banco, a câmera acompanha a altura do
  jogador subindo e descendo os dois lances, mantendo uma
  faixa segura acima dele e sem passar do teto do 3º andar.
  Lojas/delegacia/hospital e subsolo mantêm os limites
  próprios. Save/config e LAN v7 iguais; pacote só normal.
- Instalação: substitua **só o `default.xex`**, mantendo save
  e config. Teste: suba até o cofre e desça até a porta; a
  câmera deve subir/descer junto, sem ficar no térreo.

## Novidades v0.4.0 — polimento: desempenho e resolução

Primeira etapa do roteiro `POLIMENTO-1.0.md` (0.4 desempenho/
resolução → 0.5 personagens/veículos → 0.6 cidade/props/
iluminação → 0.7 gameplay/UI/áudio → 0.8 LAN/estabilidade →
0.9 release candidate → 1.0 só após testes no Xbox).

- **Saída de TV (Start → OPCOES → SAIDA TV):** **KERNEL
  640×480** continua o padrão recomendado (scaler de hardware,
  B baixo). Nova opção **NATIVA TV (experimental)**: superfície
  no tamanho da TV, só em modo progressivo (interlaçado cai
  para KERNEL sozinho), vale **ao reabrir o jogo** e custa
  blit (B maior, FPS menor — é o A/B para medir nitidez ×
  desempenho). **Tela preta ou imagem errada? Segure Back ao
  abrir o jogo**: força KERNEL e limpa a opção. O contador
  mostra `KERNEL` ou `NATIVA<largura>X<altura>`.
  - Limite honesto: o xexkit só expõe KERNEL 640×480 ou a
    superfície nativa da TV, sem tamanho intermediário e sem
    troca em runtime. A saída "nítida" 864×480/960×540 do
    patch binário ainda não testado exigiria mudar o runtime
    de vídeo na fonte — fica como decisão separada depois do
    A/B no Xbox; nada foi tornado padrão irreversível.
- **Otimizações sem reduzir conteúdo:** senos/cossenos uma vez
  por caixa rotacionada (veículos/heli), tabelas de anel nos
  personagens (sem trig por faceta), mapa de colunas do blit
  completo. Benchmark host das cenas seca/chuva/noite/
  trânsito/banco/ilhas registrado no check `v040bench`
  (PC, não prova o Xbox).
- **Base dos modelos polidos (só de perto, LOD):** personagem
  com cinto, gola, colete (polícia/rival/aliado), punhos e
  sola; carros comuns com retrovisores, maçanetas, vinco da
  porta, grade, placa, escape e calotas. Orçamento e
  inventário do que falta para 0.5/0.6 no roteiro.
- **Preservado:** save/config (config ganha `saida_idx=`,
  padrão 0=KERNEL), LAN v7, HUD minimalista, créditos, sem
  online/rádio/gancho. Pacote só com a versão normal.
- Instalação: substitua **só o `default.xex`**, mantendo save
  e config. A v3.25 continua disponível para rollback.
- **Teste A/B no Xbox:** 1) KERNEL + 854×480: foto do contador
  (segurar Back) em rua seca e na chuva; 2) OPCOES → SAIDA TV
  → NATIVA, feche e reabra: mesma rua/chuva, foto do contador
  e da tela inteira (bordas, proporção, nitidez, R+B);
  3) se der tela preta, reabra segurando Back e me conte.

## Novidades v3.25 — escadas do banco + escada de incêndio

- **Banco (bug relatado pelo Arthur):** a superfície da escada
  era escolhida pela altura mais próxima da atual, então no pé
  do lance o térreo (distância zero) sempre ganhava da rampa e
  o jogador atravessava os degraus sem subir; o mesmo no 2º
  andar. Correção: vale a superfície física mais alta dentro
  da tolerância de degrau, sem piso invisível sobre os vãos,
  pilares fora da largura dos lances, corrimão interno com
  colisão (não entra/sai pelo meio do lance), pulo liberado no
  banco com teto, descida colada no degrau e guardas subindo/
  descendo pelas escadas de verdade (sem teleporte de andar).
  Sobe e desce andando ou correndo pelos dois lances até o
  cofre, sem exigir pulo. Dificuldade, guardas, recompensa,
  save/config e LAN v7 iguais.
- **Prédios (referência do Arthur):** as escadas externas dos
  16 prédios altos viraram **escada de incêndio metálica
  grafite** estilo Nova York: sacada gradeada por andar,
  lances diagonais em **zigue-zague** em duas faixas (junto à
  fachada / borda externa) com aberturas nas sacadas,
  corrimãos com barras verticais, suportes diagonais na
  fachada e ponte para o telhado. Mesmos prédios, entrada
  pelo chão na ponta sul, mesmo ícone no mapa; a face
  preferida agora alterna leste/oeste. Colisão acompanha
  lances/patamares: sobe/desce andando sem pular, corrimão
  externo e de ponta barram a queda lateral sem prender,
  NPCs/trânsito são empurrados para fora da estrutura.
  LOD por distância para não derrubar o FPS.
- **Nada mais mudou:** saída KERNEL, letras da v3.24,
  resolução/opções, controles, save/config e protocolo
  **LAN v7** iguais. Sem o patch binário "nítido" (ainda não
  testado no Xbox). Pacote só com a versão normal.
- Instalação: substitua **só o `default.xex`**, mantendo save
  e config. A v3.24 continua disponível para rollback.

## Novidades v3.24 — só as letras maiores

- Pedido do Arthur com foto da v3.23 em **1280×720 a 24 FPS**:
  as letras ficavam pequenas demais. Causa: títulos e parte do
  HUD já escalavam com a resolução, mas o **contador FPS,
  prompts, mensagens e as linhas pequenas de menus/mapa estavam
  fixos em escala 1** — ao subir a resolução (e depois do
  downsample KERNEL para a TV) eles encolhiam relativamente.
- Correção **só no texto**: essas letras agora acompanham a
  altura do render acima de 480p — **854×480 = 1,0× (igual à
  v3.23), 960×540 = 1,125×, 1024×576 = 1,2×, 1152×648 =
  1,35×, 1280×720 = 1,5×**. Na máxima, o tamanho relativo na
  TV fica o mesmo da resolução mínima. Espaçamentos de texto
  (changelog, controles, prompts, relógio/bairro/LAN) foram
  ajustados só para não cortar nem sobrepor.
- **Nada mais mudou:** resolução, desempenho intencional,
  ícones, minimapa, barras, controles, gameplay, save/config e
  protocolo **LAN v7** (compatível com a v3.23) são os mesmos.
  Online continua removido. Pacote só com a versão normal
  (sem autodestrutivo/APK/código-fonte), a pedido do Arthur.
- Instalação: substitua **só o `default.xex`**, mantendo save
  e config. A v3.23 continua disponível para rollback.

## Novidades v3.23 — LAN 8, banco 3 andares, sem online

- **Online removido totalmente** (menu, IP/código, relay,
  UPnP/NAT-PMP/PCP/STUN/hole punch e ajuda). Config antiga de
  online é limpa na migração. **LAN continua** — e agora vai
  até **8 jogadores** no mesmo Wi-Fi: host + até 7 convidados,
  descoberta automática, entrada/saída no meio, contagem
  `LAN n/8`, cores P1–P8 no avatar/minimapa, mundo
  host-autoritativo (NPCs/trânsito/clima/distritos/banco),
  PvP receiver-authoritative, timeout de 3 s e host encerrando
  devolve todo mundo à tela inicial. Protocolo **v7**: versão
  diferente na rede mostra aviso e não conecta; o 9º jogador
  recebe "sala cheia". **Todos na mesma v3.23** — APK antigo
  (protocolo v6) não entra.
- **Banco de 3 andares:** térreo, 2º e 3º (último) com o
  cofre no topo. Escadas reais laterais, 8 policiais guardando
  escadas/patamares/cofre (reforço pela porta), objetivo por
  etapa (subir → segurar o cofre 18 s → fugir), recompensa
  **$4000**. O dinheiro roubado **não é garantido** até perder
  a polícia (procurado zero) ou chegar em casa: se for preso
  antes, a polícia **apreende todo o roubado + fiança**
  (tela PRESO mostra os dois valores, saldo nunca negativo);
  morrer também perde o roubado. Save antigo carrega (campos
  novos tolerantes).
- **Chuva mais leve sem baixar a resolução:** menos gotas/
  poças/splash e overdraw, densidade adaptativa mais cedo,
  efeitos cedem antes (fx) e trânsito reduz na chuva. Piso
  continua **854×480**. Medição host (PC, não prova o Xbox):
  seco 854×480 ~3,17 ms, chuva ~3,60 ms, guerra ~4,81 ms
  (fx2 ~4,55); blit kernel 854→640 ~1,00 ms. A foto do
  contador no Xbox (seco e chuva) é o que decide.
- **Moto empina no analógico esquerdo:** puxar para baixo
  levanta proporcional à altura, empurrar para cima abaixa
  rápido, freio abaixa, exagerar com acelerador cheio derruba.
  Segurar **A** continua como alternativa (altura clássica).
- **30 pacotes escondidos** (telhados, becos, praça, píer,
  ilhas, metrô, esgoto) com contagem salva na pausa e bônus
  em 10/20/30 pacotes ($1000/$2000/$5000), sem ícone no mapa.
  **3 armas exclusivas** fora da loja, em lugar difícil:
  Pistola Dourada (telhado mais alto com escada), Escopeta de
  Assalto (Ilha do Contrabando) e Fuzil Fantasma (fundo do
  esgoto). Munição limitada; morrer/ser preso perde a arma e
  ela reaparece após 60 s.
- **Mais carros e mais trânsito:** SUV, picape, táxi e
  conversível novos (dirigíveis, com dano/nitro/oficina),
  diretor sobe o teto de trânsito para 16 perto (chuva/fx
  reduz), spawn inicial maior.
- **Bug do Y após morrer em veículo corrigido:** estado de
  veículo/assento/timers é limpo ao morrer/prender/respawn e
  há watchdog por frame; destróço por perto avisa
  "ESSE VEICULO ESTA DESTRUIDO" em vez de parecer travado.
- **Start → OPCOES → RESOLUCAO:** 854×480 (mínima,
  recomendada), 960×540, 1024×576, 1152×648 e 1280×720.
  Aplica na hora, salva no config, nunca abaixo da escolhida
  (quem cede sob carga é o efeito) e o contador mostra a
  atual. Maior = mais nítido e menos FPS. Saída KERNEL.
- **Start → VOLTAR AO INICIO:** volta à tela inicial onde fica
  o LAN, salvando e encerrando a sessão LAN com segurança,
  sem reiniciar o XEX.
- **Verificação (host):** suíte principal completa (inclui
  checks v3.23: escadas do banco, apreensão/fiança, morte
  perdendo roubado, moto proporcional, pacotes/exclusivas,
  save tolerante, carros novos, caps de trânsito, resolução
  fixa/piso, morrer em carro/moto/barco/heli e reentrar com
  Y), blit em todas as resoluções do menu, protocolo LAN v7
  e menu LAN 8 simulando 7 convidados + 9º rejeitado +
  retransmissão + BYE/timeout/versão diferente — tudo verde,
  incluindo ASan/UBSan. **Ainda não testado no Xbox real:**
  FPS da chuva, LAN com aparelhos reais e sensação do banco/
  moto só o console confirma.

## Novidades v3.22 — 480p mínimo, sempre (correção da v3.21)

Foto do Arthur na v3.21: **23 FPS, 426×240, R14+B29, TV1920×1080**.
O erro foi a **superfície nativa 1080p**: o blit escrevia
2,07 milhões de pixels por frame na memória write-combined
(B29) e a política adaptativa despencou a resolução interna
para compensar. **Memória não é o gargalo**: o framebuffer
854×480 tem ~1,6 MB e o jogo inteiro usa poucos MB dos 512 MB
do console — "RAM virtual no HD" (swap) só pioraria, porque o
custo é CPU rasterizando e copiando pixels, não armazenamento.
Nenhum cache em disco foi adicionado: não há dado frio cujo
custo apareça no frame.

- **Render interno mínimo 854×480 (480p), nunca abaixo.** Sobe
  para 960×540 só com folga sustentada (~4 s abaixo de 20 ms e
  previsão abaixo de 27 ms, sem chuva/guerra); qualquer aperto
  volta para 854×480. Android continua 854×480 fixo.
- **Saída KERNEL 640×480 de volta** (provada: B10 na v3.8): o
  scaler de hardware estica para a TV de graça. O frame 480p
  entra na janela kernel por **downsample box 2×2**
  (supersampling: média de 4 px, sem sharpen — a média já é o
  anti-aliasing e o texto do HUD não perde traço como no
  nearest). Contador (segurar Back) mostra ex.
  `30FPS 854X480 R20+B11 KERNEL`.
- **Sob carga quem cede é o efeito, não a resolução**
  (`g_fx_level` 0–3, com histerese): L1 sharpen off + fog em
  blocos de 16 px + sombras mais perto + chuva a 70%; L2 LOD
  distante −25% (janelas/árvores/faixas), sem poças, glow de
  poste só perto, pedestres até 150 m; L3 LOD −38%,
  partículas mínimas, chuva a 45%, pedestres até 120 m.
  Sobe de nível rápido (média >30/34/38 ms), desce só após
  2 s abaixo de 26 ms.
- **Otimizações sempre ligadas**: LOD distante menor nos
  degraus 854/960 (o gargalo vira fill), mapa de colunas do
  downsample pré-computado (sem divisão por pixel), ponteiros
  `restrict` no span do rasterizador. Threads nos outros
  núcleos **não** foram usadas: o xexkit não expõe API de
  thread segura p/ o título e apostar o console num
  `ExCreateThread` não testado não vale o risco (histórico de
  travamento da v4.1); o ganho veio do blit kernel.
- **Medições no host** (PC, não prova o Xbox): draw seco
  640×360 ~2,35 ms, **854×480 ~3,20**, 960×540 ~3,67; chuva
  854 ~3,42; guerra 854 ~4,71 (fx2 ~4,38). Blit p/ kernel
  640×480: 854→kernel ~1,01 ms contra 640→kernel ~0,80
  (+26%, os pixels escritos na TV são os mesmos).
- **Estimativa p/ o Xbox** (sem promessa; a foto do contador
  decide): partindo de R16+B10 medidos em 640×360/KERNEL,
  espera-se algo como **R~20+B~12** em cena seca — perto da
  linha dos 33 ms do vsync de 30 FPS. Chuva/guerra sobem o
  nível de efeitos em vez de baixar a resolução.
- Protocolo **v6** mantido; save/config inalterados.

## Novidades v3.21 — mapa limpo, resolução adaptativa, faca e briga

- **Gancho removido completamente** (controle, menu e DEV).
  Tirolesas, planador e telhados continuam: o acesso ao telhado
  agora é por **escadas externas** em 16 prédios altos (lance
  único na face leste/oeste com corrimão amarelo e patamar no
  topo — suba andando, placa ESCADA na base, ícone no filtro
  TRANSPORTE do mapa), tirolesa, helicóptero ou voo DEV.
- **Resolução adaptativa (máxima sem perder estabilidade):** a
  saída volta a ser a **superfície nativa progressiva** da TV e a
  resolução interna começa no **640×360 provado**, subindo um
  degrau por vez (720×405 → 800×450 → 854×480 → **960×540**) só
  com folga sustentada (~2,5 s abaixo de 19 ms/frame e previsão
  do próximo degrau abaixo de 27 ms), com histerese/cooldown
  para não oscilar. Chuva forte, bairro em guerra ou 4+ estrelas
  derrubam rápido (dois degraus); o piso normal é 512×288.
  Superfície kernel/interlaçada (640 de largura) mantém o teto
  640×360 — nada de supersampling inútil. HUD, minimapa e texto
  escalam com a resolução; o contador (segurar Back) mostra
  `FPS RESOLUCAO R+B TV...`, ex. `39FPS 640X360 R16+B10
  TV1280X720`. **Não é 1080p interno**: o blit escreve cada pixel
  da TV e em 1080p ele domina; 960×540 é o teto seguro medido.
  Host (cena seca): 640×360 ~2,3–3,0 ms, 720 ~2,6–3,5, 800
  ~2,9–3,8, 854 ~3,6–4,2, 960 ~3,7–4,9 ms; chuva 640 ~2,4–3,3;
  ilha 640 ~0,9–1,3 ms. Blit host: 640→720p ~1,3–1,9 ms,
  854→720p ~1,5–1,9, 640→1080p ~2,1–3,0, 960→1080p ~2,3–3,1 ms.
  Números do PC não provam o Xbox: a foto do contador na TV do
  Arthur decide se o teto pode subir mais.
- **Mapa grande limpo:** padrão **ESSENCIAL** (você, objetivo,
  casa, metrô, esgoto, ilhas, distritos discretos sem %). **D-pad
  ←/→** troca o filtro: LOJAS, SERVIÇOS, TRABALHOS, TRANSPORTE
  (helipontos, rampas, escadas de telhado, docas) e TODOS.
  Ícones sem rótulos sobrepostos; **rótulo só do item sob o
  cursor** (nome + distância). Analógico esquerdo move o cursor
  (pan acompanha), direito ↑/↓ dá **zoom** (1×–3,4×), **A** centra
  em você. Legenda compacta só do filtro atual + distrito/
  conflito sob o cursor; inset das ilhas limpo ao dar zoom.
  Minimapa: ícones de POI distantes somem (só perto do centro).
- **Morte:** tela **VOCÊ MORREU** com causa (tiro, queda,
  explosão, faca...) e **conta do hospital** ($150 + 5% do
  dinheiro, teto $900, nunca negativa), fade, e você acorda na
  porta do **hospital** com vida cheia. **Prisão:** tela **PRESO**
  com motivo e **multa** ($200 + $150/estrela, teto $900, nunca
  negativa), sai na porta da **delegacia** com procurado limpo.
  **Nos dois casos perde TODAS as armas, munição, faca, colete
  e carga** — save imediato já sem armas. O veículo atual fica
  onde estava; a **garagem não é tocada**. No multiplayer o
  outro jogador não trava (só a sua tela mostra o overlay).
  Sem armas, RT soca/chuta e a loja roxa vende faca e armas; a
  caixa de munição da casa só repõe arma que você já tem.
- **Corpo a corpo e facas:** mãos vazias/guardada, **RT sem LT**
  = combo soco direito → soco esquerdo → **chute que derruba**
  (dano, stagger, queda, som, NPC foge/reage, calor). **Faca**
  nova na loja roxa ($120, faca extra $60), na roda de armas, no
  DEV e no save: RT golpeia de perto (34 de dano), **LT+RT
  arremessa** (42 de dano, consome 1) e a faca fica fincada no
  chão/parede — **passe por cima para recuperar**. Animação de
  braço/lâmina no jogador e nos NPCs. **Rival de perto** soca ou
  esfaqueia; **polícia de perto** usa **bastão** (a prisão por
  proximidade continua valendo). Sem briga dentro de loja.
- **Online:** protocolo continua **v6** (mesmo formato de pacote;
  faca/melee/faca arremessada usam IDs novos que builds antigas
  ignoram ou degradam). APK/relay atuais conectam; o APK antigo
  não mostra faca/mapa novo. Entrega: só o pacote XEX normal.
- **Verificação (host):** suíte completa (51 HOSTCHECK OK) +
  ASan/UBSan limpos; testes novos de política de resolução
  (sobe estável, cai na chuva/guerra, teto kernel/720), subida
  da escada externa até o telhado, morte/prisão (spawn, custo,
  perda total, save sem armas recarrega sem armas), combo
  soco/chute, golpe/arremesso/recuperação da faca, melee de
  rival e bastão policial; screenshots em `host-shots-v321/`
  (mapa padrão/serviços/zoom+inset/640, morte, preso, melee,
  960×540). **Ainda não testado no Xbox real** — resolução que
  a TV alcança, FPS por degrau e sensação da briga/escada só o
  console confirma.

## Novidades v3.20 — metrô na esquina + DEV secreto

- **Entradas do metrô reposicionadas para calçadas de esquina**,
  no estilo clássico dos filmes americanos/Nova York: abertura
  retangular na calçada, **escada visível descendo** (8 degraus
  com faixa amarela), paredes laterais de concreto, **corrimãos
  verdes** dos dois lados e no fundo, **placa METRO** sobre a
  abertura e **lampião verde**. Norte: esquina do cruzamento
  noroeste do bairro; Porto Sul: esquina ao sul, perto do porto.
  Nenhuma invade rua, prédio, porta ou prop (teste de placement
  exaustivo no host).
- **Desce e sobe andando pela escada**: sem botão — descer até o
  pé entra no subsolo e sair pela ponta devolve você ao pé da
  mesma escada, para subir de volta à calçada. Corrimão e abertura
  têm colisão: NPCs e trânsito não caem nem entram. Ícone de
  escada novo no minimapa e no mapa grande. **Esgoto inalterado**
  (RB nas pontas).
- **Menu DEV secreto**: o item não aparece mais no pause — só
  surge para quem sabe o código secreto (tela inicial ou pause).
  O desbloqueio é **só da sessão**: não salva, e voltar à tela
  inicial limpa tudo (inclusive voo/invisível ativos).
- **Online:** protocolo continua **v6**; APK/relay atuais conectam
  (o APK antigo só não mostra as escadas novas). Entrega: só o
  pacote XEX normal, como pedido.
- **Verificação (host):** suíte completa + ASan/UBSan verdes;
  placement das duas entradas, descida/subida andando nas duas,
  colisão de corrimão/abertura e código secreto (correto, errado,
  parcial, timeout, menu antes/depois) testados; cena da entrada
  do metrô ~2,1 ms/frame no host. **Ainda não testado no Xbox
  real.**

## Novidades v3.19 — bairros, verticalidade e arquipélago

As três ideias do Arthur, com cortes de otimização (geometria
low-poly reutilizada, caps por área, LOD/culling nas ilhas e no
subsolo, chuva adaptativa da v3.18 mantida, resolução igual):

- **Bairros em crise:** 6 distritos nomeados (Centro, Norte, Porto
  Sul, Vila Oeste, Leste Rico e Ilhas), cada um com facção,
  **conflito** que varia e **reputação** sua que **salva**.
  Conflito mexe nos preços de lojas/comida/armas/combustível/
  oficina/hospital/suborno (Leste Rico caro, Vila Oeste barata),
  na densidade de civis/trânsito/polícia/rivais e fecha lojas em
  guerra. Eventos rotativos de **guerra, mercado e patrulha**;
  trabalhos pagam **bônus de risco** em bairro quente. Nome do
  bairro + conflito discretos embaixo do relógio e no mapa grande.
- **Verticalidade:** telhados com colisão e **loot** (24 caixas),
  **gancho** (removido na v3.21; mirar com LT + RB), **10 tirolesas** entre
  telhados (RB na ponta, B solta) e **planador** (segurar X/B
  caindo de alto). **Subsolo:** metrô (Norte ↔ Porto Sul) e esgoto
  (Vila Oeste ↔ Norte) em trechos fechados com vendedor, civis,
  rivais e loot — só o trecho atual é desenhado.
- **Arquipélago:** 3 ilhas ao sul alcançáveis de barco/heli —
  **Ilha da Vila** (comércio), **Ilha do Contrabando** (perigosa) e
  **Ilha do Farol** (história curta em missões sequenciais, salva).
  **Carga** (peixe/peças/remédio, até 12): RB compra e D-pad ↓ vende
  nos portos, com preços diferentes por lugar. Tempestade mexe nas
  ondas, na corrente e na visibilidade; mar aberto tem **tubarão**
  e **patrulha** com recompensa. Ilhas no minimapa e no mapa grande,
  doca com barco em cada uma.
- **Save:** reputação, conflito, história e carga salvam em linhas
  novas; save antigo carrega normal (migração tolerante).
- **Online:** protocolo continua **v6** — o estado dos bairros vai
  nos bytes livres do pacote, então o **APK/relay atuais conectam**
  (o APK antigo só não mostra os sistemas novos). Host sincroniza
  conflito/evento e os NPCs como antes.
- **DEV:** nova linha de teleporte (ilhas, metrô, telhado).
- **Verificação (host):** suíte completa + ASan/UBSan verdes;
  cenas novas medidas no host: seco 1,94 ms, chuva 2,10, bairro em
  guerra 2,53, telhado 2,22, subsolo 1,03, ilha 1,17, mar em
  tempestade 0,59 ms/frame. **Ainda não testado no Xbox real** —
  foto com FPS/R+B na chuva, num bairro em guerra e nas ilhas
  decide o próximo ajuste.

## Novidades v3.18 — chuva leve, NPCs destravados, modo DEV

- **Chuva/tempestade sem derrubar o FPS**: poças de reflexo só no
  asfalto perto (antes: 2 quads alpha até 75 m cobrindo a tela),
  1 borrão redondo por poça e nada colado na câmera; gotas só no
  cone em frente à câmera (antes metade nascia atrás), linha
  incremental sem divisão por pixel e **densidade adaptativa**:
  se o render passar de ~17/22/28 ms, a chuva afina para
  85%/65%/45% (nunca some) e volta sozinha. Resolução QUALIDADE
  mantida. No host, chuva 2,28 ms vs seco 2,22 ms na garagem.
- **Faixa azul/escura esticada na TV corrigida**: a sombra blob
  quadrada colada na câmera projetava uma faixa reta até o fim da
  tela. Sombras e poças agora são octógonos com fade ao encostar
  na câmera (teste: 0 pixels de faixa com blob sob a câmera).
- **NPCs "caídos/parados" corrigidos**: civis fugindo da chuva
  agachavam empilhados no ponto de cobertura (pareciam caídos) —
  agora ficam de pé, espalhados e se mexendo; fuga tem timeout de
  7 s; e um **watchdog** vigia todo NPC: preso >2,5 s tentando
  andar, ele se recupera (novo alvo/sai do prédio); preso >5 s,
  some e o diretor respawna longe (aliado teleporta pro jogador,
  NPC de trabalho só é empurrado pra fora). Simulação de 60 s de
  tempestade: nenhum NPC agachado, NaN ou preso.
- **Menu DEV** (secreto desde a v3.20): horário
  (±1 h), clima (limpo/nublado/chuva/tempestade, fica até mudar),
  arma (qualquer uma + munição, A = 999), dinheiro (±$1000,
  A = +$10000), vida/colete (±10, A = cheio) — **esses são reais
  e salvam**, o menu avisa. **VOAR LIVRE**: analógico move,
  A sobe, B desce, segurar X rápido, desligar no alto pousa
  sozinho sem dano. **INVISÍVEL P/ IA**: você continua visível,
  mas inimigos/policia não perseguem nem atiram e civis não
  fogem (colisão continua; alvo de trabalho continua hostil).
  Voo/invisível são só da sessão (não salvam) e mostram selo
  "DEV" discreto no HUD. Convidado não muda horário/clima/voo/
  invisível do host. Protocolo multiplayer **v6** e save
  inalterados. Entrega: só o pacote XEX normal.

## Novidades v3.17 — correções visuais

- **Árvore dentro de prédio corrigida**: as árvores de esquina dos
  quarteirões normais nasciam onde vários prédios ocupam o canto.
  Agora a geração filtra qualquer árvore dentro de footprint de
  prédio, beco, prop, porta de POI ou rampa (teste exaustivo de
  coordenadas: 518 árvores, 0 dentro; postes de esquina também
  auditados, 0 dentro).
- **Rampas fora do meio das ruas**: as 8 rampas saíram das avenidas
  e foram para praça principal, plaza, 3 estacionamentos, 2 becos
  largos e areia do pier sul (ícone de cunha no minimapa/mapa).
  Aproximação e pouso livres de prédio/árvore/prop (teste
  exaustivo), trânsito NPC não é afetado.
- **Carro amassado sem textura misturada**: a deformação agora é
  por vértice (a lataria encurta/entorta de verdade) e os painéis
  retorcidos ficam fora da superfície deformada, sem faces
  embutidas/coplanares. Janelas, vitrines, faixas do chão, vidros
  e faixas dos veículos ganharam separação maior anti z-fighting;
  contraste/sharpen do blit suavizados (menos halo/embaralhamento
  de cor). Câmera parada: diff de pixels 0; movimento mínimo:
  ~3% de pixels de borda.
- **Desempenho**: colisão consulta só os quarteirões sobrepostos
  (antes 3×3) e só o poste mais próximo; desenho de árvores só
  nos quarteirões no alcance; distâncias de detalhe e sombras
  ajustadas sem baixar a resolução QUALIDADE. Cena pesada no host:
  2,20 → 2,07 ms/frame, triângulos 1811 → 1717.
- Protocolo multiplayer **v6** e save inalterados. Entrega:
  XEX normal + XEX de teste autodestrutivo + APK v3.17
  (versionCode 318).

## Novidades v3.16 — amassa, rampa e empina

- **Carros amassam**: deformação visual persistente por zona
  (frente/traseira/laterais/cantos) conforme velocidade e direção do
  impacto — painéis encurtam, abaixam e entortam, com painel escuro
  retorcido; pancada forte trinca o vidro (fica claro) e quebra o
  farol/lanterna do lado atingido (cone de luz some). Fumaça de dano
  existente mantida. **Reparo na oficina desamassa** (preço inclui a
  lataria) e guardar/retirar da garagem restaura. Amassado é visual
  local: save e protocolo multiplayer **v6** inalterados.
- **8 rampas** listradas amarelo/preto (v3.17: praças, becos,
  estacionamentos e pier sul, fora das ruas) (ícone de cunha no minimapa/mapa grande):
  colisão inclinada sobe, lançamento com velocidade vertical e
  pitch, gravidade, pouso com dano/amassado se cair forte. Moto
  também voa. Trânsito NPC desvia pela faixa do centro e não trava;
  lateral/fundo da rampa são sólidos.
- **Colisão em árvores e postes** para jogador, veículos e NPCs:
  desliza ao redor do tronco/poste, para e amassa conforme a
  velocidade; voando acima da copa/poste não colide.
- **Empinar moto: segure A** em movimento (acima de ~7 m/s). A
  frente sobe até o equilíbrio, a direção fica reduzida, soltar A
  ou frear com LT abaixa, velocidade baixa derruba a frente e
  exagerar no acelerador por muito tempo faz cair da moto. No
  carro/barco o A continua freio de mão/âncora. Piloto acompanha
  o pitch.
- **Arma sem mirar na mão direita**: grip preso ao pulso, ao lado
  do corpo, cano para baixo, balançando ao andar/correr — todas as
  armas (arremessáveis ficam na mão), NPCs abaixam a arma e só
  levantam atirando, P2 idem. Mirar com LT inalterado, alinhado à
  mira; guardar a arma continua escondendo.

## Novidades v3.15 — personagens low-poly

Jogador, P2 e todos os NPCs (civis, rivais, polícia, corruptos,
aliados, lojistas, passageiros) ganharam um modelo humanoide
low-poly **original e procedural**, inspirado no estilo de mesh
facetado da referência que o Arthur mandou (sem copiar a mesh paga
nem usar a imagem como textura): cabeça poligonal com facetas,
pescoço, torso afunilado (quadril/cintura/peito/ombros), braços com
cotovelo, mãos, coxas/canelas com joelho e pés, sombreamento flat
por faceta. Variantes masculina/feminina, tons de pele, cabelo
(curto/longo) e roupas variados; uniformes de polícia/corrupto/
rival/aliado continuam reconhecíveis (boné, faixa no peito).
Animações de andar, correr, pular, abaixar, mirar no LT por cima do
ombro (arma na mão alinhada à mira; fora da mira a arma abaixa),
atirar, drive-by, nadar, rolar ao pular do carro e dirigir moto.
LOD por distância (8 lados perto, 6 no meio, 4 longe) para não
derrubar o FPS: no host, ~330 triângulos por personagem perto e
cena com 24 NPCs perto em ~4,5 ms/frame de desenho total.

## Novidades v3.14 — clima + lugares

> Controles da v3.13 preservados; QUALIDADE 640×360/KERNEL
> fixos; HUD minimalista; sem rádio/music. Save compatível.

- **Clima**: limpo → nublado → chuva → tempestade (e de volta),
  com transição gradual de ~18 s e agenda determinística.
  Intensidade 0..1 (`g_weather_state/intensity/cloud`, prontos
  sincronizados pelo host no multiplayer). Até 350 gotas recicladas
  (teto fixo, sem alocação por frame), céu/fog/luz escurecem,
  relâmpago + trovão sintetizados, som de chuva (abafado dentro
  de interiores; **não chove dentro**), poças com reflexo simples
  no chão, pista escorregadia (grip/freio piores no molhado,
  trânsito mais lento, a pé um pouco mais lento) e civis correndo
  para cobertura (marquise do posto, portas, garagem). Ícone
  discreto do clima (sol/nuvem/gotas/raio) ao lado do relógio.
  Host: cena de tempestade 2,2 ms vs 2,1 ms limpa (640×360).
- **Postos de gasolina (2)**: marquise, bombas e totem; ícone de
  bomba no minimapa/mapa grande. Cada veículo tem tanque 0..100
  (mundo nasce cheio, consumo lento dirigindo, HUD `COMB %` só
  dirigindo). Parado no posto, **RB abastece** pagando
  proporcional ao que encheu ($1,2/unidade, parcial se faltar
  dinheiro). Sem combustível o veículo fica fraco e limitado a
  ~7 m/s — não trava de vez. Tanque da garagem persiste no save
  (save antigo sem o campo = tanque cheio).
- **Banco assaltável**: interior (RB na porta), **RB no cofre**
  inicia o assalto — fique dentro por 12 s com alarme, recompensa
  $1500, +procurado na hora e ao sair o cofre, cooldown de 10 min.
  Sair no meio abandona o assalto.
- **Delegacia**: interior com celas, **sem tiros dentro** (como
  nas lojas); RB no balcão paga multa cara ($400/estrela) e limpa
  o procurado.
- **Hospital**: interior com camas; RB no balcão cura pagando
  ($1,5 por ponto de vida, parcial se faltar dinheiro).
- **Praça**: fonte, bancos, árvores e caminhos, com ícone de
  árvore. Ícones de forma novos (bomba, banco, distintivo, cruz,
  árvore) no minimapa, mapa grande e legenda; nomes discretos
  perto dos lugares e marcadores no mundo.
- Interiores reusam o sistema das lojas (`g_interior` 8/9/10),
  sair pela porta com Y/X/RB; no solo o mundo espera lá fora e a
  posição reportada no multiplayer é a da porta. Correção extra:
  veículo de trabalho (perseguição/escolta) não corta mais
  quarteirão na diagonal nem fica preso em prédio (rota por
  cruzamentos + ré de destravamento).
- Testes: `HOSTCHECK v314a` novo (transição/gotas/grip/civil,
  posto/abastecer/sem combustível, banco/cooldown, hospital,
  delegacia, entrar/sair, ícones, save) + screenshots
  `host-v314-chuva/posto/banco/bigmap.bmp` em `/tmp`.

## Novidades v3.14 — veículos + armas

- **Ônibus dirigível** (tipo 10): grande, lento e pesado
  (topo 22 m/s, massa maior que o caminhão), janelas laterais,
  porta dianteira e letreiro. Um estacionado no **ponto de
  ônibus** (sul da praça, placa/banco) e raro no trânsito
  (1/24, cérebro trata como caminhão: curva lenta, não
  ultrapassa). Entra com Y pela lateral, câmera mais longe,
  garagem/oficina/posto/clima funcionam; buzina mais grave.
- **Viatura dirigível** (tipo 8, já existia): uma estacionada
  na frente da **delegacia** (-72,72), reposta quando o
  jogador está longe. **Toque no clique esquerdo buzina**
  (ao soltar); **segurar >0,35 s liga/desliga a sirene**
  (sem conflitar com buzina, D-pad ou RB drive-by): luzes
  piscando, sirene de dois tons discreta, trânsito encosta
  na guia e civis saem da frente. Pegar a viatura com
  policial a menos de 25 m dá +procurado.
- **Barco** (tipo 11) + **água navegável**: 2 barcos nos
  **piers de madeira leste (z=-96) e sul (x=96)**. Y entra
  pelo pier e sai preferindo pier/margem; física de flutuar
  com balanço, deriva nas curvas, ré curta, âncora no A,
  esteira de espuma e luzes de bordo. A margem/areia e os
  piers empurram de volta — **não entra na cidade**. Sem
  consumo de combustível (sem posto no mar), garagem e
  oficina recusam com aviso. Cair na água a pé: **nada
  devagar** (2,3 m/s, sem mira/tiro/pulo, sem afogar) até a
  margem/pier.
- **Minigun** na loja de armas: **$4500**, munição cara
  (200/$400). Segurar LT+RT gira os 3 canos por **0,6 s**
  (spin-up com zumbido) antes da cadência altíssima
  (~22 tiros/s, dano baixo por bala), dispersão cresce no
  fogo contínuo, recuo/shake leves e heat de polícia alto e
  contínuo. Duas mãos: fora da roda/D-pad no carro (troca
  automática ao entrar), mira no ombro com LT e RT só
  mirando, como as outras.
- **Revólver**: **$900** (24/$80), dano alto, cadência
  lenta, **tambor de 6 tiros + recarga de 1,4 s**, uma mão
  (pode no carro). Loja agora tem 12 vitrines (11 armas +
  colete); roda de armas mostra REVO/MINI com nome completo
  no centro.
- **Save compatível**: ids novos anexados (revólver 9,
  minigun 10; ônibus 10, barco 11). Save antigo carrega
  (armas novas zeradas); build antiga lendo save novo ignora
  munição/máscara extras, volta à pistola se a arma equipada
  for nova e clampa ônibus/barco da garagem para van da
  polícia — tolerante, sem crash.
- **Multiplayer**: ônibus/barco e revólver/minigun têm ids
  próprios no protocolo v6 (ver seção de sync abaixo).
- Correção extra: trânsito em deadlock num cruzamento por
  >9 s agora sai de ré e repatha (antes podia ficar parado
  para sempre perto do jogador).
- Testes: `HOSTCHECK v314b` novo (especiais nascem, ônibus
  entra/dirige/garagem/oficina, viatura entra com heat/
  buzina/sirene/trânsito abre caminho, barco entra/navega/
  margem/sai no pier, nadar, vitrines, compra/spin-up/
  cadência/dispersão/fora do carro, revólver 6+recarga,
  save novo/antigo) + screenshots
  `host-v314-onibus/viatura/barco/minigun.bmp` em `/tmp`.
  Suíte completa + ASan/UBSan verdes.

## Novidades v3.14 — NPCs sincronizados (host autoritativo)

`default.xex` normal: 1.032.192 bytes, SHA-256
`9830ecd83a6e74613d5aa654608dfaa1f6f9cc684cfbbf2a8337e2e96de9dab8`; XEX de teste autodestrutivo:
1.040.384 bytes, SHA-256 `05446c1fd813aae4eefccc1930aa0df3911b1514170cff300140ce2cb313c7be` (pasta separada
`CidadeLivre-TESTE-autodestrutivo/`, só o XEX; ao sair pelo
jogo ele apaga a si mesmo + save + config — copiar antes,
desligar o console ou sair pelo Guide evita a exclusão).

- **Protocolo v6** (`LAN_PROTO_VERSION 6`): **par v3.14
  obrigatório** — XEX/APK antigo é rejeitado pelo byte de
  versão e não conecta. LAN, direto/online e relay usam o
  mesmo protocolo; o wrapper do relay não mudou (+14
  bytes/pacote).
- **Host manda nos NPCs**: civis, rivais, polícia a pé,
  policiais corruptos (posição + suborno), trânsito,
  veículos especiais/estacionados convertidos, tanque(s) e
  helicóptero da polícia são simulados só no host e
  replicados ao guest. Guest conectado **não spawna**
  duplicados; ao desconectar, volta a spawnar local e o
  solo fica igual ao de antes.
- **Snapshots compactos**: até 8 entidades/pacote, registro
  fixo de 20 bytes (slot+geração estáveis, posição
  quantizada em 4 cm cobrindo ±640 m — inclui o anel do
  barco, yaw em byte, tipo/cor RGB565/HP%/flags
  fugindo/atirando/agachado/morto/sirene/freio/setas/motor,
  velocidade, mods básicos + esterço das rodas). Rodadas a
  **10 Hz**, em regime até 4 pacotes/rodada (24 entidades
  mais perto de qualquer jogador + 8 da cauda em rotação;
  tombstones de morte/despawn têm prioridade e podem gerar
  um 5º pacote transitório): regime de **40 pacotes/s e
  ~7,3 KB/s** host→guest de snapshot, teto absoluto de
  50 pacotes/s e ~9,1 KB/s (pacote cheio 182 bytes), mais
  STATE de 70 bytes a 20 Hz (1,4 KB/s cada lado) e eventos
  NPC de 46 bytes só quando acontecem. Guest interpola
  ~120 ms atrás (extrapolação limitada a 150 ms).
- **Eventos NPC**: tiro de NPC (tracer + som no guest),
  dano do guest a NPC (hitscan/explosão/atropelamento/
  colisão/aliado) validado e aplicado no host
  (HP/morte/recompensa/procurado com crédito ao guest),
  morte, recompensa em dinheiro, dano de NPC ao guest,
  crime do guest (acumulado, flush 4 Hz), projétil do
  tanque, recrutamento, carro estacionado tomado, suborno/
  multa, prisão do guest. Origem/alcance/geração são
  validados no host; pacote malformado é ignorado (CRC +
  clamps).
- **Entrar em veículo sincronizado**: guest entra localmente
  com Y e avisa o host, que despawna a cópia dele — sem
  duplicar; o veículo passa a aparecer pelo STATE do guest
  (inclui ônibus/barco e flag de sirene). Colisão básica do
  guest com veículos sincronizados e atropelamento
  reportado ao host.
- **Clima/hora/procurado do host**: STATE v6 leva estado do
  clima + intensidade + nuvens + flash de relâmpago e o
  procurado **de cada jogador** (host devolve ao guest as
  estrelas dele). Polícia/tanque/heli perseguem o culpado
  mais próximo; rivais/civis/corruptos reagem ao jogador
  mais próximo; spawn do host alterna âncora entre os dois
  para o guest longe também ter NPCs/trânsito ao redor.
- **Continua local de cada jogador** (declarado): aliados,
  trabalhos (NPCs/veículos do trabalho), corrida (carros
  rivais), veículo da garagem, helicópteros dos helipads,
  drops de dinheiro e efeitos menores (fumaça etc.).
- Testes: `HOSTCHECK v314c` (simulação dois endpoints em
  processo com captura/injeção de pacotes: host snapshot →
  réplicas/interpolação do guest sem spawn local → guest
  entra no trânsito, dano mata rival no host com recompensa,
  tiro/dano de NPC ao guest, clima/procurado sync, ônibus/
  barco/viatura-sirene/tanque/heli/corrupto, dano forjado
  rejeitado, desconectar volta ao solo) + protocolo
  golden/roundtrip/malformed/clamp/chunk/relay em
  `host/lan-test.cpp`. Suíte completa + ASan/UBSan verdes.
  **Não testado em Xbox real nesta etapa** — só o console
  confirma o sync entre dois aparelhos.

## Novidades v3.13 (X não entra nem sai do carro)

`default.xex` 913.408 bytes, SHA-256
`b169315f7d83f402770f409226c84be4ff5f5d9d05cf4253aa20372c56ad8f61`;
XEX de teste autodestrutivo 917.504 bytes, SHA-256
`e134fbacf512f828344201401cca011ed4643a4b570ff9835ab615c8a31152f7`.

Correção pedida pelo Arthur:

- **X não entra nem sai/pula do carro.** Entrar em veículo ou
  helicóptero é **só toque no Y**.
- Dentro do veículo: **toque Y sai** devagar/parado; **segurar Y
  em movimento pula do carro** (rolamento + dano pela velocidade,
  como na v3.11). Dentro, **X não tem função de sair**.
- A pé, **X continua pulando** (o **B** também), até encostado
  num carro — pular perto do carro não entra nele.
- Prompts, dicas, tela CONTROLES e changelog atualizados (sem
  "(OU X)"). Protocolo multiplayer continua v5.

## Novidades v3.12 (botões do Arthur)

`default.xex` 913.408 bytes, SHA-256
`da572ced0d1681d0fed55361124c5aa3f1c5fbb730248e1803b9d1f3410f506a`;
XEX de teste autodestrutivo 917.504 bytes, SHA-256
`25c771f9a019794e574a11d3e35b5ff065be5ca367f6ccfb1e55f5eead4e1783`.

Remapeamento pedido pelo Arthur:

- **Nitro no B**: no veículo, **segurar B** usa o nitro (se
  instalado na oficina e com carga).
- **Pulo também no B**: a pé, **B pula** (o **X** também pula,
  até encostado num carro; desde a v3.13 X não entra no carro).
  Pular agachado levanta o personagem.
- **Buzina no clique do analógico esquerdo**: no veículo, **toque
  no clique esquerdo buzina** — e os civis perto fogem.
- **Abaixar no clique do analógico esquerdo**: a pé, **toque no
  clique esquerdo abaixa/levanta** (liga/desliga): o modelo
  abaixa, anda mais devagar e firma a mira da sniper.
- Conflitos: **B no helicóptero continua foguete** e **B nos
  menus continua voltar**. O clique esquerdo **não corre nem dá
  nitro mais**: correr é **segurar A**, nitro é **segurar B**.
  Dicas de início, prompts e tela CONTROLES atualizados.
  Protocolo multiplayer continua v5.

## Novidades v3.11 (controles do Arthur)

`default.xex` 913.408 bytes, SHA-256
`6e42539db9775220845bb7d8202d3d27b6918ccde73f8f56cc9c77e2702365e7`;
XEX de teste autodestrutivo 917.504 bytes, SHA-256
`e2bb25bb7ad0d40aa398eec4b730a4713412f57a7c91d694a260f88f418f40f7`.

Pedidos do Arthur, um por um:

- **Correr no A**: a pé, **segurar A corre** (clique do analógico
  esquerdo continua como alternativa). **A não pula mais**; pular
  é só no **X** longe de carro.
- **Roda de armas no LB**: **segurar LB** abre a roda com as armas
  que você possui (nome + munição) e **mãos vazias** (guardar a
  arma); **analógico direito escolhe, soltar LB equipa**. Jogando
  sozinho o tempo **desacelera** com a roda aberta; no multiplayer
  não desacelera (não pausa o outro jogador).
- **Y no carro**: **Y entra**; dentro, **toque Y sai** devagar/
  parado e **segurar Y em movimento pula do carro** — o personagem
  rola com o embalo, machuca conforme a velocidade e o carro
  continua andando sem motorista.
- **No carro só arma de uma mão**: pistola, submetralhadora e
  arremessáveis leves (granada/molotov/fumígena). Escopeta,
  sniper, RPG e C4 ficam de fora da roda e do D-pad dentro do
  carro; entrar com uma de duas mãos troca sozinho para a última
  de uma mão usada. Drive-by continua no **RB**.
- **Sem mira andando**: a cruz só aparece **segurando LT**, com a
  câmera **por cima do ombro** (personagem à esquerda, cruz no
  centro, tiro alinhado); soltar LT volta a câmera para o meio e
  some a mira. **RT só atira mirando** (sem tiro de quadril).
- Conflitos resolvidos: **LB** era correr a pé e nitro no carro —
  agora é a roda nos dois; o nitro foi para o clique do
  analógico esquerdo no veículo (na **v3.12** foi para o **B**).
  Segurar Y longe de carro
  continua guardando/sacando a arma.
- Dicas de início, prompts e tela CONTROLES atualizados.
  Protocolo multiplayer continua v5.

## Novidades v3.10 (câmera no meio + controles intuitivos)

`default.xex` 901.120 bytes, SHA-256
`1fc06f7183acbde3952802559dd142c3f6da83d62d792b06df2b5865725f4e1b`;
XEX de teste autodestrutivo 905.216 bytes, SHA-256
`5a472886e58f3cbfa8a00dd18fd3a13d6bfce7bf056e08b3c3b4021138efa4d4`.

Feedback de um tester do grupo Xbox Brasil: o personagem ficava
meio no canto da tela e os controles eram confusos. Correções:

- **Câmera centrada**: personagem, veículo e helicóptero ficam no
  **meio horizontal da tela** em todos os modos, inclusive mirando
  (antes o deslocamento de ombro de 1,15 m jogava o personagem
  para o canto ao mirar). Mirando, a câmera recua um pouco e a
  cabeça fica abaixo da mira, sem tapar o centro. A mira continua
  alinhada com o tiro (teste de crosshair da suíte).
- **Câmera acompanha o veículo**: dirigindo para frente com o
  analógico direito parado, a câmera volta sozinha para trás do
  carro/heli; mexer no analógico assume na hora.
- **Controles padrão GTA, sem remover os antigos**:
  - **Y** entra/sai de veículo e helicóptero (desde a v3.13,
    **só o Y**: X não entra nem sai).
  - **X** pula a pé.
  - Longe de carro, **Y** (toque) troca de arma e **segurar Y**
    guarda/saca, como antes; D-pad ←/→ sempre troca de arma.
- **Dicas de início em sequência**: uma linha discreta por vez
  (andar → câmera → entrar no carro com Y → mirar LT → atirar RT
  → mapa Back → pausa Start), avançando quando você faz a ação
  (ou após 14 s). Depois de completar, não aparecem mais
  (`dicas=1` no config). A tela de controles forçada na abertura
  saiu.
- **Tela CONTROLES organizada** por A PÉ / VEÍCULO / HELICÓPTERO /
  GERAL (Start → CONTROLES).
- Sem rádio/pasta `music` (v4.0/v4.1 descartadas; base é a v3.9).
  Protocolo multiplayer continua v5.

## Novidades v3.9 (QUALIDADE + KERNEL fixos)

`default.xex` 897.024 bytes, SHA-256
`2f5d3957c0371adee9714538e89cc77bce71e8f717611f5f78ab908e163910d8`;
APK `CidadeLivre-3.9.apk` 856.910 bytes, SHA-256
`46547e86d5926f9678593d59ea36e81f1db511b8f3a503d80c7ddc996e9aeb3b`;
XEX de teste autodestrutivo 897.024 bytes, SHA-256
`beeb63cdd67caa3a4811bbee42630185aef75747fdd7387917142c83922759d4`.

Depois da foto do Arthur com **39 FPS, 360p, R16+B10** em
KERNEL+QUALIDADE (render caiu de 51 para 16 ms com a v3.8), ele
pediu para fixar nessa qualidade. Então:

- **Resolução sempre QUALIDADE**: 640×360 fixo no Xbox, 854×480
  fixo no celular, com contraste + sharpen na cópia para a tela.
  Sem AUTO, sem DESEMPENHO, sem queda dinâmica de resolução.
- **Saída sempre KERNEL** no Xbox (superfície 640×480 + scaler do
  console). A saída NATIVA foi removida (em 1080p media 16 FPS,
  R50+B12).
- **Menu inicial com 5 itens**: JOGAR SOZINHO, CRIAR SALA LAN,
  ENTRAR NA SALA LAN, ONLINE (OUTRA REDE) e MUDANCAS. Saíram
  RESOLUCAO e SAIDA TV, nos dois aparelhos.
- **Config antigo migrado sozinho**: se o
  `cidade-livre-config.txt` tiver `saida=nativa` ou
  `resolucao=desempenho` (ou qualquer valor), as linhas são
  ignoradas na abertura e apagadas do arquivo, preservando o
  último IP/código do online. Não precisa apagar nada na mão.
- Contador FPS (segurar Back) sem a letra do modo:
  `39FPS 360P R16+B10 640X480`.

## Novidades v3.8 (mais FPS na qualidade alta)

`default.xex` 897.024 bytes, SHA-256
`597f67ee063b309d695d6f510f5995ae7fbcb1aca224270719fdf78c2d7dae32`;
APK `CidadeLivre-3.8.apk` 856.910 bytes, SHA-256
`360fb1f76165a371f5496a3f67e97ba81c48f2babe506720f8262d4154688a9f`;
XEX de teste autodestrutivo 901.120 bytes, SHA-256
`6d874acc173f353b8b5734f034356f94369cd12a5214789aafd89f81b77ebbd0`.

Foto do Arthur na v3.7: **~16 FPS, 360p, R51+B9** no modo
QUALIDADE — o render (R) dominava, o blit (B) estava ok. A
resolução **continua 640×360**; o desenho é que ficou leve:

- **Frustum culling de verdade**: blocos, prédios, props, árvores,
  postes, veículos e pedestres fora da câmera (atrás/ao lado) são
  descartados antes de qualquer triângulo. Antes, tudo num raio
  era enviado em todas as direções — metade atrás da câmera.
- **Chão em faixas**: água/areia viraram anéis fora da cidade e o
  asfalto virou as faixas das ruas entre os quarteirões. Antes
  eram 3 quads de tela quase cheia empilhados embaixo de tudo
  (~3× os pixels da tela só de teste de profundidade).
- **Fog em blocos de 8 px** (antes por pixel): a cor da neblina
  muda devagar na tela; o teste do asfalto azul continua em 0.
- **Rasterizer sem divisão por linha** (edge-walking), blend de
  cor empacotado, cantos transformados uma vez por quad/caixa,
  céu preenchido em pares de 64 bits e `-ffp-contract=fast`
  (instruções `fmadd` do Xenon).
- **LOD de detalhe distante**: janelas/faixas/árvores/postes/
  props pequenos só aparecem mais perto (a neblina começa a
  65 m; detalhe a 110 m era meia dúzia de pixels apagados).
  Carros estacionados e o horizonte de prédios continuam longe.

Medição no PC (cena central pesada, 640×360, 8 direções):
**3,93 → ~2,1 ms/frame (−46%)**; pixels testados 788 mil →
528 mil; triângulos 1.836 → 1.496. No Xbox quem confirma é o
contador: o R deve cair bem dos 51 ms da foto (se cair na mesma
proporção do PC, algo como R~27+B9, perto de 27 FPS — estimativa,
não promessa). AUTO e DESEMPENHO ganham junto. Threads do Xenon
existem no xexkit (`ExCreateThread`), mas não foram usadas: sem
teste em hardware, o risco de travar não compensa agora.

## Novidades v3.7 (ícones no minimapa e no mapa grande)

`default.xex` 892.928 bytes, SHA-256
`5c285998df0b903fe63d8cdda00cded937159f2ced6a7c781a1da1c8f8478f27`;
APK `CidadeLivre-3.7.apk` 840.526 bytes, SHA-256
`c4d25a177b3ccb4cc7db7e0e6ec857164078908a526fc49a22e690c4b883fad1`;
XEX de teste autodestrutivo 892.928 bytes, SHA-256
`89c85690259f25fe080344f0463f3a8590c378f48a9ab75fced0a54f5183ca9e`.

Pedido do Arthur: cor sozinha confundia. Agora cada lugar é um
**desenho reconhecível**, com fundo escuro e contorno claro, no
minimapa e no mapa grande:

- **Pistola** = loja de armas; **hambúrguer** = loja de comida;
  **casa** = casa; **roda/pneu** = garagem; **chave inglesa** =
  oficina; **H** = heliponto; **bandeira xadrez** = corrida;
  **$** = policial corrupto (suborno).
- Trabalhos têm símbolo próprio: **caixa** (entrega), **táxi**,
  **sirene** (perseguição), **alvo** (caçada) e **escudo**
  (escolta). O **objetivo** continua o losango ciano.
- Os ícones ficam **sempre em pé**: o minimapa gira com a câmera,
  mas os desenhos não inclinam junto. Tamanho discreto e legível
  de 144p a 360p; polícia/rival/aliado/veículos seguem pontinhos.
- A **legenda do mapa grande** (Back) mostra os desenhos de
  verdade, com casa e garagem separados.

## Novidades v3.6 (minimapa giratório, asfalto azul)

- **Minimapa novo, redondo e giratório.** Ele gira com a câmera e a
  sua seta fica **sempre apontando para cima** — o que está na sua
  frente está em cima no mapa, atrás está embaixo. As **ruas de
  verdade** são desenhadas (grade da cidade, avenidas a cada 3
  quarteirões mais claras) sobre os quarteirões escuros, com fundo
  semitransparente. O **N** anda na borda mostrando onde fica o
  norte. Ícones menores e discretos, sem nomes: casa azul, lojas
  verde/roxa, oficina laranja, heliponto amarelo, corrida amarela,
  policial corrupto dourado, polícia azul, rival vermelho, aliado
  verde, objetivo ciano e P2 laranja — objetivo, corrida e P2
  **grudam na borda** na direção certa quando estão longe.
- **Zoom automático suave**: perto a pé (~78 m), mais longe
  dirigindo conforme a velocidade (até ~215 m) e mais longe ainda
  no helicóptero conforme a altitude (até ~285 m). O **mapa grande**
  (toque no Back) continua com o norte fixo para cima.
- **Corrigido o asfalto azul piscando** ao virar a câmera. Causa:
  o chão é um quad gigante; a neblina era calculada pela distância
  média dos vértices (centenas de metros = cor da neblina, azul
  claro) e o recorte só no plano próximo deixava vértices atrás da
  câmera, quebrando a precisão do rasterizador em certos ângulos —
  o asfalto sumia e o céu azul aparecia. Agora os triângulos são
  recortados nos 4 lados da tela e a **neblina é por pixel**, pela
  distância real de cada pixel.

## Novidades v3.5 (estacionados, farol, abertura)

Correções dos três problemas relatados na v3.4:

- **Carros estacionados são veículos de verdade.** Chegue perto de
  qualquer carro/moto parado (rua, loja, estacionamento) e toque
  **Y** (celular: **ENTRAR**): ele vira o seu veículo com o mesmo
  tipo e cor, dá para dirigir, sair, reentrar, guardar na garagem e
  levar na oficina. O dano fica nele enquanto ele existir. Roubar um
  estacionado dispara o **alarme** (pisca-setas + som), provoca
  rivais/polícia mesmo de arma guardada e tem 35% de chance de
  ganhar 1 estrela. A vaga vazia ganha outro carro depois de ~90 s,
  só quando você estiver longe (nunca aparece na sua frente).
- **Farol só com o motor ligado.** Carro estacionado ou abandonado
  fica com farol, lanterna e cone de luz **apagados** dia e noite.
  Entrar acende (à noite), sair apaga. Trânsito dirigindo, corrida,
  perseguição/escolta e o carro do P2 seguem com farol aceso.
- **Abertura sem tela preta longa.** A causa: tudo rodava antes do
  primeiro frame (gerar a cidade, carregar o save e abrir o socket
  de rede, que no Xbox pode travar por segundos). Agora a tela
  **CARREGANDO** com a logo do Caju e barra de progresso aparece
  logo após o vídeo abrir, antes do trabalho pesado, e cada etapa
  (cidade → progresso → rede) atualiza a barra. Se a rede demorar,
  você vê a tela de carregamento, não preto.

## Novidades v3.4 (guardar arma, resolução, código-fonte)

### Guardar a arma (não receber ataques)

- **Segure Y** (toque rápido continua trocando de arma). No celular,
  botão **GUARDAR** (vira **SACAR** quando guardada). HUD mostra
  **GUARDADA**, a arma some da mão e a mira some: não dá para atirar,
  mirar nem atirar dirigindo.
- Guardada: **rivais te ignoram** (passeiam como civis) e a **polícia
  não atira** — mas se estiver procurado ela **persegue e prende**
  igual, e o **nível de procurado cai mais rápido** (0,12/s depois de
  6 s, mesmo com polícia perto; antes era 0,06/s depois de 18 s sem
  ser visto). **Tanque e helicóptero da polícia seguram o fogo**
  (tanque também não atropela/empurra).
- **Provocar reativa por 12 s** mesmo guardada: sacar a arma, bater
  em NPC (tiro/atropelar), **roubar carro do trânsito**, explodir
  algo (RPG/C4/granada), atirar com o helicóptero. **Alvos de missão
  seguem hostis**: turma da caçada e emboscada da escolta atiram
  mesmo com a arma guardada; o carro da perseguição continua fugindo.
- **Aliados seguram o fogo** enquanto você está guardado, exceto
  defendendo contra alvos de missão/provocação. No multiplayer o P2
  vê você sem arma (protocolo v5: **par v3.4 + v3.4 obrigatório**).

### Resolução: menu RESOLUCAO (AUTO / QUALIDADE / DESEMPENHO) — removido na v3.9

> **Nota v3.9:** este menu não existe mais; QUALIDADE+KERNEL são
> fixos (ver Novidades v3.9). O texto abaixo é o registro da v3.4.

Na tela inicial, **RESOLUCAO** alterna entre três modos e vale
**na hora, sem reiniciar** (fica salvo no config; valores antigos
`economia`/`alta` continuam lidos):

- **AUTO** (padrão): resolução dinâmica mirando ~30 FPS (v2.2).
- **QUALIDADE**: fixa o tier máximo (**640×360** no Xbox, 854×480 no
  celular) sem cair nunca + **contraste e sharpen** na cópia para a
  TV, para compensar o borrão do scaler. O FPS pode cair em cena
  pesada — é a troca que você está pedindo.
- **DESEMPENHO**: teto 426×240 com política mirando 60 FPS.

O contador (segurar **Back**) agora termina com a letra do modo:
`30FPS 360P R12+B3 640X480 Q` (A/Q/D). Para comparar: mesmo lugar,
mesma câmera, anote FPS/R+B em AUTO, depois QUALIDADE (360P fixo) e
DESEMPENHO (240P). Blit também ganhou: linhas de letterbox puladas
(no kernel são 25% do plano) e escrita de 64 bits por par de pixels.

Limite honesto (não mudou): sem GPU no xexkit, o desenho é por
software na CPU; a superfície kernel tem 640 de largura, então
640×360 é o teto útil no modo liso. Saída **NATIVA** continua
experimental e lenta em 1080p (B=23 ms medido); se testar, deixe o
console em **720p**.

### Código-fonte

Junto com esta versão sai **`cidade-livre-codigo-fonte-v3.4.zip`**:
`src/`, `android/` (sem toolchain baixada), `host/`, `relay/`,
`Makefile`, `xex.toml`, este README e **`CODIGO.md`** (estrutura,
onde mudar armas/preços/cidade/NPCs/trabalhos, como compilar XEX e
APK, testes no PC, créditos 1616Arth + Caju).

## Novidades v3.3 (missões e trabalhos)

Dinheiro agora tem como ganhar: **5 trabalhos repetíveis**, cada um
com **nível próprio de 1 a 10** (sobe a cada 2 conclusões: destino
mais longe, dificuldade maior, paga mais). Comece de dois jeitos:

- **Start → TRABALHOS** (de qualquer lugar): lista com nível,
  conclusões e pagamento típico de cada trabalho; D-pad escolhe,
  **A** começa, **B** volta. No celular: **PAUSA → TRABALHOS** com
  as setas **^/v** e **OK/VOLTAR**.
- **Marcadores no mundo**: losangos coloridos perto do centro da
  cidade (também no mapa grande, Back). Chegue perto, devagar ou a
  pé, e aperte **RB** (celular: **PAGAR**).

Um trabalho por vez. O objetivo é uma **linha discreta no topo da
tela** (nome + distância + tempo) e um **losango ciano no minimapa**
(grudado na borda apontando o caminho) e no mapa grande — o HUD
continua minimalista. **Cancelar:** segure **D-pad ↓** por 1 s
(celular: segure **DISP**) ou Start → TRABALHOS → CANCELAR. Falha
por tempo esgotado, morte ou prisão; a mensagem diz o motivo e
**Start → TRABALHOS** tenta de novo. Dentro de loja o relógio do
trabalho pausa (o mundo da rua espera). No multiplayer os trabalhos
são **locais de cada jogador** (marcadores e NPCs não sincronizam),
como corrida e aliados.

| Trabalho | Como é | Paga típico NV1 → NV10 |
|---|---|---|
| **ENTREGA** (ciano) | Pegue o pacote no marcador e entregue do outro lado da cidade contra o tempo. **Bônus frágil +$60** se não bater o veículo; sobra de tempo também paga. A pé ou de veículo (não de helicóptero). | ~$210 → ~$650 |
| **TAXI** (amarelo) | Busque o passageiro (precisa de veículo, pare do lado), leve ao destino. **Taxímetro** roda com a distância; **gorjeta** cai a cada batida. O passageiro comenta a viagem. Sair do carro faz ele esperar. | ~$200 → ~$620 |
| **PERSEGUICAO** (vermelho) | Um carro foge pelas ruas (mais rápido e resistente nos níveis altos). **Pare ele**: batendo, atirando (a polícia pode entrar na briga) até ele ficar bem danificado/parado, antes do tempo acabar ou ele sumir (>260 m). | ~$280 → ~$820 |
| **CACADA** (roxo) | Turma rival marcada num ponto da cidade; elimine todos. Níveis altos têm **ondas** (até 3) e rivais mais resistentes. **Aliados ajudam** atirando junto. | ~$260 → ~$780 |
| **ESCOLTA** (verde) | Uma van verde dirige sozinha até o destino; siga e **proteja ela das emboscadas** de rivais pelo caminho. Se você ficar muito para trás ela espera; pagamento cai conforme o dano dela. | ~$290 → ~$850 |

- **Sequência:** terminar trabalhos um atrás do outro dá **bônus de
  +8% por sequência, até +40%** (falhar ou cancelar zera). O recorde
  de sequência fica salvo e aparece no menu TRABALHOS.
- **Desbloqueio NV5:** ao chegar no nível 5 de um trabalho, um
  veículo aparece na **garagem da casa** (se houver vaga): van de
  entrega ciano (ENTREGA), sedã amarelo táxi (TAXI), esportivo
  (PERSEGUICAO), hot rod roxo (CACADA) ou van blindada verde
  (ESCOLTA).
- **Progresso salvo:** nível, conclusões e total ganho de cada
  trabalho + sequência vão no save (linhas `job`/`jobstreak`,
  tolerantes: save antigo sem elas carrega normal, nível 1). A pausa
  (Start) mostra os níveis: `TRABALHOS ENT1 TAX1 PER1 CAC1 ESC1`.
- Pagamento pensado junto dos preços do jogo (armas $200–$3.000,
  oficina $150–$800): um trabalho paga uma arma simples no começo e
  quase um RPG no nível 10 com sequência.

## Novidades v3.2 (online sem abrir porta + relay/túnel)

O Arthur criou a sala online, o IP público apareceu (STUN OK, sem
CGNAT), mas o roteador não respondeu ao UPnP
(`UPNP FALHOU (SEM RESPOSTA DO ROTEADOR)`). A v3.2 ataca isso de
quatro jeitos — menu inicial → **ONLINE (OUTRA REDE)**:

### 1) Direto sem abrir porta (hole punch) — tente primeiro

- Quem cria: **CRIAR SALA DIRETO**. A tela mostra
  **`PASSE ESTE IP:PORTA: x.x.x.x:porta`** (endereço público mapeado
  pelo NAT, descoberto via STUN) + **código**.
- Quem entra: **ENTRAR DIRETO**, digita **IP:PORTA + código** igual
  (porta `00000` = 27960). Os dois mandam sondas um para o outro e
  furam o NAT dos dois lados; quem cria aceita o amigo de qualquer
  porta de origem com o código certo e trava no endereço aprendido.
- Se não fechar em ~15 s, quem cria aperta **X** na tela da sala e
  digita o **IP:PORTA público de quem vai entrar** (ele descobre o
  dele criando uma sala direta só para ver a tela, ou em site de
  "meu IP" + porta que o jogo mostrar). Aí o furo é dos dois lados.
- A tela mostra o palpite de NAT (dois servidores STUN comparados):
  **CONE** = hole punch tende a funcionar; **SIMÉTRICO** = pode
  falhar — nesse caso use o relay (item 3).

### 2) UPnP reforçado + NAT-PMP/PCP + manual

- O pedido de abertura agora tenta **multicast e unicast** para os
  gateways prováveis (`.1`/`.254` da rede), com **vários alvos SSDP**
  (InternetGatewayDevice 1/2, WANIPConnection, WANPPPConnection,
  rootdevice) e mais tempo — e, em paralelo, **NAT-PMP** e **PCP**
  (UDP 5351), que muitos roteadores falam mesmo com UPnP desligado.
- A tela mostra a **etapa** (`SSDP`, `IGD ACHADO`, `SOAP`,
  `NAT-PMP`, `PCP`...), o **gateway** e o tipo de NAT, para foto de
  diagnóstico.
- Manual continua valendo: página do roteador (gateway da tela) →
  redirecionamento/port forwarding/servidor virtual → regra
  **UDP 27960 → IP LOCAL** mostrado na sala. Com a porta aberta,
  passe `IP:27960` + código.

### 3) Relay (túnel, efeito VPN)

O Xbox não roda cliente VPN sozinho, então o "túnel" é um relay:
um PC/VPS com IP público roda o script do pacote e os dois conectam
nele "para fora" — **ninguém abre porta em casa**.

```sh
python3 relay/cidade-livre-relay.py     # UDP 27961, só stdlib
```

- Quem cria: **CRIAR VIA RELAY** → IP do relay (porta `00000` =
  27961) + código. Quem entra: **ENTRAR VIA RELAY**, mesmo IP +
  mesmo código. A tela confirma `RELAY RESPONDEU: SIM` e quantos
  estão na sala; HUD mostra `RELAY <ping>MS`.
- Só o relay precisa da **UDP 27961** aberta (VPS: firewall; PC de
  amigo: redirecionar no roteador dele). Detalhes e segurança em
  [`relay/README.md`](relay/README.md). O código é trava simples,
  não senha; máx. 2 por sala, com limite de taxa e expiração.

### 4) AJUDA ONLINE no jogo + PC ponte

- **ONLINE → AJUDA ONLINE / VPN / DIAGNÓSTICO**: caminhos ranqueados
  (hole punch → manual → relay → PC ponte) e diagnóstico ao vivo
  (IP local, gateway, público:porta, NAT, etapa do mapeamento).
- **PC ponte**: XLink Kai/ZeroTier/Tailscale num PC de cada rede com
  ponte para a LAN pode carregar o modo **LAN** (broadcast UDP
  27960) — depende da VPN encaminhar broadcast, **não testado**. Sem
  ponte, tente o IP da VPN em **ENTRAR DIRETO**.

> **Par v3.2 + v3.2 obrigatório** (protocolo v4: PUNCH + relay).
> Limites honestos: hole punch pode falhar com NAT simétrico dos
> dois lados ou CGNAT de quem cria; relay depende de alguém rodar o
> script com IP alcançável; NPCs/trânsito continuam locais.

## Novidades v3.1 (créditos, trânsito, veículos, oficina)

### Veículos variados (10 tipos)

Cada tipo tem modelo 3D próprio e comportamento próprio (velocidade,
aceleração, aderência, vida, tamanho e som do motor). Ao entrar, o
nome aparece discretamente na tela.

| Veículo | Estilo |
|---|---|
| Hatch popular | O de sempre: equilibrado |
| Sedã | Um pouco maior e mais resistente |
| Esportivo | Baixo, com aerofólio: o mais rápido, mas frágil |
| Clássico | Arredondado, com rabo-de-peixe e cromados: lento e tanque |
| Hot rod | Motor exposto, rodas traseiras gordas, chama no escape: acelera absurdo, escorrega nas curvas |
| Caminhão | Cabine + baú: lento, vida enorme, empurra tudo |
| Van | Caixote espaçoso, meio-termo |
| Moto | Ágil e frágil |
| Viatura / Van da polícia | Variantes policiais com giroflex |

O trânsito e os carros estacionados misturam os tipos (populares e
sedãs são os mais comuns; esportivo, hot rod e caminhão são raros).
A corrida agora é contra um **esportivo laranja** e um **clássico
roxo**. No multiplayer o outro jogador vê seu tipo de veículo, cor,
rodas e a chama do nitro.

### Trânsito inteligente e fluído

- Cada carro anda na **faixa da direita**, na velocidade do seu tipo
  (caminhão devagar, esportivo mais rápido).
- **Distância de segurança**: freia atrás do carro da frente (luz de
  freio acende), forma fila sem bater.
- **Cruzamentos**: diminui, dá preferência a quem está cruzando ou
  chegou primeiro, **seta piscando** ao virar, e não entra se a saída
  estiver bloqueada (sem engarrafamento travado).
- Freia para **pedestre e para você** atravessando (e buzina).
- **Ultrapassa** carro parado/lento pelo meio da rua quando está
  livre; senão espera na fila.
- Desvia de carros estacionados, se recupera de ré se ficar preso e
  o fluxo se mantém (carros longe são reciclados).
- Medido no host: simulação de 60 s com 11 motoristas — velocidade
  média ~5,7 m/s na cidade densa, 10 eventos de colisão, nenhum
  carro travado para sempre.

### Oficina (pequenas alterações no seu veículo)

Duas **oficinas** laranjas na cidade (ícone de chave no minimapa e
no mapa grande; uma a noroeste da casa, outra a sudeste). Entre de
veículo na área coberta e aperte **RB** (celular: botão PAGAR/RB;
no menu, setas/OK/VOLTAR da tela):

| Alteração | Preço | Efeito |
|---|---|---|
| Pintura (12 cores, prévia ao vivo) | $150 | Cor nova (só paga ao confirmar com A) |
| Rodas (originais/esportivas/cromadas) | $200 | Visual + aderência |
| Motor nível 1 / 2 | $400 / $800 | +aceleração e velocidade máxima |
| Freios nível 1 / 2 | $250 / $500 | Freia bem mais forte |
| Blindagem leve nível 1 / 2 | $350 / $650 | +45 de vida por nível, menos dano |
| Nitro (instalar / recarregar) | $600 / $150 | **Segurar B** acelera com chama azul (v3.12); HUD mostra a carga |
| Reparo | conforme o dano | Vida cheia |

As alterações ficam **salvas com o veículo na garagem da casa**
(guardar e tirar mantém pintura, rodas, motor, nitro e carga) e o
save antigo continua carregando. Sair sem confirmar desfaz a prévia
de pintura/rodas não paga.

> **Par v3.1 + v3.1 obrigatório** no LAN/online: o protocolo mudou
> (tipos de veículo e alterações). NPCs/trânsito continuam locais.

## Novidades v3.0 (lojas por dentro, arsenal, save)

### Interior das lojas (armas e comida)

- Chegue perto de uma loja a pé e aperte **RB** (celular: botão
  PAGAR/RB): você **entra** na loja. Dentro tem piso, paredes, teto
  com luminárias, **balcão**, **atendente** e luz quente (mesmo à
  noite). As 2 lojas de armas e as 2 de comida compartilham o
  interior, com variação de cor.
- **Loja de armas**: uma **vitrine para cada arma** (modelo 3D +
  etiqueta de preço) e uma de **colete**. Encoste na vitrine e aperte
  **RB**: primeira vez compra a arma (já vem com munição), depois
  compra **pacote de munição**. Sem tiroteio dentro da loja.
- **Restaurante**: cardápio no balcão — **lanche $20 (+30 vida)**,
  **refresco $20 (+18)**, **refeição $40 (+65)** e **banquete $60
  (vida cheia)** — com mesas e cadeiras.
- **RB/X na porta** sai exatamente no ponto da rua onde você entrou.
  Polícia e NPCs **não entram**; o procurado espera lá fora (não
  diminui dentro da loja). No multiplayer, o P2 te vê parado na
  porta enquanto você está dentro.

### Arsenal: 9 armas, cada uma com estilo

| Arma | Preço | Munição | Estilo |
|---|---|---|---|
| Pistola | $200 | 30 / $40 | Equilibrada: dano 26, alcance médio |
| Submetralhadora | $600 | 90 / $70 | Rajada rapidíssima, dano baixo, espalha se segurar o gatilho |
| Escopeta | $700 | 12 / $60 | 8 projéteis, dano enorme de perto (empurra), inútil depois de ~18 m, recarga lenta 1,1 s |
| Sniper | $1.500 | 8 / $120 | **LT abre mira telescópica com zoom**, dano 90 a 200 m+, balança a mira (agachar firma), tiro lento 1,6 s |
| RPG | $3.000 | 2 / $250 | Foguete explosivo de longe com rastro de fumaça, recarga 2,2 s, machuca você de perto |
| Granada | $150 | 3 / $60 | Explosiva em arco |
| Molotov | $150 | 3 / $60 | Fogo no chão |
| C4 | $800 | 2 / $150 | Planta no chão (até 4), **RB detona** de longe |
| Fumígena | $250 | 3 / $50 | Nuvem de fumaça que **cega NPCs** (não atiram através dela) |
| Colete | $300 | — | Vitrine própria na loja de armas |

- Cada arma tem **modelo próprio na mão e na vitrine**, som próprio e
  abreviatura no HUD. **Y/D-pad** alterna só entre as armas que você
  tem; munição de cada uma fica salva. Você já começa com pistola,
  submetralhadora, escopeta, granada e molotov; sniper, RPG, C4 e
  fumígena são compradas. Se for preso, perde as armas compradas.
- **Drive-by** (atirar do veículo com RB) só com pistola e
  submetralhadora. Armas pesadas chamam mais atenção da polícia.
- Multiplayer: sniper, RPG, C4 (plantar e detonar) e fumígena do P2
  funcionam dos dois lados. **Atualize os dois lados para v3.0.**

### Save e dinheiro (bug corrigido)

- O bug: dinheiro editado acima de ~2,1 bilhões transbordava o número
  inteiro antigo, virava negativo e **bloqueava qualquer compra**.
- Agora o dinheiro tem teto de **$999.999.999**, compras funcionam com
  qualquer saldo e o HUD mostra valores grandes abreviados
  (`$12.3K`, `$1.2M`, `$999.9M`).
- O save ganhou uma linha de **verificação** (`check`). Se você editar
  o arquivo na mão, o jogo **carrega mesmo assim**, só limita valores
  absurdos a faixas sãs (dinheiro, colete, munição) — sem travar
  compra e sem apagar progresso. Save antigo (5 munições) carrega.

## Novidades v2.9 (HUD minimalista)

O Arthur mandou foto da TV e achou a tela poluída — com razão: o HUD
antigo cobria ~24% da tela em 360p (29% em 144p). O novo cobre
**~6% em 360p** e **~11% em 144p** (medido pixel a pixel no host, com
contador FPS, mensagem e 3 estrelas na tela).

- **Sem painel grande**: saiu o título "CIDADE LIVRE", a faixa da arma
  e a faixa "ZONA SEGURA". Canto superior esquerdo agora é só
  **dinheiro + estrelas** (só se procurado), **barras finas** de vida e
  colete (colete só se tiver), pontinhos verdes de aliados e um
  pontinho "SEGURA/PROTEGIDO" pequeno quando vale.
- **Arma pequena** no canto inferior direito, abreviada
  (`METR x94`, `PIST`, `ESCOP`...). Velocidade só aparece dirigindo;
  no helicóptero, altitude e foguete no mesmo lugar.
- **Minimapa ~30% menor e transparente**, borda fina, **sem nomes**:
  só ícones/pontos (casa azul, H, $, corrida amarela, lojas coloridas)
  e o N pequeno. Os nomes continuam no **mapa grande** (Back), que é
  para isso.
- **Relógio** pequeno embaixo do minimapa; ping do LAN/online numa
  linhazinha (`LAN 12MS`) — TX/RX foi para o menu de pausa.
- **Contador FPS** numa linha só, pequena, no topo (segurar Back
  liga/desliga, como antes).
- **Avisos discretos**: prompt contextual pequeno embaixo no centro,
  mensagens viraram um aviso que **some aos poucos** no topo, sem caixa
  atrás. Contagem da corrida continua grande; a faixa da corrida ficou
  compacta. Cruz da mira menor (pontinho + risquinhos) e vinheta de
  dano mais suave.
- **Nomes dos lugares discretos**: CASA, GARAGEM, CORRIDA, MUNICAO, H
  e $ pequenos e **somem com a distância** (texto só de perto; de longe
  ficam os marcadores coloridos e o minimapa). Marcadores flutuantes
  (losangos da casa/lojas) menores e só de perto. Nome do P2 pequeno.
- **Celular**: botões de toque menores e mais transparentes, e
  **esmaecem quando você fica sem tocar** (voltam ao encostar). A área
  de toque continua do mesmo tamanho.
- Nada de informação se perdeu: o **menu de pausa** (Start) mostra
  dinheiro, vida, colete, arma/munição, aliados e horário em detalhe.

## Novidades v2.8 (cidade maior e detalhada, pausa, changelog)

### Cidade 18×18 (antes 12×12)

- A cidade cresceu de **12×12 para 18×18 quarteirões**: de 576×576 m
  para **864×864 m** (2,25× a área). O **centro original ficou no mesmo
  lugar** — casa, garagem, spawn, lojas e helipads antigos continuam
  nas mesmas coordenadas, e o **save antigo carrega** (posição, dinheiro
  e garagem) sem migração.
- Cada quarteirão normal agora tem **2 a 4 prédios** com **becos/frestas
  atravessáveis** entre eles (4–6 m de largura, piso escuro, caçamba,
  cerca com vão no fundo): dá para cortar caminho a pé, fugir da polícia
  pelos becos e pousar o helicóptero nos telhados variados. A colisão
  segue exatamente os prédios — sem parede invisível.
- Ruas mais detalhadas: **calçadas e meios-fios**, **faixas tracejadas**
  no meio das ruas, **faixas de pedestre** nos cruzamentos, **vitrines
  com toldo** no térreo de vários prédios, **caixas de ar e caixas
  d'água** nos telhados, **carros estacionados**, árvores e floreiras.
- Novos tipos de quarteirão: **praças com fonte** e **estacionamentos**
  com vagas marcadas, além dos parques.
- Pontos espalhados pela cidade maior: **5 helipads** (antes 3),
  **2 lojas de comida + 2 de armas** (antes 1+1), **5 policiais
  corruptos** (antes 3) e **percursos de corrida mais longos**
  (~1,9–2,3 km, antes ~1,4 km). Minimapa e mapa grande reescalados —
  no mapa grande dá para ver os prédios e os becos de cada quarteirão.
- Desempenho: prédios/props só são desenhados nos quarteirões perto da
  câmera (culling por distância) e janelas/vitrines só de perto, para o
  custo de frame ficar parecido com o da cidade menor.

### Menu de pausa (Start)

- **Start** abre o menu de pausa: **CONTINUAR / TRABALHOS / MAPA /
  MUDANCAS (changelog) / CONTROLES / CREDITOS / VOLTAR A TELA
  INICIAL / SAIR DO JOGO**
  (D-pad + A, B ou Start volta; no celular, botões PAUSA + setas/OK/VOLTAR).
- No solo o mundo pausa; no **multiplayer o mundo continua** atrás do
  menu (o menu avisa) e seu personagem fica parado.
- **VOLTAR A TELA INICIAL** salva o progresso, desconecta do LAN/online
  (avisa o outro jogador) e volta ao menu inicial — dá para criar/entrar
  em outra sala **sem reiniciar o jogo** (antes precisava reiniciar).
- **SAIR DO JOGO** salva e fecha; o atalho Back+Start segurado continua
  valendo.

### Changelog dentro do jogo

- Tela **MUDANCAS DO JOGO** com o resumo de todas as versões, da v2.9
  até a v1.0. Rola com D-pad (cima/baixo linha, esquerda/direita página)
  ou analógico esquerdo; B volta.
- Acessível pelo menu de pausa **e pela tela inicial** (nova opção
  **MUDANCAS (CHANGELOG)** no menu de abertura).

## Novidades v2.7 (dia/noite, mapa grande, dano de queda, suborno)

### Dia e noite

- Ciclo completo em **~8 minutos** de relógio real (começa às 08:00):
  manhã → pôr do sol laranja (~18:30) → noite → nascer do sol (~06:30).
- Céu, neblina e iluminação da cena mudam juntos; **sol e lua** cruzam o
  céu e à noite aparecem **estrelas**.
- À noite: **janelas acesas** nos prédios, **postes de luz** nos cruzamentos
  com brilho no asfalto e **faróis** nos carros/motos.
- **Relógio HH:MM** no HUD (na v2.9, pequeno embaixo do minimapa).
- No LAN/online o horário de quem criou a sala vale para os dois.

### Mapa grande (tela cheia)

- **Toque no Back** abre/fecha o mapa da cidade inteira (norte para cima):
  você, P2, casa/garagem, helipads (H), corrida, lojas de comida/armas,
  policiais corruptos ($) e o checkpoint da corrida, com legenda.
- No solo o jogo **pausa** com o mapa aberto; no multiplayer o mundo
  continua andando atrás dele.
- **Segurar o Back** por mais de meio segundo liga/desliga o contador de
  FPS (antes era só tocar). No celular o botão virou **MAPA** (toque =
  mapa, segurar = FPS) e entrou o botão **PAGAR** (RB: loja/garagem/suborno).
- Atenção: na v2.7 era só a **tela** do mapa que ficou grande; a cidade
  em si cresceu na v2.8 (18×18 quarteirões).

### Dano de queda

- Queda de até **4 m**: nada. Acima disso dói cada vez mais: ~19 de dano
  caindo de 8 m, ~92 de 20 m, e do teto do helicóptero (70 m) é fatal.
  O colete absorve a parte dele, como nos tiros.
- Pousar em **telhado** conta como chão (dá para sair do heli no telhado
  e descer... com cuidado). Pulo normal não machuca.
- Se o helicóptero explodir com você dentro, você é **ejetado** e cai: o
  dano da queda é limitado (sobrevivível, como antes), além do dano da
  explosão.
- Queda alta faz barulho de impacto e a câmera dá uma baixada.

### Policiais corruptos (suborno)

- **3 policiais corruptos** parados em pontos fixos da cidade (uniforme
  escuro, **$ dourado** sobre a cabeça e no minimapa/mapa grande).
- Chegue perto (a pé ou de carro devagar) e aperte **RB**: paga
  **$150 por estrela** de procurado (mínimo $150) e a ficha fica **limpa
  na hora** — polícia, tanque e helicóptero policial vão embora.
- Cada corrupto tem **60 s de espera** depois de um suborno. Sem estrelas
  ou sem dinheiro ele recusa (a mensagem explica).
- Ele não atira nem prende. Se você matar um, ganha procurado e ele volta
  ao ponto dele depois de 45 s.

## Novidades v2.6 (alcance dos inimigos + diretor de NPCs)

O problema relatado: os inimigos atiravam de muito longe e, mesmo no
teto de altura do helicóptero (70 m), a turma acumulada embaixo ainda
causava muito dano. Antes, rivais/polícia atiravam a até 42 m
**horizontais, sem checar altitude**, com dano cheio — embaixo do
helicóptero eles acertavam do chão. Agora:

- **Armas leves de chão:** alcance duro de **38 m em 3D** (contando a
  altura) e **nenhum tiro em alvo acima de 30 m** de altitude. Voar
  baixo continua perigoso; no teto, o chão não te alcança. Além de
  18 m a precisão e o dano caem (a 38 m, ~45% do dano e cone de tiro
  bem mais aberto) e a cadência diminui.
- **Helicóptero da polícia:** alcance 55 m em 3D, com queda de
  precisão/dano além de 25 m. Ele continua sendo a ameaça no céu.
- **Tanque:** o canhão não eleva para alvo acima de **35 m**; no chão
  e em voo baixo continua igual.
- **Aliados:** alcance de 30 m com a mesma queda de precisão/dano
  além de 18 m. Suas armas não mudaram.
- **No máximo 4 inimigos atirando ao mesmo tempo** (os mais perto);
  os outros se reposicionam em vez de derreter você juntos. E no
  máximo ~9 hostis aglomerados perto de você: o excesso recua para
  um anel em volta.
- **Diretor de NPCs por altitude/velocidade:** com você alto
  (>25 m) ou muito rápido, a cidade de chão esvazia aos poucos —
  tetos caem de 5 rivais/9 civis/até 10 policiais/11 trânsito para
  **2/3/até 3/5**, os nascimentos ficam mais lentos e mais longe, o
  excesso se dispersa em ~10 s em vez de acumular embaixo do
  helicóptero, e NPC longe some mais cedo e pensa com menos
  frequência (menos CPU/memória). Ao descer, a cidade volta a encher
  aos poucos, sem aparecer todo mundo de uma vez na sua frente.
  Com você alto, a polícia de chão também não segura o nível de
  procurado — só o helicóptero da polícia faz isso.
- Explosão no chão não machuca mais helicóptero em altitude só por
  estar embaixo dele (distância da explosão agora é 3D).
- LAN, online, corrida, aliados e saída nativa **inalterados**;
  mesmo assim use o par v2.6 + v2.6.

## Novidades v2.5 (corrida e aliados)

Os dois últimos sistemas do jogo original que faltavam no port.

### Corrida

- O ponto de largada é o marcador **amarelo "CORRIDA"** no minimapa
  (rua a leste da cidade). Chegue de carro ou moto e aperte
  **D-pad cima** (no celular, botão **ALIADO**).
- Contagem **3-2-1-VAI** com o veículo segurado no grid, ao lado de
  **dois carros rivais** (laranja e roxo, como no original) que correm
  o mesmo percurso.
- São **8 checkpoints**: portão amarelo brilhante com pilar de luz e
  seta, marcador amarelo no minimapa (gruda na borda apontando o
  caminho) e faixa no topo da tela com checkpoint, tempo, posição e
  distância. Se dirigir para o lado errado por um tempo, o jogo avisa
  "SENTIDO ERRADO".
- Prêmio por posição, como no original: **1º $500, 2º $200, 3º $100**.
  O **recorde de cada percurso** fica salvo no save e aparece no
  prompt de largada. São **dois percursos** que alternam a cada
  corrida.
- Cancelar: sair do veículo ou segurar **D-pad baixo** por 1 s.
  Trânsito, rivais e polícia continuam ativos durante a corrida.
- No multiplayer (LAN/online) a corrida é **local de cada jogador**:
  os checkpoints e os carros rivais não são sincronizados.

### Aliados (gangue)

- Chegue perto de um pedestre a pé e aperte **D-pad cima** (celular:
  botão **ALIADO**) para recrutar por **$100**, até **3 aliados** de
  camisa verde, como no original. O contador "ALIADOS n/3" aparece
  embaixo do painel e eles são pontos verdes no minimapa.
- Eles seguem você em formação, correndo para acompanhar (se ficarem
  muito para trás, reaparecem perto), e **atiram nos rivais e na
  polícia** que estiverem por perto. Rivais e polícia também atiram
  neles quando estão mais perto que você. Seus tiros e explosões não
  machucam os aliados, e eles nunca atiram em você nem no outro
  jogador.
- Ao entrar num veículo ou helicóptero, os aliados **vão junto
  escondidos** (como no original) e descem ao seu lado quando você
  sai.
- Aliado que cai **volta pela casa em 30 s**, ainda recrutado.
  **D-pad baixo** (celular: botão **DISP**) dispensa o último aliado.
- Dentro da zona segura da casa eles seguram o fogo enquanto você
  estiver protegido; se você atirar de dentro, eles voltam a atirar.
- No multiplayer os aliados são **locais** (o outro jogador não os vê).

## Novidades v2.4 (saída nativa da TV sem derrubar o FPS)

O problema: no modo `SAIDA TV: NATIVA`, a CPU copia cada frame para a
superfície da TV (1920x1080 = 2,07 milhões de pixels) na memória
write-combined do console. O loop antigo decodificava a posição de
cada pixel no tile, lia dois mapas de origem e convertia a cor pixel
a pixel — foi o gargalo dos 13–14 FPS da v1.1 e continuava lento.

- **Blit novo:** plano pré-computado (um deslocamento de origem por
  pixel de destino, na ordem de endereços da superfície tiled) +
  cópia da imagem interna já convertida para o formato da tela. A
  conversão de cor roda uma vez por pixel **interno** (230 mil em
  640x360) em vez de uma vez por pixel da TV (2,07 milhões); o loop
  principal só lê o plano em sequência, busca o pixel convertido e
  escreve em sequência dentro de cada tile 32x32. As escalas inteiras
  são exatas: **640x360 -> 1280x720 é 2x** e **-> 1920x1080 é 3x**,
  sem reamostragem. No PC, o blit 1920x1080 caiu de 8,3 ms para
  1,3 ms por frame; no Xbox o ganho exato só o contador confirma,
  porque a memória write-combined continua recebendo os mesmos
  8,3 MB por frame.
- **Contador com diagnóstico (Back):** agora separa render e blit,
  ex.: `V2.4 30FPS 360P 26MS R12+B14 1920X1080`. **R** = atualizar +
  desenhar a cena; **B** = copiar para a TV. Se o FPS cair na saída
  nativa, fotografe o contador: R alto é cena pesada, B alto é a
  cópia para a TV. Detalhe: trabalho logo acima de 33 ms apresenta a
  cada 3 vsyncs = 20 FPS, então baixar o blit pode destravar 30 FPS
  de uma vez.
- **Aviso automático:** se a saída nativa ficar abaixo de 20 FPS por
  ~5 s, aparece "SAIDA NATIVA LENTA: VOLTE P/ KERNEL NO MENU". A opção
  do menu agora avisa `NATIVA (TESTE, LENTA 1080P)`. O padrão continua
  **KERNEL** (640x480 + scaler do hardware), que é o modo rápido e
  recomendado; a nativa vale mais a pena com o console configurado em
  **720p** nas definições de vídeo do Xbox. Para voltar: menu inicial
  -> `SAIDA TV: KERNEL` -> reiniciar o jogo (ou apagar
  `cidade-livre-config.txt` ao lado do XEX).
- Não há como pedir ao scaler do hardware uma superfície menor que a
  saída no modo nativo: ou é a superfície do kernel 640x480 esticada
  pelo scaler (modo KERNEL), ou a superfície do tamanho da TV com o
  scaler desligado (modo NATIVA). Por isso a otimização é no blit.
- LAN e online **inalterados** (mesmo protocolo da v2.3); mesmo assim
  use o par v2.4 + v2.4.

## Novidades v2.3 (online: jogar com Xbox/celular em OUTRA rede)

O System Link oficial do Xbox 360 (XSession) é uma API de jogos
comerciais e **não está disponível para homebrew** — nenhum título
feito com xexkit consegue aparecer no System Link de verdade. O
equivalente aqui é o mesmo jogo de 2 jogadores da v2.1/v2.2, mas com
conexão **direta pela internet** (UDP porta 27960), sem servidor: um
cria a sala online e passa o IP público + um código de 4 dígitos; o
outro digita IP + código e entra. Funciona Xbox+Xbox, Xbox+celular e
celular+celular, cada um na sua rede. O modo LAN continua igual.

### Opção A — direto por IP (recomendado)

1. Os dois instalam a **v2.3** (XEX novo no Xbox, APK novo no celular).
2. Quem cria: menu inicial → **CRIAR SALA ONLINE**. A tela mostra:
   - **CODIGO DA SALA** (4 dígitos, muda a cada sala);
   - **PASSE ESTE IP: x.x.x.x** — o IP público, descoberto via STUN;
   - o status do **UPNP**: o jogo pede ao roteador, sozinho, para
     abrir a porta UDP 27960. Se aparecer `UPNP OK`, não precisa fazer
     mais nada. Se `UPNP FALHOU`, a tela mostra a instrução manual:
     **ABRA UDP 27960 NO ROTEADOR P/ <IP local>** — entre na página do
     roteador (geralmente 192.168.0.1 ou 192.168.1.1), procure
     "redirecionamento de porta / port forwarding / servidor virtual",
     crie uma regra **UDP 27960 → IP local mostrado**, salve e volte
     para a tela da sala (pode precisar recriar a sala).
3. Quem cria passa para o amigo o **IP público + código** (por
   mensagem, foto da tela etc.).
4. Quem entra: menu inicial → **ENTRAR POR IP (ONLINE)**. Digite o IP
   e o código: no Xbox, D-pad cima/baixo muda o número, esquerda/
   direita move, **A confirma**, B volta; no celular aparece um
   teclado numérico na tela (APAGAR/VOLTAR/OK). O último IP+código
   fica guardado para a próxima vez.
5. Conectando, os dois começam juntos. HUD mostra
   `ONLINE P2 <ping>MS TX.. RX..`; a pausa mostra o IP do outro
   jogador. Quem entra não precisa abrir porta nenhuma (a conexão
   parte dele e atravessa o NAT dele); só quem cria precisa da porta
   aberta (UPnP ou manual). Código errado é recusado com
   "CODIGO ERRADO"; sala com 2 jogadores recusa o terceiro.

### Se não conectar

- **"SEM RESPOSTA: IP? UDP 27960 ABERTA? CGNAT?"** — confira, nesta
  ordem: IP e código digitados certos; quem criou continua na tela da
  sala (não voltou ao menu); `UPNP OK` ou regra manual UDP 27960
  apontando para o **IP local** que a tela mostra (se o Xbox trocar de
  IP local, a regra quebra — reserve o IP no roteador se puder).
- **CGNAT (internet sem IP público próprio):** se a tela de quem cria
  avisar `IP PUBLICO EM CGNAT` ou `... DIFERE DO UPNP`, a operadora
  coloca vários clientes atrás de um IP só e **ninguém de fora consegue
  conectar direto**, nem abrindo porta. Saídas: pedir IP público à
  operadora (às vezes é grátis, às vezes pago), trocar quem cria a
  sala (se o amigo tiver IP público, ele cria), ou usar a opção B/C.
- **Dois roteadores em série (double NAT):** o UPnP abre só no
  roteador de dentro; a porta também precisa estar aberta no de fora,
  ou coloque o de dentro em modo bridge/DMZ.
- Fotografe a tela da sala dos dois lados: código, IP público, linha
  UPNP, linha SOCKET, TX/RX e último erro dizem onde travou.

### Opção B — XLink Kai (não testado)

O XLink Kai normalmente tunela o tráfego do System Link oficial.
Nosso tráfego **não é** System Link oficial: é UDP broadcast comum na
porta 27960. Se o Kai (com um PC em cada rede, na mesma arena)
encaminhar esse broadcast, o modo **LAN** normal (CRIAR SALA LAN /
ENTRAR NA SALA LAN) funciona sem digitar IP — mas isso **não foi
testado** e pode simplesmente não encaminhar. A opção A é o caminho
suportado.

### Opção C — VPN de LAN virtual

ZeroTier/Tailscale (ou outra VPN) com **ponte para a LAN** dos dois
lados também pode carregar o broadcast do modo LAN, nas mesmas
condições da opção B: depende de a VPN encaminhar broadcast UDP
27960 entre as redes, o que varia por configuração. Sem ponte, use a
opção A com o IP que a VPN atribui ao aparelho de quem cria (digitado
em ENTRAR POR IP), se a VPN rotear UDP entre os aparelhos.

### Limitações honestas da v2.3

- NPCs, polícia e trânsito continuam **locais** (não sincronizados),
  como na v2.1/v2.2; sincronizam os dois jogadores, veículos/heli,
  tiros e dano entre vocês.
- Sem servidor de relay: se quem cria estiver atrás de CGNAT ou de
  roteador que não abre a porta, a conexão direta não fecha (ver
  acima). Quem entra atrás de CGNAT funciona normalmente.
- O código de 4 dígitos é só uma trava simples contra entrada
  aleatória na porta aberta, não é senha forte. O mapeamento UPnP é
  removido ao sair da sala/jogo; a regra manual no roteador fica até
  você apagar (pode deixar: só serve para este jogo na UDP 27960).
- O IP público é descoberto via STUN (stun.l.google.com) e o nome é
  resolvido via DNS 8.8.8.8; se a rede bloquear, a tela avisa
  "IP PUBLICO: NAO DETECTADO" e você pode passar o IP que aparece em
  sites tipo "meu IP" no celular.
- No Xbox, sockets de internet em homebrew dependem do privilégio
  "inseguro" do XEX (o mesmo do modo LAN, que já funcionou no teste
  real). Se o console recusar, a tela mostra os códigos na linha
  SOCKET/erro — fotografe e mande.

## Como instalar no RGH (Aurora/FSD)

1. Pegue o `default.xex` do pacote (ou compile, abaixo).
2. Copie para uma pasta própria no HD ou pendrive do console, por exemplo:
   - `Hdd1:\Games\CidadeLivre\default.xex`, ou
   - `Usb0:\Games\CidadeLivre\default.xex`
3. Na Aurora, adicione a pasta aos caminhos de scan (Content → Scan Paths) ou
   navegue até o `default.xex` pelo gerenciador de arquivos e execute. No FSD
   é o mesmo: adicione o caminho ou lance pelo File Manager.
4. O save é gravado **ao lado do XEX**, em `game:/cidade-livre-save.txt`
   (ou seja, `CidadeLivre\cidade-livre-save.txt` na pasta acima). Mantenha a
   pasta gravável.
5. **Versão de teste autodestrutiva**
   (`CidadeLivre-TESTE-autodestrutivo/default.xex`, pasta
   separada): mostra "VERSAO DE TESTE - APAGA AO SAIR" e, ao
   sair pelo jogo, apaga a si mesma + save + config da pasta
   dela. Copie antes se quiser guardar; desligar o console
   ou sair pelo Guide evita a exclusão. Não use na pasta do
   jogo normal.
6. Multiplayer v3.14: **os dois lados na v3.14** (protocolo
   v6); XEX/APK antigo não conecta. Quem cria a sala é o
   host e manda nos NPCs/clima (ver Novidades v3.14 — sync).

## Novidades v2.2 (mais resolução + fim do cerco na casa)

### Resolução maior no Xbox

- Nova escada de resolução interna: **640×360 → 512×288 → 426×240 →
  320×180 → 256×144** no Xbox (o celular pode subir até **854×480**).
  O jogo começa em 640×360, que preenche a largura da superfície do
  kernel (640×480) **1:1 na horizontal**, sem borrão de reamostragem; o
  scaler do hardware só estica na vertical. Se o tempo de CPU passar de
  ~30 ms sustentados, desce um degrau sozinho; com folga abaixo de
  ~17 ms, sobe de volta. A estimativa a partir do dado real da v1.3
  (56 FPS/240p/17 ms) é ~30 FPS em 360p nas cenas comuns — o contador
  (Back) mostra FPS, resolução interna, MS e o tamanho da superfície
  (ex.: `V2.2 30FPS 360P 26MS 640X480`) para confirmar no console.
- **Saída nativa experimental (Xbox, removida na v3.9):** no menu inicial, a 4ª opção
  `SAIDA TV: KERNEL/NATIVA (TESTE)` grava `cidade-livre-config.txt` ao
  lado do XEX e vale ao **reiniciar o jogo**. Nativa usa a resolução da
  TV/console: se o console estiver em **720p**, pode ficar mais nítido
  (blit 1280×720); em **1080p** tende a ficar lento (foi o gargalo da
  v1.1, 13–14 FPS). Se ficar lento ou estranho, volte para `KERNEL` no
  mesmo menu e reinicie (ou apague o `cidade-livre-config.txt`). Se a
  saída nativa falhar ao iniciar, o jogo cai sozinho para kernel.
- No celular, a 4ª opção do menu é `RESOLUCAO: ALTA/ECONOMIA`
  (economia limita a 426×240, para bateria/esquentamento); também vale
  ao reiniciar o app.

### Fim do cerco ao renascer perto da casa

- **Zona segura da casa** (raio ~28 m cobrindo casa, garagem e ponto de
  renascimento): rivais e policiais não entram, não atiram em quem está
  dentro e esperam do lado de fora com as armas abaixadas; tanque e
  helicóptero da polícia mantêm distância e não atiram para dentro.
  Atirar de dentro desliga a proteção por 10 s. Ficar dentro sem atirar
  limpa o nível de procurado em poucos segundos ("CASA SEGURA").
  O HUD mostra um pontinho **SEGURA** / **PROTEGIDO** pequeno (v2.9).
- **Ao morrer ou ser preso:** todos os hostis perto do renascimento/casa
  são removidos (voltam depois, longe), você renasce com **8 s de
  proteção** contra NPCs (atirar encerra) e 3 s contra o jogador LAN.
- **Kit de emergência:** ao renascer, pistola e metralhadora são
  completadas para pelo menos 36/60 balas. Na casa há uma **caixa de
  munição** verde gratuita (mesmo completamento, recarga de 60 s).
- Rivais/polícia nunca mais nascem a menos de 40 m da casa nem a menos
  de 30 m de você.

## Novidades v2.1 (multiplayer LAN Xbox + celular — TESTE)

Build de teste: 2 jogadores na mesma rede local, um no Xbox e outro num
celular Android com o APK `CidadeLivre-2.1.apk` (mesmo jogo, controles de
toque). Também funciona Xbox+Xbox ou celular+celular com o mesmo pacote.

### Como testar

1. Xbox e celular na **mesma rede Wi-Fi** (mesmo roteador; se o roteador
   tiver "isolamento de clientes/AP isolation", desligue — ele bloqueia
   os aparelhos de se enxergarem).
2. No Xbox, substitua o `default.xex` pelo da v2.1 (mantenha o save).
   No celular, instale o APK (permita instalar de fontes desconhecidas
   quando o Android perguntar; é um APK assinado com chave de debug,
   arm64 — celulares 32 bits não instalam).
3. Nos dois, o jogo abre num menu: **JOGAR SOZINHO / CRIAR SALA LAN /
   ENTRAR NA SALA LAN** (D-pad + A no Xbox; botões ^/v/OK/VOLTAR no
   celular). Num aparelho escolha **CRIAR SALA LAN** e espere; no outro,
   **ENTRAR NA SALA LAN**. A descoberta é automática (broadcast UDP na
   porta 27960), sem digitar IP. Quando conectar, os dois começam juntos.
4. O jogador remoto aparece de laranja com nome **P2**, marcador no
   minimapa, a pé, de carro/moto ou de helicóptero. Tiros, granada,
   molotov e foguete machucam o outro jogador (PvP); morte e respawn
   funcionam dos dois lados. O HUD mostra `LAN <ping>MS` pequeno (TX/RX no menu de pausa, v2.9).

### Controles no celular (toque)

Joystick virtual embaixo à esquerda anda/dirige; arrastar o lado direito
gira a câmera. Botões: **ATIRAR**, **MIRAR**, **PULAR**, **ENTRAR/SAIR**,
**CORRER**, **ARMA** (trocar), **FOGUETE**; em cima, **PAUSA** e **FPS**
(segurar os dois sai do jogo) e o cluster do menu. No veículo, ATIRAR
acelera e MIRAR freia; no helicóptero, ATIRAR sobe e MIRAR desce (como
RT/LT no Xbox). Controle físico Bluetooth/USB também é aceito.

### Limitações honestas deste teste

- **NPCs, polícia e trânsito NÃO são sincronizados** (nesta
  versão antiga; resolvido na v3.14, protocolo v6): cada
  aparelho tem os seus. O que sincroniza é os dois jogadores
  (posição, veículo/heli, tiros e dano entre vocês).
- Quem cria a sala fica esperando no lobby (pausado) até o outro entrar.
  Se o outro sair ou a rede cair por 3 s, aparece "JOGADOR SAIU" e você
  continua sozinho; para jogar de novo, reinicie o jogo (menu é no início).
- A rede do Xbox usa os sockets do sistema (NetDll). Em console RGH o
  socket "inseguro" pode ser recusado sem um privilégio especial do XEX;
  o menu mostra os códigos (`SOCKET OK BIND x INS x LAN x`, IP local,
  último erro, TX/RX) justamente para diagnosticar. Se não conectar,
  fotografe o menu dos dois aparelhos e mande: IP, linha SOCKET, erro e
  TX/RX dizem onde travou.
- Sem internet, sem servidor: só rede local. Nada sai da sua rede.

## Novidades v2.0 (casa, garagem, helicóptero e tanque)

O conteúdo que tinha ficado de fora do port, agora que o desempenho está
bom no console (v1.3: 56 FPS em 240p, 17 ms). Corrida e aliados continuam
de fora — não foram pedidos desta vez.

- **Casa e garagem:** quadrado azul no minimapa (nome "CASA" no mapa grande), a oeste
  do ponto de nascimento. A casa tem telhado, porta e janelas; ficar ao
  lado dela recupera vida (+15/s, como no original). Ao lado fica a
  garagem coberta com placa "GARAGEM" e piso azul: dirija até lá e aperte
  **RB** para guardar o carro/moto (até 6, guardando tipo e cor); a pé na
  garagem, **RB** tira o próximo veículo guardado. A garagem fica salva no
  arquivo de save (linhas novas no fim do arquivo — saves antigos da v1.x
  continuam carregando normalmente).
- **Helicóptero com armamentos:** 3 helipads no chão marcados com **H**
  amarelo no minimapa (um perto da casa, dois do outro lado da cidade).
  Chegue a pé e toque **Y** para entrar; só sai (toque Y) com ele pousado.
  Controles de voo: **RT sobe, LT desce** (analógicos), **analógico
  esquerdo avança/recua e vira**, **A** freia/estabiliza, analógico direito
  é a câmera. Armamentos: **RB** metralhadoras laterais gêmeas e **B**
  foguetes (recarga de 1,2 s), os dois convergindo para o ponto da cruz,
  como as armas a pé. O helicóptero inclina ao voar, o rotor gira, tem
  sombra no chão, som de rotor, colide com prédios (dano em batida forte),
  pousa no chão e em telhados, e o HUD mostra altitude e recarga do
  foguete. Se explodir com você dentro, você é ejetado com dano e um
  helicóptero novo volta ao helipad depois de um tempo.
- **Helicóptero da polícia:** aparece com **3 estrelas**, mantém distância
  e altitude (acompanha se você estiver voando), atira a cada 0,8 s e
  mantém o nível de procurado vivo enquanto estiver perto. Derrubar vale
  +$200; ele volta depois de 20 s se as estrelas continuarem.
- **Tanque da polícia:** aparece com **4 estrelas** (2 tanques com 5),
  persegue devagar, a torre mira em você e o canhão dispara um projétil
  explosivo em arco a cada 3,5 s; encostar no seu carro empurra e
  danifica. É blindado: pistola/metralhadora quase não arranham —
  escopeta de perto, granada, molotov e foguete funcionam. Destruir vale
  +$150. Helicóptero e tanques somem quando você despista a polícia.

No teste, anote: FPS/resolução/MS voando e com tanque/helicóptero da
polícia na tela, se o voo está fácil de controlar, se guardar/tirar
veículo da garagem funcionou e se o save antigo carregou.

## Novidades v1.3 (HUD proporcional + resolução ~30 FPS)

Do teste da v1.2 no console (foto do Arthur): o contador mostrou
`V1.2 60FPS 144P 13MS` — ou seja, a cópia para a superfície do kernel
resolveu o gargalo e sobrou CPU — mas o HUD estava exageradamente
grande, porque ele usava tamanhos fixos em pixels pensados para
512×288 e a resolução interna tinha caído para 256×144.

- **HUD proporcional:** painel, barras, arma/munição, dinheiro,
  estrelas, minimapa, prompts, mensagens, contador de FPS e cruz agora
  escalam com a resolução interna e ocupam a mesma fração da tela em
  todos os tiers (painel ~41%×26%, minimapa ~20%×36%), inclusive em
  144p. A fonte usa escala fracionária (título 2→1, estrelas 3→1,5),
  nunca abaixo de 1 para continuar legível; os rótulos VIDA/COLETE
  somem nos tiers baixos (as barras ficam) e mensagens longas quebram
  em duas linhas. A tela de controles/pausa também cabe em 144p
  (versão compacta das linhas nos tiers baixos).
- **Resolução mira ~30 FPS com imagem maior:** a política antiga
  (descer acima de 14 ms, subir só abaixo de 7,5 ms) estacionava em
  144p a 60 FPS. Agora o jogo começa em 426×240, só desce de tier se o
  trabalho de CPU ficar acima de ~30 ms (abaixo de 30 FPS) e sobe se
  ficar abaixo de ~17 ms por um tempo, com histerese e espera entre
  trocas para não oscilar. Com os 13 ms medidos em 144p, a expectativa
  é estabilizar em 240p perto de 30–40 FPS (ou 180p se apertar), com
  144p só como último recurso. Expectativa, não promessa: quem
  confirma é o contador no console.

No teste, anote: FPS, resolução e MS do contador parados e dirigindo,
se o tamanho do HUD ficou normal e se a imagem ficou mais nítida.

## Novidades v1.2 (correções do teste no console)

Os três problemas que o Arthur relatou testando a v1.1 no Xbox:

- **Não atira mais dirigindo sem querer:** no veículo o **RT só acelera**
  (antes acelerava e atirava ao mesmo tempo, gastando munição). Para
  atirar de dentro do veículo, segure **RB**; a pé, o RB continua sendo
  comprar na loja.
- **Desempenho:** a v1.1 rodou a 13–14 FPS em 240p no console. O maior
  suspeito era a cópia da imagem para a superfície nativa da TV
  (1920×1080 = ~2,07 milhões de pixels escritos por frame na memória
  write-combined do Xbox). Agora o jogo pede a superfície do kernel
  (~640×480, ~0,31 milhão de pixels, ~6,7× menos trabalho de cópia) e o
  scaler do hardware estica para a TV. Junto: resolução interna dinâmica
  mais baixa e mais rápida para descer (512×288 → 426×240 → 320×180 →
  256×144), névoa e distâncias de desenho menores, menos janelas/
  partículas, IA distante atualizando em rodízio, áudio mais barato e
  compilação com `-O3`. O contador agora mostra também o tempo de CPU:
  `V1.2 60FPS 288P 12MS`.
- **Mira alinhada com a cruz:** o tiro agora converge para o ponto exato
  onde a cruz aponta (raio da câmera pelo centro da tela), em vez de sair
  paralelo à câmera deslocado pelo ombro. Vale mirando, sem mirar, no
  veículo (RB) e para granada/molotov, que voam em arco até o ponto da
  cruz. A mira assistida continua sutil, ao redor da cruz.

No PC (simulação de 420 frames, blit 640×480): 4,13 → 2,79 ms/frame.
Número de PC não é número de Xbox — quem confirma é o contador no
console: anote FPS, resolução (288P/240P/180P/144P) e os MS parados e
dirigindo.

## Novidades v1.1 (desempenho e controles)

Sem conteúdo novo: é a mesma cidade, só mais leve e com controle melhor.

**Desempenho**

- Contador no topo da tela: `V1.1 FPS 60 360P` (versão, FPS e resolução
  interna). **Back** liga/desliga o contador.
- Resolução interna dinâmica: começa em 640×360 e, se o trabalho de CPU
  por frame ficar acima do orçamento, desce para 512×288 e depois
  426×240 (o número no contador mostra onde está); volta a subir sozinha
  quando sobra folga. Junto descem detalhes distantes (janelas, árvores,
  faixas da rua, partículas).
- Rasterizador por spans, descarte de faces traseiras das caixas, colisão
  com prédios só nos quarteirões vizinhos, distâncias ao quadrado nos
  testes de proximidade e blit para a TV com mapas pré-computados e
  escrita na ordem de endereços da superfície tiled.
- Física em substeps: se o FPS cair, o jogo mantém a velocidade certa sem
  atravessar paredes.
- No PC (simulação de 840 frames): 13,7 → 6,6 ms/frame com blit 1280×720
  e 19,5 → 11,3 ms/frame com blit 1920×1080, na mesma cena.

**Controles**

- Analógicos com deadzone radial e curva de resposta: movimento fino perto
  do centro (mirar devagar) e total na borda, sem deriva diagonal.
- Câmera com suavização de velocidade e sensibilidade menor mirando;
  **clique no analógico direito** centraliza a câmera atrás de você/do
  veículo.
- Gatilhos analógicos de verdade: apertar RT/LT devagar acelera/freia
  devagar. Mirar e atirar também têm limiar, para não disparar com toque
  leve.
- Direção do veículo suavizada (volta ao centro mais rápido do que vira) e
  mais leve em alta velocidade.
- **D-pad esquerda/direita** troca de arma (além do Y e da roda no
  LB); **segurar A** corre a pé (clique do analógico esquerdo
  também).
- Mira assistida sutil: mirando (LT), o tiro entorta um pouco em direção
  ao rival/policial mais próximo do centro da mira, se não houver parede
  no caminho.
- Sair do jogo agora é **Back+Start segurado** por um instante (sem saída
  acidental); Back sozinho alterna o contador de FPS.

## Controles (controle do Xbox 360, jogador 1)

| Controle | A pé | No veículo |
|---|---|---|
| Analógico esquerdo | Mover | Virar |
| Clique analógico esquerdo (toque) | Abaixar/levantar (liga/desliga) | Buzina (civis perto fogem); na viatura, **segurar** liga/desliga a sirene |
| Analógico direito | Câmera | Câmera |
| Clique analógico direito | Centralizar câmera | Centralizar câmera |
| A (segurado) | Correr | Freio de mão |
| Y | Entrar no veículo/helicóptero (longe de carro: trocar de arma) | Toque: sair devagar; segurado em movimento: pular do carro |
| X | Pular (também encostado em carro; não entra) | — (não sai do veículo) |
| B | Pular (também encostado em carro) | Nitro (segurado, se instalado) |
| Y (toque) ou D-pad ←/→ | Trocar de arma | Trocar de arma |
| Y (segurado) | Guardar/sacar a arma | Guardar/sacar a arma |
| D-pad ↑ | Perto de pedestre: recrutar aliado ($100); longe: abrir o **celular** (aliado $250 / veículo da garagem $150 / munição $120) | Largar na corrida (no marcador amarelo) |
| D-pad ↓ | Dispensar aliado (segurar: cancelar trabalho) | Segurar: cancelar corrida/trabalho |
| LB (toque rápido) | Entrar/sair de cobertura baixa (LT levanta/mira, soltar LT abaixa) | — |
| LB (segurado) | Roda de armas (analógico direito escolhe, soltar equipa) | Roda de armas (só uma mão + mãos vazias) |
| RB | Comprar na loja / tirar da garagem / suborno no $ / começar trabalho no marcador | Atirar (segurar) / guardar na garagem / suborno devagar / trabalho devagar no marcador |
| LT (analógico) | Mirar por cima do ombro (a cruz só aparece aqui) | Freio / ré proporcional |
| RT (analógico) | Atirar / arremessar (só mirando com LT) | Só acelerar proporcional |

No helicóptero: **RT sobe, LT desce** (analógicos), **analógico esquerdo
avança/recua e vira**, **A** freia/estabiliza, **RB** metralhadoras,
**B** foguete, **toque Y** sai (só pousado), analógico direito é a câmera.
| Start | Menu de pausa (TRABALHOS fica aqui) | Menu de pausa (TRABALHOS fica aqui) |
| Back (toque) | Mapa grande | Mapa grande |
| Back (segurado) | Mostrar/esconder FPS | Mostrar/esconder FPS |
| Back + Start (segurado) | Sair do jogo | Sair do jogo |

Na primeira vez, dicas discretas em sequência ensinam o básico
(andar/segurar A correr, câmera/X ou B pular/clique esquerdo
abaixar, Y entrar no carro, LT
mirar no ombro, RT atirar mirando/segurar LB roda de armas, Back
mapa, Start pausa) e somem conforme você faz cada ação. Pelo menu de
pausa (Start → CONTROLES) dá para rever os controles quando quiser,
organizados por a pé / veículo / helicóptero / geral.

## O que foi preservado do HTML

- Cidade aberta 18×18 quarteirões (864×864 m) com ruas, prédios de alturas/cores variadas
  e janelas, parques com árvores, calçadas, areia e água nas bordas, céu e
  neblina; colisão com prédios.
- Jogador a pé: andar, correr, pular, agachar; câmera em terceira pessoa no
  analógico direito, com modo mira no LT.
- Carros e motos estacionados e no trânsito (IA simples seguindo as ruas,
  parando para obstáculos e buzinando), entrar/sair com toque Y (segurar Y pula do carro), dirigir com
  aceleração, freio/ré, freio de mão com derrapagem, colisão com prédios,
  outros veículos e pedestres; veículo danificado solta fumaça, pega fogo e
  explode.
- Rivais (vermelho) que se aproximam e atiram; polícia (azul) e sistema de
  procurado com estrelas: a polícia persegue, atira a partir de 2 estrelas e
  tenta prender se encostar em você a pé e devagar (preso = perde as armas e
  metade do dinheiro, como no original). Despistar a polícia faz as estrelas
  caírem.
- Vida, colete e dinheiro; 5 armas como no original — pistola, metralhadora,
  escopeta, granada e molotov (com fogo que fica no chão) — troca com Y,
  munição, mira no centro da tela, HUD e minimapa (rivais/polícia/lojas).
- Lojas simplificadas: comida (verde no mapa) e armas (roxo). Chegue perto e
  aperte RB: refeição +55 de vida por $20; munição da arma atual ou colete.
- Casa (azul no mapa) que cura ao ficar ao lado e garagem ao lado dela que
  guarda até 6 veículos (tipo e cor), salva no arquivo de save.
- Helicóptero pilotável com metralhadoras e foguetes em 5 helipads (H no
  mapa), helicóptero da polícia com 3 estrelas e tanque da polícia com
  4–5 estrelas (blindado, canhão explosivo).
- Civis andando pela cidade que fogem de tiros/atropelamentos; dinheiro cai
  de quem morre e é coletado andando por cima.
- Sons sintetizados (tiros, explosão, buzina, motor, compras) via
  `xex_audio`, sem arquivos de áudio.
- Save automático (dinheiro, colete, arma, munição, posição e os veículos
  da garagem) em `game:/cidade-livre-save.txt`, gravado ao comprar,
  guardar/tirar veículo, morrer/ser preso, a cada 25 s e ao sair. Saves
  antigos (sem as linhas da garagem) carregam normalmente.

## Simplificado ou ainda não portado

Para manter o núcleo estável em um arquivo só, ficaram de fora por enquanto
(não estão escondidos no jogo — simplesmente não existem nesta versão):

- Interiores de lojas (compra é por proximidade + RB) e texturas externas
  do HTML (tudo é cor chapada procedural, com janelas desenhadas).
- Controles de toque/teclado do HTML (só controle do Xbox) e o
  `localStorage` (virou o arquivo de save acima).

## Como compilar

Pré-requisitos: toolchain GCC do xenon (imagem free60/libxenon, que fornece
`xenon-g++` e o newlib) e o `xex-link` do xexkit compilado
(`xexkit/tools/build-xex-link.sh`).

```sh
DEVKITXENON=/caminho/do/devkitxenon make
# gera build/cidade-livre/default.xex (e app.elf com símbolos)
```

O `Makefile` segue o exemplo do xexkit: `XEXKIT := xexkit`,
`TITLE := cidade-livre`, `TITLE_SRC := src/main.cpp`,
`TITLE_TOML := xex.toml` (title id `0x434C5631`, "CLV1").

## Teste no host (sem console)

`host/` tem stubs das APIs do xexkit (janela 640×480 por padrão, como a
superfície do kernel; `HOST_WIN=1920x1080` muda para benchmark) e um
roteiro de controle simulado (andar, entrar no carro, dirigir só com RT,
atirar com RB, frear, sair, mirar, atirar, trocar de arma, pular, correr)
por 420 frames a 60 Hz fixos, com checagens de regressão: dirigir com RT
não gasta munição, RB no veículo gasta, e um rival no centro da cruz é
atingido a 12/30/55 m mirando, sem mirar e no veículo. As checagens da
v2.0 cobrem guardar/tirar veículo da garagem, ida e volta do save
(incluindo save antigo sem garagem), cura na casa, entrar/subir/voar/
atirar/foguete/pousar/sair do helicóptero, o cerco policial e o
cenário de spawn-camp da v2.2 (hostis na casa removidos ao renascer,
graça sem dano, kit de munição, rival barrado na zona segura, procurado
limpo na casa, spawn longe da casa, caixa de munição)
(helicóptero com 3 estrelas, tanque com 4, tiros, destruição, retorno e
sumiço ao despistar). O script também
roda o teste de equivalência do blit (`host/blit-test.cpp`) em várias
geometrias, incluindo 640×480 em todos os tiers:

```sh
./host/build-and-run.sh
```

Ele compila com `-Wall -Wextra -DHOST_TEST`, roda a simulação e imprime um
resumo (frames, checksum do framebuffer, pixels com profundidade, posição,
vida, dinheiro, veículo, nível de procurado) e as frações de tela do
painel/minimapa em cada tier, além de salvar `host-shot-foot.bmp`,
`host-shot-end.bmp`, `host-hud-tier0..3.bmp`,
`host-controls-tier0..5.bmp`, `host-casa.bmp`, `host-heli.bmp` e
`host-siege.bmp` em `/tmp`. Os arquivos de `host/`
**não** fazem parte do título; o XEX usa só `src/main.cpp`.

## Notas técnicas

- Renderização por software: buffer interno dinâmico (começa em
  640×360; tiers 854×480 só Android → 640×360 → 512×288 → 426×240 →
  320×180 → 256×144 conforme o tempo
  de CPU medido por frame, sem contar a espera de vsync; desce só acima
  de ~30 ms sustentados e sobe abaixo de ~17 ms, mirando ~30 FPS na
  maior resolução que couber) com depth buffer, upscale
  nearest-neighbor para a superfície do kernel (~640×480,
  `xex_video_native = 0`; o scaler do hardware estica para a TV) com
  mapas de origem pré-computados e escrita na ordem de endereços da
  superfície tiled; bordas letterbox só são escritas uma vez por front
  buffer. Triângulos são recortados no near plane, com culling de
  frustum/distância/névoa e descarte de faces traseiras.
- Sem alocação por frame depois da inicialização; entidades em arrays fixos.
- Tempo via `xex_timebase`; dt de jogo até 100 ms dividido em até 3
  substeps de física; entrada via `xex_input_get(0, ...)`; sair com
  Back+Start segurado, só quando o Guide não está visível, como recomenda
  o xexkit.
