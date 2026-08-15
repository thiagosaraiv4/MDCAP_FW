# MDCAP_FW — Contexto Completo: Migração LVGL 8.4.1 → 9.2.2 → 9.5.0

> Documento de transferência. Escrito para que outra pessoa (ou outra IA) retome o
> trabalho sem precisar do histórico da conversa.
>
> **Corpo escrito em 03/08/2026; cabeçalho e avisos revisados em 14/08/2026.**

---

## 0. LEIA ANTES: o que deste documento é HISTÓRICO

Este arquivo é o registro da migração, e **o registro é para ser preservado, não
reescrito**. Mas duas afirmações dele deixaram de valer, e quem abrir na seção 1
acredita nelas:

| O documento diz | Vale hoje |
|---|---|
| "funciona em LVGL **9.2.2**" | **9.5.0** desde 07/08/2026 — ver a seção "Continuação: 9.2.2 → 9.5.0", no fim |
| "Hardware: **STM32H743ZI**" | **O H743 saiu do projeto em 11/08/2026.** O alvo é o STM32U5G9 e não há placa |
| "Acentuação e ícones ❌ pendente" | **Resolvido.** A cobertura de idioma fechou em 14/08, nos três idiomas |

**O estado corrente do projeto não está aqui — está no `ESTADO_DO_PROJETO.md`.**
Este documento responde "como a migração foi feita e por quê", que continua
sendo pergunta legítima e não é respondida em outro lugar.

---

## 1. Estado ao fim da migração 8.4.1 → 9.2.2 (03/08/2026)

> Congelado como estava naquela data. Ver a seção 0 para o que mudou depois.

**O firmware BOOTA e funciona em LVGL 9.2.2.** Splash completa as 9 inicializações, tela inicial
carrega, telas de calorimetria desenham as ondas.

| Item | Estado |
|---|---|
| Boot completo até a tela inicial | ✅ |
| Versão da biblioteca LVGL | ✅ **Migrado para 9.2.2** |
| Gráficos desenhando (linha contínua) | ✅ |
| Eixos dos gráficos (réguas/ticks) | ✅ **Reimplementados com `lv_scale`** |
| Arrasto/Navegação de telas por toque | ✅ **Funcionando de forma fluida** |
| Cards com títulos/valores corretos | ✅ |
| Periféricos (SpO2, EtCO2, bateria) | ✅ religados |
| Modo Testes / Bancada | ⚙️ `SIMULATE_CALORIMETRY 1` e `LV_USE_SYSMON 1` (desligar p/ prod) |
| Suporte a Aceleração DMA2D | ✅ Habilitado `LV_USE_DRAW_DMA2D` (v9.2.2) |
| Acentuação e ícones (`ç`, `ã`, sino, bateria) | ❌ **pendente** |

Hardware: STM32H743ZI, 480 MHz, display 800×480 RGB565, SDRAM 8 MB.
*(Alvo da época. Substituído pelo STM32U5G9 em 11/08/2026 — ver seção 0.)*

---

## 2. A CAUSA RAIZ DE TUDO: cinco patches perdidos

O projeto na v8 tinha **modificações enxertadas dentro da pasta da biblioteca
LVGL**. Ao substituir `Core/Application/Library/lvgl/` inteira pela v9, todas
sumiram de uma vez. Cada uma gerou um sintoma diferente e aparentemente sem relação.

| # | O que se perdeu | Sintoma | Estado |
|---|---|---|---|
| 1 | `lv_conf.h` (mudou de lugar) | pool de 64 KB, insuficiente | ✅ corrigido |
| 2 | Chamada de `initTTfont()` em `lv_obj.c` | travamento sem HardFault | ✅ corrigido |
| 3 | `LV_THEME_DEFAULT_DARK 1` | tela toda branca | ✅ corrigido |
| 4 | `lv_font_montserrat_14` customizada | tofu em acentos e ícones | ❌ **pendente** |
| 5 | Contrato de `get_glyph_bitmap` (mudou na v9) | HardFault ao desenhar texto | ✅ corrigido |

**Lição:** se aparecer um sexto sintoma inexplicável, compare com o commit
`bcd9de4` (baseline v8):

```bash
git grep -n "<simbolo>" bcd9de4 -- "*.c" "*.h"
```

Tudo que existia lá dentro de `Library/lvgl/` e não existe hoje é suspeito.

---

## 3. Correções aplicadas (arquivo por arquivo)

