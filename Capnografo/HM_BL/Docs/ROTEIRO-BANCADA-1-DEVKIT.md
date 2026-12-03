# Roteiro da primeira sessão de bancada com o dev kit (sem o MAG)

Escrito em 24/10/2026, para quando chegar o STM32U5G9J-DK2 que o Thiago espera
nesta semana. **Foco: o firmware a 60 quadros por segundo.** As últimas
gravações, as de 10/09, rodaram "pesadas" (o pacote B, *"a interface tá
pesadona, o fps tá muito baixo"*) e "com menos desempenho" (o pacote A), e desde
então nada foi gravado: nenhuma correção posterior a 24/09 rodou na placa.

## O alvo, em número

O painel varre a **62,6 Hz**: relógio de pixel de 25 MHz (PLL3: 16 MHz ÷ 4 ×
125 ÷ 20) sobre 812 × 492 pontos por quadro, com as margens do RK050HR18. O
LVGL tenta redesenhar a cada 16 ms (`LV_DEF_REFR_PERIOD`). Então:

- **60 fps quer dizer um quadro novo a cada varredura enquanto algo se mexe**:
  troca de tela, painel deslizando, lista rolando, números mudando. Com a tela
  parada o LVGL não redesenha nada, e isso está certo.
- **Orçamento: 16 ms por quadro**, desenho mais a cópia entre os dois
  framebuffers mais a entrega.
- **Critério de aprovado:** em cada cenário com movimento, pelo menos 55 quadros
  por segundo, e nenhum quadro acima de 33 ms (acima disso o olho vê o tranco).

## Regras da sessão

- **Sem o MAG, ficam de fora o R-1 (watchdog, e com ele o R16-16) e o R-7**,
  como o Thiago decidiu.
- **Uma mudança por gravação.** Cada experimento muda uma coisa e repete os
  mesmos cenários; duas juntas escondem uma à outra.
- **Medir, não sentir.** A impressão do Thiago entra na tabela ao lado do
  número, mas a decisão sai do número.
- **Gravar sempre o build do Makefile pelo `STM32_Programmer_CLI`**, o caminho
  do `GRAVAR-3`, que rodou fluido em 02/09. O pacote A, "com menos
  desempenho", saiu do CubeIDE, com o pool do LVGL em outra SRAM; o build do
  Makefile de hoje tem o mesmo arranjo de RAM do `GRAVAR-3` (abaixo). O build do
  CubeIDE fica para o DT-1, noutro dia.
- **O que muda o que a tela mostra é decisão do Thiago**: tirar o esmaecimento
  das páginas, por exemplo. Medir, sim; mudar, só com o OK dele.

## O que já se sabe, antes de ligar

Lido no código e no binário de 17/10 (`d6cbfd8`); nada disto foi medido na
placa.

| Suspeito | O que o código faz | Por que pesa |
|---|---|---|
| Texto | a fonte TrueType é rasterizada pelo `stb_truetype` **a cada redesenho**, sem cache (`Fonts/tt_font.c:184`); e a NemaGFX manda e espera a GPU **a cada letra** (`lv_draw_nema_gfx_label.c:368-369`), porque só a fonte bitmap nativa pega o atalho | uma tela com 300 letras são 300 rasterizações e 300 esperas por quadro |
| Troca de página | esmaecimento de 180 ms pela opacidade da página inteira (`gui/guiNav.c`, `GUI_NAV_MS`). Opacidade num objeto com filhos obriga o LVGL a desenhar numa camada intermediária, e com `LV_DRAW_LAYER_SIMPLE_BUF_SIZE` de 24 KB uma página de 800 px de largura sai em dezenas de pedaços por quadro | é o cenário mais caro do aparelho, e já existia no `GRAVAR-3` |
| Cópia entre os framebuffers | no modo `DIRECT` com dois buffers, a área redesenhada é copiada para o outro buffer pela CPU, linha a linha (`refr_sync_areas`, `lv_draw_buf.c`) | numa troca de tela, 768 KB por quadro |
| Otimização | `-Os` (`Makefile`, `OPT`) | o desenho por software é laço de CPU |
| Estilos | `LV_OBJ_STYLE_CACHE 0` | cada propriedade de estilo é procurada na árvore |
| Toque | o GT911 é lido pelo I²C a cada 16 ms (o LVGL 9.5 usa o mesmo `LV_DEF_REFR_PERIOD` do redesenho, `lv_indev.c:132`), dentro do mesmo laço que desenha | se a leitura demorar, o quadro espera |
| Entrega | o `flush_cb` troca o buffer no apagamento vertical e libera o LVGL na hora, sem esperar a troca (`Core/Src/main.c:455-486`) | não custa tempo, mas o LVGL pode começar o quadro seguinte no buffer que ainda está no ar: rasgo, a olhar |

E o que **não** é suspeito: o processador está a 160 MHz (lido na placa em
01/09), a cache de instrução está ligada, a de dados fica de fora de propósito
(a SRAM tem de ficar coerente com a GPU e o LTDC), e o laço principal só dorme
quando o LVGL não tem nada a fazer.

### O arranjo de RAM, comparado

| | `GRAVAR-3` (fluido, 02/09) | build do Makefile de hoje | pacote A (10/09, CubeIDE) |
|---|---|---|---|
| pool do LVGL (512 KB) | `0x201D93B8`, SRAM5 | `0x201D9A6C`, SRAM5 | `0x200101C4`, SRAM1 |
| FB2 | `0x20050CC0` | `0x20050BC0` | `0x200E0BC0` |
| FB1 | `0x2010C4C0` | `0x2010C3C0` | `0x2019C3C0` |

Se o build de hoje rodar pesado com o mesmo arranjo do fluido, a causa está no
código que entrou depois de 02/09, e não na RAM.

## Painel × simulador não vale para curvas

O comentário de `demo_backends.c` diz que a conta é a mesma do simulador: é falso desde 17/09 (AUD-CORE-APP-027). O simulador reproduz um exame real de 56 amostras e, sem exame, entrega o ar. A demonstração do firmware é uma senoide em VO2 250 o tempo todo, inclusive na tela inicial. Curva diferente na placa não aponta defeito de desenho nem de LTDC. O comentário só muda com autorização, porque o arquivo é protegido.

## O que a auditoria de 30/10 acrescenta

Do `DOC-SW-14` e da `AUDITORIA-CORE-APP-2026-10-30.md` §13. Antes de ligar:

- **Não compare curva do painel com a do simulador.** O comentário do
  `demo_backends.c` diz que a conta é a mesma, e não é mais: o simulador reproduz
  um exame real, e a demonstração é uma senoide. Diferença de curva não é defeito
  de desenho.
- **Não aperte o botão azul durante medida de relógio.** O kit é LQFP, e a
  transição no PC13 pode perturbar o cristal do RTC (ES0595 §2.2.1).
- **`PLL3CFGR`:** o valor de `PLL3RGE` lido será `11`, a faixa de 8 a 16 MHz, com
  entrada de 4 MHz. Isso já está confirmado no RM0456 como errado. Medir antes e
  depois de sobrescrever `MX_LTDC_ClockConfig`.

Acrescentar às medidas:

1. **Bus error no toque** (`AUD-CORE-APP-057`): contar `BERR` e `BUSY` no I2C2
   com o dedo arrastando por minutos.
2. **Recarga pendente do LTDC** (`AUD-CORE-APP-058`): contar `VBR` já ligado ao
   entrar no `flush_cb`, alternando tela cheia e tela parada. É onde o rasgo e os
   60 fps se encontram.
3. **Quadros em `DEMO=0` também** (`AUD-CORE-APP-053`): o arranjo de RAM muda.
4. **PLL1 do HSE:** feito em 03/12/2026 (R16-17), +0,001 % no kit. Falta medir o baud da UART4 com o MAG real (orçamento de 3,33 %).

## Antes de o kit chegar (no PC, sem placa)

Até 24/10 o firmware não contava quadros entregues: o `g_perf.frame_count` conta
voltas do laço, e o `render_us` mede o `lv_timer_handler()` inteiro. Sem isso a
sessão voltaria para o "parece pesado".

1. ✅ **Instrumentação no firmware (24/10).** Onze campos novos no fim do
   `g_perf` (`Application/Commons/perf_measure.h`), lidos por SWD, sem nada na
   tela: o contador desenhado na tela do pacote B provavelmente foi o que se leu
   como "fps baixo", e ele mesmo custa quadro.
   - `frames`: quadros entregues ao LTDC (o `flush_cb` com o último pedaço);
   - `draw_us` e `draw_max_us`: de `LV_EVENT_RENDER_START` a
     `LV_EVENT_RENDER_READY`, o último e o pior;
   - `refr_us` e `refr_max_us`: de `LV_EVENT_REFR_START` a
     `LV_EVENT_REFR_READY` (layout, cópia entre buffers, desenho e entrega), só
     das atualizações que desenharam;
   - `glyphs` e `font_us_sum`: letras rasterizadas e o tempo somado delas
     (`Fonts/tt_font.c`);
   - `touch_us` e `touch_max_us`: a leitura do GT911;
   - `tick_ms`: o `HAL_GetTick()` da última volta, para cada leitura trazer o
     próprio relógio;
   - `stress`: escrito por SWD; com 1, a tela inteira é invalidada a cada volta,
     e os quadros por segundo dão a capacidade, não a taxa de mudança. Só no
     build de demonstração.
   Os máximos se zeram escrevendo 0 por SWD. Conferido: o firmware compila pelo
   Makefile com os 7 avisos de sempre (+320 B de código, `g_perf` com 68 bytes,
   e o build para se a struct ganhar campo que não seja `uint32_t`); a bateria
   do simulador, sem janela, deu 1262 ok / 0 falhas com os mesmos nomes; das
   41 capturas, 7 mudaram, todas na data, porque a referência é de 17/10
   (olhadas). **Na placa, nada disto foi visto ainda:** o primeiro passo da
   sessão confere que os contadores andam.
2. ✅ **O script de medida, `tools/bancada-desempenho.py` (24/10).** Tira os
   endereços e os deslocamentos do `.elf` pelo `gdb` do CubeIDE; lê o `g_perf`
   inteiro e o `last_cl_id` da NemaGFX duas vezes, pelo gravador em
   `mode=hotplug` (o processador não para); e imprime quadros por segundo,
   tempos, letras por segundo, a parte da fonte, o pior toque e as submissões
   da GPU por segundo, com o tempo até a numeração de 24 bits voltar (R16-05).
   As taxas usam o relógio da placa; só a da GPU usa o do PC. Antes de medir,
   confere que o `SystemCoreClock` lido dá 160 MHz: se não der, o `.elf` não é
   o do binário gravado. Anota cada medida em
   `D:/arquivo-capnografo/bancada-1/medidas.csv`. Conferido sem placa: o
   `--confere` acha os endereços (iguais aos do `nm`) e acerta as contas, com o
   tick e a numeração da GPU dando a volta; quatro sabotagens das contas, todas
   pegas; um `.elf` de antes da instrumentação é recusado; e sem placa ligada o
   erro do gravador sai claro.
3. **As variantes já compiladas**, cada uma de uma cópia limpa do commit e com
   o SHA-1 anotado, em `D:/arquivo-capnografo/bancada-1/`:

   | | o que muda | por quê |
   |---|---|---|
   | B0 | nada: o firmware de hoje, com a instrumentação | a linha de base |
   | B1 | `-O2` no lugar de `-Os` | o desenho por software é laço de CPU |
   | B2 | `make LV_NEMA=0`: tudo por software | se ficar mais rápido no texto, o custo é a espera por letra |
   | B3 | `LV_OBJ_STYLE_CACHE 1` | procura de estilo |
   | B4 | a correção `40a64b3` aplicada | é correção de defeito; medir quanto custa |
   | B5 | `LV_USE_REFR_DEBUG 1` | pinta de cor aleatória o que foi redesenhado: mostra o que se redesenha à toa |
   | B6 | `LV_DRAW_LAYER_SIMPLE_BUF_SIZE` maior, com o pool conferido | o esmaecimento em menos pedaços |
   | B7 | cache de glifo na fonte TrueType, se der tempo de fazer e de ver no simulador que as capturas não mudam | o suspeito número um do texto |

   Tirar o esmaecimento das páginas fica pronto como opção, e só grava se o
   Thiago quiser ver.

## Na bancada

Uns 4 h, no total. O Claude roda os comandos pelo PC; o Thiago faz os toques e
diz o que vê.

### 1. Ligar e conferir (20 min)

1. Cabo USB-C no **CN8** (o do ST-LINK) e a chave **SW1 em "Internal Flash"**.
2. Gravar a referência fluida, para lembrar como ela é:
   `u5-amanha/3-EXPERIMENTO-app-completo-com-gpu.hex` (SHA-1 do `.bin`
   começa com `e571f8e3`, conferido em 24/10). Dois minutos de toque.
3. Gravar o **B0**:

   ```
   PROG=".../cubeprogrammer.win32_2.2.500.202603051304/tools/bin/STM32_Programmer_CLI.exe"
   "$PROG" -c port=SWD -w build/HM_BL.hex -v -rst
   ```

4. Conferir por SWD, sem parar o processador: `g_bootStep` no fim do arranque,
   `g_falta` e `g_gpu2dErro` em 0, o clock em 160 MHz. Os endereços saem do
   `.elf` gravado e mudam a cada build:

   ```
   python tools/bancada-desempenho.py --estado
   ```

5. Baixar a tela para PNG e olhar:
   `python tools/bancada-desempenho.py --tela D:/arquivo-capnografo/bancada-1/B0-inicial.png`.
6. **Conferir que os contadores andam:** medir 10 s parado e 10 s mexendo na
   tela. Parado, quase nenhum quadro; mexendo, `frames` e `glyphs` sobem, e o
   `touch_us` deixa de ser zero.

### 2. A linha de base, no B0 (40 min)

Cada cenário dura 20 s, medido duas vezes, com os máximos zerados antes:

```
python tools/bancada-desempenho.py --zera --segundos 20 --rotulo "B0 C3"
```

Para o C7: `--estresse 1`, medir, e `--estresse 0` no fim.

| | cenário | o que se faz |
|---|---|---|
| C1 | tela inicial parada | nada; conferir que quase não se desenha |
| C2 | monitoração com o exame da demonstração | olhar; os números e as curvas mudam sozinhos |
| C3 | troca de página | cinco trocas seguidas: inicial, monitoração, resultado, lista, inicial |
| C4 | painel e teclado | abrir e fechar o painel Info; abrir o cadastro e deixar o teclado subir |
| C5 | lista de exames | rolar com o dedo, para cima e para baixo |
| C6 | digitação | digitar um nome no teclado do cadastro |
| C7 | estresse | `estresse = 1` em cada tela principal: o teto com a tela inteira mudando |

Anotar em cada um: quadros por segundo, desenho médio e pior, pior quadro,
letras por segundo, a parte da fonte no tempo, pior leitura do toque e
submissões da GPU por segundo. E a impressão do Thiago: fluido, aceitável ou
pesado.

### 3. Os experimentos (1 h 30 a 2 h)

Um por gravação, B1 a B7, e em cada um os cenários que estiverem piores no B0
(sempre o C3 e o C7). Para cada variante, anotar também o tamanho do código e,
no B6, a marca d'água do pool (`HM_BL/Docs/analisa-heap.py` sobre o pool
baixado).

