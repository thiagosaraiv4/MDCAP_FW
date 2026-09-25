# 06 — Software de terceiros (SOUP)

| | |
|---|---|
| **Documento** | DOC-SW-06, Lista e avaliação de SOUP |
| **Cláusula** | IEC 62304 §5.3.3 e §5.3.4 (requisitos de SOUP), §7.1.2 e §7.1.3 (SOUP como causa de risco), §8.1.2 (identificação) |
| **Base** | fontes e build no commit `c556901` |
| **Situação** | lista conferida no código. A **avaliação de anomalias conhecidas** de cada SOUP ainda não foi feita |

SOUP é todo software que entra no produto sem ter sido desenvolvido sob o
processo deste projeto. Ferramentas (compilador, Qt, Python) não entram no
produto e ficam na seção 3.

---

## 1. SOUP que entra no binário do firmware

| # | Componente | Versão | Origem e licença | Onde | Uso no produto | Modificado? |
|---|---|---|---|---|---|---|
| S-01 | **LVGL** | 9.5.0 (`lv_version.h`) | lvgl.io, MIT | `Application/Library/lvgl/` | toda a interface: objetos, desenho, temporizadores cooperativos, entrada de toque | não. Configurado por `lv_conf.h` |
| S-02 | **ThorVG** | 0.15.3 (`thorvg/config.h`) | embarcado no LVGL, MIT | dentro do LVGL | desenho vetorial (SVG) | não |
| S-03 | **NemaGFX** | a do LVGL 9.5.0, `libnemagfx-float-abi-hard.a` (Cortex-M33) | Think Silicon, **binário fechado** | `Application/Library/lvgl/libs/nema_gfx/` | acelerador GPU2D NeoChrom | não se aplica. **Sem arquivo de licença junto do `.a`** |
| S-04 | **Adaptador LVGL ↔ NemaGFX** | o do LVGL 9.5.0 | MIT | `lv_draw_nema_gfx_stm32_hal.c` | espera de fim de lista da GPU | não. A espera sem teto é um achado (R-1) |
| S-05 | **stb_truetype** | sem versão declarada | domínio público ou MIT | `Application/Fonts/gl_true_type.c` | rasterização das fontes TrueType | **sim**: alocadores em vetores estáticos. Tem defeito latente (R-9) |
| S-06 | **STM32U5 HAL** | driver 1.6.3 (`__STM32U5xx_HAL_VERSION`), do pacote CubeU5 1.9.0 | STMicroelectronics, BSD-3-Clause | `Drivers/STM32U5xx_HAL_Driver/` | periféricos (UART, GPU2D, LTDC, RTC, USB, I²C) | não |
| S-07 | **CMSIS** (núcleo e dispositivo) | a do pacote CubeU5 1.9.0 | Arm e ST, Apache-2.0 e BSD-3-Clause | `Drivers/CMSIS/` | acesso ao núcleo, vetores, `SystemInit` | não |
| S-08 | **BSP STM32U5G9J-DK2** | o do pacote CubeU5 1.9.0 | ST, BSD-3-Clause | `Drivers/BSP/` | painel RK050HR18, toque GT911, LEDs | não |
| S-09 | **STM32 USB Device Library** | a do pacote CubeU5 | ST, licença do pacote | `Middlewares/ST/STM32_USB_Device_Library/` | porta serial virtual (CDC) | não |
| S-10 | **newlib-nano** | a da GNU Arm 14.3 do STM32CubeIDE 2.2.0 | licenças da newlib (BSD e similares) | ligada pelo `-specs=nano.specs` | `snprintf`, `malloc` pela classe `String`, `assert` do rasterizador | não. O `_sbrk` do `nosys` não tem limite |
| S-11 | **Fonte Ubuntu** | Regular 0.83 (Canonical), **modificada** | Ubuntu Font Licence 1.0 | `gl_system_font.c` | quase todo o texto da tela | **sim**: subconjunto com 50 glifos trocados por ícones. A licença pede renomear versão modificada, e ela ainda se chama `Ubuntu Regular` |
| S-12 | **Ícones Lucide** | rasterizados em A8 | ISC | `gui/lucide.h` e dados | ícones das telas | rasterizados para o formato do LVGL |

### 1.1 Requisitos que o produto faz a cada SOUP (§5.3.3)

