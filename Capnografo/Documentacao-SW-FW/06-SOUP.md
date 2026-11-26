# 06 — Software de terceiros (SOUP) e software legado

| | |
|---|---|
| **Documento** | DOC-SW-06, Lista e avaliação de SOUP e de software legado |
| **Cláusula** | IEC 62304 §4.4 (software legado), §5.3.3 e §5.3.4 (requisitos de SOUP), §7.1.2 e §7.1.3 (SOUP como causa de risco), §8.1.2 (identificação) |
| **Base** | fontes e ELF do commit `c556901`; revisão de 25/09/2026, depois da auditoria da documentação |
| **Situação** | lista conferida no código **e no ELF** (`arm-none-eabi-nm`). A **avaliação de anomalias conhecidas** foi feita em 14/10/2026 e completada em 23/10/2026, com a NemaGFX e as três bibliotecas Arduino (§1.3) |

SOUP é todo software que entra no produto sem ter sido desenvolvido sob o
processo deste projeto. **Software legado** (§4.4) é o que a própria MDI escreveu
antes deste processo. Ferramentas (compilador, Qt, Python) não entram no produto
e ficam na seção 4.

> **Corrigido em 25/09/2026.** A primeira versão deste documento omitia três
> bibliotecas que estão no binário (`String`, `BQ24295`, `BQ27441`) e listava o
> ThorVG, que não está. Achado da auditoria da documentação (DOC-01, DOC-02).

---

## 1. SOUP que entra no binário do firmware

"No ELF" diz quantos símbolos do componente o `nm` acha no binário do
`c556901`, para que ninguém precise acreditar na lista.

