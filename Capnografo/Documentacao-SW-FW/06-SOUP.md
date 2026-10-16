# 06 — Software de terceiros (SOUP) e software legado

| | |
|---|---|
| **Documento** | DOC-SW-06, Lista e avaliação de SOUP e de software legado |
| **Cláusula** | IEC 62304 §4.4 (software legado), §5.3.3 e §5.3.4 (requisitos de SOUP), §7.1.2 e §7.1.3 (SOUP como causa de risco), §8.1.2 (identificação) |
| **Base** | fontes e ELF do commit `c556901`; revisão de 25/09/2026, depois da auditoria da documentação |
| **Situação** | lista conferida no código **e no ELF** (`arm-none-eabi-nm`). A **avaliação de anomalias conhecidas** foi feita em 14/10/2026 (§1.3), menos a NemaGFX, sem lista pública, e as três bibliotecas Arduino |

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
| S-01 | **LVGL** | 9.5.0 (`lv_version.h`) | lvgl.io, MIT | `Application/Library/lvgl/` | toda a interface: objetos, desenho, temporizadores cooperativos, entrada de toque | não, pelo que o git mostra (entrou por importação). Configurado por `lv_conf.h` |
| S-03 | **NemaGFX** | a do LVGL 9.5.0: API 1.4.11, implementação de 2024-06 (`nema_version.h:41-44`); `libnemagfx-float-abi-hard.a`, 298.818 B | Think Silicon, **binário fechado** | `Application/Library/lvgl/libs/nema_gfx/` | acelerador GPU2D NeoChrom | não se aplica. **Sem arquivo de licença junto do `.a`** |
| S-04 | **Adaptador LVGL ↔ NemaGFX** | o do LVGL 9.5.0 | MIT | `lv_draw_nema_gfx_stm32_hal.c` | espera de fim de lista da GPU | não. A espera sem teto é um achado (R-1) |
| S-05 | **stb_truetype** | sem versão declarada | domínio público ou MIT | `Application/Fonts/gl_true_type.c` | rasterização das fontes TrueType | **sim**: alocadores em vetores estáticos. Tem defeito latente (R-9) |
| S-06 | **STM32U5 HAL** | driver 1.6.3 (`__STM32U5xx_HAL_VERSION`), do pacote CubeU5 1.9.0 | STMicroelectronics, BSD-3-Clause | `Drivers/STM32U5xx_HAL_Driver/` | periféricos (UART, GPU2D, LTDC, RTC, USB, I²C) | não |
| S-07 | **CMSIS** (núcleo e dispositivo) | CMSIS-Core 6.1 (`cmsis_version.h:33-34`), do pacote CubeU5 1.9.0 | Arm e ST, Apache-2.0 e BSD-3-Clause | `Drivers/CMSIS/` | acesso ao núcleo, vetores, `SystemInit` | não |
| S-08 | **BSP STM32U5G9J-DK2** | o do pacote CubeU5 1.9.0 | ST, BSD-3-Clause | `Drivers/BSP/` | painel RK050HR18, toque GT911, LEDs. **O driver da Octo-SPI não entra no binário** | não |
| S-09 | **STM32 USB Device Library** | a do pacote CubeU5 | ST, licença do pacote | `Middlewares/ST/STM32_USB_Device_Library/` | porta serial virtual (CDC) | não |
| S-10 | **newlib-nano** | a da GNU Arm 14.3 do STM32CubeIDE 2.2.0 | licenças da newlib (BSD e similares) | ligada pelo `-specs=nano.specs` | `snprintf`, `malloc` pela classe `String`, `assert` do rasterizador | não. O `_sbrk` do `nosys` não tem limite |
| S-11 | **Fonte Ubuntu** | Regular 0.83 (Canonical), **modificada** | Ubuntu Font Licence 1.0 | `gl_system_font.c` | quase todo o texto da tela | **sim**: subconjunto com 50 glifos trocados por ícones. A licença pede renomear versão modificada, e ela ainda se chama `Ubuntu Regular` |
| S-12 | **Ícones Lucide** | rasterizados em A8 | ISC | `gui/lucide.h` e dados | ícones das telas | rasterizados para o formato do LVGL |
| S-13 | **String** (Wiring/Arduino, Paul Stoffregen) | sem versão declarada | **LGPL 2.1** (`String.hpp:1-20`) | `Application/Library/String/` | classe de texto usada pelo driver do carregador | desconhecido. **No ELF: 12 símbolos** |
| S-14 | **BQ24295** (daumemo.com, VIDI-X) | sem versão declarada | **LGPL**, com a v3 recomendada (`BQ24295.cpp:34-40`) | `Application/Devices/BQ24295/` | driver do carregador de bateria da placa do produto | desconhecido. **No ELF: 4 símbolos** |
| S-15 | **BQ27441** (SparkFun) | sem versão declarada | **MIT**, pelo `LICENSE.md` do repositório de origem, lido em 14/10/2026 (cópia em `D:/arquivo-capnografo/referencias`); o arquivo não traz licença (`BQ27441.cpp:1-5`) | `Application/Devices/BQ27441/` | driver do medidor de bateria da placa do produto | desconhecido. **No ELF: 14 símbolos** |