### `Core/Application/Library/lv_conf.h`
> Note que o arquivo saiu de dentro de `lvgl/` — hoje fica um nível acima.

```c
#define LV_MEM_SIZE (256 * 1024U)   // era 64 KB
#define LV_MEM_ADR 0                // RAM interna, NÃO SDRAM
#define LV_THEME_DEFAULT_DARK 1     // era 0 → tela branca
```

**Sobre o pool:** houve uma tentativa de pô-lo na SDRAM (`LV_MEM_ADR 0xC0200000`).
**Não funcionou** — `lv_malloc_zeroed()` dentro de `lv_theme_default_init()`
devolvia NULL e dava HardFault já no `lv_display_create()`. A região `0xC0200000`
nunca havia sido exercitada (os framebuffers só vão até `0xC0177000`).

Na RAM interna cabe folgado:
```
RAM_D1 = 512 KB;  bss sem pool ≈ 53 KB;  53 + 256 = 309 KB
```
A v9 usa muito menos BSS que a v8 (que tinha 318 KB), por isso agora cabe.

### `Core/Src/main.c`

```c
lv_init();
lv_tick_set_cb(HAL_GetTick);
initTTfont();               // ← SEM ISTO O FIRMWARE TRAVA

uint16_t * FB1 = (uint16_t*)0xC0000000;   // era lv_color_t* (enganoso)
uint16_t * FB2 = (uint16_t*)0xC00BB800;

lv_display_set_buffers(lv_display_driver, FB1, FB2,
                       MY_DISP_HOR_RES * MY_DISP_VER_RES * (LV_COLOR_DEPTH / 8),
                       LV_DISPLAY_RENDER_MODE_DIRECT);
```

⚠️ **`sizeof(lv_color_t)` vale 3 na v9**, não 2. O `lv_color_t` deixou de
acompanhar o `LV_COLOR_DEPTH` e virou sempre uma struct `{blue, green, red}`.
A conta antiga declarava 1.152.000 bytes para um buffer de 768.000.

### `Core/Application/App/app.h`
Protótipo de `initTTfont(void)` acrescentado, com o histórico documentado.

### `Core/Application/Fonts/tt_font.c`
**O contrato de `get_glyph_bitmap` mudou entre v8 e v9:**

```c
// v8: devolvia uint8_t* cru com os pixels
// v9: devolve lv_draw_buf_t*  — lv_draw_sw_letter.c faz:
//        lv_draw_buf_t * db = glyph_draw_dsc->glyph_data;
//        blend_dsc.mask_buf    = db->data;
//        blend_dsc.mask_stride = db->header.stride;
```

Devolvendo o array cru, o LVGL lia os primeiros bytes do glifo **como se fossem um
ponteiro** → HardFault com `BFAR = 0x3D003941` (que era pixel da letra 'H').

A correção rasteriza dentro do `draw_buf` fornecido, respeita
`lv_draw_buf_width_to_stride()` e devolve o próprio `draw_buf`.

### `Core/Application/App/gui/monitor.c`

**Ordem de `cardParams[]` estava trocada aos pares** (REE↔VO2, RQ↔VCO2). O array
é indexado pelo enum `sensor_t`, então tudo saía no card errado: a TAB_8 mostrava
"VO2 = 1975" (valor do REE) e "VCO2 = 0" (o RQ de 0,79 formatado como inteiro).

> A ordem **tem** de ser: EtCO2, SpO2, FR, PR, REE, RQ, VO2, VCO2, FiO2, FeO2, FeCO2.

**Gráfico saía como pontos soltos.** Na v9 as propriedades ficam em partes
diferentes do widget:

```c
static void applyChartLineStyle(lv_obj_t *chart)
{
    lv_obj_set_style_line_width(chart, 2, LV_PART_ITEMS);   // a linha
    lv_obj_set_style_width(chart, 0, LV_PART_INDICATOR);    // o marcador
    lv_obj_set_style_height(chart, 0, LV_PART_INDICATOR);
}
```
Chamada nos três criadores: `createChart`, `createChartDual`, `createChartDualAxis`.

### `Core/Application/App/app.cpp`
`ENABLE_PERIPHERALS_ON_BOOT` — chave para desligar SpO2/EtCO2/PowerManager de uma
vez. Está em `1`. Se o boot voltar a travar sem HardFault, pôr em `0` separa
"problema de periférico" de "problema de interface" numa gravação só.

---

## 4. PENDÊNCIAS

### 4.1 Fonte com acentos e ícones