| # | Componente | Versão | Origem e licença | Onde | Uso no produto | Modificado? |
|---|---|---|---|---|---|---|
| S-01 | **LVGL** | 9.5.0 (`lv_version.h`) | lvgl.io, MIT | `Application/Library/lvgl/` | toda a interface: objetos, desenho, temporizadores cooperativos, entrada de toque | **sim, desde 10/11/2026, num ponto:** `src/draw/nema_gfx/lv_draw_nema_gfx_label.c`, função `_draw_letter`. O original decidia se pedia o bitmap cru olhando a fonte pedida, e não a que resolveu a letra (`g.resolved_font`); com a TrueType pedida e a Montserrat de reserva respondendo, lia o bitmap cru como `lv_draw_buf_t`, e os símbolos do teclado saíam como retângulos pretos no kit. Corrigido e visto no kit (`D:\arquivo-capnografo\bancada-1\B0-teclado.png` e `B8-teclado.png`); o simulador não compila esse arquivo. A conferir se a 9.6.0 já traz a correção. **Desde 11/11/2026, um segundo ponto, só de medida:** `src/draw/nema_gfx/lv_draw_nema_gfx_stm32_hal.c`, função `nema_wait_irq_cl`, mede quanto a CPU espera a GPU e anota em `g_perf` (`perfGpuWait`, `perf_measure.c`); naquele dia a espera em si não mudou. Mudou depois, em 17 e 18/11/2026 (teto de 2 s, comparação circular e marca da lista 0): ver S-04. O simulador não compila esse arquivo. **Desde 12/11/2026, um terceiro ponto:** `src/core/lv_obj_pos.c`, função `blur_walk_cb`, pula objeto escondido (`LV_OBJ_FLAG_HIDDEN`). A cada invalidação o LVGL 9.5 percorre a tela inteira procurando *blur* para invalidar junto; as páginas do aparelho são filhas da mesma tela, e 817 dos 865 objetos estão escondidos. Objeto escondido não é desenhado, então a imagem não muda (41 capturas iguais fora a hora do exame; quadro idêntico pixel a pixel na troca de vista, com controle). Medido no kit: troca de vista com a pior volta do laço de 125,8 para 77,5 ms; alternando telas, pior quadro de 95,7 para 64,6 ms. Ao atualizar o LVGL, conferir se a versão nova faz a mesma varredura. **Desde 13/11/2026, um quarto ponto:** `src/draw/nema_gfx/lv_draw_nema_gfx_fill.c`, função `lv_draw_nema_gfx_fill`: o preenchimento que é um círculo inteiro (largura igual à altura, raio igual à metade do lado) vai para `nema_fill_circle_aa`, uma primitiva de hardware da GPU, em vez de `nema_fill_rounded_rect_aa`, que recorta os cantos em triângulos na CPU (visto na desmontagem da biblioteca). São os marcadores de ponto dos gráficos ampliados (120 por gráfico com a tendência cheia) e os pontos indicadores de página. Medido no kit: tela do gráfico inteira de 28,5 para 23,0 ms; o marcador de 5 px sai um pouco menor, um círculo de 5 px de verdade, e o Thiago não viu nada estranho. O simulador não compila esse arquivo. **Desde 18/11/2026, um quinto ponto, o envio por lista cheia:** `src/draw/nema_gfx/lv_draw_nema_gfx.c` (funções `lv_draw_nema_gfx_adia_envio` e `lv_draw_nema_gfx_barreira`, e os casos LAYER e LINE), `lv_draw_nema_gfx_fill.c`, `lv_draw_nema_gfx_border.c`, `lv_draw_nema_gfx_line.c`, `lv_draw_nema_gfx_img.c` e `src/draw/sw/lv_draw_sw.c`; e ainda `lv_draw_nema_gfx.h` (os dois protótipos novos), `lv_draw_nema_gfx_init` (guarda a unidade em `hmblUnidade`, para a barreira) e `nema_gfx_wait_for_finish` (zera `hmblPendente`), estes no mesmo `lv_draw_nema_gfx.c` (revisão de 18/11/2026, C-1). No original, preenchimento, borda e cada segmento de linha terminavam com `nema_cl_submit`, e cada envio espera a GPU acabar o anterior; agora só acrescentam comandos, e a lista vai à GPU quando metade enche ou numa barreira (envio e espera): fim de imagem e de camada, e antes de toda tarefa desenhada por software. As barreiras também fecham três corridas que o original tinha com `LV_OS_NONE`: o buffer da camada e a imagem decodificada eram liberados com a GPU ainda lendo, e a tarefa de software atrás de uma camada escrevia junto com a GPU (análise do Agente E, 16/11). Provado no kit (bancadas 5 e 7): tela idêntica pixel a pixel ao original nos gráficos VO2/VCO2 e RQ/EE de um exame, nas licenças e na tela inicial; esperas da GPU por quadro de 188 para 93 e envios por segundo de 5,6 mil para 3,1 mil; o pior quadro não muda (preso à varredura do painel). Contadores por SWD: `g_envioAdiados`, `g_envioBarreiras`. O simulador não compila a NemaGFX. **Uso de internos, sem mudar o LVGL** (ao atualizar, conferir que ainda existem e fazem o mesmo): `Core/Src/main.c` percorre `draw_info.unit_head` e chama `wait_for_finish_cb` antes de entregar o quadro (`9686731`); `App/gui/calCharts.c` (13/11/2026, escalas como imagem) monta um `lv_layer_t` próprio, troca o `layer_head` do display, usa `lv_refr_set_disp_refreshing` e `lv_obj_redraw`, o mesmo caminho de `lv_snapshot_take_to_draw_buf`, que não serve aqui porque o `lv_scale` declara 100 px de margem de desenho. No mais, como importado. Configurado por `lv_conf.h` |
| S-03 | **NemaGFX** | a do LVGL 9.5.0: API 1.4.11, implementação de 2024-06 (`nema_version.h:41-44`); `libnemagfx-float-abi-hard.a`, 298.818 B | Think Silicon, **binário fechado** | `Application/Library/lvgl/libs/nema_gfx/` | acelerador GPU2D NeoChrom | não se aplica. **Sem arquivo de licença junto do `.a`** |
| S-04 | **Adaptador LVGL ↔ NemaGFX** | o do LVGL 9.5.0 | MIT | `lv_draw_nema_gfx_stm32_hal.c` | espera de fim de lista da GPU | **sim, desde 17/11/2026:** teto de 2 s na espera (`nema_wait_irq_cl`): estourando, liga o bit 31 de `g_gpu2dErro` e chama o `Error_Handler` (tela vermelha), provado no kit desligando a IRQ 132. **Desde 18/11/2026:** a volta do contador de envios (R16-05): o número vai de 0xFFFFFF a 0, a lista 0 não pede interrupção e a espera antiga (`last_cl_id < cl_id`) retornava sem esperar nas listas 0 e 1; agora a comparação é circular em 24 bits e a lista 0 é esperada por uma marca (`nema_rb_submit_cl_id`, função interna da biblioteca), contada em `g_clVoltas`. Provado no kit forçando o contador a 0xFFFFF0. O watchdog do R-1 continua fora |
| S-05 | **stb_truetype** | sem versão declarada | domínio público ou MIT | `Application/Fonts/gl_true_type.c` | rasterização das fontes TrueType | **sim**: alocadores em vetores estáticos. Tem defeito latente (R-9) |
| S-06 | **STM32U5 HAL** | driver 1.6.3 (`__STM32U5xx_HAL_VERSION`), do pacote CubeU5 1.9.0 | STMicroelectronics, BSD-3-Clause | `Drivers/STM32U5xx_HAL_Driver/` | periféricos (UART, GPU2D, LTDC, RTC, USB, I²C) | não |
| S-07 | **CMSIS** (núcleo e dispositivo) | CMSIS-Core 6.1 (`cmsis_version.h:33-34`), do pacote CubeU5 1.9.0 | Arm e ST, Apache-2.0 e BSD-3-Clause | `Drivers/CMSIS/` | acesso ao núcleo, vetores, `SystemInit` | não |
| S-08 | **BSP STM32U5G9J-DK2** | o do pacote CubeU5 1.9.0 | ST, BSD-3-Clause | `Drivers/BSP/` | painel RK050HR18, toque GT911, LEDs. **O driver da Octo-SPI não entra no binário** | não |
| S-09 | **STM32 USB Device Library** | a do pacote CubeU5 | ST, licença do pacote | `Middlewares/ST/STM32_USB_Device_Library/` | porta serial virtual (CDC) | não |
| S-10 | **newlib-nano** | a da GNU Arm 14.3 do STM32CubeIDE 2.2.0 | licenças da newlib (BSD e similares) | ligada pelo `-specs=nano.specs` | `snprintf` e `assert` do rasterizador; a `String` saiu em 25/11/2026, mas o `malloc` da newlib continua no binário, referenciado pelo `snprintf` (`__ssputs_r`, `__submore`) e pelo `mktime` (`_tzset_unlocked_r`), conforme o mapa de ligação; medido no kit em 26/11/2026 (bancada 10), o `_sbrk` não foi chamado depois do percurso completo (a afirmação de 25/11 de que o `malloc` tinha saído estava errada) | não. O `_sbrk` do `nosys` não tem limite |
| S-11 | **Fonte Ubuntu** | Regular 0.83 (Canonical), **modificada** | Ubuntu Font Licence 1.0 | `gl_system_font.c` | quase todo o texto da tela | **sim**: subconjunto com 50 glifos trocados por ícones. A licença pede renomear versão modificada, e ela ainda se chama `Ubuntu Regular` |
| S-12 | **Ícones Lucide** | rasterizados em A8 | ISC | `gui/lucide.h` e dados | ícones das telas | rasterizados para o formato do LVGL |
| S-13 | **String** (Wiring/Arduino, Paul Stoffregen) | sem versão declarada | **LGPL 2.1** (`String.hpp:1-20`) | `Application/Library/String/` | classe de texto do driver do carregador | desconhecido. **No ELF: nenhum símbolo desde 25/11/2026** (eram 12): a única String montada, `batt` no `powerManager.cpp`, foi tirada. O código continua no repositório, para os getters de texto do BQ24295, que nada chama |
| S-14 | **BQ24295** (daumemo.com, VIDI-X) | sem versão declarada | **LGPL**, com a v3 recomendada (`BQ24295.cpp:34-40`) | `Application/Devices/BQ24295/` | driver do carregador de bateria da placa do produto | desconhecido. **No ELF: 4 símbolos** |
| S-15 | **BQ27441** (SparkFun) | sem versão declarada | **MIT**, pelo `LICENSE.md` do repositório de origem, lido em 14/10/2026 (cópia em `D:/arquivo-capnografo/referencias`); o arquivo não traz licença (`BQ27441.cpp:1-5`) | `Application/Devices/BQ27441/` | driver do medidor de bateria da placa do produto | desconhecido. **No ELF: 14 símbolos** |

