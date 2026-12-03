# 04 — Arquitetura de software

| | |
|---|---|
| **Documento** | DOC-SW-04, Arquitetura de software |
| **Cláusula** | IEC 62304 §5.3 (arquitetura), §5.3.3 (SOUP), §5.3.5 (segregação) |
| **Produto** | Metabolix M1 (calorímetro indireto de beira de leito), firmware HM_BL |
| **Base** | código no commit `c556901` da branch `main` |
| **Situação** | rascunho técnico. Descreve o que o código faz hoje, conferido nos fontes |

Os diagramas estão em Mermaid, que o GitHub desenha direto no navegador. Onde o
diagrama resume, a tabela ao lado dá arquivo e função.

---

## 1. Contexto do sistema

```mermaid
flowchart LR
    OP([Operador<br/>enfermagem, nutrição])
    subgraph M1[Metabolix M1]
        IHM[Painel de toque<br/>800×480]
        FW[Firmware HM_BL<br/>STM32U5G9]
        ST[(Armazenamento<br/>de exames)]
        BZ[Alarme sonoro<br/>TIM3 CH2 no produto]
    end
    MAG[Módulo analisador MAG4<br/>O2, CO2, fluxo]
    PC[PC de bancada<br/>porta serial virtual]
    PAC([Paciente<br/>ventilado ou espontâneo])

    OP <-->|toque, leitura| IHM
    IHM <--> FW
    FW <-->|UART4 115200 8N1<br/>comandos C1/CB/CF| MAG
    PAC -.->|gás expirado| MAG
    FW --> ST
    FW --> BZ
    FW -.->|USB CDC, espelho<br/>do tráfego do MAG| PC
```

| Fronteira | Hoje (kit STM32U5G9J-DK2) | No produto |
|---|---|---|
| Painel e toque | LCD RK050HR18 pelo LTDC, toque GT911, do BSP da ST | a definir com a placa |
| Analisador (MAG4) | UART4 em PC10/PC11 (CN1, pinos 16 e 18). **Só transmite**; a recepção é guardada e não interpretada | o mesmo protocolo, com parser (R-7) |
| Armazenamento | em RAM, pelo backend de demonstração: some ao reiniciar | backend de arquivo (FatFS ou flash), a definir |
| Alarme sonoro | **não existe**: o kit não tem buzzer, e o TIM3 CH4 é o PWM da luz da tela | a decidir, buzzer no TIM3 CH2 ou DAC (pergunta 13 da auditoria). O motor de alarmes não passa por `beep()`: precisa de `audioSetBackend` (AUD-CORE-APP-024) |
| Relógio | RTC com LSE; a data nunca foi acertada na placa. Ano antes de 2026 conta como sem hora, com alarme técnico baixo (D-15, 16/10) | o mesmo, com ajuste pela tela |
| USB (CN2) | porta serial virtual que espelha o tráfego do MAG, para a bancada | a definir; exportação de exames em pendrive pede host USB, que a CN2 não é |

A placa própria do calorímetro **não foi fabricada**. O projeto Altium em
`Capnografo/MDI IHM/` é uma placa da MDI que este documento não descreve: os
esquemas elétricos pertencem ao arquivo de projeto de hardware.

---

## 2. Plataforma

| Item | Valor | Onde está no código |
|---|---|---|
| Microcontrolador | STM32U5G9ZJ, Cortex-M33 com FPU simples, 160 MHz | `SystemClock_Config`, `main.c` |
| Flash | 4 MB, a partir de `0x08000000` | `STM32U5G9ZJTXQ_FLASH.ld` |
| RAM | 3.008 KB contíguos a partir de `0x20000000` (SRAM1+2+3+5+6) | idem |
| Vídeo | LTDC, RGB565, 800×480, dois framebuffers na SRAM interna (`FB1`, `FB2`) | `main.c:76-77` |
| Aceleração gráfica | GPU2D NeoChrom, pela biblioteca NemaGFX | `board_shim.c`, `lv_draw_nema_gfx_*` |
| Cache | ICACHE ligada; a SRAM fica fora da DCACHE; DCACHE2 desligada | `main.c` |
| Sistema operacional | **nenhum** (`LV_OS_NONE`) | `lv_conf.h:154` |
| Biblioteca gráfica | LVGL 9.5.0, pool TLSF estático de 512 KiB, redesenho a cada 16 ms | `lv_conf.h:116`, `:137` |
| Biblioteca C | newlib-nano com `nosys` | `Makefile:343-356` |
| **Build oficial** | build gerenciado do STM32CubeIDE (`.cproject`). Hoje tem **uma configuração, "Debug", com `DEMO=1`**; a de produção (`DEMO=0`) não existe ainda. O `Makefile` é conferência independente, sem prova de que gera o mesmo binário | `HM_BL/.cproject`, decisão do RT de 25/09 |

