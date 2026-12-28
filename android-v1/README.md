# Cidade Livre V1 — APK da primeira versão

A primeira versão do jogo (v1, 26/12/2026, só Xbox 360) nunca teve APK;
o primeiro APK foi o 2.1, com LAN. Este é um APK novo daquela v1, com os
controles touch atualizados estilo Xbox 360 da 1.0.

O código-fonte exato da v1 não existe mais (restaram o `default.xex` e o
README do pacote `cidade-livre-xbox360-rgh.zip`), então `main_v1.cpp` é
uma reconstrução fiel à especificação dela: cidade aberta 12×12, carros e
motos com trânsito, rivais, polícia com estrelas, 5 armas (pistola,
metralhadora, escopeta, granada e molotov), lojas simples de comida e
armas comprando com RB, civis, dinheiro no chão, HUD, minimapa, sons
sintetizados e save. Como na v1, não tem garagem, corrida, helicóptero,
aliados, tanque, campanha nem online.

Controles (layout touch estilo Xbox da 1.0, funções da v1): analógico
esquerdo move/vira, direito é a câmera, A pula/freio de mão, X entra e
sai do veículo, Y troca de arma, B agacha/buzina, LB corre, RB compra na
loja, LT mira/freio, RT atira/acelera, Start pausa, Back+Start sai.

Package separado (`com.cidadelivre.primeira`) para instalar ao lado do
Free City atual sem sobrescrever o jogo nem o save dele.

Compilar: `android-v1/build-apk.sh` (usa a toolchain em
`../android-toolchain/`, igual ao APK principal).