S-13, S-14 e S-15 **não compilam no simulador** (`Simulador/QtLvgl.pro`), então a
bateria de testes não as exercita. S-14 e S-15 servem a chips que o kit não tem.

### 1.1 Risco de conformidade legal: LGPL ligada estaticamente

⚠️ **Registrado em 25/09/2026 como risco de conformidade legal de SOUP**, por
decisão do responsável técnico.

- `BQ24295` (LGPL) está **ligada estaticamente** no firmware. A `String`
  (LGPL 2.1) esteve até 25/11/2026, quando a única instância foi tirada; o
  código dela continua no repositório.
- Até 14/10/2026 a tela de Licenças não citava nenhuma das duas, nem a
  `BQ27441`. **Desde então cita as três**, com o aviso que cada arquivo traz.
  Não traz o texto completo da LGPL: se isso basta é parte da análise jurídica.
- A licença da `BQ27441` não está no arquivo. A do repositório de origem é MIT,
  "Copyright (c) 2016 SparkFun Electronics, Inc.", lida em 14/10/2026; falta
  confirmar que a cópia daqui veio desse repositório e de uma versão sob ela.

**Plano de ação, decidido pelo RT:** em ciclos futuros, analisar o isolamento
dessas bibliotecas, ou trocá-las por alternativas de licença permissiva.

**Nota técnica para essa análise.** Num microcontrolador sem sistema
operacional não existe ligação dinâmica: o firmware é uma imagem só. O caminho
que a LGPL 2.1 prevê para ligação estática (§6) é entregar ao usuário os
objetos da aplicação, para que ele possa religar o binário com outra versão da
biblioteca. As outras saídas são reescrever as três partes (são pequenas e
servem a chips de energia) ou usar drivers de licença permissiva. A análise
jurídica é da empresa.