### 2.1 Memória dinâmica: o pool do LVGL (justificativa, 25/11/2026)

O aparelho não usa `malloc` da biblioteca C: desde 25/11/2026 a `String`
não está no binário, e o `malloc` da newlib, que continua lá referenciado pelo
`snprintf` e pelo `mktime`, não foi chamado no percurso completo medido no kit
em 26/11/2026 (heap da newlib em 0 B; DOC-SW-06 §1.3). A única memória dinâmica é o **pool do LVGL**, um vetor estático de
512 KiB (`LV_MEM_SIZE`, `lv_conf.h`), gerido pelo alocador TLSF do próprio
LVGL. Ele aloca a cada tela criada e a cada troca de texto.

| | Valor | Fonte |
|---|---|---|
| Pico no kit (ponteiros de 4 bytes) | ~264 KB de 512, ~52 % | bancada 9, K7 (25/11/2026), lido por SWD |
| Pico no simulador (ponteiros de 8 bytes) | 448 KB de 465 utilizáveis; maior bloco livre de 15 KB | `lv_conf.h`, medido em 31/10/2026 |
| Vazamento | nenhum em sete ciclos de uso (caso "heap: sete ciclos...") e em vinte ciclos (31/10) | bateria do simulador |

**Por que 512 KiB.** Com 256 KiB o pool chegou a 86 % de ocupação e 83 % de
fragmentação, e a interface travava em tela diferente a cada execução
(histórico em `lv_conf.h`). No kit a folga é de quase metade do pool.

**O que acontece quando acaba.** O LVGL chama `LV_ASSERT_HANDLER`, que desde
17/11/2026 grava `g_falta = 7`, desliga a camada do LTDC e deixa a tela
vermelha, com o LED piscando (provado no kit, bancada 6). Não há recuperação:
o aparelho para de forma visível, e não congelado com aparência normal. Um
caminho do LVGL usa o retorno de `lv_malloc_zeroed` sem conferir nulo
(`update_obj_state`); o efeito disso no alvo não foi provocado no kit.

**O que falta.** O pico no kit foi medido uma vez, como marca d'água depois de
abrir todas as telas; o caso de folga da bateria oscila por fragmentação
(DOC-SW-10). Sem watchdog (R-1), a parada visível depende do próprio núcleo.

### 2.2 Memória estática: o `licRam` (medido em 03/12/2026)

Além do pool, a tela de licenças guarda uma cópia do texto inteiro numa
variável estática, o `licRam` (`calLicenses.c:392`, `char[sizeof(licencas)]`).
A cópia é feita uma vez (`calLicenses.c:396`) e cortada em blocos de até 30
linhas, para que o arraste não refaça as quebras do texto todo a cada quadro.
Fica **fora** do pool de propósito: copiar os 15 KB para o pool estourou o heap
do simulador (`calLicenses.c:389-390`).

| | `DEMO=1` | `DEMO=0` | Fonte |
|---|---|---|---|
| `.bss.licRam` | 0x398D = **14.733 B** (~14,4 KiB) em `0x201F7CB0` | idem, mesmo endereço | `.map` da bancada 12, `hse-nmi\D1-U0` e `D0-U0` |
| `.bss` inteiro, para comparar | 0x2C6EB4 = 2.911.924 B | 0x2C6EB8 = 2.911.928 B | idem |

Ocupa a RAM o tempo todo, com a tela de licenças aberta ou não. O tamanho
acompanha o texto das licenças: se ele crescer, o `licRam` cresce junto.

---

## 3. Camadas