Como ler o resultado:
- **o B2 mais rápido que o B0 no texto** quer dizer que a espera por letra pesa
  mais que a GPU ajuda: o próximo passo é a fonte em bitmap ou o cache de glifo
  (B7), e não desligar a GPU de vez;
- **o B5 piscando onde nada mudou** é invalidação à toa: corrigir na tela
  culpada, no simulador, com caso de bateria;
- **o C3 muito pior que o resto** aponta o esmaecimento: o B6 diz se a camada
  maior resolve; se não resolver, a opção de tirar o esmaecimento vai para o
  Thiago;
- **o B4 mais lento** não tira a correção: ela conserta defeito (DOC-SW-06
  §1.3). Entra, e o custo dela vai para a conta.

### 4. Juntar e confirmar (30 min)

1. Um build com o que ganhou sem mudar a tela, de uma cópia limpa.
2. Todos os cenários de novo.
3. Dez minutos com o exame da demonstração rodando: nenhum travamento, e os
   quadros por segundo estáveis.
4. **R16-05:** com as submissões por segundo do build final, quanto tempo falta
   para a numeração de 24 bits da GPU voltar. Se der menos de 24 h, que é o
   teto de um exame, a correção dessa volta entra antes de qualquer exame longo.

### 5. Se sobrar tempo: o resto da bancada sem o MAG

