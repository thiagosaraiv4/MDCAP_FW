# O `.ioc` de referência — leia antes de abrir

## ⚠️ NÃO clique em "Generate Code" esperando atualizar o firmware

Este `.ioc` **não gera o nosso firmware**, e nunca vai gerar. Ele existe para
**ver e conferir a pinagem** no CubeMX, que é uma pergunta legítima e que até
agora só tinha resposta lendo código.

Ele fica nesta subpasta de propósito: o CubeMX gera na pasta do próprio `.ioc`,
então "Generate Code" cria um projeto descartável **aqui dentro** e não encosta
em `MDCAP_U5/Core/`. Se ele estivesse na raiz do projeto, um clique
sobrescreveria o `Core/Src/main.c` — e ali estão o marcador de arranque, o
firmware de diagnóstico, o `flush_cb`, a decisão de cache da SRAM e a guarda do
toque. Dias de trabalho.

## Por que o projeto não tem um `.ioc` "de verdade"

Porque **os projetos da própria ST para esta placa também não têm.** Conferido:
todos os `.ioc` de `STM32Cube_FW_U5_V1.9.0/Projects/STM32U5G9J-DK2/` declaram
`board=custom` e **nenhum configura o LTDC** — as ocorrências de "LTDC" neles
são apenas variáveis da árvore de clock.

Nesta placa o painel é território do **BSP**: `LTDC_MspInit` programa os 28
pinos, `MX_LTDC_ClockConfig` monta o PLL3, e o `TIMx_PWM_Init` cuida do
retroiluminador. O CubeMX não participa disso em nenhum projeto da ST.

## O que este arquivo tem

Os **34 pinos** que o firmware usa, com o sinal de cada um. O mapeamento
pino → sinal não foi escrito à mão: saiu de `db/mcu/STM32U5G9ZJTxQ.xml`, a base
de dados do próprio CubeMX.

## Como ele foi validado

Não por leitura. O CubeMX foi executado em modo linha de comando, carregou o
arquivo e exportou o pinout:

```bash
STM32CubeMX.exe -q script.txt
#   config load MDCAP_U5_REFERENCIA.ioc
#   csv pinout pinout.csv
```

Terminou com `OK`, e o CSV resultante — `pinout-conferido-pelo-cubemx.csv`, que
está nesta pasta — traz os 34 pinos com as posições físicas no LQFP144. É dele
que sai o [`MAPA-DE-PINOS.md`](MAPA-DE-PINOS.md).

## O que ele NÃO tem, e por quê

| | |
|---|---|
| Timings do painel, PLL3, formato de pixel | vivem no BSP; o CubeMX não os conhece nesta placa |
| Configuração do RTC, UART, I2C1/I2C4, TIM15 | vivem no `board_shim.c` |
| A árvore de clock exata do nosso `SystemClock_Config` | herdada da base da ST (SYSCLK 160 MHz); confira no `main.c`, que é a fonte |
| Qualquer código | ver o aviso no topo |

> Base: `Projects/STM32U5G9J-DK2/Examples/GPIO/GPIO_IOToggle/GPIO_IOToggle.ioc`
> do STM32Cube_FW_U5 1.9.0 — mesmo MCU (`STM32U5G9ZJTxQ`), mesmo SYSCLK.

---

## 🔄 Atualização de 31/08/2026 — a serial do MAG entrou

O `.ioc` ganhou a **UART4 em `PC10`/`PC11`**, que não existia quando ele foi
gerado. São os pinos por onde o aparelho conversa com o analisador de gases.

| | |
|---|---|
| `PC10` | `UART4_TX`, rótulo `MAG_TX` — sai no **CN1 pino 16** |
| `PC11` | `UART4_RX`, rótulo `MAG_RX` — sai no **CN1 pino 18** |
| velocidade | `115200`, 8 bits, sem paridade, 1 stop, sem controle de fluxo |
| terra | qualquer pino **ímpar** do CN1 |

Pinos reais passaram de 34 para 36; periféricos, de 12 para 13.

> ✅ **CONFERIDO PELO CubeMX, como a primeira versão.** A edição foi feita à
> mão — o CubeMX não estava no caminho onde procurei —, e por isso passou uma
> hora marcada aqui como *não validada*. Com o caminho certo
> (`%LOCALAPPDATA%\Programs\STM32CubeMX`), ele rodou em linha de comando,
> carregou este arquivo e terminou com `OK`.
>
> E o que prova não é o `OK`: é o CSV que ele **gerou a partir do arquivo**,
> onde os dois pinos aparecem com o periférico reconhecido e o rótulo junto —
>
> ```
> "113","PC10","I/O","UART4_TX","MAG_TX"
> "114","PC11","I/O","UART4_RX","MAG_RX"
> ```
>
> Carregar só provaria que o formato não quebrou. O CSV prova que ele
> **entendeu** a atribuição. O `pinout-conferido-pelo-cubemx.csv` nesta pasta
> foi regenerado: 36 pinos com sinal, contra 34 da versão anterior.

## ⚠️ E o mais importante: o firmware do DK2 NÃO usa este `.ioc`

Vale dizer com todas as letras, porque a expectativa natural é a oposta.

Este arquivo é **referência para leitura** — serve para abrir no CubeMX e ver a
pinagem desenhada. O firmware **não é gerado a partir dele**. Quem configura o
hardware de verdade é:

| o quê | onde vive |
|---|---|
| painel, toque, relógio, GPU | o **BSP oficial** da ST para o DK2 |
| UART4 do MAG | `Core/Src/mag_uart.c`, escrito à mão |
| USB CDC da CN2 | `Core/Src/usbd_conf.c` e vizinhos |
| relógio, MPU, cache | `Core/Src/main.c` e `board_shim.c` |

**Consequência prática:** mexer neste `.ioc` e apertar *Generate Code* **não
muda o firmware** — e pior, pode sobrescrever arquivos escritos à mão. Para
mudar o comportamento, edite o `.c`. O `.ioc` acompanha depois, para o desenho
continuar batendo com a realidade.
