# 07 — Gerenciamento de risco de software

| | |
|---|---|
| **Documento** | DOC-SW-07, Contribuição do software para situações perigosas |
| **Cláusula** | IEC 62304 §7.1 a §7.4 (análise, controle, verificação e mudanças), ligado ao arquivo de gerenciamento de risco da ISO 14971 |
| **Base** | código no commit `c556901`; revisões independentes de 23 e 24/09/2026 |
| **Situação** | **entrada** para a análise de risco da empresa, e não a análise em si |

## O que este documento é, e o que não é

Ele lista **como o software pode contribuir** para uma situação perigosa, com a
cadeia causal, o controle que existe e o que está planejado. É o que a IEC 62304
§7.1 pede do processo de software.

⚠️ **Não atribui severidade nem probabilidade.** As colunas estão em branco de
propósito: severidade clínica e probabilidade de ocorrência são decisões da
equipe de gerenciamento de risco da empresa (ISO 14971), com participação
clínica. O que está escrito aqui são os fatos técnicos que ela precisa para
decidir.

**Legenda de situação:**
- 🔴 **aberto**: sem controle no software;
- 🟡 **parcial**: há controle, mas incompleto ou só verificado no simulador;
- 🟢 **controlado**: controle implementado e verificado (com a camada de
  verificação dita);
- ⚪ **decisão**: depende de decisão pendente (DOC-SW-03 §8).

**Leitura geral, que vale para todas as linhas:** o firmware de hoje é um
**demonstrador de interface**. Nenhum número da tela é medida (P-01). Nenhuma
situação abaixo deve ser dada por controlada no produto antes de o firmware ser
verificado na placa com o analisador.

---

## 1. Perigos com contribuição do software