S-13, S-14 e S-15 **não compilam no simulador** (`Simulador/QtLvgl.pro`), então a
bateria de testes não as exercita. S-14 e S-15 servem a chips que o kit não tem.

### 1.1 Risco de conformidade legal: LGPL ligada estaticamente

⚠️ **Registrado em 25/09/2026 como risco de conformidade legal de SOUP**, por
decisão do responsável técnico.

- `String` (LGPL 2.1) e `BQ24295` (LGPL) estão **ligadas estaticamente** no
  firmware.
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

**Levantamento de 14/10/2026**, na web e conferido contra o binário e o código.
Cobre LVGL, stb_truetype, a HAL, o CMSIS e o BSP da ST, a biblioteca USB e a
newlib. **Falta**: a NemaGFX, que não tem lista pública de defeitos (perguntar à
Think Silicon), e os repositórios das três bibliotecas Arduino, que servem a
chips que o kit não tem. A errata do silício do STM32U5G9 é hardware e fica
para a bancada.

| SOUP | O que se publicou | Afeta o produto? |
|---|---|---|
| LVGL 9.5.0 | Nenhum aviso de segurança publicado (página de *security advisories* do repositório, 14/10). Não houve 9.5.x; a 9.6.0, de 16/09/2026, traz cerca de 271 correções (CHANGELOG da v9.6.0) | **Sim, uma, latente:** commit `40a64b3` (PR #10230), "ensure cmd end wait in !LV_USE_OS mode". Na nossa cópia, com `LV_USE_OS = LV_OS_NONE`, o despacho da NemaGFX dá a tarefa por pronta logo depois de enviar a lista de comandos, e preenchimento, imagem, borda, linha, triângulo e arco não esperam a GPU terminar (só o texto espera). Uma tarefa por software na mesma área pode começar antes e ser pintada por cima. O quadro entregue ao display sai completo, porque o LVGL espera a GPU antes (`lv_draw_wait_for_finish`). Nunca visto na placa. **Ação: aplicar a correção na bancada e medir**, porque ela acrescenta esperas sem teto (R-1). O diff está em `HM_BL/Docs/patch-lvgl-40a64b3-nemagfx-sem-so.diff`. É outro mecanismo que o possível rasgo do `flush_cb` (DOC-SW-10) |
| LVGL 9.5.0, outras da 9.6.0 | laço infinito e acesso fora do vetor no cache de máscara circular (`f9c0597`, renderizador por software, cantos arredondados); laço infinito no cálculo de layout (`ec3b2d5`, flex); verificações de alocação que faltavam (arco `fbbc2cc`, sombra e máscara `8783e15`, buffer de glifo do rótulo `50693fc`, estouro em `lv_calloc` `6645af0`, alinhamento no TLSF `9242b9f`); referência a variável de pilha no desenho de rótulo (`01b1bca`); rolagem do campo de uma linha (`607ce5a`); sinal numa conta da matriz de botões (`1e334db`) | **Possivelmente**, em funções que o aparelho usa; nenhum foi visto. Os dois laços infinitos, lidos pelos diffs em 14/10, **são pouco prováveis aqui**: o da máscara circular (`circ_calc_aa4`) aparece com raio enorme (o caso da correção usa um objeto de 2560 px com raio de 1280), e os raios do aparelho são de poucos px; o do layout pede tamanho em porcentagem com mínimo ou máximo dentro de um pai de tamanho por conteúdo, ou mínimo maior que máximo, e o aparelho não usa mínimo nem máximo de tamanho (os nove `LV_PCT` ficam em contêineres de tamanho fixo). As alocações só pesam com heap esgotado. **Decisão do projeto**: subir para a 9.6.x ou aplicar estas correções uma a uma, com a bateria e a bancada |
| stb_truetype (modificado) | CVE-2022-25514, CVE-2022-25515 e CVE-2022-25516 (v1.26): leitura fora do vetor com arquivo de fonte malicioso; contestados, porque a biblioteca declara servir só a fonte confiável | **Não:** a única fonte é a `System_Font`, constante embutida no firmware; nenhuma fonte entra de fora |
| STM32 USB Device Library | Os CVEs publicados da ST (CVE-2021-34259, CVE-2021-34268, CVE-2021-42553) são da pilha de **host** (`USBH_ParseCfgDesc`, `USBH_ParseDevDesc`) | **Não:** o firmware só usa a pilha de dispositivo; `nm` no ELF de 14/10: 0 símbolos `USBH_`, 64 `USBD_`. A versão da biblioteca não está declarada nos fontes |
| HAL 1.6.3, CMSIS de dispositivo 1.4.3, BSP da STM32U5G9J-DK2 1.2.1 (os do pacote CubeU5 1.9.0, conferidos nos `#define` de versão) | São os mais recentes publicados (notas de versão de 03/06/2026). A HAL lista "N/A" em limitações conhecidas; as limitações do pacote são de outros componentes (USBX, NetXDuo, Wi-Fi, exemplos) | **Não**, pelo que está publicado. Uma nota da 1.9.0 manda ligar o relógio da DCACHE2 só com a GPU2D em uso: já está assim, com o motivo escrito (`board_shim.c:85-96`, `main.c:198-224`) |
| newlib-nano | CVE-2019-14871 a CVE-2019-14878: ponteiro nulo quando uma alocação interna falha (`REENT_CHECK`), corrigidos na 3.3.0 com `--enable-newlib-reent-check-verify` | **Não:** a GNU Arm 14.3 do STM32CubeIDE 2.2.0 traz a newlib **4.5.0** (`_newlib_version.h`) com `_REENT_CHECK_VERIFY 1` (`newlib.h`) |

Referências: github.com/lvgl/lvgl/security/advisories; github.com/lvgl/lvgl/releases;
docs/src/changelog/CHANGELOG.mdx da tag v9.6.0; github.com/lvgl/lvgl/commit/40a64b3;
nvd.nist.gov para os CVEs citados; o aviso da Census Labs sobre a newlib.

Anomalias que o projeto achou **por conta própria** nos SOUP:

| SOUP | Anomalia | Situação |
|---|---|---|
| stb_truetype modificado | alocador soma em unidades de 4 B e incrementa em bytes: corrupção de memória latente com mais de 64 arestas ativas | R-9. **Corrigido em 08/10**: conta em bytes e com limite, e a mesma guarda nos outros vetores; o que não cabe não é desenhado |
| Adaptador NemaGFX | `nema_wait_irq_cl` gira sem teto; com o erro da GPU desligado, trava | R-1, Fase 3 |
| LVGL | `LV_ASSERT_HANDLER` padrão é `while(1)`: congela a tela | R-1, Fase 3 |
| LVGL | `lv_timer` não recupera atraso: temporizador de 500 ms não é relógio | R4-01. **Contornado em 06/10**: o relógio do exame saiu do temporizador (`examTimerTick`, no laço) |
| LVGL | `CLICKED` chega também depois de toque longo | R-8. **Contornado em 07/10**: o toque em abortar só abre uma pergunta, e descartar pede um segundo toque |
| newlib (nosys) | `_sbrk` sem limite | R-1/R-5, a decidir |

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
| GNU Arm Toolchain | 14.3 rel1, do STM32CubeIDE 2.2.0 | compila e liga o firmware |
| GNU Make | a do STM32CubeIDE 2.2.0 | build pelo `Makefile`, conferência independente |
| STM32CubeMX | a instalada | referência de configuração (`.ioc`) |
| STM32CubeProgrammer CLI | a do CubeIDE | gravação |
| Qt | 6.11.1, MinGW 13.1 | simulador e bateria de testes (ferramenta de verificação) |
| Python | 3.11 | ferramentas de verificação em `tools/` |

---

## 5. Pendências da qualidade

1. **Levantar as anomalias conhecidas** de cada SOUP (§1.3). Feito em 14/10/2026
   para LVGL, stb_truetype, HAL/CMSIS/BSP, USB e newlib; faltam a NemaGFX e as
   bibliotecas Arduino.
2. **LGPL:** análise de isolamento ou troca (§1.1). Feito em 14/10/2026: as três
   bibliotecas na tela de Licenças, e a licença da `BQ27441` lida no repositório
   de origem (MIT).
3. **NemaGFX:** obter a licença de redistribuição do binário da Think Silicon.
4. **Fonte Ubuntu modificada:** renomear, como pede a cláusula 2 da UFL, ou
   decidir outra fonte.
5. **Software legado:** avaliar cada componente em uso. `SensorSpo2`, `EtCO2` e
   `Uart` saíram do build e do repositório em 14/10/2026 (§3, P-21).
