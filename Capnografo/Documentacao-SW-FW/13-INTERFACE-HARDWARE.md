# 13 — Interface entre firmware e hardware

| | |
|---|---|
| **Documento** | DOC-SW-13, Periféricos, pinos, memória e depuração, vistos pelo firmware |
| **Cláusula** | apoio ao IEC 62304 §5.3.2 (interfaces do software com o hardware) |
| **Base** | `HM_BL/Core/Src` (`main.c`, `board_shim.c`, `mag_uart.c`, `usbd_conf.c`), linker e BSP, commit `c556901` |
| **Situação** | descreve o **kit** STM32U5G9J-DK2. A placa do produto não existe; o que muda nela está na seção 5 |

Este documento **não** é o esquema elétrico. Os esquemas do projeto Altium em
`Capnografo/MDI IHM/` (arquivos `.SchDoc` e `.PcbDoc`) não foram conferidos
contra o firmware.

## 1. Diagrama de blocos (kit)

```mermaid
flowchart LR
    subgraph MCU[STM32U5G9ZJ · Cortex-M33 · 160 MHz]
        CPU[CPU + FPU]
        LTDC[LTDC]
        GPU[GPU2D NeoChrom]
        U4[UART4]
        OTG[USB OTG HS]
        RTC[RTC]
        TIM[TIM3 / TIM15]
        I2C[I²C do toque]
        SRAM[(SRAM 3.008 KB<br/>FB1, FB2, pool LVGL)]
        FLASH[(Flash 4 MB)]
    end
    LCD[Painel RK050HR18<br/>800×480 RGB565]
    TS[Toque GT911]
    CN1[CN1 pinos 16/18<br/>para o MAG4]
    CN2[CN2 USB-C<br/>só dispositivo]
    CN8[CN8 SWD<br/>ST-LINK]
    LSE[Cristal 32,768 kHz]
    HSE[Oscilador HSE]
    BL[Luz do painel]

    LTDC --> LCD
    GPU --> SRAM
    LTDC --> SRAM
    I2C <--> TS
    U4 <--> CN1
    OTG <--> CN2
    LSE --> RTC
    HSE --> LTDC
    TIM -->|TIM3 CH4, PE6| BL
    CPU <--> CN8
```

## 2. Periféricos usados

| Periférico | Uso | Pinos e ligação | Configurado em | Interrupção |
|---|---|---|---|---|
| LTDC | vídeo RGB565, dois framebuffers na SRAM | pinos do BSP (PC6…PC9 e outros) | `BSP_LCD_InitEx` | — |
| GPU2D | aceleração de desenho (NemaGFX); o relógio da DCACHE2 é ligado junto, como a ST pede | interna | `BoardShim_Gpu2dInit` | GPU2D e GPU2D_ER, prioridade 5 |
| I²C do toque | toque GT911 | do BSP | `BSP_TS_Init` | — |
| UART4 | analisador MAG4, 115200 8N1 | **PC10 = TX, PC11 = RX (AF8), CN1 pinos 16 e 18** | `magUartInit` | UART4, prioridade 6 |
| USB OTG HS | porta serial virtual (CDC) que espelha o tráfego do MAG | CN2 (USB-C) | `usbCdcInit` | OTG_HS, prioridade 7 |
| RTC | data e hora dos exames | cristal LSE, drive baixo | `BoardShim_RtcInit` | — |
| TIM3 | **no kit é o PWM da luz do painel** (canal 4, PE6), do BSP | PE6 | BSP | — |
| TIM15 | brilho no produto; no kit roda sem saída | — | `BoardShim_TimersInit` | — |
| SysTick | base de tempo de 1 kHz (`HAL_GetTick`) | — | HAL | a mais baixa |
| LEDs | verde e vermelho, sinal de arranque e de erro | do BSP | `BSP_LED_Init` | — |