| ID | Falha do software | Item de software | Cadeia até o dano possível | Controle hoje | Controle planejado | Requisito | Sit. | Sev. | Prob. |
|---|---|---|---|---|---|---|---|---|---|
| P-01 | O build padrão (`DEMO=1`) mostra valores **inventados** pelo gerador, sem aviso na tela | `demo_backends.c`, `sensors.c` | um número sintético é lido como medida → prescrição nutricional baseada nele | o relatório e o ESTADO dizem que o firmware é demonstrador | build do produto com `DEMO=0`; aviso "dados de demonstração" na tela enquanto `DEMO=1` (mexe em `demo_backends.*`, protegido) | RS-PLT-07 | 🔴 |  |  |
| P-02 | Travamento em laço infinito com a **última imagem congelada**, números e faixa de alarme incluídos | `main.c`, `stm32u5xx_it.c`, `lv_conf.h`, adaptador NemaGFX | o operador vê valores e alarme que parecem vivos, mas não mudam → atraso em perceber deterioração | nenhum: não há watchdog; o LTDC continua varrendo | R-1: IWDG, um caminho único de falha que reinicia e registra, teto na espera da GPU. **Só com a placa no depurador** | RS-PLT-03 | 🔴 |  |  |
| P-03 | **Não há som** de alarme no firmware (sem backend de áudio) | `audio.c`, `board_shim.c` | alarme que ninguém ouve | alarme visual na barra de status, em qualquer tela | backend de áudio na placa do produto; medir nível e frequência | RS-ALM-01 | 🔴 |  |  |
| P-04 | Nenhum alarme fisiológico em SETUP e CALIBRATING, nem o de FiO2 | `alarms.c` | recalibração com o paciente ligado passa sem vigilância | **decisão escrita** (`alarms.c:248-254`): nessas fases o analisador lê ar ou gás de referência | confirmar com o fornecedor o que o MAG entrega nessas fases | RS-ALM-08 | ⚪ |  |  |
| P-05 | Em FINISHED, o alarme fisiológico vale e o técnico de plausibilidade não (R2-01) | `alarms.c`, `gui/calorimeter.c` | paciente desconectado depois de finalizar dá "VO2 abaixo" (com os limites ligados) em vez de "sinal comprometido" → resposta à causa errada | fisiológicos inibidos em FINISHED (D-1), pelo contexto único do `examFlow` | — | RS-ALM-08, RS-FLX-13 | 🟢 simulador, 25/09 |  |  |
| P-06 | A flag "estável" do exame novo vem da janela de 5 min do exame **anterior** (R3-01) | `gui/calorimeter.c`, `examFlow.c` | o CSV marca como estacionário um trecho que não é → REE de trecho instável orienta a prescrição | janela, curvas e marcas zeram ao começar a gravar (D-3) | — | RS-MED-04, RS-FLX-11 | 🟢 simulador, 25/09 |  |  |
| P-07 | O painel Info mostrava o resumo de **outro exame** com o nome do paciente atual (R3-04) | `examFlow.c`, `examDaily.c`, `gui/calorimeter.c` | transcrição do número errado para o prontuário | resumo e marcadores zerados ao começar cadastro novo e ao abortar gravando | — | RS-FLX-11 | 🟢 simulador, 24/09 |  |  |
| P-08 | O tempo do exame é contagem de tiques de 500 ms, e não tempo real (R4-01) | `gui/calorimeter.c`, `examFlow.c` | `t_s` e energia acumulada subestimados de 0 a 19 % conforme o laço; o dia civil do resumo se desloca | tempo real por `examTimerTick(deltaMs)` no laço principal; amostra única depois de atraso (D-4) | medir no alvo, com o exame e o `uwTick` lidos por SWD | RS-FLX-12 | 🟡 simulador, 06/10; no alvo falta medir |  |  |
| P-09 | Entrar na tela somava 500 ms ao exame e podia gravar amostra (R4-02) | `gui/calorimeter.c` | exame mais longo que o real, com amostra duplicada | a entrada na tela só redesenha | — | RS-FLX-12 | 🟢 simulador, 24/09 |  |  |
| P-10 | Energia acumulada com deriva de arredondamento em float32 (R4-03) | `gui/calorimeter.c` | kcal do exame errado em até −1,3 % em 10 dias | soma em double | — | RS-MED-06 | 🟢 simulador, 24/09 |  |  |
| P-11 | Um toque, curto ou longo, no botão de 36×30 px **apaga** o exame em gravação, sem confirmação (R8-01) | `gui/calorimeter.c`, `examFlow.c`, `examStore.c` | perda de um exame de dias por erro de uso | confirmação modal de dois toques: o primeiro só pergunta, com o exame gravando por trás (R-8, D-5) | guardar o exame abortado como "interrompido", quando houver banco de dados (D-5) | RS-FLX-06 | 🟢 simulador, 07/10 |  |  |
| P-12 | VO2 minúsculo dá RQ infinito; valores negativos passam; CV sem dado sai "0 %" em verde (R-5) | `sensors.c`, `gui/calorimeter.c` | leitura que parece normal onde não há dado | `derive()` só calcula com VO2 ≥ 1 mL/min e VCO2 ≥ 0; a entrada recusa módulo absurdo; CV "sem dado" na tela, no resultado e no CSV (R-5, 08/10); sem RQ, arcos de substrato e RQ da monitoração em `--` e cor neutra, e não "GORD 100 %" nem "0,00" em âmbar (14/10) | decidir, com o contrato do MAG4, se o sinal negativo é recusado na entrada (R-6) | RS-PLT-05, RS-MED-02 | 🟢 simulador, 08/10 e 14/10 |  |  |
| P-13 | Corrupção de memória latente no rasterizador de fontes (R-9) | `gl_true_type.c` | comportamento indefinido, inclusive travamento (P-02) | limite conferido em todos os vetores do rasterizador; o que não cabe não é desenhado, e a recusa é contada (R-9, 08/10); e a cobertura do pixel com teto de 255, que contornos sobrepostos estouravam (R16-30, 17/10) | ler no alvo, por SWD, o contador de recusas e o pico do heap; caso para a guarda de `MemVertex` | RS-PLT-08 | 🟢 simulador, 08/10; no alvo falta ler |  |  |
| P-14 | A calibração da tela **sempre aprova**; "MAG pronto" é só o fim de 40 s; recusas do MAG são descartadas | `gui/testFlow.c`, `mag.c`, `examFlow.c` | exame começa com o analisador não pronto ou recusando, e a tela diz "Coletando" | espera de 40 s obrigatória (`mag.c`) | parser da recepção (R-7), tratar recusas (RS-MAG-06). **Só com o MAG** | RS-FLX-02, RS-MAG-05, RS-MAG-06 | 🔴 |  |  |
| P-15 | A condição do gás (STPD ou ATPS) não está definida no contrato com o MAG | `sensors.c` | VO2 com erro de ~11 a 23 % se ATPS for tratado como STPD (inferência da revisão) | nenhum | decisão D-7; conferência de Haldane (R-6) | RS-MED-10 | ⚪ |  |  |
| P-16 | Os limites de alarme sugeridos não são clínicos (planilha nunca chegou) | `alarms.c`, `appDefaults.c` | alarme que não toca, ou que toca sem parar | de fábrica nascem desligados, exceto o máximo de FR (35 irpm) | decisão D-6 | RS-ALM-05 | ⚪ |  |  |
| P-17 | A FR é julgada no modo Espontâneo, onde não aparece na tela (R2-02) | `alarms.c` | alarme de FR baixa contínuo se o mínimo estiver ligado e o sensor não medir FR | FR só julgada com ventilador (D-2) | — | RS-ALM-13 | 🟢 simulador, 25/09 |  |  |
| P-18 | No firmware de demonstração, ajustes, limites e calibração ficam em RAM | backends de persistência (`demo_backends.c`) | depois de um reinício, o aparelho volta aos padrões de fábrica sem avisar | registro **recusado** acende `LIMITS_LOST`; registro **ausente**, não | backend não volátil (RS-ARM-05/07) | RS-ARM-05, RS-ARM-07 | 🔴 |  |  |
| P-19 | O relógio do kit nunca foi acertado (nasce em 2000) | `app.cpp`, `civilTime.c` | exame datado errado segue para o prontuário | ajuste pela tela existe e grava o RTC; desde 16/10, ano antes de 2026 conta como sem hora: o exame fica sem data, a idade do paciente indisponível, e um alarme técnico baixo pede para acertar (D-15, R16-11) | acertar e manter a data na placa | RS-IHM-09, RS-ALM-15 | 🟡 simulador, 16/10: a regra (D-15); o fio do VBAT do DK2, na bancada |  |  |
| P-20 | Pilha sem guarda; `_sbrk` sem limite; pool do LVGL que acaba cai em laço | linker, `nosys`, pool do LVGL | estouro silencioso ou travamento (P-02) | margem medida: ~598 KiB livres; pool com folga | `MSPLIM`, MPU, limite no `_sbrk` | RS-PLT-08 | 🔴 |  |  |
| P-21 | Drivers antigos `SensorSpo2` e `EtCO2` sobre a mesma UART4 | `Devices/Spo2`, `Devices/EtCO2`, `Drivers/Uart` (apagados em 14/10) | se alguém os ligar: leitura fora do vetor, dois donos da UART | **tirados do build e do repositório em 14/10/2026**: as três pastas, os substitutos do simulador e os dois objetos globais do `app.cpp`; nenhum símbolo deles no ELF (`arm-none-eabi-nm`). O MAG fala só por `mag_uart.c` | — | — (DOC-SW-06 §3) | 🟢 firmware pelo Makefile, 14/10 |  |  |
| P-22 | No simulador, as teclas do tour apagavam o exame em gravação (R8-02) | `Simulador/lvglsimulator.cpp`, só simulador | só no simulador de apresentação | teclas recusadas gravando | — | — | 🟢 simulador, 24/09 |  |  |
| P-23 | O teto de 24 h (D-4) finaliza o exame sozinho, **sem aviso próprio**; o tipo de exame "contínuo" e o resumo diário foram desenhados para vários dias | `examFlow.c`, `gui/calorimeter.c` | o operador não percebe que a gravação parou → horas de monitoração sem registro | aviso próprio na monitoração e na tela inicial: texto "Encerrado: limite de 24 h" em cor de aviso, no lugar de "Teste finalizado" (13/10) | decidir se o exame contínuo recomeça sozinho; avaliar se o aviso deve ser alarme técnico | RS-FLX-14 | 🟡 simulador, 13/10: o aviso está feito; o recomeço segue em aberto |  |  |
| P-24 | `examFlowEnterSetup` e `examFlowEnterCalibration` trocam o estado mesmo com gravação em curso, sem fechá-la | `examFlow.c`, `examStore.c` | a gravação fica aberta no armazenamento e toda gravação seguinte é recusada até reiniciar → exames não registrados | guarda nas duas funções: gravando, não entram (07/10) | — | RS-FLX-15 | 🟢 simulador, 07/10 |  |  |
| P-25 | Em "Pronto", antes de gravar, a monitoração mostra as curvas do exame anterior, inclusive de outro paciente: o histórico só zera ao começar a gravar (D-3) | `gui/calorimeter.c`, `examFlow.c` | curva de outro paciente lida como a do atual, antes da gravação | a história zera ao começar um exame novo e ao abortar a gravação; cadastro e calibração não a alimentam (D-9, 12/10) | — | RS-FLX-11 | 🟢 simulador, 12/10 |  |  |
| P-26 | Sem medida de agora (enlace caído ou quadro recusado do sensor), o último valor aceito era tratado como leitura: a monitoração o mostrava com "Coletando dados" e CV 0 % verde, a energia o somava, e a amostra do quadro recusado saía válida (R16-01, R16-02, revisão de 16/10) | `sensors.c`, `examFlow.c`, `gui/calorimeter.c`, `gui/calCharts.c` | o operador lê números velhos como de agora; o trecho congelado vira os "melhores 5 min" do laudo → prescrição baseada num instante só | sem medida de agora (`sensorsReadingCurrent()`): `--` e "Sem comunicação" na monitoração, janela de 5 min que recomeça, energia e curvas sem o valor velho, amostra suspeita com motivo de sensor (16/10) | conferir no alvo com o MAG: cabo solto e quadro inválido de verdade | RS-MED-05, RS-MED-11 | 🟢 simulador, 16/10 |  |  |
| P-27 | O resultado e o CSV podiam levar o número de outro trecho, de outro paciente ou de nada: o contínuo exportado sem abrir saía com os melhores 5 min; o "% do predito" usava o paciente cadastrado agora; a exportação que falhava no meio dizia "Exportado"; o CSV não tinha data; a média sem amostra válida saía zero (R16-04, R16-06, R16-08, R16-10, R16-12, revisão de 16/10) | `examResults.c`, `gui/calResults.c`, `examStore.c`, `predicted.c` | prescrição baseada no número errado; arquivo cortado ou sem data transcrito como inteiro | janela padrão única pelo tipo do exame; predito do paciente do exame na data dele; exportação que falha devolve falha; "Inicio" e versão no CSV; `--` e campo vazio sem amostra válida (16/10) | conferir no produto com o pendrive de verdade (RS-ARM-08) | RS-MED-07, RS-MED-08, RS-ARM-03, RS-ARM-09 | 🟢 simulador, 16/10 |  |  |
| P-28 | Depois do teto de 24 h (D-4), o exame encerrado sozinho levava ao contexto DONE, e a D-1 calava os alarmes fisiológicos e a plausibilidade com o paciente ligado (R16-03, revisão de 16/10) | `examFlow.c`, `alarms.c`, `gui/calorimeter.c` | paciente ventilado em exame contínuo: na 24ª hora um alarme de FiO2 ativo apaga sozinho, e nenhum outro toca até alguém tocar em "Novo exame" | `examFlowPatientConnected()`: depois do teto os alarmes fisiológicos, a plausibilidade e o cabeçalho continuam até começar outro exame (decisão D-10, 16/10) | — | RS-ALM-08 | 🟢 simulador, 16/10 |  |  |
| P-29 | Gravação de limites, ajustes ou calibração que falhava passava calada, e a tela de limites ainda apagava o aviso de limites perdidos (R16-13, revisão de 16/10) | `alarmStore.c`, `settingsStore.c`, `calStore.c`, `gui/calAlarms.c` | depois de reiniciar voltam o registro recusado ou os valores antigos, sem alarme: o limite ajustado para este paciente some calado | alarme técnico baixo "Ajustes não gravados" até o bloco gravar; o aviso de limites perdidos fica enquanto a gravação falha (D-13, 16/10) | — | RS-ALM-14 | 🟢 simulador, 16/10 |  |  |
| P-30 | Reinício no meio da gravação (energia, travamento, um watchdog no futuro) deixava o exame calado: o aparelho voltava parado, e o arquivo parecia um exame completo (R16-07, revisão de 16/10) | `examStore.c`, `examFlow.c`, `gui/splash.c` | horas de monitoração sem registro, e um laudo de exame cortado lido como inteiro | o exame aberto fica marcado; no arranque a tela inicial avisa, e a lista e o CSV dizem "interrompido" (D-14, 16/10) | memória não volátil no produto (RS-ARM-07); o R-1 torna os reinícios mais prováveis | RS-ARM-10 | 🟢 simulador, 16/10 |  |  |
| P-31 | A tela de resultado dizia "estável" de qualquer trecho com CV abaixo de 10 %, até de três amostras (30 s), e a monitoração exige 5 min e CV ≤ 10 % (R16-09, revisão de 16/10) | `gui/calResults.c` | um REE de meio minuto, tido por estado estacionário, orienta a prescrição | "estável" só com pelo menos 5 min de amostras válidas e CV ≤ 10 %, a regra da monitoração; o trecho mais curto sai "trecho curto" (D-11, 16/10) | — | RS-MED-08 | 🟢 simulador, 16/10 |  |  |
| P-32 | "Retomar" um exame encerrado o levava a "Pronto": apagava o aviso do teto de 24 h e religava alarmes fisiológicos e plausibilidade com a máscara fora (R16-18, revisão de 16/10) | `examFlow.c`, `gui/calHome.c` | alarme falso de ar ambiente depois do exame, que ensina a desconfiar do alarme; e some o aviso de que o exame contínuo parou no teto | a monitoração abre no exame encerrado, e o exame novo é pelo "Novo exame" (D-12, 16/10) | — | RS-FLX-16 | 🟢 simulador, 16/10 |  |  |
| P-33 | Com mais de uma condição de alarme ativa, a faixa mostrava só a mais grave, e nada dizia que havia outras (R16-19, revisão de 16/10) | `app.cpp`, `alarms.c` | o operador resolve a mais grave e não sabe que outra continua de pé | "+N" ao lado da mensagem do mais grave (D-16) | — | RS-ALM-16 | 🟢 simulador, 17/10 |  |  |
| P-34 | "Iniciar gravação" e "Finalizar" são o mesmo botão, sem trava: um toque duplo começava e encerrava o exame na hora, ou, vindo do encerrado, gravava um exame vazio (R16-22, revisão de 16/10) | `gui/calorimeter.c` | o exame que o operador acha que está gravando não está | o toque no primeiro segundo depois de o botão trocar de função é ignorado (D-17) | — | RS-FLX-17 | 🟢 simulador, 17/10 |  |  |
| P-35 | As equações de predito eram aplicadas a criança, e cadastro absurdo dentro das faixas (1 kg, 33 cm) dava "800000 %" (R16-26, revisão de 16/10) | `predicted.c`, `gui/calorimeter.c`, `gui/calResults.c` | "% do predito" sem sentido ao lado de um número que orienta prescrição | predito só de adulto, nas seis equações; percentual acima de 999 % sai "--" (D-18) | — | RS-MED-07 | 🟢 simulador, 17/10 |  |  |
| P-36 | Os arcos GORD/CARB eram a fração do O2, lida como fração da energia: até uns 2 pontos de diferença (R16-27, revisão de 16/10) | `gui/calorimeter.c` | composição de substratos de 49 % onde a energia diz 51 % | fração da energia pelos equivalentes de Lusk (D-19) | — | RS-IHM-03 | 🟢 simulador, 17/10 |  |  |
| P-37 | O CSV levava o nome do paciente cru e as notas sem tratar aspas nem começo de fórmula: um ";" no nome partia a linha, e a planilha executava como fórmula a célula que começa com "=", "+", "-" ou "@" (R16-25, revisão de 16/10) | `examStore.c` | o laudo exportado sai com colunas deslocadas, ou abre executando uma fórmula que veio do teclado | `csvTexto()` na exportação (R16-25) | — | RS-ARM-03 | 🟢 simulador, 17/10 |  |  |
| P-38 | O que vinha do disco entrava sem conferência: nome e nascimento do cabeçalho sem terminador garantido, sexo de qualquer valor, e amostra com NaN ou infinito, que ia para a média e para a curva (R16-28, revisão de 16/10) | `examStore.c`, `examResults.c` | um setor estragado vira média NaN no laudo, ou a tela varre memória atrás do nome | terminador forçado, sexo conferido, e amostra que não é medida como suspeita (R16-28) | — | RS-ARM-01 | 🟢 simulador, 17/10 |  |  |

