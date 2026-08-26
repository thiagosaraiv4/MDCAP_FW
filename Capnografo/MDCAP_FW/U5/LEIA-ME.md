# Firmware para o STM32U5G9J-DK2

Projeto do alvo novo. **Compila e linka** — o binário existe. O que ele *faz* na
placa ninguém viu ainda, porque nunca foi gravado.

Antes de mexer, leia `../PORTE_U5.md`: ele explica o que veio de onde, o que
ainda é dívida, e o que não deve ser herdado do H743.

---

## Compilar

```bash
cd MDCAP_FW/U5
make -j8
```

Sai em `build/`: `MDCAP_U5.elf`, `.bin`, `.hex` e o `.map`.

Precisa só do **arm-none-eabi** e de um **make**, ambos já dentro do
STM32CubeIDE. Se o caminho não bater (muda a cada versão do CubeIDE):

```bash
make GCC_PATH=C:/caminho/para/gnu-tools/bin
```

> O `make` que funciona aqui é o do CubeIDE
> (`plugins/...externaltools.make.win32.../tools/bin`). Ponha-o no `PATH`.

## Gravar

O kit tem **STLINK-V3EC embarcado**: um cabo USB-C e pronto, sem sonda externa.

```bash
make flash
```

Usa o STM32CubeProgrammer que vem **dentro** do CubeIDE. Se você tiver o
instalador avulso, aponte para ele: `make flash PROG=/caminho/STM32_Programmer_CLI.exe`.

## Tamanho

Medido em 21/08/2026, com `-Os`:

| | Ocupado | Disponível | |
|---|---|---|---|
| Flash | **433 KB** | 4 MB | 11% |
| RAM | **2.078 KB** | 3.008 KB | 69% |

A RAM é quase toda de duas coisas conhecidas: **dois framebuffers de 768 KB** e
o **pool do LVGL de 512 KB**. Sobram ~930 KB para pilha e crescimento.

> No H743 os framebuffers moravam em SDRAM externa. Aqui cabem dentro do chip —
> é o que dispensa o FMC e tudo que vinha com ele.

---

## O que esperar da primeira gravação

**Não espere o aparelho funcionando.** Os marcos estão em `../PORTE_U5.md`,
seção 5. Deste projeto, o que dá para afirmar é que ele **linka** e que o
binário é coerente: entry em flash, primeira palavra do `.bin` igual ao topo da
RAM (`0x202F0000`) e a segunda igual ao `Reset_Handler`.

Nada além disso foi verificado — **não há placa aqui**.

### O que já se sabe que não vai funcionar

* **Alarme sonoro não soa.** O kit não tem buzzer. O alarme *visual* funciona.
  Num teste de alarme isso parece defeito e não é — ver `Core/Src/board_shim.c`.
* **Brilho não responde.** No produto é PWM por TIM15; no kit é
  `BSP_LCD_SetBrightness`. O timer roda e não chega a lâmpada nenhuma.
* **Sem bateria, sem carga.** Não há BQ24295 nem BQ27441 no kit.
* **Gases são simulados.** O protocolo do MAG4 não chegou; `App/sensors.c` gera
  o dado. O aparelho desenha curvas plausíveis **sem sensor nenhum ligado**.
* **Exames não persistem.** Falta o `examBackend_t` para a Octo-SPI — o kit tem
  1 Gbit soldado esperando. Ver `../PORTE_U5.md`, seção 3.4.

### Desenho: hoje e 100% software

**Nem o NeoChrom nem o Chrom-ART estao ligados.** O U5G9 tem os dois; o firmware
nao usa nenhum:

| Acelerador | Estado | Por que |
|---|---|---|
| **NeoChrom VG** (NemaGFX) | desligado | `LV_USE_NEMA_GFX 0`. A **cola** vem no LVGL (`lv_draw_nema_gfx_stm32_hal.c`), mas a **biblioteca NemaGFX nao** — o driver inclui `libs/nema_gfx/include/cortex_m33/nema_core.h`, e esse diretorio nao existe aqui. E da ST/Think Silicon, chega pelo pacote do CubeU5 / X-CUBE-DISPLAY. |
| **Chrom-ART** (DMA2D) | desligado | O driver de DMA2D do LVGL crava `stm32h7xx_hal.h`. Ligar no U5 exige apontar `LV_DRAW_DMA2D_HAL_INCLUDE` para o header do U5. |

Conferido, nao suposto: os objetos de `nema_gfx` no build saem com **zero bytes**
— o arquivo inteiro esta atras do `#if`.

**Isso e escolha, nao esquecimento.** Primeiro um quadro correto na tela; depois
aceleracao, com medida antes e depois. Ligar acelerador sem medir foi exatamente
o que produziu o "pico de 138 ms" que se acreditou por dias e nao era o que
parecia (secao de 21/08 no `../../ESTADO_DO_PROJETO.md`).

Espere desempenho modesto na primeira gravacao: 800x480 desenhado por software
num M33 a 160 MHz.

### O primeiro suspeito, se a tela vier errada

`HAL_ICACHE_Enable()` em `Core/Src/main.c`. No H743 as caches ficaram
**desligadas** porque apareciam falhas pretas na tela — disputa de banda com a
SDRAM. Aqui não há SDRAM e o exemplo da própria ST liga a ICACHE, então ela está
ligada. Se aparecer artefato, desligue e compare.

---

## Como isto está organizado

```
U5/
  Makefile                  build e gravação
  STM32U5G9ZJTXQ_FLASH.ld   mapa de memória (conferido no CMSIS)
  Core/Inc, Core/Src        o que é escrito à mão para este alvo
  Core/Startup              startup da ST, sem modificação
  Drivers/                  HAL, CMSIS e BSP da ST, sem modificação
```

**A camada de aplicação não é copiada para cá.** O `Makefile` a compila de
`../Core/Application`, que é a mesma árvore que o simulador Qt usa. Duas cópias
divergiriam na primeira correção — e a correção costuma vir do simulador, onde
há 534 casos automáticos e 35 capturas.

### O que é nosso, e por quê

| Arquivo | Por que existe |
|---|---|
| `Core/Src/main.c` | clock, LVGL, `flush_cb`, toque, laço principal |
| `Core/Src/board_shim.c` | os símbolos de placa que a aplicação usa e o kit não tem |
| `Core/Src/stm32u5xx_it.c` | vetores. ⚠ **Não chame o LVGL daqui** — ver o topo do arquivo |
| `Core/Src/stm32u5xx_hal_msp.c` | enxuto: quem configura painel e toque é o BSP |
| `Core/Inc/*_conf.h` | gerados dos `_template` da ST |
| `STM32U5G9ZJTXQ_FLASH.ld` | RAM como **um bloco** de 3.008 KB (SRAM1+2+3+5+6 são contíguas) |

### Por que Makefile e não projeto do CubeIDE

Porque o Makefile é legível, entra no controle de versão como texto e roda em
qualquer máquina com o `arm-none-eabi` — inclusive numa integração contínua, sem
IDE. Quem preferir o CubeIDE importa este diretório como *Makefile project*.

Duas armadilhas de Windows já estão resolvidas dentro dele, e as duas dão erro
que aponta para o lugar errado:

* **`Error 127`** — o `sh.exe` do make da ST não entende caminho `/c/...`. Por
  isso `GCC_PATH` está na forma `C:/...`.
* **`Error 206`** — são ~1.700 objetos e o Windows corta a linha de comando em
  32 KB. O link vai por **arquivo de resposta**, escrito pelo próprio `make`.
