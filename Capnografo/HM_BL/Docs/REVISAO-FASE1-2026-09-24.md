> **O que é este arquivo.** O relatório, na íntegra, da **segunda** revisão
> independente do firmware, pedida pelo Thiago em 23/09/2026 à noite e
> terminada em 24/09: um agente Opus **sem o contexto da sessão**, com o prompt
> de revisão adversarial da **Fase 1** (R-2, R-3, R-4, R-8) escrito pelo
> Thiago. Ele confronta a primeira revisão
> (`REVISAO-FIRMWARE-2026-09-23.md`) com o código do `3a36955`.
>
> Só leitura no repositório. Ele compilou firmware e simulador numa cópia em
> `D:\` (apagada) e rodou uma **sonda** (`sonda_fase1.inc`) que existiu só
> nessa cópia. A sonda, os registros das rodadas e o `energia_f32.c` foram
> guardados em `D:rquivo-capnografouditoria-fase1-2026-09-24\`; os
> caminhos de scratchpad citados no fim do relatório eram temporários.
>
> **Nada foi aplicado.** O que foi decidido, e o que o Claude conferiu à parte,
> está no `ESTADO_DO_PROJETO.md`, seção "SEGUNDA REVISÃO — FASE 1".

# Revisão adversarial da Fase 1 (R-2, R-3, R-4, R-8) — HM_BL no `3a36955`

Não alterei nada no repositório: nenhum commit, nenhuma branch, nenhum push. O `git status` está vazio antes e depois.

**Etiquetas usadas:**
- **[SIMULADOR]**: medido rodando o simulador.
- **[COMPILAÇÃO]**: conferido no ELF do firmware.
- **[FIRMWARE]**: lido no código que entra no ELF, sem rodar na placa.
- **[HARDWARE]**: nada nesta rodada.
- **[INFERÊNCIA]**: raciocínio ainda não medido.

---

## ESTADO VERIFICADO

**Commit e árvore**
- HEAD da `main` é `8a6fc46`. O firmware analisado é o `3a36955c816cb66cb234c801da4ac0808936cac8`.
- Entre `3a36955` e HEAD só mudaram 4 arquivos de texto (ESTADO, REVISAO-FIRMWARE, RELATORIO_SW_FW, HISTORICO).
- `git diff --quiet 3a36955 -- HM_BL/Application HM_BL/Core HM_BL/Makefile Simulador` não acusa diferença, e a árvore local está limpa. Por isso li o disco: ele é idêntico ao `3a36955`.
- Nenhum arquivo de código tem byte NUL (`grep -P '\x00'`). Refiz todas as afirmações de "não há outro chamador" com `grep -a -F`.

**Build do firmware** [COMPILAÇÃO]
- Exportei o commit com `git archive` para `D:\auditoria-fase1-20260923` e rodei `make -j12` com o make e o GCC 14.3.1 do CubeIDE 2.2.0, com as flags padrão.
- As 587 linhas de compilação têm `-DHM_BL_DEMO=1` (vem de `DEMO ?= 1`, `Makefile:230`).
- Tamanho: 499.988 B de código, 676 B de `.data` e 2.474.928 B de `.bss`, igual à revisão anterior.
- `nm`: `calorimeterRestartHistory`, `calorimeterTaskForTest` e `magReset` estão **ausentes** do ELF. Estão presentes `examFlowTick`, `examFlowAbort`, `examStoreAbort`, `examDailyReset`, `demoSeedExams`, `demoPumpSensors`, `magTick`, `abortEvent`, `loadCalorimeterScreen` e `guiBack`.
- `objdump`:
  - `loadCalorimeterScreen` termina em `b.w calorimeterTask`;
  - `abortEvent` faz `examFlowState` → `examFlowAbort` → `guiEnterRoot` → `b.w loadCalHomeScreen`, sem nenhuma confirmação no meio.

**Simulador** [SIMULADOR]
- Compilei a mesma cópia com Qt 6.11.1 e MinGW 13.1, em release. Conferi o `.exe`: PE válido, sem zeros.
- **Bateria original** (`HM_BL_NAVTEST`, `HM_BL_EXAMS` apontando para uma pasta vazia, plataforma `offscreen` para não abrir janela na área de trabalho): **913 ok, 0 FALHA, saída 0**. Ou seja, a bateria fica verde no `3a36955` com todos os defeitos abaixo presentes.
- **Sonda**: um arquivo `sonda_fase1.inc` que existiu só na cópia, acionado por `HM_BL_SONDA=1`. Ela percorre o caminho real:
  - `examFlowStartSetup` → `SetupDone` → `CalibrationPassed`;
  - toques pelos botões reais (`lv_obj_send_event(..., LV_EVENT_CLICKED)`);
  - `sensorsTick` com um backend próprio de valores constantes (o `derive()` do `sensors.c` calcula RQ e REE);
  - `calorimeterTaskForTest` e `alarmsTick`;
  - leitura do arquivo gravado com `examStoreReadSample`.
- Rodei a sonda duas vezes; os números citados são da segunda. A pasta de `D:\` foi apagada no fim.

**Simulador × firmware nos caminhos da Fase 1**

| Aspecto | Firmware (DEMO=1) | Simulador |
|---|---|---|
| Laço | `main.c:393-437`: `demoPumpSensors` → `magTick(agora−antes)` → `magUartDrena` → `lv_timer_handler` → `HAL_Delay(≤5)` | `LvglSimulator::tick`, `lv_timer_handler` em `lvglsimulator.cpp:7346`, reagendado com no máximo 16 ms. O simulador não compila o `main.c` |
| Fonte do `lv_tick` | `HAL_GetTick` (`main.c:289`) | `QElapsedTimer` + `s_tickSalto` (`:7066-7076`, `:1087`). Só a bateria faz o relógio saltar |
| Bomba de sensores | No laço, por `HAL_GetTick`, recuperando o atraso (`ultimo += 500`, `demo_backends.c:333-341`) | Timer do LVGL de 500 ms com dt fixo (`sim_stubs.cpp:254-258`) |
| O que o sensor entrega | Sempre "paciente", em torno de 250 mL/min (`demo_backends.c:70-94`) | Paciente se `estado != IDLE`, ar se IDLE (`sim_stubs.cpp:163-190`). O comentário diz que foi feito assim **porque o histórico não zera entre exames**. MAG real: EVIDÊNCIA AUSENTE (não há parser) |
| `magTick` | No laço (`main.c:412-416`) | Só em casos da bateria (`:1145-1223`), nunca no laço |
| Semeadura | `demoSeedExams` antes do laço (`main.c:379-386`). Abre a monitoração, então o `calTimer` roda desde o arranque, e deixa o `examDaily` com o dia do exame "Leito 7 - demo" | Não há |
| Armazenamento | Em RAM (`demo_backends.c:280-287`). Com `DEMO=0` não existe backend: `examStoreSetBackend` só é chamado em `demo_backends.c:322` e em `examStore_sim.cpp:197` | Em arquivo; apagar usa `QFile::remove` (`examStore_sim.cpp:138`) |
| Modo inicial | Ventilador | Espontâneo (`calorimeter.c:2054-2058`) |
| Entrada | Toque; o teclado é um no-op (`main.c:520-525`) | Toque e mouse, mais F1–F15 e PageUp/PageDown (`mainwindow.cpp:424-475`) |
| Bateria | — | Roda **dentro** de `tick()`, depois do `lv_timer_handler` (`:7368-7375`). As esperas próprias chamam `lv_timer_handler` (`:706-714`, `:2438`, `:2967`, `:2977`, `:3049-3056`) |

**Contratos relevantes, escritos no código**
- `examFlow.h:5-13`: as telas não guardam estado de exame; deve haver uma fonte de verdade só.
- `examFlow.h:105-113`: `examFlowTick` deve ser "chamado do timer da tela". O acoplamento do exame à tela está escrito como contrato.
- `alarms.c:243-265`: `measuringPatient` vale em READY, RECORDING e FINISHED. SETUP e CALIBRATING ficam de fora **de propósito**.
- Formato do arquivo:
  - o cabeçalho tem `startEpoch` e `sampleIntervalMs`, e cada amostra tem `t_s`;
  - o CSV grava `t_s` (`examStore.c:630-638`);
  - o `examDaily` calcula o dia civil como `início + t_s` (`examDaily.c:31-35`).
  - Portanto **o formato promete tempo de parede**.
- `examStore.c:25-35`, `:238-260`: exame interrompido tem de continuar legível. O projeto valoriza retenção.
- `examList.c:89-107`: apagar um exame **salvo** pede um painel de confirmação.

**Limitações**
- [HARDWARE] nada rodou na placa.
- Período do laço na placa: EVIDÊNCIA AUSENTE. Só há o relato de "~30 fps" no ESTADO.
- O que o MAG manda durante SETUP e CALIBRATING: EVIDÊNCIA AUSENTE.

---

## MAPA DA FASE 1

### R-2 — transições e chamadores no firmware

| Função (`examFlow.c`) | Transição | Chamadores no firmware |
|---|---|---|
| `Init` `:46` | → IDLE. Não zera `markerCount` | `splash.c:353`, `StartSetup` |
| `StartSetup` `:87` | Se gravando, chama `examStoreAbort`. → SETUP | `calHome.c:140` (cartão "Novo exame") |
| `EnterSetup` `:102` | qualquer estado → SETUP | `calPatients.c:89`, `:119`; `testFlow.c:1076` |
| `SetupDone` `:124` | SETUP → CALIBRATING | `testFlow.c:590` |
| `CalibrationPassed` `:130` | CALIBRATING → READY, `elapsedMs = 0` | `testFlow.c:1082` |
| `EnterMonitoring` `:116` | qualquer estado ≠ RECORDING → READY (inclusive FINISHED) | `calHome.c:177` ("Retomar"), `demo_backends.c:384`, `:392` |
| `StartRecording` `:142` | READY ou FINISHED → RECORDING | `calorimeter.c:1347` |
| `Finish` `:260` | RECORDING → FINISHED | `calorimeter.c:1326` |
| `Abort` `:237` | → IDLE. Se gravando, apaga | `calorimeter.c:1368`; `testFlow.c:564` (só em SETUP); `demo_backends.c:358`, `:398` |

**Predicados de "exame ativo"** (letras da revisão anterior; M, N e O são novos). Estados: I = IDLE, S = SETUP, C = CALIBRATING, R = READY, G = RECORDING, F = FINISHED.

| # | Local | Predicado | O que o código entende | Consequência |
|---|---|---|---|---|
| A | `alarms.c:266-276` | R, G, F | "há paciente medido" | Avalia os limites fisiológicos (`:345`) |
| B | `calorimeter.c:2364` | ≠ I | "há exame aberto" | Alimenta a janela de 5 min (`:2366-2371`) e o passo da tendência (`:2517`) |
| C | `calorimeter.c:2386-2388` | R, G | "dado ao vivo a julgar" | `signalOk` alimenta o `SIGNAL_BAD` (`sensors.c:152-153`), o `EXAM_WHY_IMPLAUSIBLE` (`examFlow.c:297`), o "estável" (`:2668`) e o "SINAL RUIM" (`:2112`) |
| D | `calorimeter.c:2450-2454` | G | gravando | Energia acumulada |
| E | `calorimeter.c:657-658` | sem dia no `examDaily`, ou hoje e G | Info "ao vivo" | R3-04 |
| F | `calHome.c:176`, `:492` | R, G, F | exame vivo na tela inicial | "Retomar" e cartão de estado |
| G | `app.cpp:157`; `calorimeter.c:1316`, `:1368`, `:1378`, `:2138-2145` | G | gravando | Barra de status; o botão da barra vira "descartar"; Finalizar; marcador |
| H | `examFlow.c:146` | R, F | pode começar a gravar | — |
| I | `examFlow.c:120` | ≠ G vira R | abrir a tela é "estar pronto" | "Retomar" em FINISHED vira READY (sonda) |
| K | `examStore.c:17` | flag própria | arquivo aberto | Só diverge do estado por atalho do simulador (R8-02) |
| L | `sensors.c:132-139` | todos | — | SENSOR_LINK e SENSOR_FAIL |
| M | `examFlow.c:81` | G | intervalo congelado | Passo da tendência |
| N | `sim_stubs.cpp:166-169` | ≠ I | paciente ligado (**só simulador**) | O que o sensor simulado entrega |
| O | `testFlow.c:564` | S | voltar do cadastro aborta | — |

### R-3 — estruturas que guardam histórico

| Estrutura | Onde nasce | Onde é atualizada | Onde é zerada | Sobrevive ao próximo exame? |
|---|---|---|---|---|
| `varHistVO2/VCO2`, `varIdx`, `varCount` (600 leituras = 5 min) | `calorimeter.c:274-278`, `:332` | `:2366-2371`, em S, C, R, G, F | Só em `calorimeterRestartHistory`, cujo único chamador é trocar o arquivo de dados do simulador (`exames_usb.cpp:423`) | **Sim**, no firmware e no simulador |
| Séries VO2/VCO2/RQ/REE (60 pontos) e `trendFiO2` | `calorimeterInit`, `:291` | `:2521-2527` | `calorimeterResetTrends`, só quando o passo muda (`:2510-2515`) | **Sim** |
| `trendMark` e `trendMarkSeen` | `:306-307` | `:2529-2532` | idem | **Sim** (marcador fantasma) |
| `trendBad` | `:315` | `:2534-2535` | idem | **Sim** |
| Energia (`energyKcal`, `energyCount`, `energyMark`, `trendEnergy`, …) | `:326-331` | `:2454-2496` | `calorimeterResetEnergy`, ao entrar em G (`:2450`) | Não no exame gravado. Sim no gráfico até a gravação começar |
| `hmbl.monitor.elapsedSec` | `app.h:318` | `:2540`, em qualquer estado | Nunca (só a bateria escreve nele, `lvglsimulator.cpp:4235-4266`) | **Sim** (cronômetro) |
| `markerCount` | `examFlow.c:33` | `:360` | Só em `StartRecording` (`:194`) | Até a próxima gravação |
| `elapsedMs`, `sinceSampleMs`, `intervalMs`, estado do marcador pendente | `examFlow.c:27-43` | `examFlowTick` | Init, Abort, CalibrationPassed, StartRecording | Não no exame gravado |
| Resumo diário (`s_dias`, `s_n`, `s_inicio`, …) | `examDaily.c:12-16` | `examDailyAdd` | Só em `StartRecording` (`examFlow.c:180`) | **Sim**, inclusive depois de abortar |
| `curHeader`, `recording`, `curNoteCount` | `examStore.c:15-23` | Begin, Append, Note | Begin; Abort só zera `recording` e `curId` | Só é lido gravando |

### R-4 — fontes de tempo e chamadores

- **O único que avança o exame é `examFlowTick(dt)`.** Ele é chamado:
  - pelo `calorimeterTask`, com dt fixo de 500 ms (`calorimeter.c:86`, `:2538`);
  - pela semeadura, com 10.000 ms;
  - por 44 chamadas diretas na bateria e no tour.
- **O `calorimeterTask` roda por três caminhos:**
  - o `calTimer` de 500 ms (`:2061-2062`): nasce pausado, é retomado a cada entrada na tela (`:2931`) e **nunca mais é pausado**;
  - uma chamada direta em `loadCalorimeterScreen` (`:2936`), que roda a partir de `EnterMonitoring`, `CalibrationPassed` e do `guiBack` da tela de gráficos (`calCharts.c:803`);
  - `calorimeterTaskForTest`, com 34 usos na bateria.
- **O LVGL não recupera atraso:**
  - `lv_timer_exec` grava `last_run = lv_tick_get()` na hora em que dispara (`lv_timer.c:348`), então o atraso se perde;
  - `lv_timer_resume` não mexe em `last_run` (`:219-224`);
  - o timer dispara no máximo uma vez por chamada de `lv_timer_handler`.
- **Outras fontes de tempo:**
  - `elapsedSec++` (cronômetro), `:2540`;
  - energia calculada como REE × 0,5 s (`:2456`);
  - `magTick` com dt real (`main.c:412-416`).

### R-8 — caminho do abortar

1. Toque no `bt_avgToggle`, um botão de 36×30 px na barra (`calorimeter.c:1993-2011`). Fora da gravação ele mostra uma casa; durante, um quadrado vermelho (`:2160-2173`).
2. Ao soltar o dedo, o LVGL emite `LV_EVENT_CLICKED` (`lv_indev.c:1531`), **também depois de toque longo**. Só o `SHORT_CLICKED` depende de o toque não ter sido longo (`:1528-1529`).
3. `abortEvent` (`:1365-1371`) → `examFlowAbort` (`examFlow.c:237-258`) → `examStoreAbort` → `be->remove(curId)` (`examStore.c:223-229`).
4. Depois volta para a tela inicial (`guiEnterRoot` + `loadCalHomeScreen`).

O outro caminho que descarta gravação é `StartSetup` (`examFlow.c:91`). No firmware ele é **inalcançável gravando**: saindo da monitoração durante a gravação só se chega ao abortar, ao finalizar ou aos gráficos, que voltam para a monitoração (conferi os quatro `guiEnterRoot(loadCalHomeScreen)` e todos os `guiBack`). No simulador é alcançável por atalho de teclado (R8-02).

---

## HIPÓTESES DA REVISÃO ANTERIOR

| Item | A revisão anterior disse | O código confirma? | Evidência |
|---|---|---|---|
| N-1 | 12 definições de "exame ativo" | Existem. **Só duas divergências mudam comportamento**: A×C em FINISHED, e B em SETUP/CALIBRATING (que é problema do R-3) | Tabela acima |
| N-1 | SETUP e CALIBRATING sem alarme fisiológico, nem o de FiO2: CRÍTICO | O comportamento existe, mas **não é defeito**: é decisão escrita em `alarms.c:251-254` | Sonda: FiO2 de 12 % com os limites sugeridos ligados, em SETUP e em CALIBRATING, não dá alarme nenhum |
| N-1 | Em FINISHED os fisiológicos valem e o "implausível" não, o que dá alarme falso | Sim. Mas com os limites de fábrica o resultado é **silêncio**, não alarme falso | R2-01 |
| N-1 | FR julgada em qualquer modo; máximo de FR ligado pela ordem do enum | Sim | `alarms.c:45`; `appDefaults.c:22`; `app.h:94-106` |
| N-2 | `calorimeterRestartHistory` só no simulador, fora do ELF | Sim [COMPILAÇÃO]. **Incompleta:** o simulador também não zera o histórico no fluxo de exame | `nm`; `exames_usb.cpp:423` |
| N-2 | Curvas do exame anterior, ESTÁVEL nas primeiras amostras, marcador fantasma | Sim, medido. O fantasma aparece também depois de **abortar** | R3-01, R3-02, R3-03 |
| N-2 | Energia, marcadores e resumo diário zerados em StartRecording | Sim. Mas por só zerar ali, **o resumo diário vaza para o painel Info** do exame seguinte | R3-04 (novo) |
| N-2 | `elapsedSec` nunca é zerado | Sim | R3-05 |
| A-2 | dt fixo de 500 ms, tique extra por abertura, atraso nunca recuperado | Sim, medido | R4-01, R4-02 |
| M-4 | Energia em float32: de −1,3 % a +0,7 % | Sim, reproduzido. É o **menor** erro da cadeia de tempo | R4-03 |
| N-4 | Um toque apaga o exame em gravação | Sim, e o toque longo também | R8-01 |
| R-8 | Toque longo como gesto deliberado | A proposta navega **com o dedo na tela** | Crítica na seção R-8 |
| N-3 (parte) | `StartSetup` descarta sem encerrar o MAG | Sim no código. Inalcançável gravando no firmware; alcançável no simulador | R8-02 |
| I, K | EnterMonitoring pula etapas; `recording` diverge do estado | I: só pela semeadura e no simulador, e "Retomar" transforma FINISHED em READY. K: só por atalho do simulador | Sonda (E4), R8-02 |
| ESTADO | Laço do simulador em `:7346`; esperas em `:706`, `:2438`, `:2967`, `:2977`, `:3055` | Sim. A bateria roda dentro de `tick()` | `:7368-7375` |
| ESTADO | "As esperas também precisam chamar `examTimerTick()`" | **Discordo**: não devem chamar. O relógio deve entrar como parâmetro | Seção R-4 |
| ESTADO | Resetar o histórico "também em `examFlowStartSetup()`" | Sozinho não basta: ali o `markerCount` ainda é o do exame anterior | `examFlow.c:194`; `calorimeter.c:2341` |

---

## AUDITORIA ADVERSARIAL

### R-2

**ID:** R2-01 — Em FINISHED o alarme fisiológico vale e o técnico de plausibilidade não

- **STATUS:** CONFIRMADO [SIMULADOR], com o mesmo código no firmware [FIRMWARE].
- **SEVERIDADE:** MÉDIO.
- **EVIDÊNCIA:** `alarms.c:266-276` (`measuringPatient`); `calorimeter.c:2386-2388` (`calorimeterTask`); `sensors.c:152-153`.
- **TRECHO:**
  ```c
  /* alarms.c:268 */  case EXAM_READY: case EXAM_RECORDING: case EXAM_FINISHED: return true;
  /* calorimeter.c:2387 */ const bool aoVivo = (st == EXAM_READY || st == EXAM_RECORDING);
                           signalOk = !aoVivo || valuesPlausible();
  ```
- **PRÉ-CONDIÇÕES:**
  - o exame foi finalizado;
  - o sensor passa a ler ar (paciente desconectado);
  - para o alarme fisiológico disparar, os mínimos de calorimetria precisam estar ligados. De fábrica estão desligados; o botão "Aplicar sugeridos" (`calAlarms.c:358`) liga todos.
- **SEQUÊNCIA DE FALHA:**
  1. Finalizar leva a FINISHED.
  2. O sensor lê VO2 = 0.
  3. `signalOk` é forçado para verdadeiro, então o `SIGNAL_BAD` não sobe.
  4. O motor de alarmes compara VO2 = 0 com o mínimo.
- **IMPACTO (sonda):**
  - READY + ar: `'Sinal comprometido' SIGNAL_BAD=1`.
  - FINISHED + ar, limites de fábrica: nenhum alarme.
  - FINISHED + ar, limites sugeridos: `'VO2 abaixo da faixa'`, `SIGNAL_BAD=0`.
  - Cadeia:
    1. defeito: dois predicados do mesmo conceito divergem em FINISHED;
    2. consequência funcional: aparece uma causa fisiológica onde a causa é técnica, ou não aparece aviso nenhum;
    3. medida: nada do que foi gravado muda;
    4. segurança: potencial de resposta errada ao alarme, que não avalio;
    5. avaliação formal: pendente, junto com o P-4.
- **POR QUE A REVISÃO ANTERIOR:** confirmada. Correção: com os limites de fábrica o efeito é silêncio, não alarme falso.
- **COMO CONFIRMAR:** na bateria, instalar um backend de teste que entregue ar depois de `examFlowFinish()`, chamar `alarmsTick` e conferir a decisão tomada (`alarmsTechActive(SIGNAL_BAD)` ou ausência de fisiológico). Hoje o teste falha para as duas escolhas possíveis.
- **CORREÇÃO MÍNIMA:** não aplicar. **DECISÃO DE PRODUTO / RISCO.** As duas saídas coerentes mudam alarme:
  - (a) FINISHED passa a entrar na plausibilidade: o "Sinal comprometido" volta à tela inicial depois de finalizar;
  - (b) FINISHED sai dos fisiológicos.
- **RISCO DE REGRESSÃO:** médio. É o mesmo tipo de mudança que a regra de 22/09 fez no sentido contrário.

**ID:** R2-02 — FR julgada no modo Espontâneo, onde ela não aparece na tela

- **STATUS:** PROVÁVEL (código lido, não rodei).
- **SEVERIDADE:** BAIXO.
- **EVIDÊNCIA:**
  - `alarms.c:45`: a regra de FR não depende de modo;
  - `calorimeter.c:2091-2097`: o modo Espontâneo esconde RF;
  - `calorimeter.c:2050-2053`: o exame do simulador não traz FR (FR = 0).
- **PRÉ-CONDIÇÕES:** modo Espontâneo; mínimo de FR ligado ("Aplicar sugeridos" liga FR 8).
- **SEQUÊNCIA DE FALHA:** FR = 0 é menor que 8, então sobe um alarme médio de "FR abaixo", com a RF escondida.
- **IMPACTO:** alarme de um parâmetro que a tela não mostra. De fábrica só o máximo de 35 está ligado, que não dispara com FR = 0.
- **POR QUE A REVISÃO ANTERIOR:** confirmada; a consequência é condicional.
- **COMO CONFIRMAR:** na bateria: `calorimeterSetMode(MODE_SPONTANEOUS)`, `alarmsApplySuggestions(true)`, estado READY, FR = 0, `alarmsTick`, e ler `alarmsTopMessage()`.
- **CORREÇÃO MÍNIMA:** não aplicar. **DECISÃO DE PRODUTO / RISCO**: depende do que o MAG mede no modo Espontâneo, e isso é EVIDÊNCIA AUSENTE.
- **RISCO DE REGRESSÃO:** baixo.

**Refutação (não é defeito):** não haver alarme fisiológico em SETUP e CALIBRATING está documentado como intenção em `alarms.c:251-254`: nessas fases o analisador lê ar ou gás de referência. A premissa desse comentário (o que o MAG entrega nessas fases) é EVIDÊNCIA AUSENTE. E o simulador a **contradiz**: em SETUP e CALIBRATING ele entrega dado de paciente (`sim_stubs.cpp:166-169`). Isso é para registrar na análise de risco, não para corrigir.

**Respostas às perguntas do R-2:**
1. **Existem definições incompatíveis?** Existem várias definições. Incompatíveis para o mesmo conceito são só A×C (em FINISHED) e B em SETUP/CALIBRATING.
2. **Diferentes de propósito:** D, G e M ("gravando"), H ("pode iniciar"), L (enlace), K (arquivo aberto) e A em SETUP/CALIBRATING (decisão escrita).
3. **Deveriam ser o mesmo conceito:** A, C, F (e N no simulador), todos querendo dizer "o dado atual vem de paciente". B é outro conceito ("o que entra na janela do exame"), e o problema dele é o R-3.
4. **O que as divergências alteram:**
   - alarmes e plausibilidade: R2-01;
   - histórico e gravação: B, via R3-01;
   - navegação: I ("Retomar" transforma FINISHED em READY);
   - apresentação: E (R3-04).
   - O rótulo "Novo exame" da monitoração (estado FINISHED) não parece alcançável no firmware [INFERÊNCIA pelo grafo de navegação].

Um exame unificado como o `examFlowContext()` proposto antes muda alarme e **não resolve o R-3**. Observo também que a correção mínima do R-3 não depende da decisão de produto do R-2. A ordem oficial fica com você.

### R-3

**ID:** R3-01 — A flag "Estável" do exame novo é gravada com a janela do exame anterior

- **STATUS:** CONFIRMADO [SIMULADOR]. Também [COMPILAÇÃO]: não há nenhum reset no ELF. Mesmo código no firmware [FIRMWARE].
- **SEVERIDADE:** ALTO. A flag vai para o registro gravado: coluna "Estável" do CSV (`examStore.c:638`) e percentual de estabilidade do dia (`examDaily.c:90`). A tela de resultado não usa essa flag.
- **EVIDÊNCIA:** `calorimeter.c:2364-2371`, `:2675-2676`; `examFlow.c:352`.
- **TRECHO:**
  ```c
  /* calorimeter.c:2366 */ if(!semExame) { varHistVO2[varIdx] = ...; if(varCount < VAR_WINDOW) varCount++; }
  /* :2675 */ return varCount >= VAR_WINDOW && lastCvVO2 <= VAR_STEADY_PCT && lastCvVCO2 <= VAR_STEADY_PCT;
  /* examFlow.c:352 */ if(calorimeterIsSteady()) s.flags |= EXAM_FLAG_STEADY;
  ```
- **PRÉ-CONDIÇÕES:** a janela de 600 leituras já está cheia e com CV ≤ 10 %; o exame seguinte começa sem reiniciar o aparelho.
- **SEQUÊNCIA DE FALHA (sonda):**
  1. Exame do paciente B gravado com VO2 = 350, depois abortado.
  2. Paciente C cadastrado, calibrado, em READY: `varCount=600 estavel=1`.
  3. Toque em Gravar: `E3 amostra 0: t_s=0 VO2=300 estavel=1`.
  - Controle negativo na mesma rodada: o primeiro exame depois do arranque, com 10 leituras na janela, saiu `estavel=0`.
  - Contaminação: os zeros de uma desconexão em FINISHED ficaram na janela, e as 30 primeiras amostras do exame seguinte saíram "não estável" por causa deles.
- **IMPACTO:** a amostra diz "estável" com base em até 5 min de dado que não está no arquivo, de outro paciente ou das fases de cadastro, calibração ou finalizado. Cadeia:
  1. defeito: a janela não tem fronteira de exame;
  2. consequência funcional: a flag sai errada no CSV e no percentual diário;
  3. medida: o REE gravado não muda, muda a qualificação dele;
  4. segurança: se a flag orientar qual trecho usar, pode levar a usar um trecho não estacionário. Não avalio;
  5. avaliação formal: pendente.
- **POR QUE A REVISÃO ANTERIOR:** confirmada. Incompleta em dois pontos:
  - o simulador tem o mesmo defeito no fluxo de exame;
  - a bateria não enxerga:
    - o caso de estado estacionário aceita janela já cheia (`lvglsimulator.cpp:4993-4995`, `varCount < janela ? !estavel : true`);
    - **nenhum caso passa por `examFlowStartSetup()`**.
- **COMO CONFIRMAR:** estender o bloco de estado estacionário (`:4986-5005`):
  1. gravar um exame até a janela ficar cheia e estável;
  2. `examFlowAbort()` (e, numa variante, `examFlowFinish()`);
  3. `StartSetup` → `SetupDone` → `CalibrationPassed`;
  4. toque no botão de gravar e um `calorimeterTaskForTest()`;
  5. exigir que a amostra 0 **não** tenha `EXAM_FLAG_STEADY`. Hoje falha.
  - Tornar incondicional a verificação de `:4993`.
- **CORREÇÃO MÍNIMA:** `calorimeterRestartHistory()` dentro de `examFlowStartRecording()`, **depois** de `markerCount = 0`, porque `calorimeterResetTrends` lê o contador (`:2341`). Com isso, nenhuma amostra poderá sair "estável" nos primeiros 5 min de gravação, e o período em READY deixa de contar. O gerador de CSV do simulador (`sim_stubs.cpp`, `simulateExamRecording`) já usa essa regra, mas isso não é requisito escrito. **DECISÃO DE PRODUTO:** o período em READY conta para o "estável"? A alternativa é resetar em `CalibrationPassed`.
- **RISCO DE REGRESSÃO:** médio.
  - Há casos da bateria que se apoiam na janela herdada.
  - Interage com o R-5: com a janela zerada, os arcos mostram "0 %" em verde no começo de **todo** exame (`coefVariation` devolve 0 com menos de 2 leituras, `:2268`). Hoje isso só aparece no primeiro exame depois de ligar. O sentinela "--" do R-5 deveria entrar junto.

**ID:** R3-02 — Marcador fantasma na tendência

- **STATUS:** CONFIRMADO [SIMULADOR].
- **SEVERIDADE:** MÉDIO. Só na tela: o arquivo não muda, porque a flag de marcador vem de `markerPending` (`examFlow.c:357-360`).
- **EVIDÊNCIA:** `examFlow.c:194` é o único `markerCount = 0`; `Init` e `Abort` (`:46-55`, `:237-258`) não o zeram; a barra é decidida em `calorimeter.c:2529-2532`.
- **TRECHO:**
  ```c
  uint16_t mc = examFlowMarkerCount();
  trendMark[TREND_POINTS - 1] = (mc != trendMarkSeen) ? 1u : 0u;
  trendMarkSeen = mc;
  ```
- **PRÉ-CONDIÇÕES:** o exame anterior teve pelo menos 1 marcador.
- **SEQUÊNCIA DE FALHA:**
  1. `trendMarkSeen` guarda N, do exame anterior.
  2. StartRecording zera o `markerCount`.
  3. No primeiro passo da tendência, 0 ≠ N, e o código desenha uma barra.
- **IMPACTO (sonda):**
  - depois de finalizar: barra nova no tique 11, com `markerCount=0`;
  - depois de abortar: no tique 1;
  - aparece também no gráfico ampliado.
- **POR QUE A REVISÃO ANTERIOR:** confirmada. Incompleta: também acontece depois de abortar.
- **COMO CONFIRMAR:** estender "barra do marcador na tendência" (`:3910-3927`): finalizar, começar novo exame, rodar 21 tiques e exigir que o último ponto seja 0. Hoje falha.
- **CORREÇÃO MÍNIMA:** a mesma do R3-01. Opcionalmente, zerar `markerCount` também em `Init` e `Abort`, porque o Info o usa quando não há dia gravado (`:730`).
- **RISCO DE REGRESSÃO:** baixo.

**ID:** R3-03 — Curvas, FiO2 e faixas "não vale" do exame anterior na tendência do seguinte

- **STATUS:** CONFIRMADO no código [FIRMWARE]. A sonda viu as marcas atravessarem, mas não inspecionei os valores das séries.
- **SEVERIDADE:** MÉDIO.
- **EVIDÊNCIA:** `calorimeter.c:2509-2536`. Só limpa quando o passo muda.
- **TRECHO:** `if(stepMs != trendStepMs) { ... calorimeterResetTrends(); }` (`:2510-2513`).
- **PRÉ-CONDIÇÕES:** a próxima gravação começa a menos de 60 × intervalo do fim da anterior (10 min a 10 s), com o mesmo intervalo.
- **SEQUÊNCIA DE FALHA:** a série é circular e só avança; nada a zera na fronteira de exame.
- **IMPACTO:** o gráfico do paciente novo começa com a curva e as faixas cinzas do anterior.
- **POR QUE A REVISÃO ANTERIOR:** confirmada.
- **COMO CONFIRMAR:** exigir que `calorimeterTrendData(CAL_TREND_VO2)` esteja todo em `LV_CHART_POINT_NONE`, exceto os pontos do exame novo.
- **CORREÇÃO MÍNIMA:** a do R3-01.
- **RISCO DE REGRESSÃO:** baixo.

**ID:** R3-04 — O painel Info mostra o resumo de outro exame, inclusive de exame apagado, com o nome do paciente atual (NOVO)

- **STATUS:** CONFIRMADO [SIMULADOR].
- **SEVERIDADE:** ALTO.
- **EVIDÊNCIA:**
  - `examDaily.c:18-25` só é zerado por `examFlow.c:180`;
  - o painel lê o resumo em `calorimeter.c:651`, `:658` e `:694`;
  - `infoEvent` não verifica o estado do exame (`:834-842`).
- **TRECHO:**
  ```c
  const examDay_t * d = dailyDayOf(k);                       /* :651, dia de qualquer exame */
  const bool aoVivo = (d == NULL) || (k == 0u && gravando);  /* :658 */
  if(d != NULL) temMed = examDailyMeanREE(d, &med);          /* :694, "Medido" = média do dia */
  ```
- **PRÉ-CONDIÇÕES:** um exame anterior gravou pelo menos 1 amostra; o operador abre o Info em READY do exame seguinte.
- **IMPACTO (sonda):**
  - Paciente B em READY: `'Medido 1.737 kcal/d · Predito 1.738 (100%)'`, `'Amostras válidas 100% · estável 25%'`, enquanto o REE atual era 2.464. O 1.737 é a média do paciente A.
  - Paciente C em READY: `'Medido 2.464 kcal/d (142%)'`, `'estável 38%'`, enquanto o REE atual era 2.085. São números do exame B, que o abortar **tinha acabado de apagar** (`exames 2 -> 1`).
  - No firmware DEMO, a semeadura deixa no resumo o dia do exame "Leito 7 - demo" [INFERÊNCIA, mesmo código].
  - O próprio código diz que esse é o número "que conversa com a prescrição diária" (`:686-690`).
  - Cadeia:
    1. defeito: o resumo diário não tem fronteira de exame;
    2. consequência funcional: um número medido de outro exame aparece sob o nome atual;
    3. medida: nada do que é gravado muda;
    4. segurança: potencial de leitura ou transcrição do número errado, que não avalio;
    5. avaliação formal: pendente.
- **POR QUE A REVISÃO ANTERIOR:** nova descoberta.
- **COMO CONFIRMAR:**
  1. na bateria, gravar e abortar um exame;
  2. levar o exame seguinte até READY;
  3. tocar no botão de Info;
  4. exigir que `calorimeterDailyQuality()` esteja no ramo "ao vivo" (`STR_INFO_VARIATION`). Hoje falha.
- **CORREÇÃO MÍNIMA:** `examDailyReset(0, …)` em `examFlowAbort` (quando gravava) e em `examFlowStartSetup`. É só RAM, sem decisão de formato.
- **RISCO DE REGRESSÃO:** baixo. Os casos `runDailyTests` (`:1253-1348`) chamam o reset direto e não mudam.

**ID:** R3-05 — O cronômetro da tela não é o tempo do exame

- **STATUS:** CONFIRMADO [SIMULADOR].
- **SEVERIDADE:** MÉDIO.
- **EVIDÊNCIA:** `calorimeter.c:2540`, `:2565`, comparados com `:729` (o Info usa `examFlowElapsedSec()`).
- **TRECHO:**
  ```c
  hmbl.monitor.elapsedSec++;                          /* :2540, em qualquer estado */
  uint32_t seg = hmbl.monitor.elapsedSec / 2u;        /* :2565, rótulo do cronômetro */
  ```
- **PRÉ-CONDIÇÕES:** qualquer exame depois da primeira visita à tela de monitoração.
- **SEQUÊNCIA DE FALHA:** o contador anda a cada tique, em qualquer estado, e nada o zera.
- **IMPACTO (sonda):**
  - com 10 s de exame, o cronômetro mostrava `06:55` num exame e `14:54` noutro;
  - depois de abortar continuou em `14:42`;
  - na mesma tela, o Info mostra outra duração.
- **POR QUE A REVISÃO ANTERIOR:** confirmada. O único caso da bateria que olha o cronômetro (`:4213-4267`) escreve o valor à mão e testa só o formato.
- **COMO CONFIRMAR:** no mesmo bloco, começar um exame novo, rodar 20 tiques e exigir `"00:10"`.
- **CORREÇÃO MÍNIMA:** o rótulo passar a usar `examFlowElapsedSec()`. READY mostraria 00:00 e FINISHED a duração final. Depois de "Retomar", mostraria congelada a duração do exame anterior (cosmético).
- **RISCO DE REGRESSÃO:** baixo. O caso `:4213-4267` precisa ser reescrito.

**Casos pedidos**

| Fronteira | O que atravessa |
|---|---|
| A. finaliza → novo exame | Janela (R3-01), séries e faixas (R3-03), marcador fantasma (R3-02), Info (R3-04), cronômetro (R3-05). Não atravessam: energia, marcadores e notas do arquivo, intervalo, falha de armazenamento [SIMULADOR] |
| B. aborta → novo exame | O mesmo, e o resumo que vaza é de um exame que já não existe no disco [SIMULADOR] |
| C. READY → sai pela casa → novo exame | O estado continua READY na tela inicial, com alarmes e plausibilidade valendo (coerente com o cartão "Retomar"). O READY do primeiro paciente entra na janela do segundo [FIRMWARE, lido] |
| D. sair e voltar à tela | Nada é recriado: a tela só nasce no splash (`splash.c:350`) e o tema só vale no próximo arranque. Cada volta soma 500 ms ao exame (R4-02) [SIMULADOR] |
| E. reinício do firmware | A RAM zera. No DEMO, os exames somem; a semeadura deixa o dia "Leito 7 - demo" no Info e o cronômetro contando desde o arranque [FIRMWARE, lido] |

### R-4

**Como é hoje:**
- Quem avança o exame é `examFlowTick(500)`, dentro do `calorimeterTask`, com incremento fixo.
- Depende do LVGL, da troca de tela e do `lv_timer_handler`.
- Depois da primeira visita à tela, não para, porque o timer nunca é pausado.
- Pode andar duas vezes: a cada entrada na tela, e na primeira retomada, que dispara logo em seguida.
- Deixa de andar em qualquer trecho em que ninguém chama `lv_timer_handler`, como callbacks longos ou os `msleep` da bateria em `:2742` e `:2814-2851`. Esse trecho inteiro vira um único tique.

**Pergunta central:** hoje o tempo do exame é o **número de execuções da tarefa × 500 ms**, ou seja, tempo de software. O formato do arquivo promete tempo de parede. Os dois discordam.

**ID:** R4-01 — Relógio por contagem, com o atraso descartado

- **STATUS:** CONFIRMADO [SIMULADOR], com o mesmo `lv_timer.c` do firmware. A magnitude na placa é [INFERÊNCIA].
- **SEVERIDADE:** ALTO.
- **EVIDÊNCIA:** `lv_timer.c:348`; `calorimeter.c:2538`, `:2456`.
- **TRECHO:**
  ```c
  timer->last_run = lv_tick_get();      /* lv_timer.c:348: o atraso some aqui */
  examFlowTick(CAL_TASK_MS);            /* calorimeter.c:2538: sempre 500 */
  ```
- **PRÉ-CONDIÇÕES:** o laço gasta tempo em cada volta, o que sempre acontece.
- **SEQUÊNCIA DE FALHA:** o timer dispara depois de 500 ms mais o atraso até a próxima chamada, conta só 500, e o atraso nunca volta.
- **IMPACTO (sonda, 30 s de parede por linha, período real de cada volta medido):**

  | Período real de cada volta | Tempo de exame / tempo de parede |
  |---|---|
  | 1,8 ms | 100,00 % |
  | 37,3 ms | 98,26 % |
  | 41,3 ms | 93,27 % |
  | 122,4 ms | 81,35 % |
  | cerca de 125 ms (1ª rodada) | 98,27 % |

  - A perda depende de como o período cabe em 500 ms: 4 × 125 = 500 quase não perde; 5 × 122,4 = 612 perde 18 %.
  - Com os "~30 fps" relatados na placa, a perda esperada fica entre 0 e cerca de 6 % [INFERÊNCIA].
  - Cadeia:
    1. o relógio é por iteração;
    2. `t_s` e a duração ficam atrás do relógio de parede, e o intervalo real entre amostras é maior que o do cabeçalho. A virada do dia civil no `examDaily` se desloca (cerca de 43 min por dia a 3 %) [INFERÊNCIA];
    3. medida: a energia acumulada em kcal fica subestimada na mesma proporção; REE e médias não mudam;
    4. segurança: notas e eventos anotados pelo relógio de parede deixam de casar com `t_s`. Não avalio;
    5. avaliação formal: pendente.
- **POR QUE A REVISÃO ANTERIOR:** confirmada (A-2), agora medida.
- **COMO CONFIRMAR:**
  - no simulador, o mesmo laço da sonda;
  - na placa [HARDWARE], ler por SWD o `elapsedMs` de `examFlow.c` (confirmar o nome no `.map`) e o `uwTick`, com 10 min de intervalo.
- **CORREÇÃO MÍNIMA:** usar dt real, de uma fonte monotônica. Isso dá para fazer até dentro do `calorimeterTask` (`lv_tick_elaps`). Levar o relógio para o laço principal, como você decidiu, é mais do que o mínimo. Justifica-se pela testabilidade e por separar o registro da tela, não pelo relógio em si.
- **RISCO DE REGRESSÃO:** médio a alto. Mexe na base de tempo das 44 chamadas de `examFlowTick` e das 34 de `calorimeterTaskForTest` da bateria.

**ID:** R4-02 — Cada entrada na tela soma 500 ms ao exame e pode gravar amostra

- **STATUS:** CONFIRMADO [SIMULADOR] e [COMPILAÇÃO] (`b.w calorimeterTask`).
- **SEVERIDADE:** MÉDIO.
- **EVIDÊNCIA:** `calorimeter.c:2931-2936`. É chamado por `EnterMonitoring`, `CalibrationPassed` e pelo `guiBack` de `calCharts.c:803`.
- **TRECHO:**
  ```c
  lv_timer_resume(calTimer);
  calorimeterTranslateWidgets();
  calorimeterTask(NULL);        /* examFlowTick(500) + energia + janela + cronômetro */
  ```
- **PRÉ-CONDIÇÕES:** gravando; abrir o gráfico ampliado e voltar, ou tocar em "Retomar".
- **SEQUÊNCIA DE FALHA:** cada volta à tela roda uma tarefa inteira fora do timer.
- **IMPACTO (sonda):** 40 idas e voltas ao gráfico, sem nenhum tempo real passar: exame de 350 s para 370 s, amostras de 36 para 38. Tem sinal oposto ao R4-01, então os dois podem se esconder um ao outro.
- **POR QUE A REVISÃO ANTERIOR:** confirmada, agora medida.
- **COMO CONFIRMAR:** 40 vezes (toque em `calorimeterTopChart()` + `guiBack()`) e exigir que `examFlowElapsedSec()` e `examStoreSampleCount()` não mudem.
- **CORREÇÃO MÍNIMA:** a entrada na tela só redesenhar. Com dt real, esse tique passa a valer dt ≈ 0 e o problema some sozinho.
- **RISCO DE REGRESSÃO:** baixo a médio. O primeiro quadro precisa continuar mostrando valores atualizados, que é o motivo da chamada (`:2932-2934`).

**ID:** R4-03 — Energia acumulada em float32 com dt fixo

- **STATUS:** CONFIRMADO. Reproduzi em float32 IEEE no PC com a mesma expressão; para o alvo é [INFERÊNCIA].
- **SEVERIDADE:** BAIXO.
- **EVIDÊNCIA:** `calorimeter.c:2456`.
- **TRECHO:** `energyKcal += hmbl.sensorData.REE * (CAL_TASK_MS / 1000.0f) / 86400.0f;`
- **PRÉ-CONDIÇÕES:** exame longo (dias).
- **SEQUÊNCIA DE FALHA:** a soma em float32 perde precisão conforme o total cresce.
- **IMPACTO:** +0,15 %, −0,83 % e −1,27 % a 1.200 kcal/d (1, 4 e 10 dias); +0,08 %, +0,69 % e −1,34 % a 2.500 kcal/d. Idêntico à revisão anterior. É o menor dos erros de tempo: trocar para double sem trocar o dt não resolve o R4-01.
- **POR QUE A REVISÃO ANTERIOR:** confirmada.
- **COMO CONFIRMAR:** o programa `energia_f32.c`; na bateria, exame sintético longo comparado com REE × horas.
- **CORREÇÃO MÍNIMA:** acumular em double, com dt real.
- **RISCO DE REGRESSÃO:** baixo.

**ID:** R4-04 — `elapsedMs` em uint32 dá a volta com 49,7 dias

- **STATUS:** HIPÓTESE.
- **SEVERIDADE:** BAIXO.
- **EVIDÊNCIA:** `examFlow.c:28`, `:328`, `:335`. O código prevê exames de mais de um mês (`EXAM_DAILY_MAX 31`, com tratamento explícito para "passou de um mês").
- **TRECHO:** `elapsedMs += dtMs; … s.t_s = elapsedMs / 1000u;`
- **PRÉ-CONDIÇÕES:** mais de 49,71 dias de gravação contínua.
- **SEQUÊNCIA DE FALHA:** `elapsedMs` volta a 0, `t_s` volta a 0, e CSV e notas saem fora de ordem.
- **IMPACTO:** registro com tempo que anda para trás.
- **POR QUE A REVISÃO ANTERIOR:** nova. A revisão anterior só tratou a subtração do tique, que está certa.
- **COMO CONFIRMAR:** somar dt acima de 2^32 ms na bateria e conferir que `t_s` só cresce.
- **CORREÇÃO MÍNIMA:** acumulador em uint64 (ou segundos + resto). A duração máxima de exame é **DECISÃO DE PRODUTO**.
- **RISCO DE REGRESSÃO:** baixo.

**A conta, se o tempo for de parede**

Chame de `t_k` a leitura do relógio monotônico (em ms, uint32) na chamada k, e `dt_k = t_k − t_{k−1}` com subtração sem sinal. A soma Σ dt_k é telescópica e dá exatamente `t_n − t_0` se cada dt_k for menor que 2^32. Daí:
- **atraso ou chamada atrasada:** o atraso entra no próprio dt; nada se perde;
- **pausa:** vira um dt grande; a soma continua certa;
- **várias chamadas seguidas:** dt ≈ 0 não muda nada, e isso elimina o R4-02;
- **troca de tela:** não importa;
- **estouro do relógio:** a subtração sem sinal atravessa corretamente; o **acumulador** do exame é que não pode ser uint32 (R4-04);
- **salto de tempo:** `HAL_GetTick` e `QElapsedTimer` não saltam. Nunca usar o RTC ou o epoch para dt. O `s_tickSalto` da bateria se comporta como uma pausa.

Para a amostragem, `s += dt; while (s ≥ I) { … s −= I; }` mantém a cadência média exata. Se dt for maior que o intervalo I (um buraco), o `if` de hoje grava uma amostra e empurra o resto; um `while` gravaria várias com o mesmo dado. O arquivo promete "índice × intervalo = tempo", então o que gravar num buraco é **DECISÃO DE PRODUTO / FORMATO DE DADOS**.

A energia fica `E += REE · dt / 86.400.000` (REE em kcal/dia, dt em ms), somada em double. A janela de 5 min tem de continuar recebendo uma leitura a cada 500 ms de tempo real, com um acumulador próprio; senão, chamado a cada volta, 600 leituras virariam segundos.

**Onde colocar**
- **Firmware:** `examClockService(HAL_GetTick())` no `main.c`, depois de `demoPumpSensors`/`magTick` e antes do `lv_timer_handler` (`:426`).
- **Simulador:** `examClockService(lv_tick_get())` logo antes do `:7346`.
- **O que a função faz:** fica num arquivo de `App/`, calcula dt e chama APIs que já recebem dt: `examFlowTick(dt)` e uma nova `calorimeterModelStep(dt)`, que leva a parte de modelo do `calorimeterTask` (janela, plausibilidade, energia, séries). A tela passa a só desenhar.
- **Bateria (discordo do ESTADO):**
  - as esperas **não** devem chamar a função. A bateria roda dentro de `tick()`, então a função não roda enquanto ela roda, e isso é o que se quer para determinismo;
  - os casos que precisam de tempo avançam o relógio sintético: `examClockService(t += 500)`;
  - por isso o `nowMs` **tem de ser parâmetro**. Se a função lesse o relógio por dentro, a primeira chamada depois de uma espera receberia segundos de dt, e o número de amostras dependeria da máquina.
- **A proposta anterior (`appModelService`)** está certa na conta (`antesMs = agoraMs`). Não trata o acumulador de 49,7 dias, a cadência da janela de 5 min, nem o buraco (que ela mesma resolve com um "bit de motivo novo", o que é formato de dados).

**Testes do R-4, com relógio sintético:**
- (a) 1.200 chamadas de +500 ms devem dar 600 s e 60 amostras;
- (b) passos alternados de 480 e 520 ms devem dar o mesmo;
- (c) 40 × `loadCalorimeterScreen()` não pode mudar nada;
- (d) partindo de `now = 0xFFFFF000`, a conta atravessa o estouro;
- (e) duas chamadas com o mesmo `now` não mudam nada;
- e o laço lento da sonda como teste de integração, com tolerância de 1 %.

### R-8

**Requisito atual.** O código especifica "descartar": `examFlow.h:99` e os comentários de `calorimeter.c:1351-1356`, `:2142-2162`. Não há requisito escrito de confirmação. Em contraste, apagar um exame **salvo** pede confirmação (`examList.c:89-107`), e exame interrompido por queda de energia é recuperado (`examStore.c:25-35`).

**ID:** R8-01 — Um toque apaga a gravação, sem confirmação, e a tela depois não diz nada

- **STATUS:** CONFIRMADO [SIMULADOR] e [COMPILAÇÃO].
- **SEVERIDADE:** ALTO.
- **EVIDÊNCIA:** `calorimeter.c:2011`, `:1365-1371`; `examFlow.c:251`; `examStore.c:223-229`; `lv_indev.c:1528-1531`.
- **TRECHO:**
  ```c
  lv_obj_add_event_cb(bt_avgToggle, abortEvent, LV_EVENT_CLICKED, NULL);  /* :2011 */
  if(examFlowState() == EXAM_RECORDING) examFlowAbort();                  /* :1368 */
  if(be && be->remove) be->remove(curId);                                 /* examStore.c:227 */
  ```
- **PRÉ-CONDIÇÕES:** gravando; um toque, curto ou longo, no botão de 36×30 px.
- **SEQUÊNCIA DE FALHA:** toque → `abortEvent` → `examFlowAbort` → `examStoreAbort` → `remove` → tela inicial.
- **IMPACTO:**
  - Sonda: `exames 2 -> 1, id 2 (48 amostras) legivel=0 arquivo=apagado cartao='Equipamento pronto'`, sem nenhum alarme.
  - O mesmo botão, no mesmo lugar, é a "casa" fora da gravação e o "descartar" durante (`:2163-2170`).
  - Não há disparo duplo: um CLICKED por soltar; o segundo toque cai num botão escondido (sonda).
  - Não há corrida com a gravação: é tudo de um fio só (`LV_OS_NONE`) [INFERÊNCIA].
  - Não há recuperação:
    - no simulador, `QFile::remove`, sem lixeira;
    - no firmware DEMO, apagado da RAM;
    - com `DEMO=0`, nada chega a gravar.
  - Firmware e simulador rodam o mesmo código; muda só o backend.
  - Cadeia:
    1. ação destrutiva sem confirmação e sem desfazer;
    2. perda do exame inteiro, que no modo contínuo pode ser de dias;
    3. nenhuma medida errada, e sim falta de medida;
    4. perda de dado por erro de uso;
    5. avaliação IEC 62366-1 / ISO 14971 pendente.
- **POR QUE A REVISÃO ANTERIOR:** confirmada (N-4). Completada em quatro pontos:
  - o toque longo também apaga;
  - o mesmo lugar tem dois significados;
  - a tela inicial não avisa;
  - é inconsistente com a confirmação do `examList`.
- **COMO CONFIRMAR:** perto de `lvglsimulator.cpp:5266-5275` ("voltar do cadastro não aborta exame em gravação"):
  1. gravar 20 tiques;
  2. guardar `n = examStoreCount()`;
  3. tocar em `calorimeterHomeButton()`;
  4. exigir o comportamento decidido. Hoje a contagem cai 1 e o arquivo some.
- **CORREÇÃO MÍNIMA:** não aplicar. Parei aqui por duas decisões:
  - **DECISÃO DE PRODUTO** (o gesto): painel de confirmação como o do `examList`, segurar o botão, ou separar a casa do descartar;
  - **DECISÃO DE PRODUTO / FORMATO DE DADOS** (retenção): apagar, ou guardar marcado como "interrompido". O "v3" proposto muda o cabeçalho, e `readHeader` recusa versão mais nova (`examStore.c:235`); firmware v2 não leria esses exames.
- **RISCO DE REGRESSÃO:** médio.

**Crítica à proposta anterior de toque longo**
- `LONG_PRESSED` dispara com o dedo encostado, aos 400 ms, que é o padrão da biblioteca (`lv_indev.c:39`, `:1426-1433`). Abortar e navegar ali troca a tela com o dedo na tela, o contrário da lição do próprio projeto de disparar ao soltar.
- Com `PRESS_LOCK`, que vem ligado (`lv_obj.c:586`), e sabendo que esconder o botão não zera o toque (`lv_obj.c:253-277`), o soltar volta ao botão escondido e o LVGL ainda emite CLICKED. Se esse registro for mantido, a ação dispara duas vezes.
- 400 ms não é gesto deliberado.
- Se a escolha for toque longo: armar no `LONG_PRESSED`, com feedback na tela, e agir no soltar.

**ID:** R8-02 — No simulador, atalhos de teclado mexem no exame em curso (NOVO)

- **STATUS:** PROVÁVEL (código lido, não rodei). **Só no simulador.**
- **SEVERIDADE:** BAIXO. Não existe no firmware, mas o pacote 1.0.13 é demonstração para terceiros.
- **EVIDÊNCIA:** `mainwindow.cpp:456-475`; tour em `lvglsimulator.cpp:585-632`.
- **TRECHO:** `if(event->key() >= Qt::Key_F1 && ...) lvgl->showTourScreen(idx);` — não olha o estado do exame.
- **PRÉ-CONDIÇÕES:** gravando no simulador; o operador aperta uma tecla F ou PageUp/PageDown.
- **SEQUÊNCIA DE FALHA / IMPACTO:**
  - F6 e F14 (e a tela 22 por PageUp/PageDown) começam com `examFlowAbort()` (`:236`, `:170`, `:211`) e apagam o exame;
  - F1 leva à tela inicial gravando; tocar "Novo exame" ali chama `StartSetup`, que descarta calado;
  - F4 e F5 levam o estado a SETUP ou CALIBRATING com o arquivo ainda aberto. Nem `Abort` nem `StartSetup` fecham o arquivo fora de RECORDING (`examFlow.c:91`, `:251`), então o `examStoreBegin` seguinte recusa (`examStore.c:95`) até reiniciar. É o predicado K da revisão anterior;
  - F2 e F3 injetam 1.200 tiques, ou seja 10 min de exame e 60 amostras, em milissegundos.
- **POR QUE A REVISÃO ANTERIOR:** nova. A revisão anterior tratou o K como hipotético.
- **COMO CONFIRMAR:** gravando, chamar `showTourScreen` com os índices 0 a 5, 13 e 21, e conferir `examStoreCount()`, o estado, `examStoreIsRecording()` e `examFlowElapsedSec()`.
- **CORREÇÃO MÍNIMA:** recusar os atalhos quando o estado for RECORDING. É código só do simulador.
- **RISCO DE REGRESSÃO:** baixo.

---

## Decisões que ficam com você

1. **R2-01:** em FINISHED, a plausibilidade passa a valer ou os fisiológicos saem?
2. **R2-02:** a FR vale no modo Espontâneo?
3. **R3-01:** o período em READY conta para o "estável" do exame gravado? Isso decide se o reset é na gravação ou no fim da calibração.
4. **R-4:** o que gravar quando dt passa do intervalo (formato de dados), e a duração máxima de um exame.
5. **R8-01:** o gesto de abortar, e a retenção (apagar ou marcar "interrompido" num formato v3, com a compatibilidade de leitura que isso implica).

**Não precisam de decisão sua** (sem mudança de alarme e sem formato): R3-04, R3-05, R4-02, R4-03 e R8-02. R3-02 e R3-03 saem junto com o R3-01 assim que o ponto de reset for decidido.

**Artefatos** (no scratchpad desta sessão, fora do repositório):
- `C:\Users\thiag\AppData\Local\Temp\claude\C--Users-thiag-OneDrive--rea-de-Trabalho-Capnografo\8c4ab81f-3d39-4c4c-9c84-192050e98406\scratchpad\auditoria-fase1\`
  - `sonda_fase1.inc`: o código da sonda
  - `sonda2.log`: registro citado neste relatório
  - `sonda.log`: primeira rodada
  - `bateria.log`: 913 ok
  - `fw-build.log`: compilação do firmware
- `…\scratchpad\energia_f32.c`: a conta do float32

A pasta `D:\auditoria-fase1-20260923` foi apagada.