⚠️ **O TIM3 não está livre no kit.** O produto usaria o TIM3 canal 2 para um buzzer
(buzzer ou DAC está em aberto, e o `beep()` não é o caminho do alarme: AUD-CORE-APP-024);
no kit, o canal 4 é a luz do painel. Por isso o `beep()` não toca no TIM3 quando
`HM_BL_BOARD_DK2` está definido (`board_shim.c:42-52`). **O alarme sonoro não soa
no kit**, e num teste de alarme isso parece defeito e não é.

## 3. Memória

| Região | Endereço | Tamanho | Conteúdo |
|---|---|---|---|
| Flash | `0x08000000` | 4 MB | código e constantes: 530.964 B com `DEMO=1` e 528.764 B com `DEMO=0` (`a039fdc`, 24/11/2026, pelo Makefile) |
| RAM | `0x20000000` | 3.008 KB contíguos | framebuffers `FB1` e `FB2` (800×480×2 B cada), pool do LVGL de 512 KiB, `.bss` total de 2.916.552 B com `DEMO=1` e 2.588.024 B com `DEMO=0` (`a039fdc`); desde setembro entraram os caches da fonte (10/11) e o vetor de 177 KB das escalas (13/11) |
| Pilha | fim da RAM | reserva de 8 KiB conferida no link | **sem guarda**; **~150 KiB realmente livres com `DEMO=1`** (153.724 B: 3.080.192 menos `.data`, `.bss` e os 9 KiB mínimos de heap e pilha do `.ld`) e ~471 KiB com `DEMO=0`. Eram ~598 KiB em 25/09 (revisão de 24/11/2026, D-08). O pico da pilha no kit não foi medido |

A RAM contígua depende de a ECC da SRAM3 estar desligada, e nada confere isso no
arranque (achado da revisão de 23/09).

## 4. Depuração e medida sem estar na placa

| Recurso | O que dá |
|---|---|
| **SWD pelo CN8** | com o cabo do ST-LINK basta: ler variáveis, baixar o framebuffer como PNG (`HM_BL/Docs/framebuffer-para-png.py`) |
| `g_bootStep` | a última etapa de arranque alcançada: 1 `BOOT_CLOCK`, 2 `BOOT_CACHE`, 3 `BOOT_SHIM`, 4 `BOOT_LCD`, 5 `BOOT_TOUCH`, 6 `BOOT_LVGL`, 7 `BOOT_APP`, 8 `BOOT_RODANDO` (o normal). O 9, `BOOT_DIAG`, só existe no firmware de LCD puro (`make DIAG=1`) e nunca sai dali (`main.h`) |
| `g_falta` | a parada fatal: 0 nenhuma, 1 HardFault, 2 MemManage, 3 BusFault, 4 UsageFault, 5 SecureFault, 6 NMI, 7 `LV_ASSERT` do LVGL (heap esgotado ou ponteiro nulo), 8 pedido de memória ao `malloc` da newlib (`_sbrk` de `syscalls.c`, desde 26/11/2026; antes do `BSP_LED_Init` a placa para sem tela vermelha nem LED, e o código só se lê por SWD) (`main.h`) |
| **tela vermelha** | toda parada que passa pelo `HmblPainelDeFalta` (`main.c`) desliga a camada 1 do LTDC (`L1CR` = 0) e pinta o fundo de vermelho (`BCCR` = `0x00FF0000`); os LEDs alternam. Lida por SWD nesses dois registros, sem câmera. **Não cobre** IRQ sem tratador (`Default_Handler`): ali a tela fica congelada com aparência normal (P-02, bancada 9) |
| `g_gpu2dErro` | erros da GPU; o **bit 31** liga quando a espera da GPU passa do teto de 2 s, e então vem o `Error_Handler` |
| `g_vbrEstouros` | quantas vezes a espera do recarregamento do LTDC (VBR) passou de 40 ms; zero é o esperado. Satura (`main.c`) |
| `g_clVoltas` | esperas da lista 0 da GPU feitas pela marca, depois da volta do contador de listas (`lv_draw_nema_gfx_stm32_hal.c`) |
| `g_perf` | tempo de desenho por volta do laço |
| contadores da UART4 | `recebidos`, `perdidos`, `erros` |
| CN2 | porta serial virtual com o espelho do tráfego do MAG |