**Estado: RESOLVIDO e confirmado na tela em 03/08/2026, pela via de runtime.**
`ç`, `ã` e os demais acentos aparecem corretos. Custo de CPU: ligeiramente maior,
sem mudança perceptível de FPS. A regeração por `lv_font_conv` (descrita abaixo)
continua sendo a solução mais barata em runtime, mas deixou de ser bloqueante.

**O que foi feito.** A fonte padrão deixou de ser o montserrat de fábrica e
passou a ser o motor TrueType que o projeto já carregava:

```c
/* lv_conf.h */
#define LV_FONT_CUSTOM_DECLARE   LV_FONT_DECLARE(lv_font_tt_14)
#define LV_FONT_DEFAULT &lv_font_tt_14
```

`lv_font_tt_14` é uma instância nova em `tt_font.c` (tamanho 14, `line_height` 16,
`base_line` 3 — métricas copiadas do montserrat_14 de propósito, para a caixa de
linha não mudar e as telas não se deslocarem). Ela rasteriza a partir do
`System_Font[]`, que tem os 243 glifos, então ícones **e** acentos resolvem juntos.

**Duas coisas a verificar na próxima gravação:**

1. *Tamanho aparente.* `stbtt_ScaleForPixelHeight` normaliza por ascent−descent e
   o `lv_font_conv` normaliza pelo quadrado em. O texto deve sair um pouco menor
   que o montserrat. Se incomodar, subir `dsc_tt_14` de 14 para 15 ou 16 em
   `tt_font.c` — o `line_height` fica em 16 de qualquer jeito.
2. *Custo de CPU.* Não existe cache de glifo: cada letra é rasterizada de novo a
   cada redesenho. **Cuidado com uma pegadinha:** `LV_CACHE_DEF_SIZE` **não**
   resolve isso na 9.1 — esse define só alimenta o decodificador de imagens
   (`lv_image_decoder.c`); o único cache de glifo da biblioteca vive dentro do
   binding do FreeType. Para cachear os glifos do motor TT seria preciso montar
   um `lv_cache_t` no próprio `tt_font.c` (`lv_cache_create` com
   `lv_cache_class_lru_rb_count`), copiando o que o `lv_freetype_glyph.c` faz.
   Medido: o custo ficou pequeno, não compensou fazer isso agora.

`LV_FONT_MONTSERRAT_14` continua em 1. Nenhum código da aplicação referencia o
símbolo; desligar economiza ~10 KB de flash, mas é mudança à parte.

---

**Solução definitiva (fonte bitmap, sem custo de runtime).** Faixas que faltam no
montserrat_14 padrão da v9:

| Faixa | Conteúdo |
|---|---|
| 0x20–0x7E | ASCII (tem) |
| **0xA1–0xFA** | **ç ã õ á é í ó ú** (falta) |
| **0xFC–0x130** | **ícones** (falta) |

**A fonte de origem já está no repositório**: o array `System_Font[]` em
`Core/Application/Fonts/gl_system_font.c` **é um arquivo TTF completo** embutido
como bytes. Já foi extraído para:

```
Docs/Font/SystemFont_extraido.ttf     (48.880 bytes, 243 glifos)
```

Verificado: cobre `20-7E`, `A0-C5`, `C7-CF`, `D1-D7`, `D9-DD`, `E0-E4`, `E7-EE`,
`F1-F7`, `FC-130` — exatamente o que a fonte v8 tinha. O `lv_font_montserrat_14`
da v8 foi gerado deste mesmo arquivo; o nome "montserrat" é herança.

**Comando para regerar:**
```bash
npm i -g lv_font_conv
lv_font_conv --font SystemFont_extraido.ttf --size 14 --bpp 4 --format lvgl \
  --no-compress --force-fast-kern-format \
  -r 0x20-0x7E -r 0xA1-0xFA -r 0xFC-0x130 \
  -o lv_font_montserrat_14.c
```
Pôr o resultado em `Core/Application/Fonts/` (fora da pasta do LVGL!) e remover o
que veio com a v9.

### 4.2 Desempenho — LINHA DE BASE MEDIDA (03/08/2026)

Medido com `LV_USE_PERF_MONITOR`, já com `LV_DEF_REFR_PERIOD 16` e o
`HAL_Delay(5)` fixo substituído pelo retorno de `lv_timer_handler()`:

| Situação | FPS | CPU |
|---|---|---|
| Tela inicial parada | 56–60 | 3–5% |
| Telas de monitorização (gráficos) | 40–55 | 40–50% |
| **Troca de aba com animação** | **3** | **99%** |