Na ordem do item 2 da lista do que falta (`ESTADO_DO_PROJETO.md`):
1. a checagem pelo depurador: `SHCSR`, `PWR_VOSR` e `PLL3CFGR` (R16-31 a R16-33);
2. os três testes de tela dos SOUP: os ícones Lucide (alinhamento), um
   caractere que falta na fonte e as barras de rolagem (DOC-SW-06 §1.3);
3. a pausa do silêncio cronometrada (R16-14);
4. acertar o relógio do kit.

## Ao terminar

- Os números na tabela abaixo, no `ESTADO_DO_PROJETO.md` e no DOC-SW-08, com o
  SHA-1 de cada binário gravado.
- Binários, `.elf` e PNGs em `D:/arquivo-capnografo/bancada-1/`.
- O que ganhou vira commit, com a medida no texto; o que muda a tela espera o
  OK do Thiago.

## Tabela para preencher

| build | cenário | quadros/s | desenho médio / pior (ms) | pior quadro (ms) | letras/s | fonte (% do tempo) | toque pior (ms) | GPU (submissões/s) | impressão |
|---|---|---|---|---|---|---|---|---|---|
| B0 | C1 | | | | | | | | |
| B0 | C2 | | | | | | | | |
| B0 | C3 | | | | | | | | |
| B0 | C4 | | | | | | | | |
| B0 | C5 | | | | | | | | |
| B0 | C6 | | | | | | | | |
| B0 | C7 | | | | | | | | |