### 1.2 Requisitos que o produto faz a cada SOUP (§5.3.3, §5.3.4)

| SOUP | Requisito funcional | Desempenho, recursos e hardware exigidos |
|---|---|---|
| LVGL | desenhar a interface e entregar os eventos de toque sem perder um | pool estático de 512 KiB; Cortex-M33; tique de 1 kHz. O quadro de 247 µs medido em 01/09 foi **com a tela parada** e antes das telas atuais: não serve de evidência para a versão de hoje |
| NemaGFX | terminar cada lista de comandos | GPU2D do U5G9 com o relógio da DCACHE2 ligado; a espera tem de ter teto, e hoje não tem |
| stb_truetype | rasterizar os glifos usados, sem escrever fora dos vetores | até 64 arestas ativas por glifo (acima disso, o defeito do R-9) |
| HAL, CMSIS, BSP | UART a 115200 sem perda de byte; RTC; LTDC; GPU2D; toque | STM32U5G9 e o kit DK2; a ISR da UART custa ~0,5 µs por byte |
| USB Device | CDC para bancada | USB OTG HS; não é função do produto hoje |
| newlib-nano | `snprintf` correto | `malloc` com limite (não tem) |
| String, BQ24295, BQ27441 | ler carregador e medidor de bateria | I²C da placa do produto; o kit não tem os chips |

### 1.3 Anomalias conhecidas (§7.1.3)

**Levantamento de 14/10/2026**, na web e conferido contra o binário e o código:
LVGL, stb_truetype, a HAL, o CMSIS e o BSP da ST, a biblioteca USB e a newlib.
**Completado em 23/10/2026** com a NemaGFX e as três bibliotecas Arduino. A
Think Silicon e a ST não publicam lista de defeitos da NemaGFX: o registro
público é o rastreador do LVGL, que distribui o binário: as issues que citam
a NemaGFX, de 10/2024 até 23/10/2026, foram listadas todas, e lidas as que
tocam o que o aparelho usa. Das bibliotecas Arduino, os repositórios de
origem, com issues e pull requests, e o histórico das correções do `String`
no Arduino. A errata do silício do STM32U5G9 é hardware e fica para a
bancada.