Conclusão: interface estática é grátis; as ondas custam mas cabem; a animação de
troca de aba redesenha os 800×480 inteiros por quadro (~330 ms cada) e é
inviável sem aceleração. **Animação desligada** (`LV_ANIM_OFF` em `monitor.c`) —
reavaliar depois do DMA2D.

### 4.2.1 Progresso e otimizações aplicadas

1. **Migração para LVGL 9.2.2**: Concluída. A biblioteca foi atualizada para v9.2.2 e `#define LV_USE_DRAW_DMA2D 1` habilitado no `lv_conf.h`.
2. **Desempenho do Laço Principal**: `main.c` atualizado para usar o retorno de `lv_timer_handler()` evitando `HAL_Delay(0)` em renderização contínua.
3. **Réguas dos Gráficos com `lv_scale`**: Ticks e escalas verticais reimplementados nativamente com `LV_SCALE_MODE_VERTICAL_LEFT` e `LV_SCALE_MODE_VERTICAL_RIGHT`.
4. **Instrumentação DWT (480 MHz)**: Implementada em `perf_measure.h` / `perf_measure.c` registrando tempos em microssegundos (`g_perf`).
5. **Navegação por Toque**: Reativada em `monitor.c` (`LV_OBJ_FLAG_SCROLLABLE`) mantendo resposta tátil sem sobrecarga de animação inercial.

### 4.3 Simulador ainda ligado
`monitor.c` tem `#define SIMULATE_CALORIMETRY 1` — gera VO2/VCO2/RQ/REE
fisiologicamente coerentes (RQ derivado, REE por Weir). **Pôr em 0 para produção.**
Ele também acelera os timers de tendência; ao desligar, os períodos reais voltam.

### 4.4 Outros
- `TREND_POINT_COUNT` foi reduzido de 1440 para 360 quando o pool era 64 KB.
  Com 256 KB dá para voltar a 1440 (24 h) se quiser.
- Alarme de calorimetria desligado de fábrica (`DEFAULT_CAL_MAX_ENABLE`) — sem
  isso o aparelho apita sem parar, pois REE ≈ 1800 e o limiar genérico é 120.
- `setAlarms.c` ainda só conhece EtCO2/SpO2/FR/PR e limita o spinbox em 100.
- Rótulo "12 mm/s" do gráfico é fixo, não reflete `sensorCO2.chartSpeed`.

---

## 5. Armadilhas do STM32H7 + LVGL 9 (aprendidas na marra)

**Ponteiro nulo NÃO gera HardFault no H7.** O endereço `0x00000000` é ITCMRAM
válida — ler de `NULL` devolve lixo em vez de falhar. Foi isso que transformou o
`initTTfont()` faltando num travamento silencioso e impossível de pausar.

**A imagem na tela pode ser fantasma.** O LTDC varre a SDRAM continuamente,
independentemente do software. Depois de gravar, o que aparece pode ser resíduo do
firmware anterior. **Imagem coerente não prova que o firmware roda** — a prova é
algo se movendo. Um ciclo de energia apaga a SDRAM e o fantasma vira ruído.

**"Suspend operation timeout" no debugger** = o núcleo não pode ser pausado. Laço
infinito de software pode; acesso a periférico ou barramento que não completa, não.

**Acentos no caminho quebram o GDB.** `OneDrive\Área de Trabalho` vira
`\303\201rea` e o "Source not found" aparece. O debug funciona mesmo assim — use
`bt` na Debugger Console. **Recomendado mover o projeto para `C:\MDCAP\`** (sem
acento, fora do OneDrive, que também disputa arquivos `.o` durante o build).

---

## 6. Técnicas de diagnóstico que funcionaram

**`bt` na Debugger Console** é a ferramenta mais eficaz. Foi ela que apontou
`lv_theme_default_init` e depois `lv_draw_sw_blend_color_to_rgb565`.

**Caminhada de breakpoints** quando o Suspend falha: marque pontos sucessivos, dê
`c` repetidamente e veja qual foi o **último** atingido. O travamento está entre
esse e o seguinte.

```
delete
b main.c:138
b main.c:153
c            → bt a cada parada
```

**Registradores de falha:**
```
p/x *(uint32_t*)0xE000ED28   → CFSR  (tipo da falha)
p/x *(uint32_t*)0xE000ED38   → BFAR  (endereço que causou)
```
`CFSR = 0x8200` = BFARVALID + PRECISERR → erro de barramento preciso.

**A barra do splash é um indicador embutido.** O valor é `(initScreen + 1) * 10`:
10% = `homeScreenInit`, 30% = `monitorInit`, 90% = `menuInit`. Mas o valor é
gravado **antes** da chamada e só desenhado no ciclo seguinte — se travar na
primeira init, a barra fica em 0%.

---

## 7. Mapa de memória

```
FLASH    0x08000000   2 MB      (uso atual ~485 KB)
DTCMRAM  0x20000000   128 KB
RAM_D1   0x24000000   512 KB    bss ~315 KB (inclui pool LVGL de 256 KB)
RAM_D2   0x30000000   288 KB
RAM_D3   0x38000000   64 KB
ITCMRAM  0x00000000   64 KB     ← por isso NULL não falha

