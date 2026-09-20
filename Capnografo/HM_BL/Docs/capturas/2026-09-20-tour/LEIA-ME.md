# Tour de capturas — 20/09/2026

As 35 telas do `s_tour[]` (`Simulador/lvglsimulator.cpp`), salvas pelo modo
`HM_BL_SHOTS`. Nenhuma tela quebrada; `heap.csv` ao lado, com o uso do pool do
LVGL tela a tela (75% em todas, pico de 356.560 B).

Guardadas aqui porque captura de sessão se perde, e é por elas que a revisão
visual acontece — foi assim que a tela de ajustes gerais ficou para trás com o
estilo antigo, por estar fora do tour.

## A tela de monitoração (02 e 03) segue batendo com o desenho

`tools/fidelidade-desenho.py` sobre `02-calorimetro-ventilador.png` contra
`Docs/desenho-william/02-monitoracao-painel.jpg`:

| medida | captura | desenho | diferença |
|---|---|---|---|
| início da coluna da direita | x=444 | x=440 | 4 px |
| início do primeiro cartão | y=72 | y=57 | 15 px |
| diferença média por bloco | — | — | 22,6 de 255 |

São **os mesmos três números de 17/09/2026** — a implementação não andou de
lugar. O `--prova` continua acusando 20 px na vertical e 0 na horizontal, então
o medidor enxerga.

## O que a captura mostra e ainda é decisão pendente

`09-grafico-gases.png`: os picos de VO2/VCO2 **encostam achatados em 400**, que é
o topo do eixo. Não é defeito de desenho, é o corte de escala já registrado como
pendência 5 do `ESTADO_DO_PROJETO.md` (o exame real chega a 486; 10 das 106
amostras passam do teto). A captura é a evidência visual do que lá está em
número.

## Como reproduzir num Linux (foi assim que estas saíram)

O simulador é de Qt 6 (`QPointingDevice`, `QTouchEvent::points`) — Qt 5 não
compila. Com `qt6-base-dev` e `qt6-serialport-dev`:

    qmake6 Simulador/QtLvgl.pro INCLUDEPATH+=<atalhos> DEFINES+=crc32=hm_bl_crc32
    make -j4
    QT_QPA_PLATFORM=offscreen HM_BL_SHOTS=<dir> ./QtLvgl

Duas pedras que só existem fora do Windows, e nenhuma é defeito do firmware:

1. **`#include <Drivers.hpp>`** em `Devices/*/Sensor*.hpp`, com o arquivo
   chamando-se `drivers.hpp`. O Windows não distingue maiúscula; o Linux sim.
   Resolvido por um link com o nome escrito, fora da árvore — o projeto não foi
   tocado.
2. **`crc32`** — `App/crc32.c` exporta um símbolo global com esse nome, e no ELF
   ele vence o da zlib para quem resolve dinamicamente. A `libpng` que o Qt usa
   para gravar o PNG chama `crc32` com a assinatura da zlib, cai na nossa (que
   recebe dois argumentos diferentes) e o processo morre em `png_write_info`.
   Daí o `DEFINES+=crc32=hm_bl_crc32`, só no build do PC. No STM32 não há
   libpng, e no Windows a ligação é por biblioteca de importação — o conflito
   não aparece nos dois alvos que importam.