```mermaid
flowchart TB
    subgraph APP["Aplicação — HM_BL/Application/App, igual no firmware e no simulador"]
        direction TB
        GUI["Telas<br/>gui/*.c"]
        REG["Regras<br/>examFlow · alarms · sensors<br/>examStore · examResults · examDaily<br/>calibration · predicted · mag"]
        PERS["Persistência<br/>settings · cal · alarm stores<br/>patientArchive"]
    end
    subgraph IF["Interfaces trocáveis — tabelas de funções"]
        direction TB
        B1[sensorBackend_t]
        B2[examBackend_t]
        B3[audioBackend_t]
        B4[backends de<br/>persistência]
        B5[magSetTransport]
    end
    subgraph PORT["Porte para o alvo — HM_BL/Core/Src"]
        direction TB
        MAIN[main.c]
        LVP[lvgl_port.c]
        SHIM[board_shim.c]
        MU[mag_uart.c]
        USB[usbd_*]
        DEMO[demo_backends.c]
    end
    subgraph SOUP["Terceiros — SOUP, DOC-SW-06"]
        direction TB
        LV[LVGL 9.5]
        NEMA[NemaGFX]
        HAL[HAL U5, CMSIS,<br/>BSP DK2]
        USBL[USB Device<br/>Library]
        NL[newlib-nano]
        ARD[String, BQ24295,<br/>BQ27441 · LGPL]
        LEG[legado MDI<br/>Uart, Rtc, EtCO2, Spo2]
    end
    HW[(Hardware)]

    APP --> IF
    IF --> PORT
    PORT --> SOUP
    SOUP --> HW
    APP -. telas desenham pelo LVGL .-> SOUP
```

**Regra de dependência, conferida no código:** as telas e as regras não chamam a
HAL. Os únicos arquivos de `App/` que tocam hardware são `app.cpp` (TIM3 e RTC),
`gui/power.c` (GPIO) e `powerManager.cpp` (I²C). Todo o resto passa por uma
interface trocável, e é isso que deixa o simulador compilar a mesma árvore.

| Interface | Implementação no firmware hoje | No simulador | Falta para o produto |
|---|---|---|---|
| `sensorBackend_t` | com `DEMO=1`, gerador sintético (`demo_backends.c`, **sem aviso na tela**); com `DEMO=0`, desde 26/11/2026 (`b440bbf`), o leitor dos quadros do MAG (`magSensorBackend()`, `magSensor.c`) | exame real gravado, em loop | o parser do MAG4 (R-7) está parcial: falta a sequência de comandos, o batimento e a reação às recusas, e nunca rodou com o MAG real |
| `examBackend_t` | em RAM (`demo_backends.c`) | arquivo em disco | arquivo em memória não volátil |
| `audioBackend_t` | **nenhum** (`audioSetBackend` fora do ELF) | contadores | buzzer ou DAC |
| backends de ajustes, calibração e limites | em RAM | arquivo em disco | memória não volátil |
| `magSetTransport` | UART4 (`mag_uart.c`) | memória, para teste | o mesmo |

~~Com `DEMO=0` (o build que iria para o produto), `examStoreSetBackend` não é
chamado por ninguém: o firmware não grava exame nenhum. [COMPILAÇÃO, revisão de
24/09]~~ Valeu até 26/11/2026. Desde `b440bbf` o `DEMO=0` chama
`produtoInstallBackends()` (`demo_backends.c`), que instala o sensor do MAG e a
mesma memória em RAM do `DEMO=1` (`ramStoreInstall()`: ajustes, calibração,
limites e exames). O `DEMO=0` grava exame, mas em RAM: some ao desligar, como
no `DEMO=1` (P-18). Conferido no código em 02/12/2026.

---

## 4. Itens de software