SDRAM (8 MB, não mapeada pelo linker — ponteiros fixos no código)
  0xC0000000   FB1     768 KB   (800x480x2)
  0xC00BB800   FB2     768 KB
  0xC0177000   livre até 0xC0800000
```

SDRAM configurada no FMC: 256 colunas × 4096 linhas × 4 bancos × 16 bits.
⚠️ Só o primeiro 1,5 MB foi exercitado na prática. **Não confirmado** se os 8 MB
existem de fato. Teste, se precisar:
```
set *(uint32_t*)0xC0200000 = 0xDEADBEEF
p/x *(uint32_t*)0xC0000000     ← se também for 0xdeadbeef, há aliasing
```

---

## 8. Contexto anterior à migração (trabalho na v8)

Correções feitas na v8 que **devem continuar funcionando** — servem de lista de
verificação anti-regressão:

1. **Escala dos gráficos.** `createChart()` fixava 0–240 para todos. Agora recebe
   `yMin`/`yMax`: EtCO2 em 0–60 mmHg, SpO2 em 0–127 (byte cru do pletismograma).
2. **Rótulos dos eixos dentro da tela.** O LVGL desenha os rótulos do eixo Y
   **fora** do gráfico, à esquerda: 1 px + tick 7 + gap 2 + largura do texto.
   Um gráfico nunca pode ficar em `x < 40`. Para 4 dígitos ("3000") são 56 px.
   Constantes: `CHART_Y_LABEL_ROOM`, `CHART_Y_LABEL_ROOM_4`, `CHART_TOP_LABEL_ROOM`.
   ⚠️ Na v9 o `lv_chart_set_axis_tick()` **não existe** — está dentro de
   `#if LVGL_VERSION_MAJOR < 9`. Os eixos viraram o widget `lv_scale` e **ainda
   não foram reimplementados**.
3. **Eixo do RQ.** O RQ é multiplicado por 100 para caber em eixo inteiro. Um
   callback em `LV_EVENT_DRAW_PART_BEGIN` reescreve o rótulo para `0.80`.
4. **Largura dos labels.** `lv_obj_invalidate()` só redesenha; o label guarda a
   largura calculada no primeiro texto. Um valor que cresce de "0" para "1737"
   sai cortado. Use `lv_label_set_text_static()`, que recalcula o tamanho.
5. **Fonte `Monitor_val`.** Só tem dígitos `0–9` (sem `.`) e mede 45,1 px por
   dígito. Calorimetria usa `ubuntu_16` (TrueType, ~29 px/dígito e tem ponto).
6. **Telas de calorimetria** TAB_7 a TAB_12 (grade numérica, tempo real,
   tendência 24 h, curto prazo, e duas no estilo Q-NRG da COSMED).

---

## 9. Projeto paralelo: TouchGFX no STM32U5

