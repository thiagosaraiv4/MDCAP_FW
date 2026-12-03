# Porte para o STM32U5G9J-DK2

> Documento de passagem. Quem for gravar no kit lê **isto** antes de abrir o
> projeto — inclusive as duas primeiras seções, que evitam a conclusão errada
> logo no começo.
>
> Escrito em 21/08/2026. Fatos do kit conferidos no *data brief* DB5075 e no BSP
> oficial da ST (`STMicroelectronics/stm32u5g9j-dk2-bsp`), não de memória.

> ## 🎉 ATUALIZADO EM 29/08/2026 — **O PORTE ESTÁ VIVO**
>
> Em **28/08/2026, às 22:40**, o firmware arrancou de primeira no
> STM32U5G9J-DK2: tela, toque, LVGL com acentos e a aplicação inteira, por
> desenho de **software**. No dia seguinte o NeoChrom também rodou — a GPU nunca
> foi o problema.
>
> A pergunta que este documento abria — *"a tela acende?"* — está **respondida**.
> O que se sabe hoje e não se sabia:
>
> * o **LSE parte** nesta placa (o relógio corre; só nunca foi acertado, e por
>   isso a data nasce em 2000);
> * a cadeia de vídeo inteira funciona — HSE, PLL3, LTDC, `PE4`, `PE6`;
> * **não se sabe qual das seis correções resolveu.** O binário carrega todas.
>
> Entraram depois disso, e são **andaime do kit**, guardados por
> `HM_BL_BOARD_DK2`: o protocolo do **MAG I** (`App/mag.c`) e uma **porta serial
> virtual pela CN2** (pilha USB CDC clássica, trazida do pacote do H7 porque a
> ST só publica a USBX para o U5). Nenhum dos dois foi testado em silício.
>
> O ponto do **produto** está na etiqueta `v0.1-produto-tela-viva`.
>
> Continua valendo: **quem vai gravar não começa por aqui**, e sim pelo
> [`../PRIMEIRA-GRAVACAO.md`](../PRIMEIRA-GRAVACAO.md).

> ## ⚠️ ATUALIZADO EM 27/08/2026 — muita coisa mudou desde que isto foi escrito
>
> **Quem vai gravar não deve começar por aqui.** O documento operacional é
> [`../PRIMEIRA-GRAVACAO.md`](../PRIMEIRA-GRAVACAO.md): ele tem
> as conferidas físicas, o marcador de arranque e a lista do que já se sabe que
> não funciona. Este arquivo continua valendo para o **porte** — a arquitetura,
> o que é portável e o que é dívida.
>
> O que aconteceu entre 21 e 27/08:
>
> * **NeoChrom VG ligado** (a biblioteca estava dentro do LVGL, não no pacote da
>   ST) e o Chrom-ART saiu — os dois não convivem;
> * **firmware de demonstração** com sensores sintéticos e persistência em RAM;
> * **revisão independente** achou 6 defeitos, o primeiro fatal (o HSE do LCD
>   nunca era ligado);
> * **erratas conferidas** (ES0595): o contorno da leitura do RTC entrou, e o
>   PC13 não tem contorno — **não apertar o botão de usuário**;
> * **o kit foi gravado de verdade** e um defeito real apareceu: o `beep()`
>   desligava o retroiluminador, porque no kit o **TIM3 é o PWM da luz do
>   painel** e no produto é o buzzer.
>
> 🔴 **A lição que mais afeta este documento:** ele lista onze símbolos de placa
> como "dívidas anotadas", dando a entender que mexer neles é inofensivo. **Não
> é.** *"Este periférico não existe aqui"* e *"este periférico está livre aqui"*
> são afirmações diferentes — o kit não tem buzzer, mas o TIM3 estava segurando
> a luz do painel. Antes de usar qualquer handle do `board_shim.c`, pergunte
> **o que o kit faz com aquele periférico**.

---

## 0. As duas coisas que precisam ser ditas antes de qualquer outra

**1. O projeto do U5 é o `HM_BL/`, e ele é autocontido.** Foi montado em
21/08/2026 como `MDCAP_U5/`, renomeado para `HM_BL` em 02/09 e, em 04/09,
recebeu a aplicação para dentro — ela vive em `HM_BL/Application/`. Quem
compila é o STM32CubeIDE (*Project > Build Project*); o `Makefile` continua ali
como conferência independente. Instruções em `HM_BL/LEIA-ME.md` e em
`Docs/COMPILAR-NO-CUBEIDE.txt`.

