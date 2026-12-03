# Pior caso da pilha — análise estática de 25/11/2026

Pedida pela IEC 62304 (DOC-SW-01 §11.1: "análise de pilha, com o pior caso e a
procura de recursão"). Feita sobre o `main` em `7c63f77`, firmware `DEMO=1`.

## Como foi feita

O GCC escreve, para cada função compilada, o tamanho do próprio quadro de pilha
e as chamadas que ela faz (`-fcallgraph-info=su`). `tools/pilha-pior-caso.py`
lê esses arquivos e soma o caminho de maior custo.

```
cd HM_BL
make -j8 DEMO=1 BUILD=build/pilha OPT="-Os -g3 -fcallgraph-info=su"
python ../tools/pilha-pior-caso.py build/pilha
```

**A opção não muda o código gerado:** o `.bin` saiu idêntico byte a byte ao do
build normal (`cmp`), com os mesmos 531.716 B de código.

## Resultado

| Medida | Valor |
|---|---|
| Funções com quadro conhecido | 6.561, **todos de tamanho fixo** (nenhum vetor de tamanho variável nem `alloca`) |
| Maior quadro isolado | 2.912 B, `fillFromFile` (`gui/calCharts.c`), um vetor local |
| (a) `main`, só chamadas diretas | 1.344 B |
| (a) pior tratador de interrupção ligado | 96 B, `OTG_HS_IRQHandler` |
| (b) pior função que entra por ponteiro (evento do LVGL) | 3.668 B, `chartTapEvent` → `loadCalChartsScreen` → `mirrorTick` → `fillFromFile` → leitura do exame |
| (c) limite composto, 2 níveis de chamada por ponteiro | 1.344 + 2 × 3.668 + 96 + 104 (quadro de exceção com ponto flutuante) = **8.880 B** |
| Pilha disponível no `.elf` | `_estack` 0x202F0000 − `end` 0x202C5F88 − heap 1 KB = **~171 KB** |

**Folga: a pilha disponível é cerca de 19 vezes o limite composto.** Por esta
análise, estouro de pilha não é um risco provável no kit.

## O que o número não cobre

- **Chamada por ponteiro.** São 422 sítios em 247 funções (eventos do LVGL,
  unidades de desenho, tabelas de backend). A análise não sabe o destino deles.
  O limite composto supõe até dois níveis empilhados, cada um do pior callback.
  É uma estimativa razoável, não uma prova.
- **Recursão.** 29 funções estão em ciclos do grafo direto, quase todas do
  LVGL (percorrer a árvore de objetos, redesenhar, aplicar tema, `lv_vsnprintf`)
  e do rasterizador TrueType (`stbtt__tesselate_*`, ordenação das arestas). A
  análise corta cada ciclo na primeira volta. A profundidade real depende da
  profundidade da árvore de objetos das telas, que não foi contada aqui.
- **Código sem informação de pilha.** A NemaGFX vem pré-compilada, e a newlib e
  a libgcc vêm da toolchain: 63 funções entram com custo zero (lista na saída do
  script). O número real é um pouco maior.
- **Interrupções aninhadas.** O limite soma só o pior tratador. Com prioridades
  diferentes, um tratador pode interromper outro; os tratadores ligados são
  pequenos (até 96 B), então isso não muda a conclusão.

## A prova é a medida no alvo

O K7 da bancada 9 ficou com a pilha pendente: pintar a região livre no arranque
e ler, por SWD, até onde ela foi usada depois de um percurso completo (todas as
telas, exame gravando, gráficos, exportação). A análise diz o que esperar: algo
entre ~2 e ~9 KB. Se a medida passar disso, alguma das premissas acima está
errada.

## Medido no kit em 26/11/2026 (bancada 10, K7)

Build do `main` `a5e5b80` com a região de `end` a `SP - 256` pintada com
`0xA5A5A5A5` no começo do `main()` (só na cópia de bancada,
`D:\arquivo-capnografo\bancada-10\pinta_pilha.py`), lida por SWD sem parar o
processador (`le_pilha.py`).

| Momento | Pilha usada |
|---|---|
| Logo depois do arranque | 5.476 B |
| Depois do percurso completo (cadastro, exame, os quatro gráficos ampliados, resultado com nitrogênio, Exames e melhores minutos, Limites, Serviço, Licenças) | **5.480 B** |

O ponto mais fundo é a montagem das telas no arranque, e não o caminho dos
gráficos que a análise apontou. A estimativa de 8.880 B é conservadora porque
soma o pior callback ao pior caminho do `main` como se viessem juntos. Folga
medida até os 8 KiB: 2.712 B. Fora da medida: alarme técnico, USB e o caminho
de falta. O heap da newlib ficou em 0 B (o `_sbrk` não foi chamado).

## Recomendação (feita em 02/12/2026)

> **Feito em 02/12/2026, no commit `c2505d7`, com o OK do Thiago:** o
> `_Min_Stack_Size` do `STM32U5G9ZJTXQ_FLASH.ld` passou de `0x2000` (8 KB) para
> `0x4000` (16 KB). Conferido no `.map` dos três builds de 02/12/2026
> (`D:\arquivo-capnografo\bancada-12\pend0212\`, `DEMO=1`, `DEMO=0` e `DEMO=0
> MAG_USB=1`): `_Min_Stack_Size = 0x4000`, e os três ligam. O texto abaixo é a
> recomendação como foi escrita em 25/11, quando o valor ainda era 8 KB.

O linker script reservava (até 02/12/2026) `_Min_Stack_Size = 0x2000` (8 KB) só como conferência
na ligação. Esse valor está **abaixo** do limite composto (8,9 KB). Não é defeito,
porque a pilha usa toda a RAM livre (~171 KB), mas a conferência não protege nada.
Subir para 16 KB (`0x4000`) faria a ligação falhar se um dia a `.bss` crescer
até sobrar menos que o limite. O binário não muda; fica para decisão. Com a
medida de 26/11 (5.480 B), os 8 KB atuais cobrem o uso medido com 2,7 KB de
folga; os 16 KB cobririam também o limite estático.
