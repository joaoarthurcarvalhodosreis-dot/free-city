# Cidade Livre — roteiro de polimento rumo à 1.0

Pedido do Arthur (27/12/2026): sair das versões beta 0.3.24
para uma **1.0 fluida, com resolução aprimorada e modelos 3D
mais polidos e completos** — sem pular direto para a 1.0.
Cada etapa é uma beta testável no Xbox dele; a 1.0 só sai
depois dos testes de hardware de todas as etapas.

Regras que valem para todas as etapas:

- Só versão normal (default.xex + README), sem APK, sem XEX
  autodestrutivo e sem código-fonte, até o Arthur pedir.
- Save/config compatíveis e LAN protocolo v7, salvo
  necessidade justificada e anunciada.
- HUD minimalista, créditos 1616Arth/Caju, sem online, sem
  rádio/música, sem gancho.
- Separar sempre: verificado no host (PC) × confirmado no
  Xbox (foto/contador do Arthur). Host não prova hardware.
- Manter a versão anterior disponível para rollback.

## Orçamento de frame (alvo)

Medição no Xbox pelo contador (segurar Back): `FPS RES R+B`.

- Cena seca comum em 854×480: **≥30 FPS** sustentados
  (trabalho R+B ≤ ~33 ms; acima disso o vsync quantiza para
  20 FPS).
- Chuva/tempestade e cena pesada (guerra/trânsito): **≥24 FPS**
  sem baixar de 854×480 — quem cede é efeito/LOD distante.
- Blit (B) em saída KERNEL: manter na casa de **≤11 ms**.
- Resolução interna mínima **854×480** intocável; opções acima
  são escolha do jogador e custam FPS (letras proporcionais
  desde a v3.24).

## Cenas de benchmark (host + Xbox)

1. **Seca:** centro, dia, rua com trânsito.
2. **Chuva:** mesma posição, tempestade.
3. **Noite:** mesma posição, 22h, faróis/postes.
4. **Trânsito:** avenida cheia, muitos veículos/NPCs.
5. **Banco:** interior, escadas e guardas.
6. **Ilhas:** pier da Vila olhando para a cidade/mar.
7. **Escada de incêndio:** prédio alto de perto (LOD cheio).

No host: ms/frame, triângulos, caixas e pixels por cena
(check `v040bench`). No Xbox: foto do contador em cada cena
que a etapa mexer.

## Etapas

### 0.3.25 — escadas (beta intermediária, feita)

- Colisão das escadas do banco corrigida.
- Escadas externas dos prédios em estilo escada de incêndio
  metálica em zigue-zague.
- Critério: subir/descer banco e escada de incêndio andando
  no host; confirmação no Xbox pelo Arthur.

### 0.4 — desempenho e resolução

- Perfilamento host das cenas de benchmark.
- Otimizações reais de rasterização/culling/LOD/blit sem
  reduzir conteúdo (trig cacheada, LOD de modelos, blit).
- Saída de TV como opção segura e reversível: **KERNEL**
  (padrão, provada) ou **NATIVA** experimental (superfície da
  TV, só progressiva; interlaçado cai para KERNEL), aplicada
  no boot, com **segurar Back ao abrir = força KERNEL** e
  limpa a opção (sem risco de tela preta permanente).
  - Limite conhecido: o xexkit só expõe superfície KERNEL
    640×480 ou nativa no tamanho da TV, sem tamanho
    intermediário (864×480/960×540 do patch binário "nítido")
    e sem troca em runtime. Superfície 864×480 limpa na fonte
    exige mudar o runtime de vídeo — decisão separada, depois
    do teste A/B do patch/da saída nativa no Xbox.
- Base dos modelos polidos: orçamento de triângulos/LOD e
  detalhes nos modelos mais visíveis (jogador/NPCs e veículos
  comuns), sem quebrar animação/colisão/LAN.
- Critério: suíte host + ASan/UBSan limpos (exceto limiar de
  perf sob sanitizer), benchmark registrado, teste A/B no
  Xbox (KERNEL × NATIVA: FPS/R+B, nitidez, bordas).

### 0.5 — personagens e veículos

- Modelos completos: jogador, NPCs por tipo (civil, polícia,
  rival, aliado, corrupto), veículos comuns e especiais,
  moto, barco, helicóptero, tanque.
- Silhueta, rodas/retrovisores/maçanetas/placa, uniformes
  legíveis, cabelo/roupas variados, LOD por distância.
- Critério: lineup host fotografável, custo medido por modelo,
  animação/colisão/amassado/LAN sem regressão.

### 0.6 — cidade, props e iluminação

- Fachadas/janelas/telhados, calçadas, postes, árvores,
  props, interiores, distritos e ilhas com o mesmo padrão.
- Dia/noite, sombras, chuva e névoa revisados sem flicker.
- Critério: benchmark das 7 cenas sem regressão de FPS host;
  fotos do Arthur em dia/noite/chuva.

### 0.7 — gameplay, UI e áudio

- Controles, HUD/mapa/menus, prompts, trabalhos/missões,
  economia, polícia, banco e objetivos revisados.
- Áudio: motor, tiros, ambiente, UI.
- Critério: checklist de regressão completo jogado no host e
  amostrado no Xbox.

### 0.8 — LAN e estabilidade

- LAN até 8: entrada/saída, host autoritativo, sincronização
  de NPCs/trânsito/clima/banco, timeouts e mensagens.
- Save/config: migração, corrupção, rollback.
- Critério: teste LAN real com 2+ aparelhos; sem crash em
  sessão longa.

### 0.9 — release candidate

- Congela conteúdo; só correções.
- Checklist de regressão inteiro + benchmark + fotos.
- Critério: Arthur joga a RC no Xbox e aprova ou lista o que
  falta.

### 1.0 — lançamento

- Só depois da RC aprovada no hardware.
- README final, créditos, changelog completo e pacote normal.

## Checklist de regressão (toda etapa)

- [ ] Suíte host completa (`host/build-and-run.sh`): simulação,
      blit, LAN 8 e menu LAN.
- [ ] ASan/UBSan sem erro (limiar de perf sob sanitizer é
      ruído conhecido, não falha de código).
- [ ] Banco: térreo→2º→3º→cofre e volta, bordas, guardas.
- [ ] Escada de incêndio: subida/descida, telhado, corrimão.
- [ ] Resolução/opções/letras, saída KERNEL padrão.
- [ ] Save antigo carrega; config antigo migra.
- [ ] LAN v7: criar/entrar/sair, versão diferente avisa.
- [ ] Morte/prisão perdem armas; respawn correto.
- [ ] Chuva/noite sem flicker; contador R+B registrado.
- [ ] Pacote só com `CidadeLivre/default.xex` +
      `CidadeLivre/README.md`, hashes conferidos, versão
      anterior mantida para rollback.