| Item | Responsabilidade | Arquivos |
|---|---|---|
| Fluxo do exame | máquina de seis estados, relógio e amostragem do exame, marcadores | `examFlow.c/.h` |
| Sensores | dono único de `hmbl.sensorData`: valida a leitura, deriva RQ e REE, vigia o enlace | `sensors.c/.h` |
| Alarmes | três prioridades, condições técnicas e fisiológicas, pausa de 120 s, sinalizador | `alarms.c/.h`, `audio.c/.h` |
| Armazenamento | formato binário versionado (cabeçalho 104 B, amostra 44 B), exportação CSV | `examStore.c/.h` |
| Resultados | média de intervalo e busca dos melhores 5 min | `examResults.c/.h` |
| Resumo diário | o exame em curso por dia de calendário | `examDaily.c/.h` |
| Calibração | fatores dos analisadores e faixas | `calibration.c/.h`, `calStore.c/.h` |
| Protocolo do MAG | quatro estados, três comandos, espera de 40 s | `mag.c/.h`; transporte em `Core/Src/mag_uart.c` |
| Predito | seis equações de gasto energético predito | `predicted.c/.h` |
| Persistência | ajustes, limites de alarme, pacientes | `settingsStore`, `alarmStore`, `patientArchive` |
| Tempo civil | calendário, fuso, formato de hora | `civilTime.c/.h` |
| Textos | tabela central em pt, en e es | `i18n.c/.h` |
| Telas | 43 telas e estados no roteiro de captura, navegação com pilha de retorno, tema de cores | `gui/*.c` |
| Porte | arranque, laço, vídeo, GPU, UART, USB | `Core/Src/*.c` |

O detalhe de cada item está no DOC-SW-05.

---

## 5. Execução

### 5.1 Arranque

```mermaid
flowchart LR
    subgraph P1[Hardware]
        direction TB
        A[HAL_Init] --> B[LEDs] --> C[SystemClock_Config<br/>160 MHz] --> D[ICACHE] --> E[BoardShim<br/>GPIO, timers, RTC] --> F[BSP_LCD_InitEx<br/>RGB565] --> G[BSP_TS_Init<br/>toque]
    end
    subgraph P2[Software]
        direction TB
        H[GPU2D] --> I[lv_init<br/>fontes] --> I2[demoInstallBackends<br/>só DEMO: escolhe<br/>sensores e armazenamento] --> J[usbCdcInit] --> K[magUartInit] --> L[main_app<br/>splash e telas] --> M[semeadura de exames<br/>só DEMO, até 15 s<br/>antes do laço] --> N((laço))
    end
    P1 --> P2
```

Cada etapa grava `g_bootStep` (`BOOT_CLOCK` … `BOOT_RODANDO`), legível por SWD.
Com `DEMO=1`, `demoInstallBackends` (`main.c:315-320`) é quem escolhe o sensor
sintético e o armazenamento em RAM, e a semeadura de exames de demonstração roda
por até 15 s antes do laço principal (`main.c:380-387`), chamando o `examFlow`
direto.
É assim que se sabe, sem depurador ligado, onde um arranque parou.

### 5.2 O laço principal

Não há RTOS. A concorrência é cooperativa: um laço único e os temporizadores do
LVGL, cada um rodando até o fim.

```mermaid
flowchart TB
    L0{{while 1}} --> L1[demoPumpSensors<br/>só DEMO=1, 2× por segundo]
    L1 --> L2[magTick agora − antes<br/>tempo real]
    L2 --> L2b[examTimerTick agora − antes<br/>relógio do exame]
    L2b --> L3[magUartDrena<br/>anel da UART → USB]
    L3 --> L4[lv_timer_handler<br/>roda os temporizadores vencidos e desenha]
    L4 --> L5[HAL_Delay até 5 ms]
    L5 --> L0
```

| Temporizador do LVGL | Período | Função |
|---|---|---|
| `alarmTask` | 100 ms (`ALARM_TICK_MS`) | avalia alarmes, pisca o sinalizador, sequência sonora |
| `calorimeterTask` | 500 ms (`CAL_TASK_MS`) | **só redesenha** a tela de monitoração. O modelo e o exame andam por `examTimerTick`, no laço |
| `appTask` | 1 s | barra de status, relógio, bateria |
| `stateTask` (tela inicial) | 500 ms | cartão de estado do aparelho |
| `mirrorTick` (gráficos ampliados) | 500 ms | espelho das séries |
| `testTick`, `refresh` (serviço) | 180 ms, 500 ms | teste do alto-falante, diagnóstico do enlace |
| `PowerTask` | 2 s | energia (herdado) |
| `SplashTask` | 20 ms | abertura; monta uma tela por ciclo |
| `calRunTick` | `CAL_TICK_MS` | progressão da calibração na tela |