`C:\TouchGFXProjects\MyApplication\` — exploração separada, 800×480, TouchGFX
4.26.1, alvo STM32U5G9J-DK2. **Não compartilha código com o H7** (LVGL e TouchGFX
são incompatíveis); o que porta é o desenho e o modelo do simulador.

Feito: `SwipeContainer` com 3 páginas (grade numérica, gráfico+números, estilo
Q-NRG), simulador de calorimetria portado, cards e fundo em **SVG vetorial**
rasterizado pela NeoChrom, realce de aba animado com `cubicEaseInOut`, medidores
circulares com cor por faixa de qualidade.

Regras do conversor de SVG do TouchGFX, descobertas na prática:
- `gradientUnits="userSpaceOnUse"` **não é suportado** — só `objectBoundingBox`
  (coordenadas de 0 a 1)
- **O parser lê o conteúdo dos comentários XML** — nada de `<tag>` dentro de comentários
- `<path>`, `<rect rx>`, `linearGradient`, `stop-opacity` são suportados
- Um SVG inválido **derrota o build inteiro**, não só a imagem
- `card_bg.svg` → enum `SVG_CARD_BG_ID`

Armadilha: `AbstractDataGraph` chama `setTouchable(true)` no construtor e engole
o arraste do `SwipeContainer`. Use `setTouchable(false)`.

---

## 10. Ordem de inicialização obrigatória

```
HAL_Init() → SystemClock_Config() → MX_GPIO_Init() → MX_FMC_Init()
→ GPIO (PRH_EN, LTDC_EN) → PWM TIM15 (backlight)
→ lv_init() → lv_tick_set_cb(HAL_GetTick) → initTTfont()
→ lv_display_create() → lv_display_set_buffers() → lv_display_set_flush_cb()
→ lv_indev_create() x2 (touch + keypad)
→ main_app() → appInit() → SplashInit()
→ while(1) { lv_timer_handler(); }
```

`initTTfont()` tem de vir **depois** do `lv_init()` e **antes** de qualquer criação
de tela — o LVGL mede o texto já na criação do label, não só ao desenhar.

---

## Continuação: 9.2.2 → 9.5.0 (07/08/2026)

A migração 8 → 9 documentada acima quebrou fontes, recolor, eixos e o simulador.
A 9.2.2 → 9.5.0 foi **muito mais tranquila** — compilou de primeira, zero erros,
apesar de atravessar três releases.

**O motivo de ter sido fácil:** o contrato dos callbacks de fonte
(`get_glyph_dsc` / `get_glyph_bitmap`) não mudou. Era o maior risco, dado o
estrago que a 8 → 9 fez no motor TrueType próprio.

**O motivo de ter sido necessária:** só a partir da 9.3 existe
`src/draw/nema_gfx/`, o backend para a GPU NeoChrom do STM32U5G9. A 9.2.2
trazia apenas NXP, Renesas, SDL, software e VG-Lite.

### Como foi validada

Sem hardware, com a suíte de captura: 13 telas antes, migrar, 13 telas depois,
comparação pixel a pixel ignorando a barra de status. Nenhuma passou de 1,1%, e
as duas maiores eram justamente as de dado vivo.

Levou minutos. **Vale manter esse hábito para a próxima migração.**

### Pendências de configuração que apareceram em cascata

Habilitar vetorial exigiu, cada um travando a compilação com `#error`:

1. `LV_USE_VECTOR_GRAPHIC` + `LV_USE_THORVG_INTERNAL` + `LV_USE_SVG`
2. `LV_USE_MATRIX` — desenhar vetor sem transformar não faz sentido
3. `LV_USE_FLOAT` — o matrix precisa

Nenhum estava no nosso `lv_conf.h`, então vinham com default 0. O `.pro` também
teve que passar a compilar `.cpp`: o ThorVG são 47 arquivos C++ e o glob só
pegava `.c`.

### Correções de resíduo da 8 → 9 que só apareceram agora

- **Markup de recolor** (`"#RRGGBB texto#"`) aparecia cru na tela de alarmes. A
  API `lv_label_set_recolor()` saiu no LVGL 9. Recolorir hoje exige
  `lv_spangroup`.
- **Tofu em teclado e dropdowns**: a causa não era falta de glifo no icon font.
  `TT_get_glyph_dsc_cb` retornava `true` mesmo quando `stbtt_FindGlyphIndex`
  devolvia 0 (o `.notdef`, o próprio retângulo vazio). Como o LVGL só consulta
  `font->fallback` quando o callback falha, o fallback nunca entrava. Agora
  retorna `false` no `.notdef`, e a classe inteira se resolveu de uma vez.

### Para ligar a GPU no U5

Três linhas no `lv_conf.h`, já comentadas lá:

```c
#define LV_USE_NEMA_GFX  1
#define LV_USE_NEMA_LIB  LV_NEMA_LIB_M33_REVC   /* ou _M33_NEMAPVG p/ vetorial */
#define LV_USE_NEMA_HAL  LV_NEMA_HAL_STM32
```

E desligar o DMA2D — no U5 quem acelera é o NeoChrom. O HAL da ST já vem pronto
dentro do LVGL; a integração **não é trabalho nosso**, ao contrário do que se
supunha antes de olhar a 9.5.