---

## 2. Controles de risco já implementados e verificados

Estes são controles que existem no código, com a verificação que os cobre. A
camada é o simulador, salvo dito o contrário.

| Controle | Perigo que reduz | Onde | Requisito | Verificação |
|---|---|---|---|---|
| Leitura não finita recusada na entrada, com guarda contra `-ffast-math` | NaN que cala alarme (a comparação com NaN é sempre falsa) | `sensors.c`, `calibration.c` | RS-MED-02 | "REV-35"; controle negativo registrado em 06/09 |
| Falha de gravação vira alarme técnico e fica até a gravação seguinte | exame que parece gravando e não grava | `examFlow.c` | RS-ALM-10 | "falha de armazenamento: os tres retornos que ninguem lia" |
| Encerramento só concluído se o cabeçalho foi reescrito | arquivo com contagem zero, ilegível | `examStore.c` | RS-ALM-10 | "falha de armazenamento: os tres retornos que ninguem lia" |
| Pausa de som limitada a 120 s; prioridade maior rearma | silenciar vira desligar | `alarms.c` | RS-ALM-03 | "alarmes (FW03)" |
| Volume de alarme sem zero | desligar o alarme pela configuração | `gui/calSettings.c`, `audio.c` | RS-ALM-06 | "alarmes (FW03)" ("volume zero ainda emite pulso") |
| Limites mínimo e máximo travados para não se cruzarem | alarme que nunca para, e o operador o desliga | `gui/calAlarms.c:193-201` | RS-ALM-04 | runAuditoriaTests ("RS-ALM-04: …", pelo botão de passo, com controle negativo) |
| Plausibilidade só com exame ao vivo | alarme técnico falso na tela inicial, que ensina a ignorar alarme | `gui/calorimeter.c` | RS-MED-03 | "sem exame, o sensor le o AR" |
| A tela de calibração do aparelho dura mais que os 40 s do MAG (6 × 6.667 ms). O `mag.c` recusa iniciar antes, **mas o exame não bloqueia pela recusa** (`examFlowStartRecording`, `examFlow.c:208-212`); a barreira é só a duração da tela | exame com o analisador aquecendo (P-14) | `gui/testFlow.c:930-940`, `mag.c` | RS-MAG-03, RS-FLX-02 | runMagTests ("a tela de calibracao DO APARELHO nao termina antes do MAG") |
| Transporte que falha não congela a máquina do MAG | aparelho preso sem exame possível | `mag.c` | RS-MAG-04 | runMagTests |
| Formato do arquivo versionado com travas de layout | exames gravados ilegíveis depois de uma mudança | `examStore.h` | RS-ARM-01 | "exame gravado no formato ANTIGO continua legivel" |
| Resumo do exame anterior esquecido ao começar outro | número de outro paciente no Info | `examFlow.c` | RS-FLX-11 | runDailyTests (R3-04), controle negativo em 24/09 |
| Entrada na tela não anda o exame | tempo e amostras a mais | `gui/calorimeter.c` | RS-FLX-12 | runFase1Tests (R4-02), controle negativo em 24/09 |
| Energia em double | deriva do total | `gui/calorimeter.c` | RS-MED-06 | runFase1Tests (R4-03), controle negativo em 24/09 |
| Alvo de toque ≥ 44 px, todo tocável alcançável | toque que não chega ao botão | todas as telas | RS-IHM-06 | "todo clicavel de todas as telas recebe o proprio toque" (34 telas; as modais ficam fora) |
| Sem medida de agora, o último valor aceito não passa por leitura | número velho lido como de agora; o trecho congelado no laudo (P-26) | `sensors.c`, `examFlow.c`, `gui/calorimeter.c`, `gui/calCharts.c` | RS-MED-05, RS-MED-11 | runSemMedidaTests ("R16-01: …", "R16-02: …"), controle negativo em 16/10 |
| O laudo e o CSV saem do exame certo, do trecho certo e de alguma amostra | número de outro trecho, de outro paciente ou de nada (P-27) | `examResults.c`, `gui/calResults.c`, `examStore.c`, `predicted.c` | RS-MED-07, RS-MED-08, RS-ARM-03, RS-ARM-09 | runLaudoTests ("R16-04: …" a "R16-12: …"), controle negativo em 16/10 |
| Depois do teto de 24 h o paciente segue ligado para os alarmes | alarme que se cala com o paciente ventilado (P-28) | `examFlow.c`, `alarms.c`, `gui/calorimeter.c` | RS-ALM-08 | runD10Tests ("D-10: …"), controle negativo em 16/10 |
| Falha ao gravar ajustes vira alarme até o bloco gravar | limite ajustado que some calado no reinício (P-29) | `alarms.c`, `alarmStore.c`, `settingsStore.c`, `calStore.c`, `gui/calAlarms.c` | RS-ALM-14 | runGravacaoConfigTests ("D-13: …", "R16-13: …"), controle negativo em 16/10 |
| Exame interrompido por reinício fica marcado e avisado | gravação parada calada; exame cortado lido como inteiro (P-30) | `examStore.c`, `examFlow.c`, `gui/splash.c`, `gui/calHome.c`, `gui/examList.c` | RS-ARM-10 | runInterrompidoTests ("R16-07: …", "D-14: …"), controle negativo em 16/10 |
| Relógio antes de 2026 é relógio sem hora | exame datado de 2000; predito com a idade errada (P-19) | `app.cpp`, `alarms.c`, `predicted.c`, `gui/examList.c`, `gui/calResults.c`, `gui/general.c` | RS-ALM-15 | runRelogioSemHoraTests ("R16-11: …", "D-15: …"), controle negativo em 16/10 |
| "Estável" no resultado só com 5 min e CV ≤ 10 % | REE de trecho curto tido por estado estacionário (P-31) | `gui/calResults.c`, `app.h` | RS-MED-08 | runEstavelResultadoTests ("D-11: …", "R16-09: …"), controle negativo em 16/10 |
| "Retomar" não tira o exame do encerrado | alarme falso de ar; aviso do teto apagado (P-32) | `examFlow.c` | RS-FLX-16 | runRetomarEncerradoTests ("R16-18: …", "D-12: …"), controle negativo em 16/10 |
| "+N" ao lado do alarme mais grave | outra condição de pé sem ninguém saber (P-33) | `app.cpp` | RS-ALM-16 | runAlarmeContagemTests ("R16-19: …", "D-16: …"), controle negativo em 17/10 |
| Trava de 1 s no botão de gravar | exame encerrado ou vazio por toque duplo (P-34) | `gui/calorimeter.c` | RS-FLX-17 | runToqueDuploTests ("R16-22: …", "D-17: …"), controle negativo em 17/10 |
| Predito só de adulto, percentual com teto | "% do predito" sem sentido (P-35) | `predicted.c` | RS-MED-07 | runPreditoAdultoTests ("R16-26: …", "D-18: …"), controle negativo em 17/10 |
| Arcos de substrato na fração da energia | composição de substratos deslocada (P-36) | `gui/calorimeter.c` | RS-IHM-03 | runSubstratosEnergiaTests ("R16-27: …", "D-19: …"), controle negativo em 17/10 |
| CSV sem fórmula nem coluna partida | laudo com colunas deslocadas ou fórmula executada (P-37) | `examStore.c` | RS-ARM-03 | runBaixosTecnicosATests ("R16-25: …"), controle negativo em 17/10 |
| O que vem do disco é conferido | média NaN ou leitura atrás do nome (P-38) | `examStore.c`, `examResults.c` | RS-ARM-01 | runBaixosTecnicosBTests ("R16-28: …"), controle negativo em 17/10 |

