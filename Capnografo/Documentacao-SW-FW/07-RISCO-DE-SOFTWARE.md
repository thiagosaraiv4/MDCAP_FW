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

| ID | Falha do software | Cadeia até o dano possível | Controle hoje | Controle planejado | Sit. | Sev. | Prob. |
|---|---|---|---|---|---|---|---|
| P-01 | O build padrão (`DEMO=1`) mostra valores **inventados** pelo gerador, sem aviso na tela | um número sintético é lido como medida → prescrição nutricional baseada nele | o relatório e o ESTADO dizem que o firmware é demonstrador | build do produto com `DEMO=0`; aviso "dados de demonstração" na tela enquanto `DEMO=1` (mexe em `demo_backends.*`, protegido) | 🔴 | | |
| P-02 | Travamento em laço infinito com a **última imagem congelada**, números e faixa de alarme incluídos | o operador vê valores e alarme que parecem vivos, mas não mudam → atraso em perceber deterioração | nenhum: não há watchdog; o LTDC continua varrendo | R-1: IWDG, um caminho único de falha que reinicia e registra, teto na espera da GPU. **Só com a placa no depurador** | 🔴 | | |
| P-03 | **Não há som** de alarme no firmware (sem backend de áudio) | alarme que ninguém ouve | alarme visual na barra de status, em qualquer tela | backend de áudio na placa do produto; medir nível e frequência | 🔴 | | |
| P-04 | Nenhum alarme fisiológico em SETUP e CALIBRATING, nem o de FiO2 | recalibração com o paciente ligado passa sem vigilância | **decisão escrita** (`alarms.c:248-254`): nessas fases o analisador lê ar ou gás de referência | confirmar com o fornecedor o que o MAG entrega nessas fases | ⚪ | | |
| P-05 | Em FINISHED, o alarme fisiológico vale e o técnico de plausibilidade não (R2-01) | paciente desconectado depois de finalizar dá "VO2 abaixo" (com os limites ligados) em vez de "sinal comprometido" → resposta à causa errada | com os limites de fábrica, o efeito é silêncio | decisão D-1 | ⚪ | | |
| P-06 | A flag "estável" do exame novo vem da janela de 5 min do exame **anterior** (R3-01) | o CSV marca como estacionário um trecho que não é → REE de trecho instável orienta a prescrição | a tela de resultado não usa a flag | decisão D-3, depois `calorimeterRestartHistory` na fronteira escolhida | ⚪ | | |
| P-07 | O painel Info mostrava o resumo de **outro exame** com o nome do paciente atual (R3-04) | transcrição do número errado para o prontuário | resumo e marcadores zerados ao começar cadastro novo e ao abortar gravando | — | 🟢 simulador, 24/09 | | |
| P-08 | O tempo do exame é contagem de tiques de 500 ms, e não tempo real (R4-01) | `t_s` e energia acumulada subestimados de 0 a 19 % conforme o laço; o dia civil do resumo se desloca | nenhum | relógio em tempo real no laço principal, por função compartilhada (R-4), decisão D-4 | ⚪ | | |
| P-09 | Entrar na tela somava 500 ms ao exame e podia gravar amostra (R4-02) | exame mais longo que o real, com amostra duplicada | a entrada na tela só redesenha | — | 🟢 simulador, 24/09 | | |
| P-10 | Energia acumulada com deriva de arredondamento em float32 (R4-03) | kcal do exame errado em até −1,3 % em 10 dias | soma em double | — | 🟢 simulador, 24/09 | | |
| P-11 | Um toque, curto ou longo, no botão de 36×30 px **apaga** o exame em gravação, sem confirmação (R8-01) | perda de um exame de dias por erro de uso | nenhum | decisão D-5 (gesto e retenção) | ⚪ | | |
| P-12 | VO2 minúsculo dá RQ infinito; valores negativos passam; CV sem dado sai "0 %" em verde (R-5) | leitura que parece normal onde não há dado | NaN e infinito barrados na entrada (`sensors.c`) | R-5, Fase 2 | 🟡 | | |
| P-13 | Corrupção de memória latente no rasterizador de fontes (R-9) | comportamento indefinido, inclusive travamento (P-02) | só com mais de 64 arestas ativas num glifo | R-9, Fase 2 | 🔴 | | |
| P-14 | A calibração da tela **sempre aprova**; "MAG pronto" é só o fim de 40 s; recusas do MAG são descartadas | exame começa com o analisador não pronto ou recusando, e a tela diz "Coletando" | espera de 40 s obrigatória (`mag.c`) | parser da recepção (R-7), tratar recusas (RS-MAG-06). **Só com o MAG** | 🔴 | | |
| P-15 | A condição do gás (STPD ou ATPS) não está definida no contrato com o MAG | VO2 com erro de ~11 a 23 % se ATPS for tratado como STPD (inferência da revisão) | nenhum | decisão D-7; conferência de Haldane (R-6) | ⚪ | | |
| P-16 | Os limites de alarme sugeridos não são clínicos (planilha nunca chegou) | alarme que não toca, ou que toca sem parar | de fábrica nascem desligados, exceto o máximo de FR (35 irpm) | decisão D-6 | ⚪ | | |
| P-17 | A FR é julgada no modo Espontâneo, onde não aparece na tela (R2-02) | alarme de FR baixa contínuo se o mínimo estiver ligado e o sensor não medir FR | de fábrica o mínimo de FR vem desligado | decisão D-2 | ⚪ | | |
| P-18 | No firmware de demonstração, ajustes, limites e calibração ficam em RAM | depois de um reinício, o aparelho volta aos padrões de fábrica sem avisar | registro **recusado** acende `LIMITS_LOST`; registro **ausente**, não | backend não volátil (RS-ARM-05/07) | 🔴 | | |
| P-19 | O relógio do kit nunca foi acertado (nasce em 2000) | exame datado errado segue para o prontuário | ajuste pela tela existe e grava o RTC | acertar e manter a data na placa | 🟡 | | |
| P-20 | Pilha sem guarda; `_sbrk` sem limite; pool do LVGL que acaba cai em laço | estouro silencioso ou travamento (P-02) | margem medida: ~598 KiB livres; pool com folga | `MSPLIM`, MPU, limite no `_sbrk` | 🔴 | | |
| P-21 | Drivers antigos `SensorSpo2` e `EtCO2` sobre a mesma UART4 | se alguém os ligar: leitura fora do vetor, dois donos da UART | hoje inertes (a HAL recusa) | tirá-los do build | 🟡 | | |
| P-22 | No simulador, as teclas do tour apagavam o exame em gravação (R8-02) | só no simulador de apresentação | teclas recusadas gravando | — | 🟢 simulador, 24/09 | | |