Medido em silício em 01/09/2026 por SWD: `g_bootStep` em 8, sem falta, sem erro
de GPU; `HAL_GetTick` a 1 kHz (0,34 % de erro em 60 s); `SystemCoreClock` a
160 MHz; D-cache e MPU desligados. Os 0,34 % são uma medida de uma placa, na
bancada: o limite de pior caso do MSI é de −5,5 a +4,5 % (DOC-SW-14 §4).
**Desde 03/12/2026 o PLL1 sai do cristal HSE de 16 MHz** (M=4, N=80, R=2), com o
CSS ligado: medido no kit na bancada 12, +0,001 % em 605 s.

**Bancada 9, 24 e 25/11/2026** (`e9434ae`, `DEMO=1`, roteiro em
`D:\arquivo-capnografo\bancada-9`): `g_bootStep` 8 e `g_falta`, `g_gpu2dErro`,
`g_vbrEstouros` e `g_clVoltas` em 0 depois de passar por todas as telas. O
**relógio adianta +0,954 %** contra o do PC em 15 min (`uwTick`, à temperatura
ambiente): fora dos 0,5 % do roteiro e diferente dos 0,34 % de 01/09, ambos
dentro do limite do MSI (P-45). O pool do LVGL chegou a ~264 de 512 KiB. As três
paradas da bancada 6 dão tela vermelha; a IRQ sem tratador não (P-02).

**Bancada 12, 03/12/2026** (`main.c` com PLL1 do HSE e CSS, `DEMO=0 MAG_USB=1`,
MAG emulado pelo SWD): o relógio passou a **+0,001 %** em 605 s (era +0,91 %
com o MSI na mesma bancada). O `RCC` confirma HSE, CSS e PLL1 do HSE com M=4. O
pico do pool do LVGL (`lv_global.tlsf_state.max_used`) foi de 237 848 de
524 288 B (45,4 %), passando por todas as telas com exame gravando.

Pinos, clocks, memória e errata foram conferidos contra DS14102, UM3223, ES0595
e RM0456 em 30/10/2026: ver o DOC-SW-14.

## 5. O que o produto tem e o kit não

`board_shim.c` guarda os símbolos que a aplicação usa para o hardware do
produto. Cada um é uma **dívida anotada**, e não uma implementação:

| Símbolo | No produto | No kit |
|---|---|---|
| `PRH_EN`, `LTDC_EN` | energizam os periféricos e o painel | **não são pinos livres:** PD0 e PD1 são LCD_B4 e LCD_B5 (UM3223 tabela 10). Escrever não faz nada porque o símbolo não chega ao pino |
| `htim15` | brilho do painel | roda sem saída |
| `htim3` | buzzer do alarme | é a luz do painel (BSP) |
| `hi2c1`, `hi2c4` | carregador BQ24295 e medidor BQ27441 | iniciados vazios; não há esses chips |
| `huart4`, `huart7` | sensores de gás (herança do capnógrafo) | a UART4 do MAG é outro handle, de `mag_uart.c` |
| `hrtc` | relógio | **real** e iniciado |

**Perguntas abertas para a placa do produto:**
1. Isolamento galvânico na linha serial entre a IHM e o módulo de gases
   (IEC 60601-1).
2. Chave de carga de `VBUS`, se a exportação em pendrive continuar requisito: a
   CN2 do kit é só dispositivo (UM3223, p. 19) e nunca hospedará um pendrive.
3. O buzzer e o circuito de áudio, para medir nível e frequência do alarme.
4. Onde ficam os exames: memória da placa, flash externa ou cartão.