| SOUP | O que se publicou | Afeta o produto? |
|---|---|---|
| LVGL 9.5.0 | Nenhum aviso de segurança publicado (página de *security advisories* do repositório, 14/10). Não houve 9.5.x; a 9.6.0, de 16/09/2026, traz cerca de 271 correções (CHANGELOG da v9.6.0) | **Sim, uma, latente:** commit `40a64b3` (PR #10230), "ensure cmd end wait in !LV_USE_OS mode". Na nossa cópia, com `LV_USE_OS = LV_OS_NONE`, o despacho da NemaGFX dá a tarefa por pronta logo depois de enviar a lista de comandos, e preenchimento, imagem, borda, linha, triângulo e arco não esperam a GPU terminar (só o texto espera). Uma tarefa por software na mesma área pode começar antes e ser pintada por cima. ~~O quadro entregue ao display sai completo, porque o LVGL espera a GPU antes (`lv_draw_wait_for_finish`).~~ **Corrigido em 14/11/2026 (revisão independente de 13/11):** isso era falso com `LV_OS_NONE`, porque `lv_draw_wait_for_finish` só age sob `#if LV_USE_OS` (`lv_draw.c`); medido no kit em 12/11, a entrega podia sair com a GPU ainda escrevendo (raro, até 1,9 ms). Desde `9686731` o `flush_cb` (`main.c`) espera as unidades de desenho antes de entregar o quadro, e as escalas como imagem (`calCharts.c`, `ec8bb20`) fazem o mesmo. A corrida entre tarefas da GPU e de software DENTRO do quadro continua sem correção. Nunca visto na nossa placa; é o mecanismo da lvgl#9362, em que outro usuário viu o framebuffer corromper ao pintar um retângulo simples numa U5A9 com o LVGL sem `LV_USE_OS`, e resolveu com a mesma espera. **Ação: aplicar a correção na bancada e medir**, porque ela acrescenta esperas sem teto (R-1). O diff está em `HM_BL/Docs/patch-lvgl-40a64b3-nemagfx-sem-so.diff`. É outro mecanismo que o rasgo do `flush_cb` (DOC-SW-10; corrigido em 12/11, `2a3e333`) |
| LVGL 9.5.0, outras da 9.6.0 | laço infinito e acesso fora do vetor no cache de máscara circular (`f9c0597`, renderizador por software, cantos arredondados); laço infinito no cálculo de layout (`ec3b2d5`, flex); verificações de alocação que faltavam (arco `fbbc2cc`, sombra e máscara `8783e15`, buffer de glifo do rótulo `50693fc`, estouro em `lv_calloc` `6645af0`, alinhamento no TLSF `9242b9f`); referência a variável de pilha no desenho de rótulo (`01b1bca`); rolagem do campo de uma linha (`607ce5a`); sinal numa conta da matriz de botões (`1e334db`) | **Possivelmente**, em funções que o aparelho usa; nenhum foi visto. Os dois laços infinitos, lidos pelos diffs em 14/10, **são pouco prováveis aqui**: o da máscara circular (`circ_calc_aa4`) aparece com raio enorme (o caso da correção usa um objeto de 2560 px com raio de 1280), e os raios do aparelho são de poucos px; o do layout pede tamanho em porcentagem com mínimo ou máximo dentro de um pai de tamanho por conteúdo, ou mínimo maior que máximo, e o aparelho não usa mínimo nem máximo de tamanho (os nove `LV_PCT` ficam em contêineres de tamanho fixo). As alocações só pesam com heap esgotado. **Decisão do projeto**: subir para a 9.6.x ou aplicar estas correções uma a uma, com a bateria e a bancada |
| stb_truetype (modificado) | CVE-2022-25514, CVE-2022-25515 e CVE-2022-25516 (v1.26): leitura fora do vetor com arquivo de fonte malicioso; contestados, porque a biblioteca declara servir só a fonte confiável | **Não:** a única fonte é a `System_Font`, constante embutida no firmware; nenhuma fonte entra de fora |
| STM32 USB Device Library | Os CVEs publicados da ST (CVE-2021-34259, CVE-2021-34268, CVE-2021-42553) são da pilha de **host** (`USBH_ParseCfgDesc`, `USBH_ParseDevDesc`) | **Não:** o firmware só usa a pilha de dispositivo; `nm` no ELF de 14/10: 0 símbolos `USBH_`, 64 `USBD_`. A versão da biblioteca não está declarada nos fontes |
| HAL 1.6.3, CMSIS de dispositivo 1.4.3, BSP da STM32U5G9J-DK2 1.2.1 (os do pacote CubeU5 1.9.0, conferidos nos `#define` de versão) | São os mais recentes publicados (notas de versão de 03/06/2026). A HAL lista "N/A" em limitações conhecidas; as limitações do pacote são de outros componentes (USBX, NetXDuo, Wi-Fi, exemplos) | **Não**, pelo que está publicado. Uma nota da 1.9.0 manda ligar o relógio da DCACHE2 só com a GPU2D em uso: já está assim, com o motivo escrito (`board_shim.c:85-96`, `main.c:198-224`) |
| newlib-nano | CVE-2019-14871 a CVE-2019-14878: ponteiro nulo quando uma alocação interna falha (`REENT_CHECK`), corrigidos na 3.3.0 com `--enable-newlib-reent-check-verify` | **Não:** a GNU Arm 14.3 do STM32CubeIDE 2.2.0 traz a newlib **4.5.0** (`_newlib_version.h`) com `_REENT_CHECK_VERIFY 1` (`newlib.h`) |
| NemaGFX (S-03), a biblioteca NemaPVG | Nem a Think Silicon nem a ST publicam lista de defeitos. O nosso `.a` é idêntico ao das tags v9.5.0 e v9.6.0 e do `master` do LVGL (mesmo hash de blob do git, 23/10): não há binário mais novo. Publicado: o retângulo arredondado **semitransparente** sai com um triângulo mais escuro (`nema_fill_rounded_rect_aa`, lvgl#7337), corrigido para a U5 pela biblioteca "revC" (PR #8138, 04/2025); a NemaPVG, que é a do U5G9, entrou dois meses depois (PR #8430), e ninguém disse se traz a correção. E o antisserrilhado pobre em cantos e círculos de raio pequeno no U5G9 com a NemaVG ligada (lvgl#7866, fechada sem resposta; aqui a NemaVG é desligada) | **Possivelmente, só na aparência.** Os únicos retângulos arredondados semitransparentes das telas são as barras de rolagem das listas (60 %). **Ação: olhar na placa** as barras de rolagem e os cantos arredondados pequenos |
| Adaptador NemaGFX (S-04): alinhamento | Imagem cuja origem não está alinhada em 4 bytes sai com cores erradas, relatado no nosso kit, a STM32U5G9J-DK2 (lvgl#9975, aberta, 04/2026). A saída confirmada por dois usuários é `LV_ATTRIBUTE_MEM_ALIGN_SIZE 4` com `LV_ATTRIBUTE_MEM_ALIGN __attribute__((aligned(4)))`; a nota proposta para o `lv_conf.h` diz que a NemaGFX pede buffer de imagem alinhado em palavra | **Possivelmente.** O nosso `lv_conf.h` tem `LV_ATTRIBUTE_MEM_ALIGN_SIZE 1` e `LV_ATTRIBUTE_MEM_ALIGN` vazio, e o firmware compila com `-Os`, em que, diz o próprio `lv_conf.h`, os dados podem não sair alinhados. Os quatro ícones Lucide (A8) começam em endereço múltiplo de 4 no ELF de 17/10, mas por acaso: nada no código garante. E cada linha deles tem 18 bytes, então as linhas seguintes não ficam alinhadas; se a GPU exige isso também, não está publicado. Os glifos são desenhados no `draw_buf` do LVGL, alinhado em 4 (`LV_DRAW_BUF_ALIGN`). **Ação: ligar o alinhamento de 4 bytes e olhar os ícones na placa** |
| Adaptador NemaGFX (S-04): substituto de glifo | Com `LV_USE_FONT_PLACEHOLDER 1`, o glifo que falta desenha o retângulo de substituto e deixa a GPU no modo de preenchimento: os glifos seguintes do mesmo rótulo saem como retângulos brancos (lvgl#9966; corrigido na 9.6.0, `672e8f5`, 20 linhas em `lv_draw_nema_gfx_label.c`) | **Possivelmente.** Temos `LV_USE_FONT_PLACEHOLDER 1`, e a nossa cópia não tem a correção. Cai no substituto o caractere que nem a fonte TrueType nem a Montserrat de reserva têm (`tt_font.c` devolve falso no `.notdef`), por exemplo um nome relido do disco com byte estranho. Só com a GPU: o simulador desenha por software, e a bateria não vê. **Ação: aplicar a `672e8f5`, ou desligar o substituto** |
| Adaptador NemaGFX (S-04): os outros | Artefatos em rótulos no U5G9 com a NemaPVG, que o autor resolveu desligando a DCACHE2 (lvgl#9796). Imagem girada mais escura (lvgl#9402) ou escalada sem desenhar (`9e61721`, 9.6.0). Com `LV_USE_OS`, a tarefa dada por pronta antes de a GPU terminar (lvgl#10851, aberta em 19/10/2026). Um literal `0.5` em `double` no desenho de glifo de 1 a 4 bits, que puxa soft-float: 9 % da CPU numa cena de texto no U5G9 (`eaeed76`, 9.6.0) | **Não**, nos quatro: a DCACHE2 está desligada e a SRAM fica fora do cache (`main.c:198-230`); o aparelho não gira nem escala imagem; o firmware é `LV_OS_NONE`, e o caso sem sistema operacional é o da `40a64b3`, acima; e o soft-float só custa tempo, e só na Montserrat de reserva (4 bits), porque a fonte TrueType entrega A8 |
| String (S-13) | Nenhum CVE. A cópia corresponde ao `WString.cpp` do núcleo AVR do Arduino entre 07/2016 e 07/2019 (tem a correção `5dd628a`, do `move` de uma String inválida, e não a `c270eaa`, do teste de nulo no destrutor), reformatada e com `ltoa`, `ultoa` e `dtostrf` próprios. Corrigido depois, no ArduinoCore-API: `concat` e `copy` com `strcpy` passam do tamanho pedido quando o texto é mais longo (`59dd995`, `d6fd84f`); `move` que copia em vez de mover, e cópia sobreposta quando a origem é a própria String (`9668aa6`, `b99609e`); o construtor de `float` e `double`, com 33 bytes, estoura com número grande (`952d776`, `3c76ef2`; no núcleo AVR, em 2025 e 2026) | **Não**, no uso de hoje. Dos 12 símbolos no ELF, o `concat` só recebe literais, com o tamanho tirado do `strlen`; o `move` só recebe temporários; os construtores numéricos não estão no binário. E nada disso roda no kit, que não tem o carregador |
| BQ24295 (S-14) | Nenhum. Os dois repositórios de origem não têm issue nem pull request: `VIDI-X/VIDI-X_BQ24295`, o "v.1.1" do cabeçalho (três commits, de 28/03/2024), e `daumemo/Arduino_BQ24295`, de 03/06/2020, de que ela deriva | — (o defeito que importa é da porta para a HAL: tabela de baixo) |
| BQ27441 (S-15) | A cópia é a v1.1.0 da SparkFun, de 29/03/2020, a última (tem as funções do PR #6 e a correção da issue #4), passada da `Wire` para a HAL. O repositório tem 11 issues, 6 abertas. A que pesa: **a TI exige 66 µs de barramento livre entre pacotes** (issues #12 e #14, abertas; folha de dados SLUSBH1C, §9.5.4.3 e tabela 8.11), e acima de 100 kHz o subcomando tem de ir em escritas de 1 byte. A mesma seção proíbe repetir um comando padrão mais de duas vezes por segundo, sob pena de o medidor reiniciar. As outras são de configuração (`setCapacity`, limiares de SOC1: #2, #11, #12) de dúvida de uso (#5, #8, #9, #13) e do nome no gerenciador de bibliotecas (#7); o PR #10, fechado sem entrar, diz que a temperatura vem em 0,1 K | **Possivelmente, na placa do produto.** O `BatteryStats()` faz sete leituras seguidas, sem espera, e o `readControlWord` escreve 2 bytes e lê logo em seguida. Leitura que falha devolve 0, e só a tensão é conferida: com a tensão boa e a carga falhando, a barra mostraria "0 %" com a bateria vazia. A cadência está dentro do limite: uma leitura de cada comando por segundo (`appTask`, 1000 ms). As funções de configuração e a de temperatura não estão no binário. **No kit, nada disso roda**: o `hi2c4` não é inicializado, a tensão volta 0 e o resto não é lido |

Referências: github.com/lvgl/lvgl/security/advisories; github.com/lvgl/lvgl/releases;
docs/src/changelog/CHANGELOG.mdx da tag v9.6.0; github.com/lvgl/lvgl/commit/40a64b3;
nvd.nist.gov para os CVEs citados; o aviso da Census Labs sobre a newlib. Para
a NemaGFX e as bibliotecas Arduino (23/10): as issues e os PRs citados, em
github.com/lvgl/lvgl; github.com/sparkfun/SparkFun_BQ27441_Arduino_Library
(issues e tags); github.com/VIDI-X/VIDI-X_BQ24295 e
github.com/daumemo/Arduino_BQ24295; os históricos do `WString.cpp` em
github.com/arduino/ArduinoCore-avr e do `api/String.cpp` em
github.com/arduino/ArduinoCore-API; as folhas de dados da TI SLUSBH1C
(BQ27441-G1) e SLUSBC1B (BQ24295).

Anomalias que o projeto achou **por conta própria** nos SOUP:

| SOUP | Anomalia | Situação |
|---|---|---|
| stb_truetype modificado | alocador soma em unidades de 4 B e incrementa em bytes: corrupção de memória latente com mais de 64 arestas ativas | R-9. **Corrigido em 08/10**: conta em bytes e com limite, e a mesma guarda nos outros vetores; o que não cabe não é desenhado |
| Adaptador NemaGFX | `nema_wait_irq_cl` gira sem teto; com o erro da GPU desligado, trava | R-1, Fase 3 |
| LVGL | `LV_ASSERT_HANDLER` padrão é `while(1)`: congela a tela | R-1, Fase 3 |
| LVGL | `lv_timer` não recupera atraso: temporizador de 500 ms não é relógio | R4-01. **Contornado em 06/10**: o relógio do exame saiu do temporizador (`examTimerTick`, no laço) |
| LVGL | `CLICKED` chega também depois de toque longo | R-8. **Contornado em 07/10**: o toque em abortar só abre uma pergunta, e descartar pede um segundo toque |
| newlib (nosys) | `_sbrk` sem limite. **Resolvido em 26/11/2026:** o `_sbrk` é o de `syscalls.c`, que recusa qualquer pedido e para com `g_falta` 8; da libnosys só entra o `_exit` | R-1/R-5, a decidir |
| BQ24295, na porta para a HAL | `getRegister()` **grava 0x01 no registrador antes de ler**: usa `HAL_I2C_Mem_Write` com um byte de dado onde o original só apontava o endereço. Os registradores 00 a 07 são de leitura e escrita (SLUSBC1B, §8.6.1), e 0x01 neles desligaria, no REG05, a terminação, o watchdog e o temporizador de segurança da carga; no REG01, a própria carga; e baixaria, no REG00, a corrente de entrada para 150 mA. E o construtor global roda antes do `main()`, com o `hi2c4` zerado: a HAL responde ocupado, a detecção do chip (`gReady`) nunca dá verdadeiro, e ninguém a lê | **A leitura foi corrigida em 25/11/2026** (`getRegister()` passa a usar só o `HAL_I2C_Mem_Read`, que já aponta o registrador; comentário no arquivo), sem hardware para exercitar. **O construtor global continua** rodando antes do `main()` com o `hi2c4` zerado. Antes da correção: latente. Hoje só entram no binário as leituras do 0x0A (no construtor) e do 0x08 (`getStatus`), que são só de leitura. Mas o arquivo tem 36 chamadas sobre 00 a 07, nos getters e nos setters que leem antes de gravar. **Corrigir antes de ligar qualquer uma**, com o módulo de energia |
| String, no `powerManager.cpp` | `batt = bq24295.getStatus()` monta uma String de seis pedaços por segundo, e `batt` nunca é lida | a construção global de `batt` aloca antes do `main` em todo build (AUD-CORE-APP-044); a repetição, só na placa do produto, com o medidor respondendo: alocações a cada segundo no heap da newlib, com o `_sbrk` sem limite (linha acima). **Tirada em 25/11/2026**: a `String` não está mais no binário; o `malloc` da newlib continua no binário, referenciado pelo `snprintf` (`__ssputs_r`, `__submore`) e pelo `mktime` (`_tzset_unlocked_r`), conforme o mapa de ligação; medido no kit em 26/11/2026 (bancada 10), o `_sbrk` não foi chamado depois do percurso completo |

---

## 2. SOUP presente no repositório e fora do binário

| Componente | Situação |
|---|---|
| **ThorVG** 0.15.3 (vem com o LVGL) | desligado: `LV_USE_THORVG_INTERNAL 0` (`lv_conf.h:834`) e `LV_USE_SVG 0` (`:838`); nenhum símbolo no ELF |
| Driver da Octo-SPI `MX66UW1G45G` (BSP) | não entra no ELF |

O repositório não traz HAL nem CMSIS do STM32H7: o build do U5 usa só
`Drivers/STM32U5xx_HAL_Driver`, `Drivers/CMSIS` e `Drivers/BSP`.

---

## 3. Software legado da MDI (§4.4)

Código escrito para o capnógrafo que precedeu este projeto, antes deste
processo. Autoria declarada nos arquivos: "Samuel", e "saalr" no `fifo`. A
§4.4 pede que ele seja avaliado: o que dele entra no produto, o risco, e o que
fazer.

| Componente | Onde | No ELF | Uso hoje | Situação |
|---|---|---|---|---|
| `SensorSpo2` | `Application/Devices/Spo2/` (apagado) | não, desde 14/10 | era iniciado no arranque sobre handle de UART zerado, e inerte | **apagado do repositório em 14/10/2026** (P-21); o histórico do git guarda o código |
| `EtCO2` | `Application/Devices/EtCO2/` (apagado) | não, desde 14/10 (eram 12 símbolos) | idem | idem |
| `Uart` | `Application/Drivers/Uart/` (apagado) | não, desde 14/10 (eram 9 símbolos) | base dos dois acima; definia `HAL_UART_ErrorCallback` e `HAL_UARTEx_RxEventCallback`, que nenhuma interrupção chamava | idem |
| `Rtc` | `Application/Drivers/Rtc/` | 2 símbolos | leitura e escrita do relógio | em uso |
| `fifo` | `Application/Commons/fifo/` | 2 símbolos | fila genérica | a avaliar |
| `commons`, `perf_measure` | `Application/Commons/` | sim | tipos e medida de tempo (`g_perf`) | em uso |
| `FT5xx6` | `Application/Devices/FT5xx6/` | não | toque da placa antiga | fora do binário |

**Avaliação pendente (§4.4.2 a §4.4.5):** o risco de cada componente em uso, a
lacuna de documentação e o plano (manter, documentar ou retirar).

---

## 4. Ferramentas (não entram no produto)

| Ferramenta | Versão | Uso |
|---|---|---|
| **STM32CubeIDE** | 2.2.0 | **build oficial de produção** (build gerenciado, `.cproject`) e gravação |
| GNU Arm Toolchain | 14.3 rel1, do STM32CubeIDE 2.2.0 | compila e liga o firmware; o `arm-none-eabi-gdb` dela dá ao `tools/bancada-desempenho.py` os endereços e os deslocamentos lidos na placa |
| GNU Make | a do STM32CubeIDE 2.2.0 | build pelo `Makefile`, conferência independente |
| STM32CubeMX | a instalada | referência de configuração (`.ioc`) |
| STM32CubeProgrammer CLI | a do CubeIDE | gravação, e leitura da placa por SWD sem parar o processador (`tools/bancada-desempenho.py`) |
| Qt | 6.11.1, MinGW 13.1 | simulador e bateria de testes (ferramenta de verificação) |
| Python | 3.11 | ferramentas de verificação em `tools/` |

---

## 5. Pendências da qualidade

1. **Levantar as anomalias conhecidas** de cada SOUP (§1.3). Feito em 14/10/2026
   para LVGL, stb_truetype, HAL/CMSIS/BSP, USB e newlib, e em 23/10/2026 para a
   NemaGFX e as bibliotecas Arduino. As ações que ele deixou são de bancada
   (alinhamento, substituto de glifo, retângulos semitransparentes) e do módulo
   de energia (BQ24295 e BQ27441); estão no DOC-SW-10 §3.
2. **LGPL:** análise de isolamento ou troca (§1.1). Feito em 14/10/2026: as três
   bibliotecas na tela de Licenças, e a licença da `BQ27441` lida no repositório
   de origem (MIT).
3. **NemaGFX:** obter a licença de redistribuição do binário da Think Silicon.
   Junto, perguntar à ST se há lista de defeitos da NemaGFX e se a NemaPVG do
   LVGL traz a correção da revC (lvgl#7337).
4. **Fonte Ubuntu modificada:** renomear, como pede a cláusula 2 da UFL, ou
   decidir outra fonte.
5. **Software legado:** avaliar cada componente em uso. `SensorSpo2`, `EtCO2` e
   `Uart` saíram do build e do repositório em 14/10/2026 (§3, P-21).