**O relógio do exame é do laço principal desde 06/10/2026 (R-4, decisão D-4).**
`examTimerTick(deltaMs)` recebe o tempo real decorrido (`HAL_GetTick` no
firmware, a base monotônica no simulador) e avança o modelo da monitoração e o
exame, com qualquer tela aberta. Até ali o exame só andava quando o
`calorimeterTask` disparava, 500 ms por vez, e o LVGL não recupera o atraso de
um temporizador: medido no simulador, o exame registrava de 81 % a 100 % do
tempo real. Uma sessão tem **teto de 24 h**, e ao chegar nele o exame é
finalizado e salvo.

### 5.3 Interrupções

| Fonte | Prioridade | O que faz |
|---|---|---|
| GPU2D e GPU2D_ER | 5 | fim de lista de comandos; erro (conta e desliga a própria interrupção) |
| UART4 | 6 | um byte por interrupção para um anel de 1.024 B |
| USB OTG HS | 7 | pilha USB da ST |
| SysTick | a mais baixa | `HAL_GetTick`, 1 kHz, base de tempo do LVGL |

A única chamada ao LVGL de dentro de uma interrupção é a do próprio adaptador
da GPU: a ISR da GPU2D chama `lv_thread_sync_signal_isr()`
(`lv_draw_nema_gfx_stm32_hal.c:78-87`), que com `LV_OS_NONE` não faz nada.
Nenhuma interrupção chama `printf`.

---

## 6. Máquina de estados do exame

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> SETUP: examFlowStartSetup, cartão Novo exame
    SETUP --> CALIBRATING: examFlowSetupDone
    CALIBRATING --> READY: examFlowCalibrationPassed
    CALIBRATING --> SETUP: voltar ao cadastro
    SETUP --> IDLE: examFlowAbort, voltar
    READY --> RECORDING: examFlowStartRecording
    RECORDING --> FINISHED: examFlowFinish, salva
    RECORDING --> IDLE: examFlowAbort, apaga a gravação
    FINISHED --> FINISHED: examFlowEnterMonitoring, Retomar (D-12)
    FINISHED --> RECORDING: examFlowStartRecording
    FINISHED --> SETUP: examFlowStartSetup
    READY --> SETUP: examFlowStartSetup
    IDLE --> READY: semeadura DEMO, EnterMonitoring
    READY --> IDLE: semeadura DEMO, Abort
    FINISHED --> IDLE: semeadura DEMO, Abort
```

⚠️ **As funções do `examFlow` aceitam mais origens do que o diagrama mostra.**
Quem impede as outras transições é a **navegação**, e não o `examFlow`:
- `examFlowEnterMonitoring` leva a READY qualquer estado que não seja
  RECORDING nem FINISHED (`examFlow.c`; o FINISHED desde a decisão D-12,
  16/10/2026);
- `examFlowEnterSetup` e `examFlowEnterCalibration` **não entram gravando**
  desde 07/10/2026 (P-24). Antes trocavam o estado sem fechar a gravação: ela
  ficava aberta no armazenamento, e toda gravação seguinte era recusada até
  reiniciar;
- `examFlowAbort` leva qualquer estado a IDLE (`:301-329`);
- `examFlowStartSetup` descarta a gravação vindo de qualquer estado
  (`:106-120`).

As guardas estão nas telas, por exemplo no cartão "Retomar", que só aparece em
READY, RECORDING ou FINISHED (`calHome.c:170-178`). As três últimas setas do
diagrama só existem no build de demonstração, pela semeadura.

| Estado | Significado | O que vale nele |
|---|---|---|
| IDLE | nenhum exame | o sensor lê o ar; nada entra no histórico |
| SETUP | cadastro e modo | **nenhum alarme fisiológico** (decisão escrita em `alarms.c:248-254`) |
| CALIBRATING | calibração | idem; o MAG recebe `C1` |
| READY | pronto, sem gravar | alarmes fisiológicos e "sinal implausível" valem |
| RECORDING | gravando uma amostra a cada intervalo (10, 30 ou 60 s) | idem; energia acumula |
| FINISHED | exame salvo | encerrado pelo operador, **sem alarme fisiológico** e sem plausibilidade (D-1); encerrado pelo teto de 24 h, o paciente segue ligado (D-10). "Retomar" abre a monitoração sem sair dele (D-12) |

Desde 25/09/2026 (R-2), o que conta como "exame ativo" sai de uma função só,
`examFlowContext()`: sem exame (IDLE), preparação (SETUP, CALIBRATING), ao vivo
(READY, RECORDING) e encerrado (FINISHED). Até ali, era decidido em 12 lugares,
com critérios diferentes. A tabela completa está na revisão de 24/09
(`HM_BL/Docs/REVISAO-FASE1-2026-09-24.md`, §R-2), e a unificação é o R-2.

---

## 7. Fluxo de dados

```mermaid
flowchart TB
    MAGIN[sensorBackend.poll<br/>demo, simulador ou MAG4] --> SEN[sensors.c<br/>valida finitude · deriva RQ e REE<br/>vigia o enlace]
    SEN --> SD[(hmbl.sensorData)]
    SD --> CAL[calorimeterStep<br/>plausibilidade · janela de 5 min<br/>tendências · energia]
    SD --> ALM[alarms.c<br/>limites · condições técnicas]
    SD --> EXF[examFlowTick<br/>uma amostra por intervalo]
    CAL -->|estável?| EXF
    EXF --> STO[examStore<br/>arquivo versionado]
    EXF --> DAY[examDaily<br/>resumo por dia]
    STO --> RES[examResults<br/>média e melhores 5 min]
    STO --> CSV[CSV pt-BR]
    ALM --> BAR[sinalizador na<br/>barra de status]
    CAL -->|calorimeterSignalOk| SEN
    ALM -->|alarmsTechActive:<br/>motivo de invalidez| EXF
    TICK[examTimerTick<br/>tempo real do laço] --> CAL
    TICK --> EXF