---

## 3. Mudanças com efeito sobre risco (§7.4)

**O registro abaixo vale a partir de 25/09/2026.** Até lá, as mudanças que
mexiam em alarme, cálculo ou dado gravado eram registradas no
`ESTADO_DO_PROJETO.md` e no `RELATORIO_SW_FW.md` §5, com causa e verificação,
mas **sem avaliação de risco formal antes de liberar**. A auditoria da
documentação de 25/09 apontou isso (DOC-09). A seção 3.2 reconstitui, a partir
desses registros, as mudanças anteriores que têm efeito sobre risco. **Todas
pedem avaliação formal.**

### 3.1 Registro vigente

| Data | Mudança | Efeito sobre risco | Avaliação formal |
|---|---|---|---|
| 24/09 | R3-04, R3-05, R4-02, R4-03 e R8-02 (commit `c556901`) | reduzem P-07, P-08 (parte), P-09, P-10 e P-22; **não mudam alarme nem formato de arquivo** | pendente; verificadas tecnicamente (bateria e controles negativos) |
| 25/09 | R-2 e R-3 com as decisões D-1, D-2 e D-3: contexto único de exame; **alarmes fisiológicos inibidos em FINISHED**; **FR não julgada no Espontâneo**; o simulador só entrega paciente com o exame ao vivo; a história da monitoração zera ao começar a gravar | **muda alarme** (tira alarmes que só davam falso alarme) e **muda a flag "estável" gravada** (os primeiros 5 min de cada gravação saem "não estável"); reduz P-05, P-06 e P-17 | decisões clínicas do RT de 25/09; avaliação formal pendente |
| 06/10 | R-4 com a decisão D-4: o tempo do exame passa a ser o tempo real (`examTimerTick`); depois de um atraso, uma amostra só; **teto de 24 h com encerramento automático** | **muda o `t_s` e a energia gravados** (deixam de ser subestimados); muda a cadência depois de atraso; **cria o P-23** (encerramento sem aviso próprio); reduz P-08 | decisão do RT de 25/09; avaliação formal pendente. No alvo falta medir |
| 07/10 | R-8 com a decisão D-5: abortar passa a pedir confirmação de dois toques. Guarda do P-24 em `examFlowEnterSetup` e `examFlowEnterCalibration` | **muda um gesto de uso**: um toque a mais para descartar, nenhum para manter. Reduz P-11 e P-24. A pergunta não pausa o exame, e fecha sozinha se ele acaba: não se identificou perigo novo | D-5 decidida pelo RT em 25/09; a guarda do P-24 foi escolha delegada pelo RT em 07/10. Avaliação formal de usabilidade (IEC 62366-1) pendente |
| 08/10 | Fase 2: R-5 (proteções numéricas e o CV "sem dado") e R-9 (limites dos vetores do rasterizador de fontes) | **muda o que a tela e o CSV mostram quando não há dado**: `--` e campo vazio no lugar de "0 %" e "0,0"; sem consumo medido, RQ e REE valem zero; um glifo que não cabe sai em branco em vez de escrever fora do vetor. Reduz P-12 e P-13 | execução da Fase 2, autorizada pelo RT em 08/10. A recusa do sinal negativo na entrada ficou para o contrato do MAG4. Avaliação formal pendente |
| 12/10 | P-25 com a decisão D-9: a história da monitoração zera ao começar um exame novo e ao abortar a gravação; o cadastro e a calibração deixam de alimentá-la | **muda o que a tela de "Pronto" mostra antes de gravar**: os gráficos começam vazios e se enchem só com o paciente novo, em vez de trazer as curvas do exame anterior e um trecho no piso. Ao abortar a gravação as curvas do exame descartado somem. Nada muda no que é gravado. Reduz P-25 | decisão do RT em 12/10 |
| 13/10 | Grupo 5, primeira leva: aviso do encerramento pelo teto de 24 h (P-23); a restauração do arranque virou função própria (`SplashRestoreSaved`), sem mudar o que faz | **muda o texto e a cor do estado** quando o exame é encerrado pelo teto, na monitoração e na tela inicial. Não é alarme e não tem som. Reduz P-23, sem fechá-lo | pedido do RT em 13/10 ("faz o grupo 5"). O recomeço do exame contínuo continua decisão clínica |
| 14/10 | Grupo 5, segunda leva (commits `bc53901` e `63905db`): os drivers antigos de SpO2 e EtCO2 saem do build e do repositório; a tela de Licenças cita `String`, `BQ24295` e `BQ27441` | **não muda comportamento**: os drivers eram inertes (nenhuma das duas UARTs é inicializada) e nenhum símbolo deles sobra no ELF; reduz P-21 (o de SpO2 estava preso à UART4 do MAG). A tela de Licenças é obrigação legal, sem efeito sobre risco | pedido do RT em 13/10; apagar os arquivos aprovado pelo RT em 14/10. Avaliação formal pendente |
| 14/10 | Grupo 5, terceira leva (`cb28e87`): sem RQ medido, os arcos de substrato e o RQ da monitoração mostram `--` em cor neutra; caso para a guarda de `MemVertex` | **muda o que a tela mostra sem dado**: no lugar de "GORD 100 %", "CARB 0 %" e RQ "0,00" em âmbar (a cor de achado clínico), `--`; RQ medido fora de 0,70-1,00 continua em âmbar. Reduz P-12. Não muda o CSV nem o resultado | delegado pelo RT em 14/10 ("pode seguir"). Avaliação formal pendente |
| 14/10 | Grupo 5, quarta e quinta levas (`91e7e38`, `8cec9c6`): `-Wextra` no Makefile; casos do alvo de toque nas telas modais; auditoria de temas A-07 (contorno de edição deixa de ser o vermelho de alarme), A-09, A-10, A-11 e A-13 | `-Wextra` e os casos não mudam o binário de comportamento. O A-07 muda a cor do contorno de foco em edição por teclado ou encoder, que o toque não usa; as 41 capturas comparadas pixel a pixel não mudaram por ele. O A-10 só age com `.bss` corrompido. **Sem efeito sobre alarme, cálculo ou dado gravado** | delegado pelo RT em 14/10. Avaliação formal pendente |
| 14/10 | "1 exames" no singular (`7a4be4a`) | muda um texto da busca de paciente e do cartão "Exames"; **sem efeito sobre risco** | achado na verificação refeita de 14/10. Avaliação formal pendente |
| 16/10 | R16-01 e R16-02 (revisão de 16/10): sem medida de agora, o último valor aceito não passa por leitura | **muda o que a monitoração mostra sem enlace** (`--` e "Sem comunicação" no lugar dos últimos números e de "Coletando dados") **e o que se grava com o quadro recusado** (amostra suspeita, com os motivos "sensor" e "valor implausivel", fora das médias e dos melhores 5 min); a energia deixa de somar sem medida. Reduz P-26 | pedido do Thiago em 16/10 ("faz 1, 2 e 3"). Avaliação formal pendente |
| 16/10 | R16-04, R16-06, R16-08, R16-10 e R16-12 (revisão de 16/10): o que vai para o laudo e para o CSV | **muda o CSV**: o contínuo exportado sem abrir sai com o exame inteiro; entram "Inicio" e "Exportado pela versao"; sem amostra válida as médias saem vazias. **Muda o resultado**: o "% do predito" é o do paciente do exame, a tela diz de quem e de quando é o exame, e "Nenhum trecho válido" no lugar de "Exame curto demais" quando é o caso. A exportação que falha no meio passa a dizer que falhou. Reduz P-27 | pedido do Thiago em 16/10 ("faz 1, 2 e 3"). Avaliação formal pendente |
| 16/10 | R16-03 com a decisão D-10: depois do teto de 24 h o paciente segue ligado | **muda o alarme**: depois do teto os fisiológicos, a plausibilidade e o "Sem comunicação" do cabeçalho continuam valendo, até o operador começar outro exame; o simulador segue entregando o paciente. O encerramento pelo operador continua inibindo (D-1). Reduz P-28 | decisão do RT em 16/10 ("depois do teto os alarmes do paciente continuam ligados"). Avaliação formal pendente |
| 16/10 | R16-13 (D-13), R16-15 e R16-07 (D-14) | **muda o alarme**: condição técnica nova de prioridade baixa, "Ajustes não gravados", e o aviso de limites perdidos não se apaga mais com a gravação falhando. **Muda o arranque e o arquivo**: o exame que o reinício interrompeu fica marcado (bit alto de `formatVersion`, sem mudar o layout), a tela inicial avisa e a lista e o CSV dizem "interrompido". O espelho dos gráficos deixa de reler o arquivo fora da tela. Reduz P-29 e P-30 | decisões do RT em 16/10. Avaliação formal pendente |
| 16/10 | R16-11 (D-15), R16-09 (D-11) e R16-18 (D-12) | **muda o alarme**: condição técnica nova de prioridade baixa, "Relógio sem hora", com o relógio antes de 2026 ou sem domínio de backup; "Retomar" não religa mais os fisiológicos nem a plausibilidade num exame encerrado pelo operador. **Muda o que se grava e se mostra**: exame começado sem hora fica sem data, e a idade do paciente fica indisponível. **Muda o que a tela diz do cálculo**: "estável" no resultado só com 5 min de amostras válidas e CV ≤ 10 %. Reduz P-19, P-31 e P-32 | decisões do RT em 16/10. Avaliação formal pendente |
| 17/10 | R16-19 (D-16), R16-22 (D-17), R16-26 (D-18) e R16-27 (D-19) | **muda o alarme**: a faixa mostra "+N" com mais de uma condição ativa, e a mensagem longa perde o fim para a contagem caber. **Muda o cálculo mostrado**: os arcos de substrato passam à fração da energia (até 2 pontos), e o predito deixa de existir para menor de 18 anos e de passar de 999 %. **Muda o toque**: o botão de gravar ignora o primeiro segundo depois de trocar de função. Reduz P-33 a P-36 | decisões do RT em 16/10. Avaliação formal pendente |
| 17/10 | R16-20, R16-21, R16-23, R16-24 e R16-25 | **Muda o que se mostra e se grava**: a cor do RQ pelo número mostrado; os tempos da janela, na tela e no CSV, pelos instantes gravados; duas notas da mesma amostra juntas; os gráficos de um exame salvo com o intervalo dele; o CSV sem fórmula nem coluna partida. **Muda o teto de 24 h**: com o armazenamento falhando, o fechamento é tentado uma vez por segundo. Reduz P-37 | baixos da revisão de 16/10, sem decisão clínica. Avaliação formal pendente |
| 17/10 | R16-28, R16-29, R16-30 e R16-36 | **Muda o que se lê do disco**: cabeçalho e amostras conferidos, arquivo vazio removido. **Muda o desenho de texto**: a cobertura do pixel com teto. **Muda o cadastro**: 31/02 recusado. A exportação que falha devolve o exame da tela. Reduz P-13 e P-38 | baixos da revisão de 16/10, sem decisão clínica. Avaliação formal pendente |