O projeto **STM32H743** foi apagado do repositório em 04/09/2026 (`MDCAP_FW.ioc`, `STM32H743ZITX_*.ld`,
`Drivers/STM32H7xx_HAL_Driver`, `Core/Src`) e **não** deve ser usado como ponto
de partida: é outro chip e não linka desde 11/08. Os dois convivem porque
compartilhavam a aplicação, que hoje é `HM_BL/Application/`.

> ✅ **Gravado e funcionando desde 28/08/2026, 22h40.** A tela acende com a
> interface e responde ao toque; em 29/08 a versão com NeoChrom também rodou.
> Este aviso dizia *"linkar não é funcionar, nunca foi gravado"* — valia até
> 28/08.
>
> O que **continua** valendo: ligar não é medir. Os números na tela são
> sintéticos, não há sensor nem gás, e o kit não é a placa do produto.

**2. O firmware do H743 não linka desde 11/08/2026**, e isso é deliberado: a
placa H7 saiu do projeto. Não gaste tempo tentando fazê-lo linkar. O simulador Qt
continua sendo onde o comportamento se verifica — 654 casos e 35 capturas
quando isto foi escrito; **1713 casos em 02/12/2026**.

O que **existe** e é aproveitável: a camada de aplicação inteira — telas,
máquina de estados do exame, alarmes, persistência, cálculo, internacionalização
— verificada por 654 casos automáticos e 35 capturas de tela (1713 casos em
02/12/2026). É essa camada que
tem de subir no kit.

---

## 1. O kit contra o produto: a comparação que decide o trabalho