---

## 2. Controles de risco já implementados e verificados

Estes são controles que existem no código, com a verificação que os cobre. A
camada é o simulador, salvo dito o contrário.

| Controle | Perigo que reduz | Onde | Verificação |
|---|---|---|---|
| Leitura não finita recusada na entrada, com guarda contra `-ffast-math` | NaN que cala alarme (a comparação com NaN é sempre falsa) | `sensors.c`, `calibration.c` | "REV-35"; controle negativo registrado em 06/09 |
| Falha de gravação vira alarme técnico e fica até a gravação seguinte | exame que parece gravando e não grava | `examFlow.c` | "falha de armazenamento: os tres retornos que ninguem lia" |
| Encerramento só concluído se o cabeçalho foi reescrito | arquivo com contagem zero, ilegível | `examStore.c` | "falha de armazenamento: os tres retornos que ninguem lia" |
| Pausa de som limitada a 120 s; prioridade maior rearma | silenciar vira desligar | `alarms.c` | "alarmes (FW03)" |
| Volume de alarme sem zero | desligar o alarme pela configuração | `gui/calSettings.c` | "os tres destinos da tela de ajustes" |
| Limites mínimo e máximo travados para não se cruzarem | alarme que nunca para, e o operador o desliga | `gui/calAlarms.c` | "limites de alarme (FW03)" |
| Plausibilidade só com exame ao vivo | alarme técnico falso na tela inicial, que ensina a ignorar alarme | `gui/calorimeter.c` | "sem exame, o sensor le o AR" |
| Espera de 40 s de autocalibração obrigatória | exame com o analisador aquecendo | `mag.c` | runMagTests |
| Transporte que falha não congela a máquina do MAG | aparelho preso sem exame possível | `mag.c` | runMagTests |
| Formato do arquivo versionado com travas de layout | exames gravados ilegíveis depois de uma mudança | `examStore.h` | "exame gravado no formato ANTIGO continua legivel" |
| Resumo do exame anterior esquecido ao começar outro | número de outro paciente no Info | `examFlow.c` | runDailyTests (R3-04), controle negativo em 24/09 |
| Entrada na tela não anda o exame | tempo e amostras a mais | `gui/calorimeter.c` | runFase1Tests (R4-02), controle negativo em 24/09 |
| Energia em double | deriva do total | `gui/calorimeter.c` | runFase1Tests (R4-03), controle negativo em 24/09 |
| Alvo de toque ≥ 44 px, todo tocável alcançável | toque que não chega ao botão | todas as telas | "todo clicavel de todas as telas recebe o proprio toque" |

---

## 3. Mudanças com efeito sobre risco (§7.4)

Toda mudança que altera alarme, cálculo ou o que é gravado tem de ser avaliada
aqui antes de liberada. Registradas até agora:

| Data | Mudança | Efeito sobre risco | Avaliada? |
|---|---|---|---|
| 22/09 | "Sinal implausível" passa a valer só com exame ao vivo (READY, RECORDING) | tira um alarme técnico falso da tela inicial; cria a divergência em FINISHED (P-05) | ⚠️ **não formalmente**. Pendente (P-4 da revisão de 23/09) |
| 22/09 | Sem exame, nada entra no histórico da monitoração | tira os zeros do ar do gráfico e da janela | idem |
| 24/09 | R3-04, R3-05, R4-02, R4-03 e R8-02 | reduzem P-07, P-08 (parte), P-09, P-10 e P-22; **não mudam alarme nem formato de arquivo** | tecnicamente sim (bateria e controles negativos); formalmente pendente |
| próximas | R-2 (contexto único de exame) | **muda alarme**: tem de entrar aqui antes de ser liberada | — |

---

## 4. Pendências para a equipe de risco

1. Atribuir severidade e probabilidade às linhas da seção 1.
2. Confirmar ou mudar as prioridades das condições técnicas (DOC-SW-05 §3). A
   de falha de armazenamento foi posta em média com a nota "a atribuição
   definitiva pertence à análise de risco".
3. Registrar formalmente as mudanças de 22/09 e de 24/09 (seção 3).
4. Decidir D-1 a D-8 (DOC-SW-03 §8).
5. Definir a classe de segurança do software (DOC-SW-02), que depende desta
   análise.