### 3.2 Reconstituído dos registros (antes de 25/09)

Os números são os do `RELATORIO_SW_FW.md` §5. Os de 1 a 34 são anteriores à 1ª
emissão (09/08/2026); os de 35 em diante são de 10/08 em diante, com a data de
cada um no `ESTADO_DO_PROJETO.md`.

| Quando | Mudança | Efeito sobre risco |
|---|---|---|
| até 09/08 | #7: limiares do capnógrafo tirados das variáveis de calorimetria | alarme que dispararia com qualquer paciente |
| até 09/08 | #8: mínimo e máximo travados para não se cruzarem | alarme permanente que leva a desligar |
| até 09/08 | #12: estado estacionário passa a exigir a janela cheia | CSV declarava estável no segundo zero |
| até 09/08 | #13: data e antropometria validadas no cadastro | dado inválido gravado no exame |
| até 09/08 | #16 a #19: toda falha de gravação e de encerramento é reportada; encerramento só conclui se o cabeçalho foi reescrito | exame perdido ou ilegível sem aviso |
| até 09/08 | #22: faixa de alarme passa pela tabela de tradução | mensagem de alarme em outro idioma |
| até 09/08 | #30, #34: resultado pela média do intervalo escolhido, e exportado | valor instantâneo orientando a prescrição |
| a partir de 10/08 | #35: data do exame pelo relógio de verdade | exame datado de 2106 |
| a partir de 10/08 | #36, #44: intervalo de amostra e intervalo de média chegam a quem os usa | exame gravado e média calculados com o valor errado |
| a partir de 10/08 | #40: limites de alarme persistem; registro recusado acende alarme técnico | limite perdido sem aviso |
| a partir de 10/08 | #41: alarme fisiológico só com paciente medido | alarme falso em repouso e na calibração |
| a partir de 10/08 | #43: cartão da tela inicial não afirma aptidão com alarme técnico ativo | "Equipamento pronto" sob alarme |
| a partir de 10/08 | #55, #64, #65: notas no CSV certas; exame interrompido legível; notas gravadas na hora | dado de exame errado ou perdido |
| a partir de 10/08 | #66: alarme de calibração vencida levantado | ⚠️ a revisão de 23/09 viu que ele **não dispara** no firmware (RS-ALM-12) |
| a partir de 10/08 | #68: amostra com sinal comprometido fora da média | média que vira prescrição puxada por trecho inválido |
| 06/09 | leitura não finita barrada na entrada (`sensors.c`) | NaN que calava todos os alarmes fisiológicos |
| 22/09 | "sinal implausível" só com exame ao vivo (READY, RECORDING); sem exame, nada entra no histórico | tira alarme técnico falso da tela inicial; cria a divergência em FINISHED (P-05). **Entrou no pacote 1.0.13, liberado no mesmo dia** |

## 4. Pendências para a equipe de risco

1. Atribuir severidade e probabilidade às linhas da seção 1.
2. Confirmar ou mudar as prioridades das condições técnicas (DOC-SW-05 §3). A
   de falha de armazenamento foi posta em média com a nota "a atribuição
   definitiva pertence à análise de risco".
3. Avaliar formalmente as mudanças da seção 3 (as reconstituídas e as de 24/09).
4. Decidir D-1 a D-8 (DOC-SW-03 §8).
5. Definir a classe de segurança do software (DOC-SW-02), que depende desta
   análise.