| SOUP | Requisito funcional | Requisito de desempenho e recursos |
|---|---|---|
| LVGL | desenhar a interface e entregar os eventos de toque sem perder um | pool de 512 KiB suficiente; quadro em regime medido em 247 µs no alvo (01/09) |
| NemaGFX | terminar cada lista de comandos | a espera tem de ter teto; hoje não tem |
| stb_truetype | rasterizar os glifos usados, sem escrever fora dos vetores | até 64 arestas ativas por glifo (acima disso, o defeito do R-9) |
| HAL | UART a 115200 sem perda de byte; RTC; LTDC; GPU2D | a ISR da UART custa ~0,5 µs por byte (0,6 % da CPU com a linha cheia) |
| USB Device | CDC para bancada | não é função do produto hoje |
| newlib-nano | `snprintf` correto | `malloc` com limite (não tem) |

### 1.2 Anomalias conhecidas (§7.1.3)

⚠️ **EVIDÊNCIA AUSENTE.** Nenhuma lista de erratas ou de defeitos publicados de
cada SOUP foi levantada e avaliada contra o uso no produto. É a próxima tarefa
deste documento. Para cada SOUP: consultar a lista de problemas da versão usada
(LVGL e ThorVG no GitHub; erratas e notas de versão da ST; notas da Think
Silicon), e registrar se algum afeta função usada.

Anomalias que o projeto achou **por conta própria** nos SOUP:

| SOUP | Anomalia | Situação |
|---|---|---|
| stb_truetype modificado | alocador soma em unidades de 4 B e incrementa em bytes: corrupção de memória latente com mais de 64 arestas ativas | R-9, Fase 2 |
| Adaptador NemaGFX | `nema_wait_irq_cl` gira sem teto; com o erro da GPU desligado, trava | R-1, Fase 3 |
| LVGL | `LV_ASSERT_HANDLER` padrão é `while(1)`: congela a tela | R-1, Fase 3 |
| LVGL | `lv_timer` não recupera atraso: temporizador de 500 ms não é relógio | R4-01 |
| LVGL | `CLICKED` chega também depois de toque longo | relevante para o R-8 |
| newlib (nosys) | `_sbrk` sem limite | R-1/R-5, a decidir |

---

## 2. Código herdado que entra no binário sem ser usado

Não é SOUP (foi escrito para o capnógrafo que precedeu este projeto), mas pesa
na mesma avaliação: está no binário sem função no produto.

| Componente | Situação | Risco |
|---|---|---|
| Drivers `SensorSpo2` e `EtCO2` | **estão no ELF** (conferido com `nm`) e são iniciados no arranque sobre handles de UART zerados (`app.cpp:38-39`, `:588-589`) | hoje inertes, porque a HAL recusa. Se alguém iniciar esses handles: leitura fora do vetor e dois donos para a mesma UART4 (achado A-4) |

O repositório não traz HAL nem CMSIS do STM32H7: o build do U5 usa só
`Drivers/STM32U5xx_HAL_Driver`, `Drivers/CMSIS` e `Drivers/BSP`.

---

## 3. Ferramentas (não entram no produto)

| Ferramenta | Versão | Uso |
|---|---|---|
| GNU Arm Toolchain | 14.3 rel1, do STM32CubeIDE 2.2.0 | compila e liga o firmware |
| GNU Make | a do STM32CubeIDE 2.2.0 | build pelo `Makefile` |
| STM32CubeIDE | 2.2.0 | build gerenciado (pacote A) e gravação |
| STM32CubeMX | a instalada | referência de configuração (`.ioc`) |
| STM32CubeProgrammer CLI | a do CubeIDE | gravação |
| Qt | 6.11.1, MinGW 13.1 | simulador e bateria de testes |
| Python | 3.11 | ferramentas de verificação em `tools/` |

A IEC 62304 não pede qualificação de ferramenta, mas a rastreabilidade do build
pede a versão de cada uma. Elas estão aqui e no DOC-SW-09.

---

## 4. Pendências da qualidade

1. **Levantar as anomalias conhecidas** de cada SOUP (seção 1.2).
2. **NemaGFX:** obter a licença de redistribuição do binário da Think Silicon.
3. **Fonte Ubuntu modificada:** renomear, como pede a cláusula 2 da UFL, ou
   decidir outra fonte.
4. **Decidir se `SensorSpo2` e `EtCO2` saem do build.**