```

Três ligações do diagrama são as que menos se esperam:
- o alarme técnico de sinal implausível nasce na **tela**: `sensors.c:185-186`
  lê `calorimeterSignalOk()` para levantar `SIGNAL_BAD`;
- o alarme **alimenta o arquivo**: `examFlow.c:371-384` lê `alarmsTechActive()`
  para gravar o motivo de invalidez de cada amostra;
- o **relógio do exame** vem do laço principal, por `examTimerTick`, e não da
  tela (desde 06/10/2026).

O firmware **não** calcula Haldane, STPD nem BTPS: VO2 e VCO2 chegam prontos do
analisador, e o firmware só aplica Weir abreviado,
`REE = (3,941·VO2 + 1,106·VCO2)·1,44`, e `RQ = VCO2/VO2`, só com VO2 ≥ 1 mL/min e VCO2 ≥ 0 (`derive`, `sensors.c:64-93`). Em
que condição o gás chega (STPD ou ATPS) não está escrito no contrato com o MAG.

---

## 8. Segregação (§5.3.5)

**Não há segregação entre itens de software.** É uma imagem só, sem MPU
configurada e sem guarda de pilha. Qualquer argumento de classe que dependa de
isolar um item de outro não se sustenta hoje. A consequência prática está no
DOC-SW-07: uma falha em qualquer parte congela a tela inteira, alarmes
incluídos, e não há watchdog (R-1).

---

## 9. Simulador × firmware

A mesma árvore `Application/` compila nos dois. O que muda:

| Aspecto | Firmware | Simulador (`QT_SIM`) |
|---|---|---|
| Laço | `main.c` | `LvglSimulator::tick` (`lvglsimulator.cpp`) |
| Fonte do tique | `HAL_GetTick` | `QElapsedTimer` |
| Relógio do exame | `examTimerTick(agora − antes)`, com `HAL_GetTick` | o mesmo `examTimerTick`, com o tique do LVGL; a bateria injeta o delta |
| Sensor | gerador sintético | exame real em loop; ar sem exame |
| Armazenamento | RAM | arquivo |
| Falha de `assert` | `LV_ASSERT`: tela vermelha, LEDs e `g_falta` 7, desde 17/11/2026; o `assert()` da newlib ainda termina em laço com a tela congelada (R16-16) | grava `lv_assert.txt` e aborta |
| Calibração | 6.667 ms por passo (40 s no total) | 500 ms por passo |
| Modo inicial | Ventilador | Espontâneo |
| Entrada | toque | toque, mouse e atalhos de teclado do tour |

**A bateria do simulador não prova o firmware.** LTDC, GPU2D, cache,
interrupções e o comportamento em falha só se provam na placa.
