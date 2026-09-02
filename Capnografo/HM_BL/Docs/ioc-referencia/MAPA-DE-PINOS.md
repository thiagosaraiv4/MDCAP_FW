# Mapa de pinos — STM32U5G9J-DK2

**Gerado pelo próprio STM32CubeMX**, carregando o `MDCAP_U5_REFERENCIA.ioc` em
modo linha de comando e exportando o pinout. Não é transcrição à mão: os
números de pino e os nomes de sinal saem da base de dados da ST.

São **34 pinos**. O mapeamento pino → sinal foi extraído de
`db/mcu/STM32U5G9ZJTxQ.xml` do CubeMX — para cada pino, a função alternativa
que o BSP programa (AF7, AF8, AF4 ou AF2) corresponde a exatamente um sinal.

### Vermelho

| Pino | Nº no encapsulamento | Sinal | Rótulo |
|---|---|---|---|
| **PC6** | 98 | `LTDC_R0` | LCD_R0 |
| **PC7** | 99 | `LTDC_R1` | LCD_R1 |
| **PE15** | 61 | `LTDC_R2` | LCD_R2 |
| **PD8** | 73 | `LTDC_R3` | LCD_R3 |
| **PD9** | 74 | `LTDC_R4` | LCD_R4 |
| **PD10** | 75 | `LTDC_R5` | LCD_R5 |
| **PD11** | 76 | `LTDC_R6` | LCD_R6 |
| **PD12** | 77 | `LTDC_R7` | LCD_R7 |

### Verde

| Pino | Nº no encapsulamento | Sinal | Rótulo |
|---|---|---|---|
| **PC8** | 100 | `LTDC_G0` | LCD_G0 |
| **PC9** | 101 | `LTDC_G1` | LCD_G1 |
| **PE9** | 53 | `LTDC_G2` | LCD_G2 |
| **PE10** | 56 | `LTDC_G3` | LCD_G3 |
| **PE11** | 57 | `LTDC_G4` | LCD_G4 |
| **PE12** | 58 | `LTDC_G5` | LCD_G5 |
| **PE13** | 59 | `LTDC_G6` | LCD_G6 |
| **PE14** | 60 | `LTDC_G7` | LCD_G7 |

### Azul

| Pino | Nº no encapsulamento | Sinal | Rótulo |
|---|---|---|---|
| **PB9** | 140 | `LTDC_B0` | LCD_B0 |
| **PB2** | 48 | `LTDC_B1` | LCD_B1 |
| **PD14** | 79 | `LTDC_B2` | LCD_B2 |
| **PD15** | 80 | `LTDC_B3` | LCD_B3 |
| **PD0** | 116 | `LTDC_B4` | LCD_B4 |
| **PD1** | 117 | `LTDC_B5` | LCD_B5 |
| **PE7** | 51 | `LTDC_B6` | LCD_B6 |
| **PE8** | 52 | `LTDC_B7` | LCD_B7 |

### Sincronismo

| Pino | Nº no encapsulamento | Sinal | Rótulo |
|---|---|---|---|
| **PD3** | 119 | `LTDC_CLK` | LCD_CLK |
| **PD6** | 123 | `LTDC_DE` | LCD_DE |
| **PE0** | 141 | `LTDC_HSYNC` | LCD_HSYNC |
| **PD13** | 78 | `LTDC_VSYNC` | LCD_VSYNC |

### Toque (I2C2)

| Pino | Nº no encapsulamento | Sinal | Rótulo |
|---|---|---|---|
| **PF0** | 10 | `I2C2_SDA` | TOUCH_SDA |
| **PF1** | 11 | `I2C2_SCL` | TOUCH_SCL |

### Retroiluminador

| Pino | Nº no encapsulamento | Sinal | Rótulo |
|---|---|---|---|
| **PE6** | 5 | `TIM3_CH4` | LCD_BL_CTRL |

### Saidas simples

| Pino | Nº no encapsulamento | Sinal | Rótulo |
|---|---|---|---|
| **PE4** | 3 | `GPIO_Output` | LCD_DISP_EN |
| **PD2** | 118 | `GPIO_Output` | LED_RED_LD2 |
| **PD4** | 120 | `GPIO_Output` | LED_GREEN_LD3 |

---

## De onde cada configuração vem, no código

| O quê | Onde é configurado |
|---|---|
| Os 28 pinos do LTDC | `Drivers/BSP/STM32U5G9J-DK2/stm32u5g9j_discovery_lcd.c`, em `LTDC_MspInit` |
| `PE4` (`LCD_DISP_EN`) | mesmo arquivo, no fim do `LTDC_MspInit` |
| `PE6` (retroiluminador) | mesmo arquivo, em `TIMx_PWM_MspInit` — TIM3 canal 4, AF2 |
| `PF0`/`PF1` (toque) | `stm32u5g9j_discovery_bus.c` |
| `PD2`/`PD4` (LEDs) | `stm32u5g9j_discovery.c`, via `BSP_LED_Init` |
| Clock, PLL1 e PLL3 | `Core/Src/main.c`, em `SystemClock_Config` — e o PLL3 do LTDC vem do `MX_LTDC_ClockConfig` do BSP |
| RTC, TIM15, I2C, UART | `Core/Src/board_shim.c` |

**Nada disso é gerado por CubeMX.** É o BSP da ST mais o nosso `board_shim.c`.
Ver o `LEIA-ME.md` desta pasta antes de abrir o `.ioc`.