| | O produto espera | O STM32U5G9J-DK2 tem | |
|---|---|---|---|
| Resolução | **800 × 480** | **800 × 480** (5", TFT) | ✅ igual |
| Interface do painel | RGB paralelo | RGB paralelo 24 bits (`RK050HR18`) | ✅ |
| Toque | capacitivo, **FT5xx6** | capacitivo, **GT911** | ⚠️ trocar driver |
| RAM para 2 *framebuffers* | 1,5 MB (800×480×2×2) | **3 MB internos** | ✅ cabe **dentro** do MCU |
| Núcleo | — | Cortex-**M33** + TrustZone | ⚠️ não é M7 |
| Flash interna | — | 4 MB | ✅ |
| Memória externa | a decidir (ver 5-bis do ESTADO) | **1 Gbit Octo-SPI** já soldada | ✅ dá para prototipar |
| Aceleração gráfica | — | NeoChrom VG, Chrom-ART, Chrom-GRC | — |
| Gravador | — | STLINK-V3EC embarcado | ✅ sem sonda externa |

**A resolução bater exatamente é o que torna este kit adequado.** O `800` aparece
34 vezes escrito à mão na camada de aplicação e `SCR_H` é 440 (480 menos os 40 da
barra de status). Num kit de outra resolução, a primeira gravação mostraria tela
quebrada e a conclusão seria "o código está errado".

**Os 3 MB de SRAM interna eliminam uma classe inteira de problemas.** No H743 os
*framebuffers* moravam em SDRAM externa pelo FMC, e daí vinham ordem de
inicialização, temporização e coerência de cache. No U5G9 os dois cabem dentro do
chip — a própria ST demonstra o kit assim. **Não porte o FMC.**

---

## 2. O que é portável, e o que não é

### Portável sem tocar (a maior parte)

`HM_BL/Application/App/` — telas (`gui/`), fluxo do exame, alarmes, cálculo,
persistência, tabela de idiomas. É C/C++ sobre LVGL, sem HAL.

### Onde a aplicação toca a plataforma — **medido, não estimado**

Em 21/08/2026 a camada de aplicação foi compilada de verdade para
**cortex-m33**, hoje pelo próprio build do CubeIDE (seção 6).
O resultado não é uma opinião:

| | Arquivos com erro |
|---|---|
| Apontando o `Core/Inc` do H743 | **36** |
| Com o `main.h` do alvo no lugar | **5** |
| Depois de dois headers nossos deixarem de cravar a HAL do H7 | **3** |

**Os 36 eram medida do projeto errado, não do código.** `main.h` é a *costura
de plataforma* — o simulador tem o dele (`QtLvgl/main.h`) e o firmware tem o que
o CubeMX gera. Apontar para o `Core/Inc` do H743 fazia 36 arquivos falharem por
`stm32h7xx_hal.h`, o que não diz nada sobre portabilidade.

**Dois headers nossos cravavam `<stm32h7xx_hal.h>` à mão** — `BQ24295.hpp` e
`BQ27441.hpp` —, quando `commons.hpp` já monta o caminho a partir de
`-DMCU=...`. Cada um deles sozinho derrubava a aplicação inteira. **Já
corrigido**: os dois passam por `commons.hpp`.

### O que sobra: onze símbolos de placa, em três arquivos

É **toda** a dependência de plataforma que resta na camada de aplicação:

| Símbolo | Onde | O que é |
|---|---|---|
| `PRH_EN_Pin`, `PRH_EN_GPIO_Port` | `gui/power.c`, `app.cpp`, `powerManager.cpp` | habilita a alimentação dos periféricos |
| `LTDC_EN_Pin`, `LTDC_EN_GPIO_Port` | `app.cpp` | habilita o painel |
| `htim15` | `gui/power.c`, `app.cpp` | PWM do brilho |
| `htim3` | brilho / abertura | |
| `hi2c1`, `hi2c4` | sensores e carga | |
| `huart4`, `huart7` | sensores | |
| `hrtc` | relógio | |

**O projeto do U5 tem de nomear estes pinos assim no CubeMX** (ou fornecer um
`#define` de equivalência). Feito isso, a aplicação compila para o alvo novo —
já verificado até onde `-fsyntax-only` alcança.

`perf_measure.h` já tem dois ramos (`QT_SIM` e alvo). O ramo do alvo usa
`DWT->CYCCNT`, do Cortex-M7; no M33 o DWT existe mas a habilitação difere. Se der
trabalho, comece devolvendo zero: **é instrumentação, não função.**

### Não é portável: `Core/Src` inteiro

`main.c`, `ltdc.c`, `fmc.c`, `dma2d.c`, `gpio.c`, `i2c.c`, `rtc.c`, `tim.c`,
`usart.c`, `stm32h7xx_it.c`, `stm32h7xx_hal_msp.c`, `system_stm32h7xx.c`. Tudo
isso é gerado pelo CubeMX para o H743. **Gere de novo pelo CubeMX para o U5G9,
não converta.** Use `main.c` apenas como referência da *ordem* das chamadas.

---

## 3. O contrato: o que a plataforma tem de entregar

Quatro coisas. Nada além disto.

### 3.1 Vídeo

Um *framebuffer* RGB565 de 800×480 e um `flush_cb` do LVGL que o entregue ao
painel. No H7 era LTDC + DMA2D com troca de *framebuffer*; no U5G9 é LTDC + a
aceleração que a ST oferecer. **Comece com um só *framebuffer* e sem
aceleração** — funcionar primeiro, acelerar depois.

### 3.2 Toque

O LVGL espera um `lv_indev` do tipo `POINTER`. Hoje: `Devices/FT5xx6/`, com
`dev_touch_init()` / `dev_touch_read()`, chamado por `touchpad_read_cb` em
`main.c`. **No kit é GT911**, e o BSP da ST já traz o driver
(`Drivers/BSP/Components/gt911`). Troque a implementação, **mantenha as duas
funções** — nada acima delas precisa saber.

### 3.3 Relógio

`appNowEpoch()` devolve segundos desde a época. ⚠️ **`time(NULL)` devolve −1 no
firmware** (sem `_gettimeofday`, link com `nosys.specs`); todo exame gravado
nasceria datado de 2106. Está resolvido na aplicação — o epoch vem do RTC pela
`civilTime.c`. **Ligue o RTC do U5 e confira a data numa gravação real**, porque
o simulador não vê este problema. Detalhe na seção 6-quater do
`ESTADO_DO_PROJETO.md`.

### 3.4 Armazenamento

Uma tabela de funções, `examBackend_t` (`App/examStore.h`):

```c
bool     (*init)(void);
uint32_t (*create)(void);
bool     (*write)(uint32_t id, uint32_t offset, const void * data, uint32_t len);
bool     (*read) (uint32_t id, uint32_t offset, void * data, uint32_t len);
uint32_t (*size) (uint32_t id);
uint32_t (*list) (uint32_t * ids, uint32_t max, uint32_t skip);
uint32_t (*count)(void);
bool     (*remove)(uint32_t id);
bool     (*exportOpen)(const char * path);   /* NULL se nao suportado */
bool     (*exportWrite)(const char * text, uint32_t len);
bool     (*exportClose)(void);
```

Preencha e chame `examStoreSetBackend()`. O simulador tem uma implementação em
arquivos (`QtLvgl/examStore_sim.cpp`) que serve de referência viva.

**No kit isso pode ir para a Octo-SPI de 1 Gbit já soldada** — e aí a pergunta de
memória externa do exame contínuo, aberta desde 18/08, deixa de ser teórica: dá
para medir quantos dias cabem, e a que velocidade se lê, **antes** de escolher a
peça do produto. `exportOpen/Write/Close` pode devolver "não suportado" no
começo; só o CSV depende dele.

---

## 4. Os defeitos do H7 que NÃO devem ser herdados

Uma revisão de leitura em 11/08/2026 achou coisas que **o simulador é incapaz de
ver** — não têm LTDC, DMA2D, cache nem interrupção. Portando por cópia, vão
junto. Detalhe na seção 6-bis do `ESTADO_DO_PROJETO.md`.

| | O quê | Por que importa no alvo |
|---|---|---|
| 🔴 | **LVGL chamado de dentro de interrupção** | corrompe memória; o LVGL não é reentrante |
| 🔴 | **`keypad` compartilhado com ISR sem `volatile`** | o compilador pode cachear o valor e a tecla se perde |
| 🟠 | **Não existe `MPU_Config()`** | necessário assim que houver DMA e regiões não-cacheáveis |
| 🟠 | **Caches desligadas** | era paliativo para não tratar coerência |
| 🟠 | **Sem watchdog**, e `Error_Handler` trava com IRQ desabilitada | num equipamento que fica dias ligado, travar calado é o pior modo de falha |

Os dois primeiros são de **corrupção de memória** e aparecem como travamento
aleatório sem log — exatamente o sintoma que faz perder dias procurando no lugar
errado. Resolva-os no U5 desde o começo, não depois.

---

## 5. Ordem de *bring-up*

Marcos pequenos, e cada um com um critério que se vê. **O erro caro aqui é mirar
"o aparelho funcionando"**: qualquer tropeço vira "não funciona" e ninguém sabe
onde parou.

| # | Marco | Como saber que passou | Estado |
|---|---|---|---|
| 0 | Projeto que compila e linka | `make` produz o `.elf` | ✅ **feito em 21/08** |
| 1 | Grava e arranca | o LED verde do kit acende | ⬜ |
| 2 | Painel: alguma coisa na tela | deixa de estar preta | ⬜ |
| 3 | LVGL desenhando | a tela inicial da aplicação aparece | ⬜ |
| 4 | GT911 respondendo | um botão reage ao dedo | ⬜ |
| 5 | Fontes e ícones | texto acentuado, e nenhum ícone em caixa vazia | ⬜ |
| 6 | Percurso completo | o caminho do simulador se repete no kit | ⬜ |
| 7 | RTC → `appNowEpoch()` | um exame gravado tem a data certa | ⬜ |
| 8 | `examBackend_t` na Octo-SPI | gravar, listar, reabrir e apagar exame | ⬜ |

O marco 0 já não é o trabalho de ninguém: `U5/` compila hoje. **Comece pelo 1**,
e não pule para o 6 — se o alvo for "o aparelho funcionando", qualquer tropeço
vira "não funciona" e ninguém sabe onde parou.

⚠️ **No marco 5, atenção à fonte.** Os ícones da interface são caracteres
Unicode **fundidos dentro da fonte**, em Latin Extended-A (`ICON_CLOCK` é
`U+0105`). A fonte embarcada (`HM_BL/Application/Fonts/gl_system_font.c`) é a
Ubuntu Regular recortada, com 50 glifos daquela faixa substituídos por ícones.
**Trocar a fonte apaga todos os ícones de uma vez**, e a compilação passa.

---

## 6. Conferir sem a placa

> ⚠️ **Esta seção mudou por completo em 05/09/2026.** Ela ensinava a rodar
> `check-arm-u5.sh`, que fazia `-fsyntax-only` para cortex-m33 sem projeto
> nenhum. Aquele script vivia em `MDCAP_FW/`, apagada na véspera, e **foi junto**.
> Ele existia porque, em 21/08, ainda não havia projeto do U5 que linkasse — e
> hoje há.

**O que vale hoje são duas verificações, e as duas são mais fortes que a de
sintaxe:**

**1. O build do firmware — compila E linka.** No STM32CubeIDE, *Project > Build
Project*. Sem abrir a IDE, em cerca de 1m20s:

```
stm32cubeidec.exe --launcher.suppressErrors -nosplash \
  -application org.eclipse.cdt.managedbuilder.core.headlessbuild \
  -data C:\ws -import C:\caminho\para\HM_BL \
  -cleanBuild HM_BL/Debug
```

> ⚠️ O `-import` exige **barra invertida**. Com `C:/...` o Eclipse lê o `C:` como
> esquema de URI e morre com *"No file system is defined for scheme: C"*.

O esperado é `0 errors` e 7 avisos preexistentes. Símbolo que falta aparece aqui,
que era justamente o que o `-fsyntax-only` não pegava.

**2. A bateria do simulador — 654 verificações de comportamento, em segundos**
(1713 em 02/12/2026).
Ela roda a mesma camada de aplicação que o firmware compila, no PC:

> ℹ️ **O simulador não vai no pacote de entrega** — ele não é necessário para
> compilar nem para gravar. Se você recebeu só o `HM_BL` e vai mexer na lógica ou
> no protocolo, peça que ele vai junto.

```
HM_BL_NAVTEST=nav.log ./QtLvgl.exe
```

> ⚠️ **O que ela NÃO cobre:** o simulador não vê LTDC, DMA2D, cache, MPU nem
> ISR. Ele valida lógica, navegação e protocolo — não a subida do hardware. Para
> isso não há substituto para a placa.

**Os três arquivos que o script antigo acusava foram resolvidos** pelo
`HM_BL/Core/Inc/main.h` e pelo `board_shim.c`, que nomeiam os símbolos de placa.

---

## 7. O que não está pronto, para não surpreender ninguém

* **Sensores de gás**: o protocolo do MAG4 não chegou. `App/sensors.c` gera dado
  simulado. O aparelho vai desenhar curvas plausíveis **sem sensor nenhum
  ligado** — não confunda isso com "está medindo".
* **Bateria e carga** (`BQ24295`, `BQ27441`): I²C, nunca exercitado em hardware.
* **Nada foi testado em placa.** Os 654 casos e as 35 capturas rodam no
  simulador, que não tem LTDC, DMA2D, cache, MPU nem interrupções. *(Nota de
  02/12/2026: a bateria tem 1713 casos e continua só no simulador; a placa
  roda desde 28/08/2026 — tela, toque e GPU —, mas a UART4 do MAG, a bateria e
  a carga seguem sem prova em hardware.)*
* **Este kit não tem cartão microSD.** Se o produto previr exportação por cartão,
  ela não se prova aqui — o `exportOpen/Write/Close` fica sem destino.

---

## 8. Onde ler mais

| Assunto | Onde |
|---|---|
| Estado de tudo, e o que está pela metade | `ESTADO_DO_PROJETO.md` — comece pela seção "Leia isto primeiro" |
| Revisão do firmware, achado a achado | `ESTADO_DO_PROJETO.md`, seção 6-bis |
| Preparação para o U5, análise de 11/08 | `ESTADO_DO_PROJETO.md`, seção 6-ter |
| `time(NULL)` e o epoch | `ESTADO_DO_PROJETO.md`, seção 6-quater |
| Memória do exame contínuo | `ESTADO_DO_PROJETO.md`, seção 5-bis |
| O que foi entregue contra a proposta | `RELATORIO_SW_FW.md` |
| Rodar o simulador | `ESTADO_DO_PROJETO.md`, seção 2 |
