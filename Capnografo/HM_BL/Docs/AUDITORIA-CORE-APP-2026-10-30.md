# Auditoria técnica read-only: Core e Application/App do HM_BL

> **Documento de auditoria.** Nenhum arquivo de implementação foi alterado pela auditoria. Os documentos do projeto foram postos em dia depois, a pedido do Thiago, sem mudar código; as conferências estão no DOC-SW-14. **Em 31/10 foram corrigidos 001, 002, 003, 005, 006, 007, 012, 013, 017 e 018, e 019 em parte, além do N-3; à noite, 030 a 034, 037 a 041, 043, 046, 048, 049, 051, 052 e 055. Em 024, 026 e 056 só os comentários, e 027 só no roteiro da bancada. Os outros achados seguem abertos, e as decisões da prioridade 2 estão no DOC-SW-15.** **Posto em dia em 02/12/2026, conferido no código e no git:** as decisões 1 a 7 da §14 (008, 009, 010, 011, 012, 016 e 029) foram aceitas pelo RT e implementadas no simulador em 18/11/2026 (`87bc6e0`, DOC-SW-15); do 012 fica a equação no cabeçalho do exame, e do 016 o que o `fault` do MAG4 quer dizer. **022** (brilho) corrigido em 14/11/2026 (`548c7f9`, `backlightApply()`), visto no kit pelo Thiago; na placa do produto (TIM15), a conferir. **058** (registrador sombra do LTDC e o rasgo do `flush_cb`) corrigido em 12/11/2026 (`2a3e333`, espera do `VBR` antes de liberar o LVGL, e `9686731`, a GPU termina antes da entrega), medido no kit. Do **044**, a `String` saiu em 25/11/2026 (`987d0ec`); a leitura que falha vira "0 %" segue aberta. O **item J** da revisão de 23/09 (§12.1) foi corrigido em 02/12/2026; o **N-3**, em 31/10. Fora da numeração desta auditoria, o **R16-05** (§10.4) foi corrigido e provado no kit em 18/11/2026 (`4e0fca8`, `9c4291e`), e o `_sbrk` da libnosys (§10.4) deu lugar, em 26/11/2026, a um `_sbrk` que recusa todo pedido e para com a tela vermelha (`g_falta` 8). O texto abaixo é o de 30/10. Os achados são preliminares de engenharia: não são classificação de risco clínico, nem declaração de conformidade.

## 1. Identificação da auditoria

| | |
|---|---|
| **Repositório** | `C:\dev\Capnografo` (subpasta `Capnografo`) |
| **Branch** | `main` |
| **Commit** | `c856017b85a9d54f264d3fabafc8912e0e700f1c` ("ESTADO: pacote 1.0.14 refeito com a D-20 e conferido") |
| **Estado no início** | árvore limpa, igual a `origin/main`, sem stash, um worktree só |
| **Data** | 30/10/2026 |
| **Escopo** | `HM_BL/Core/` (24 arquivos) e `HM_BL/Application/App/` (81 arquivos): 105 arquivos, 29.477 linhas |
| **Quem fez** | um coordenador e cinco revisores especializados, todos agentes de IA (Claude), sem revisor humano. Cada achado grave foi conferido de novo pelo coordenador |
| **Alvo** | STM32U5G9 (kit STM32U5G9J-DK2, Cortex-M33 a 160 MHz, LVGL 9.5 com NeoChrom, sem RTOS), simulador Qt com a mesma aplicação |
| **Documentos da ST** | DS14102 rev 5, UM3223 rev 2, ES0595 rev 4 e RM0456 rev 7, conferidos depois da primeira entrega (§10) |

**Caminhos:** salvo indicação, `gui/...` e os arquivos sem pasta ficam em `HM_BL/Application/App/`. `Simulador/` e `Documentacao-SW-FW/` são relativos a `Capnografo/`.

**Como ler a confiança:** "Confirmado no código" é caminho seguido na leitura. Quando há execução, o achado diz "Reproduzido" e aponta a §15.2. Execução aqui é sempre em cópia do simulador, fora do repositório: nada rodou na placa.

## 2. Resumo executivo

**Resultado:** 58 achados consolidados, de 72 brutos: **0 críticos, 4 altos, 25 médios, 22 baixos e 7 informativos**. Sete foram reproduzidos em execução; os outros têm a confiança indicada um a um. Depois da primeira entrega, o datasheet, o manual do kit, a errata e o manual de referência fecharam o que estava sem confirmação (§10) e acrescentaram dois achados (AUD-CORE-APP-057, AUD-CORE-APP-058).

**Por que nenhum crítico.** Os maiores riscos do produto já estão registrados e não foram reabertos: não há medida real (R-7, formato do MAG4), não há som de alarme (P-03), não há watchdog (R-1, P-02) e não há memória não volátil (P-18). Enquanto esses quatro estiverem abertos, o firmware é demonstrador, e nenhum achado novo pesa mais do que eles.

**O que está bom.** O C está sólido onde mais costuma falhar: nenhum estouro de buffer, nenhum uso após liberação, nenhuma corrida de interrupção nova, nenhuma recursão própria, nenhum `packed` nem cast de bytes para struct. A bateria inteira rodou com verificação de comportamento indefinido nos fontes de `App`, com zero deteções e controle positivo. Clock, vetores, NVIC, UART4, mapa de memória e formato de arquivo conferem com o declarado. A conta da D-20 está certa, e a compatibilidade v1/v2/v3 também.

**O que está errado cai em três padrões:**

1. **Estado que sobrevive à troca de exame.** "Qual exame está nesta tela" tem três donos sem coordenação (`viewExamId`, `examResults.curId`, `lastExamId`). Daí vêm curvas de um paciente sob outro (AUD-CORE-APP-002, AUD-CORE-APP-003), resultado de outro exame (AUD-CORE-APP-007) e o nitrogênio de um paciente gravado no arquivo de outro (AUD-CORE-APP-005). Neste último, o erro não fica na tela: vai para o arquivo.
2. **Bateria verde num caminho que o aparelho não percorre.** Este é o achado de processo mais importante. `itReinicia()` chama `examFlowInit` *antes* de `SplashRestoreSaved`, o inverso do arranque real, e por isso a D-14 está dada por pronta sem funcionar (AUD-CORE-APP-001). `calChartsSetSource(0)` é chamada à mão em casos que o produto não chama (AUD-CORE-APP-002). O pisca do alarme é medido com tique de 10 ms, e o produto usa 100 (AUD-CORE-APP-019). Exame começa de IDLE por um caminho que a tela bloqueia. A consequência é concreta: requisitos marcados ✅ que não valem por inteiro (§12.2).
3. **Falta de caminho para a produção.** `DEMO=0` não traz nenhum código de produto: é o mesmo firmware menos a demonstração (AUD-CORE-APP-004). A chave de placa tira o transporte do MAG sem aviso (AUD-CORE-APP-023). O som do produto não passa pelo motor de alarmes (AUD-CORE-APP-024), e não há desligamento que feche o exame (AUD-CORE-APP-025).

**Respostas às perguntas da auditoria:**

| Pergunta | Resposta curta |
|---|---|
| O que está correto e merece ser preservado? | §5.4: o relógio único do exame, o alarme puxado do contexto, o formato de arquivo travado em compilação, o anel da UART, as guardas de backend nulo, a separação limpa do `HM_BL_DEMO` |
| O que está errado e precisa ser corrigido? | Os quatro altos e os médios de dado de paciente: §6 e §16 |
| O que funciona só por causa do simulador? | §13.2: a ordem do arranque, a fonte dos gráficos, o tique dos alarmes, o backend em disco |
| O que pode falhar no U5 real? | §13.1: faixa da PLL3 (R16-33), deriva do MSI (R16-17), espera da GPU sem teto (R16-05), rasgo no `flush_cb`, I2C do toque preso (AUD-CORE-APP-021), custo de `double` por software (AUD-CORE-APP-020) |
| O que foi herdado do H7 e merece investigação? | §10: o caminho de Standby, `FT5xx6`, campos de capnografia no `hmbl`, comentários de M7 e de pinos |
| O que está obsoleto ou duplicado? | §11: 74.596 B de seções próprias e legadas descartadas pelo linker, cinco formatadores decimais, campos mortos do `hmbl` |
| O que impede a evolução segura para produção? | AUD-CORE-APP-004, AUD-CORE-APP-023, AUD-CORE-APP-024, AUD-CORE-APP-025, mais R-1, R-7, P-03 e RS-ARM-07 |
| O que depende de decisões não tomadas? | §14: 15 itens, os principais são o cadastro herdado (AUD-CORE-APP-008), os limites herdados (AUD-CORE-APP-011) e o RQ não proteico limitado em silêncio |
| O que precisa ser comprovado na bancada? | §13: roteiro já existe para o dev kit, e esta auditoria acrescenta itens |

**Uma correção no estado do projeto.** O `ESTADO_DO_PROJETO.md` e o DOC-SW-03 tratavam o R16-07/D-14 como corrigido. Em execução pelo arranque real, ele não funciona. Vale também para o P-30 no DOC-SW-07. Os documentos foram corrigidos em 30/10.

### 2.1 Tabela consolidada de achados

"Reproduzido?" diz **Sim** quando rodou na cópia do simulador pelo coordenador, e **Arnês** quando foi medido pelo Revisor 2 com cópias dos módulos.

| ID | Severidade | Arquivo | Impacto | Confiança | Precisa de hardware? | Reproduzido? |
|---|---|---|---|---|---|---|
| AUD-CORE-APP-001 | Alto | gui/splash.c, examFlow.c | o aviso de exame interrompido (D-14) não aparece no arranque real; o controle do P-30 está dado por verificado e não atua | Confirmado no código | Não para reproduzir; no aparelho, pede memória não volátil | Sim |
| AUD-CORE-APP-002 | Alto | gui/calCharts.c, gui/calorimeter.c | curvas de outro paciente sob a monitoração do paciente atual, sem nada dizer de quem são | Confirmado no código | Não | Sim |
| AUD-CORE-APP-003 | Alto | gui/calCharts.c | curva e kcal de um exame lidos como sendo de outro, numa tela que não identifica o paciente | Confirmado no código | Não | Sim |
| AUD-CORE-APP-004 | Alto | Makefile, .cproject, Core/Src/main.c | não existe firmware de produção; `DEMO=0` é a demonstração menos os dados | Confirmado no código (já registrado: DT-1, N-7, P-18, RS-ARM-07) | Não para constatar | Não |
| AUD-CORE-APP-005 | Médio | gui/nitroPanel.c, gui/calorimeter.c | nitrogênio de um paciente gravado no exame de outro, com um toque em Salvar sobre número que o operador não digitou | Confirmado no código | Não | Sim |
| AUD-CORE-APP-006 | Médio | examFlow.c, gui/calorimeter.c | anotação clínica perdida depois de a tela dizer "Nota registrada" | Confirmado no código | Não | Sim |
| AUD-CORE-APP-007 | Médio | gui/calResults.c | números e nome do exame anterior sob o exame pedido | Confirmado no código | Não | Sim |
| AUD-CORE-APP-008 | Médio | gui/testFlow.c, examFlow.c | predito e cabeçalho do paciente B com nascimento, sexo, peso e altura de A | Confirmado no código; a regra depende de decisão de produto ou clínica | Não | Não |
| AUD-CORE-APP-009 | Médio | i18n.c, gui/calorimeter.c, examFlow.c | exame de B gravado em nome de A com um toque | Depende de decisão de produto ou clínica; o comportamento está confirmado no código | Não | Não |
| AUD-CORE-APP-010 | Médio | gui/calorimeter.c, gui/calHome.c | limite de alarme inadequado até 24 h, ou exame parado para ajustar | Depende de decisão de produto ou clínica; a inalcançabilidade está confirmada no código | Não | Não |
| AUD-CORE-APP-011 | Médio | alarmStore.c, gui/calAlarms.c | paciente vigiado com os limites do anterior | Depende de decisão de produto ou clínica; o comportamento está confirmado no código | Não | Não |
| AUD-CORE-APP-012 | Médio | predicted.c, settingsStore.c | o mesmo exame com "% do predito" diferente antes e depois de reiniciar | Confirmado no código | Pede memória não volátil para aparecer | Não |
| AUD-CORE-APP-013 | Médio | examStore.c, gui/calCharts.c | amostra corrompida vira número com cara de medida no CSV e no gráfico | Confirmado no código | Não | Não |
| AUD-CORE-APP-014 | Médio | examStore.c | corte na escrita do cabeçalho faz um exame inteiro sumir, sem aviso | Depende de hardware; a estrutura está confirmada no código | Sim: backend de produto | Arnês |
| AUD-CORE-APP-015 | Médio | examStore.c, examResults.c | duração e contagem sem base; exame parcial não exportável | Confirmado no código; a ocorrência depende de hardware | Sim: backend de produto | Arnês |
| AUD-CORE-APP-016 | Médio | sensors.c | quadro que o sensor renega alimenta energia, janela e curvas | Confirmado no código; o efeito depende do contrato do MAG4 | Sim: MAG | Não |
| AUD-CORE-APP-017 | Médio | examFlow.c, mag.c | analisador "em exame" sem exame, e autocalibração omitida sem aviso | Confirmado no código a sequência; depende de hardware o efeito no analisador | Sim: MAG, para o efeito | Não |
| AUD-CORE-APP-018 | Médio | gui/calPatients.c, gui/testFlow.c | cadastro digitado perdido, e máquina em SETUP sem tela | Confirmado no código | Não | Não |
| AUD-CORE-APP-019 | Médio | alarms.c, app.cpp | padrão de alarme diferente do projetado, e o número verificado não é o que o produto produz | Confirmado no código; o desvio em relação à norma depende de decisão | Medir na bancada; som ainda não existe | Sim |
| AUD-CORE-APP-020 | Médio | examResults.c, examStore.c, patientArchive.c | segundos com alarme, tela e aquisição parados | Hipótese a reproduzir: o custo é estimativa; a estrutura está confirmada no código | Sim: medir no M33 | Não |
| AUD-CORE-APP-021 | Médio | Core/Src/main.c | perda da única entrada do aparelho sem aviso; com barramento preso, laço a cerca de 1 Hz | Confirmado no código quanto à ausência de aviso e de nova tentativa; o efeito de uso depende de decisão | Sim | Não |
| AUD-CORE-APP-022 | Médio | gui/calSettings.c, settingsStore.c | a tela informa um brilho que não foi aplicado | Confirmado no código | Não para constatar | Não |
| AUD-CORE-APP-023 | Médio | Core/Src/mag_uart.c, Makefile | na migração, firmware que não fala com o analisador e não diz isso | Confirmado no código (compilação sem a macro; não linkada) | Sim, na placa do produto | Não |
| AUD-CORE-APP-024 | Médio | app.cpp, audio.h, alarms.c | alarme mudo escondido por um bipe de arranque que parece bom | Confirmado no código | Sim, na placa do produto | Não |
| AUD-CORE-APP-025 | Médio | gui/power.c, app.cpp | exame sem fechamento limpo ao desligar; código com aparência de pronto, nunca exercitado no U5 | Confirmado no código (sem chamador). A polaridade errada está confirmada no UM3223 §8.4; o despertar depende de hardware | Sim | Não |
| AUD-CORE-APP-026 | Médio | calibration.c, gui/calCalib.c | falsa confiança numa etapa que parece metrológica; RS-IHM-12 consta ✅ | Confirmado no código | Não | Não |
| AUD-CORE-APP-027 | Médio | Core/Src/demo_backends.c | tempo de bancada perdido: o painel difere do simulador, e o comentário manda procurar no lugar errado | Confirmado no código | Não | Não |
| AUD-CORE-APP-028 | Médio | gui/calorimeter.c, examFlow.c, sensors.c | regra clínica presa a widget; teste de unidade inviável sem falsos de GUI | Confirmado no código | Não | Não |
| AUD-CORE-APP-029 | Baixo | alarms.c | faixa aponta o parâmetro, e não o sinal; nenhum alarme some | Confirmado no código | Não | Não |
| AUD-CORE-APP-030 | Baixo | examFlow.c, examStore.c | notas seguintes somem do CSV depois de uma falha de escrita | Confirmado no código | Não | Arnês |
| AUD-CORE-APP-031 | Baixo | examStore.c | CSV sem notas, dito "Exportado"; R16-08 parcial | Confirmado no código | Não | Não |
| AUD-CORE-APP-032 | Baixo | examFlow.c | exame salvo dito "falha"; no teto, a D-10 cai | Confirmado no código (o caminho); hipótese a reproduzir (o efeito no teto) | Não | Não |
| AUD-CORE-APP-033 | Baixo | gui/examList.c, examFlow.c | estado e tela afirmam exame que não existe mais | Confirmado no código | Não | Não |
| AUD-CORE-APP-034 | Baixo | gui/calorimeter.c | valor velho rotulado "agora" no painel Info; o alarme mitiga | Confirmado no código | Não | Não |
| AUD-CORE-APP-035 | Baixo | gui/calorimeter.c | curva de ar ao lado do rótulo do exame encerrado | Confirmado no código a conduta; depende de decisão qual texto vale | Não | Não |
| AUD-CORE-APP-036 | Baixo | gui/general.c | exame com hora errada ou sem data, sem aviso | Confirmado no código; a recusa do RTC depende de hardware | Parcial | Não |
| AUD-CORE-APP-037 | Baixo | predicted.c | predito de adulto para menor de 1 ano, em ESPEN e Owen | Confirmado no código | Não | Não |
| AUD-CORE-APP-038 | Baixo | gui/calHome.c | valor velho na tela inicial com quadro recusado | Confirmado no código | Não | Não |
| AUD-CORE-APP-039 | Baixo | gui/calCalib.c | calibração apagada com um toque; latente | Confirmado no código | Não | Não |
| AUD-CORE-APP-040 | Baixo | gui/calorimeter.c | percentual absurdo no painel Info; telas discordando | Confirmado no código | Não | Não |
| AUD-CORE-APP-041 | Baixo | gui/nitroPanel.c, gui/testFlow.c | tecla errada no teclado da data depois de abrir o painel | Confirmado no código | Não | Não |
| AUD-CORE-APP-042 | Baixo | gui/lucide.c | ícones com cor errada depois de uma mudança sem relação | Confirmado no código (endereços); o efeito visual depende de hardware | Sim, para ver | Não |
| AUD-CORE-APP-043 | Baixo | Core/Src/main.c, sensors.c | alarme inicial de enlace apagado no alvo; soma-se ao N-7 | Confirmado no código | Não | Não |
| AUD-CORE-APP-044 | Baixo | powerManager.cpp | alocação antes do `main` em todo build; leituras sem consumidor | Confirmado no código (o bloqueio é conta, não medida) | Sim, para o bloqueio | Não |
| AUD-CORE-APP-045 | Baixo | calorimeter.c e outros | "1.850" e "1850" para o mesmo valor; correção em cinco lugares | Confirmado no código | Não | Não |
| AUD-CORE-APP-046 | Baixo | app.h | campo morto chamado "Gravação em curso" engana quem lê | Confirmado no código | Não | Não |
| AUD-CORE-APP-047 | Baixo | gui/calLicenses.c | lista de licenças incompleta frente ao que o binário leva | Fortemente sustentado; a obrigação depende de análise jurídica | Não | Não |
| AUD-CORE-APP-048 | Baixo | board_shim.c, lv_conf.h e outros | erro de diagnóstico na bancada | Confirmado no código | Não | Não |
| AUD-CORE-APP-049 | Baixo | DOC-SW-05, DOC-SW-13 | documento de projeto desalinhado do código | Confirmado no código | Não | Não |
| AUD-CORE-APP-050 | Informativo | examFlow.c | transição só barrada pela navegação (conhecido, item I de 23/09) | Confirmado no código | Não | Não |
| AUD-CORE-APP-051 | Informativo | examStore.h | nenhum hoje; comentário promete o que não existe | Confirmado no código | Não | Não |
| AUD-CORE-APP-052 | Informativo | gui/mdiTheme.c | nenhum; afirmação de verificação que não verifica | Confirmado no código | Não | Não |
| AUD-CORE-APP-053 | Informativo | Core/Src/main.c, .ld | quadros medidos em `DEMO=1` podem não valer para o binário de produção | Confirmado no código por `nm`; o efeito no desempenho depende de hardware | Sim | Não |
| AUD-CORE-APP-054 | Informativo | gui/Resouces e outros | ruído para quem audita; armadilha do stride | Confirmado no código | Não | Não |
| AUD-CORE-APP-055 | Informativo | gui/lucide.c | reprodutibilidade dos ícones | Confirmado no código | Não | Não |
| AUD-CORE-APP-056 | Informativo | vários | verde na bateria que não corresponde a função do produto | Confirmado no código | Não | Não |
| AUD-CORE-APP-057 | Médio | Core/Src/main.c, HAL I2C | soltar falso, ou toque perdido de vez sem causa física | Hipótese a reproduzir: a cadeia até o `RELEASED` está confirmada no código; a frequência e o efeito no barramento dependem de hardware | Sim | Não |
| AUD-CORE-APP-058 | Baixo | Core/Src/main.c | quadro pulado ou rasgo, mais provável perto dos 60 quadros; só visual | Confirmado no código a falta de espera; depende de hardware o efeito na tela | Sim, para o efeito | Não |

## 3. Inventário completo dos arquivos

105 arquivos: 24 em `Core/` (12 `.c`, 11 `.h`, 1 `.s`) e 81 em `Application/App/` (41 `.c`, 38 `.h`, 2 `.cpp`). Cada um tem um revisor responsável. Total de 29.477 linhas.

| Caminho | Origem | Linhas | Bytes | Revisor responsável |
|---|---|---:|---:|---:|
| `Application/App/alarmStore.c` | Próprio | 229 | 7419 | 2 |
| `Application/App/alarmStore.h` | Próprio | 132 | 5343 | 2 |
| `Application/App/alarms.c` | Próprio | 518 | 19917 | 2 |
| `Application/App/alarms.h` | Próprio | 171 | 6741 | 2 |
| `Application/App/app.cpp` | Próprio | 725 | 31727 | 1 |
| `Application/App/app.h` | Próprio | 609 | 20801 | 1 |
| `Application/App/appDefaults.c` | Próprio | 58 | 2854 | 5 |
| `Application/App/audio.c` | Próprio | 53 | 1129 | 2 |
| `Application/App/audio.h` | Próprio | 66 | 2236 | 2 |
| `Application/App/calStore.c` | Próprio | 231 | 8595 | 2 |
| `Application/App/calStore.h` | Próprio | 192 | 8683 | 2 |
| `Application/App/calibration.c` | Próprio | 211 | 7459 | 2 |
| `Application/App/calibration.h` | Próprio | 226 | 9356 | 2 |
| `Application/App/civilTime.c` | Próprio | 118 | 4195 | 2 |
| `Application/App/civilTime.h` | Próprio | 84 | 3336 | 2 |
| `Application/App/crc32.c` | Próprio | 19 | 434 | 2 |
| `Application/App/crc32.h` | Próprio | 31 | 796 | 2 |
| `Application/App/examDaily.c` | Próprio | 125 | 3459 | 2 |
| `Application/App/examDaily.h` | Próprio | 84 | 3333 | 2 |
| `Application/App/examFlow.c` | Próprio | 597 | 23625 | 1 |
| `Application/App/examFlow.h` | Próprio | 246 | 9845 | 1 |
| `Application/App/examResults.c` | Próprio | 370 | 13783 | 2 |
| `Application/App/examResults.h` | Próprio | 161 | 6564 | 2 |
| `Application/App/examStore.c` | Próprio | 902 | 37860 | 2 |
| `Application/App/examStore.h` | Próprio | 465 | 20505 | 2 |
| `Application/App/gui/Resouces/Logo.c` | Recurso gerado | 144 | 222782 | 5 |
| `Application/App/gui/Resouces/battery.c` | Recurso gerado | 213 | 97236 | 5 |
| `Application/App/gui/calAlarms.c` | Próprio | 478 | 17831 | 2 |
| `Application/App/gui/calAlarms.h` | Próprio | 66 | 2239 | 2 |
| `Application/App/gui/calCalib.c` | Próprio | 440 | 17706 | 2 |
| `Application/App/gui/calCalib.h` | Próprio | 33 | 727 | 2 |
| `Application/App/gui/calCharts.c` | Próprio | 1190 | 51864 | 2 |
| `Application/App/gui/calCharts.h` | Próprio | 83 | 2589 | 2 |
| `Application/App/gui/calHome.c` | Próprio | 632 | 27432 | 1 |
| `Application/App/gui/calHome.h` | Próprio | 36 | 933 | 1 |
| `Application/App/gui/calLicenses.c` | Próprio | 462 | 24266 | 5 |
| `Application/App/gui/calLicenses.h` | Próprio | 42 | 1257 | 5 |
| `Application/App/gui/calPatients.c` | Próprio | 233 | 8312 | 1 |
| `Application/App/gui/calPatients.h` | Próprio | 29 | 546 | 1 |
| `Application/App/gui/calResults.c` | Próprio | 857 | 34606 | 2 |
| `Application/App/gui/calResults.h` | Próprio | 61 | 1919 | 2 |
| `Application/App/gui/calService.c` | Próprio | 448 | 17018 | 2 |
| `Application/App/gui/calService.h` | Próprio | 28 | 544 | 2 |
| `Application/App/gui/calSettings.c` | Próprio | 400 | 16258 | 2 |
| `Application/App/gui/calSettings.h` | Próprio | 36 | 1004 | 2 |
| `Application/App/gui/calorimeter.c` | Próprio | 3514 | 161505 | 1 |
| `Application/App/gui/calorimeter.h` | Próprio | 252 | 10535 | 1 |
| `Application/App/gui/examList.c` | Próprio | 824 | 35934 | 1 |
| `Application/App/gui/examList.h` | Próprio | 58 | 1965 | 1 |
| `Application/App/gui/general.c` | Próprio | 684 | 31438 | 1 |
| `Application/App/gui/general.h` | Próprio | 57 | 1706 | 1 |
| `Application/App/gui/guiNav.c` | Próprio | 243 | 7876 | 1 |
| `Application/App/gui/guiNav.h` | Próprio | 119 | 4563 | 1 |
| `Application/App/gui/lucide.c` | Recurso gerado | 155 | 9905 | 5 |
| `Application/App/gui/lucide.h` | Próprio | 41 | 1165 | 5 |
| `Application/App/gui/mdiTheme.c` | Próprio | 373 | 18212 | 3 |
| `Application/App/gui/mdiTheme.h` | Próprio | 329 | 14316 | 3 |
| `Application/App/gui/nitroPanel.c` | Próprio | 277 | 9683 | 2 |
| `Application/App/gui/nitroPanel.h` | Próprio | 63 | 2073 | 2 |
| `Application/App/gui/power.c` | Próprio | 168 | 5276 | 5 |
| `Application/App/gui/screenTemplate.c` | Próprio | 53 | 1635 | 5 |
| `Application/App/gui/screenTemplate.h` | Próprio | 27 | 504 | 5 |
| `Application/App/gui/splash.c` | Próprio | 421 | 16289 | 1 |
| `Application/App/gui/splash.h` | Próprio | 29 | 729 | 1 |
| `Application/App/gui/testFlow.c` | Próprio | 1320 | 54529 | 1 |
| `Application/App/gui/testFlow.h` | Próprio | 98 | 3621 | 1 |
| `Application/App/i18n.c` | Próprio | 830 | 52434 | 3 |
| `Application/App/i18n.h` | Próprio | 197 | 8850 | 3 |
| `Application/App/mag.c` | Próprio | 134 | 3948 | 2 |
| `Application/App/mag.h` | Próprio | 155 | 5971 | 2 |
| `Application/App/patientArchive.c` | Próprio | 165 | 5891 | 2 |
| `Application/App/patientArchive.h` | Próprio | 102 | 4050 | 2 |
| `Application/App/powerManager.cpp` | Próprio | 123 | 3710 | 5 |
| `Application/App/predicted.c` | Próprio | 223 | 8252 | 2 |
| `Application/App/predicted.h` | Próprio | 132 | 5133 | 2 |
| `Application/App/sensors.c` | Próprio | 210 | 8567 | 2 |
| `Application/App/sensors.h` | Próprio | 110 | 3875 | 2 |
| `Application/App/settingsStore.c` | Próprio | 222 | 8886 | 2 |
| `Application/App/settingsStore.h` | Próprio | 93 | 3422 | 2 |
| `Application/App/substrates.c` | Próprio | 83 | 3144 | 2 |
| `Application/App/substrates.h` | Próprio | 73 | 2680 | 2 |
| `Core/Inc/gt911_conf.h` | Modelo ST adaptado | 39 | 1415 | 4 |
| `Core/Inc/lvgl_port.h` | Próprio | 96 | 4341 | 4 |
| `Core/Inc/mag_uart.h` | Próprio | 33 | 1268 | 4 |
| `Core/Inc/main.h` | Próprio | 145 | 5972 | 4 |
| `Core/Inc/mx66uw1g45g_conf.h` | Modelo ST adaptado | 51 | 1500 | 4 |
| `Core/Inc/stm32u5g9j_discovery_conf.h` | Modelo ST adaptado | 90 | 2170 | 4 |
| `Core/Inc/stm32u5xx_hal_conf.h` | Modelo ST adaptado | 535 | 20929 | 4 |
| `Core/Inc/stm32u5xx_it.h` | Modelo ST adaptado | 23 | 429 | 4 |
| `Core/Inc/usbd_cdc_if.h` | Modelo ST adaptado | 26 | 880 | 4 |
| `Core/Inc/usbd_conf.h` | Modelo ST adaptado | 62 | 2464 | 4 |
| `Core/Inc/usbd_desc.h` | Modelo ST adaptado | 12 | 231 | 4 |
| `Core/Src/board_shim.c` | Próprio | 368 | 16897 | 4 |
| `Core/Src/demo_backends.c` | Próprio | 429 | 17272 | 4 |
| `Core/Src/lvgl_port.c` | Próprio | 88 | 3753 | 4 |
| `Core/Src/mag_uart.c` | Próprio | 301 | 13254 | 4 |
| `Core/Src/main.c` | Próprio | 719 | 29670 | 4 |
| `Core/Src/stm32u5xx_hal_msp.c` | Modelo ST adaptado | 16 | 450 | 4 |
| `Core/Src/stm32u5xx_it.c` | Modelo ST adaptado | 135 | 4843 | 4 |
| `Core/Src/syscalls.c` | Modelo ST adaptado | 108 | 3402 | 4 |
| `Core/Src/system_stm32u5xx.c` | Gerado pela ST | 364 | 14139 | 4 |
| `Core/Src/usbd_cdc_if.c` | Modelo ST adaptado | 141 | 4982 | 4 |
| `Core/Src/usbd_conf.c` | Modelo ST adaptado | 306 | 11353 | 4 |
| `Core/Src/usbd_desc.c` | Modelo ST adaptado | 151 | 5275 | 4 |
| `Core/Startup/startup_stm32u5g9xx.s` | Gerado pela ST | 748 | 20021 | 4 |

**Fora do escopo, identificados à parte, e lidos só onde tocam o código próprio:** HAL e CMSIS da ST (`Drivers/`), BSP do kit (`Drivers/BSP/STM32U5G9J-DK2`), middleware USB (`Middlewares/ST`), LVGL 9.5 e NemaGFX (`Application/Library/lvgl`, binário fechado), `Application/Library/String` (LGPL), `Application/Devices` (BQ24295, BQ27441, FT5xx6), `Application/Fonts` (rasterizador TrueType), `Application/Drivers/Rtc`, `Application/Commons`. **Configuração que influencia o comportamento, lida inteira pelo Revisor 4:** `HM_BL/Makefile`, `HM_BL/STM32U5G9ZJTXQ_FLASH.ld`, `HM_BL/Application/Library/lv_conf.h`.

## 4. Cobertura da revisão por arquivo

A situação é a do revisor responsável. A coluna de achados junta o que ele apontou e os achados consolidados cuja localização cita o arquivo. **103 arquivos revisados integralmente, 2 parcialmente** (§17).

| Caminho | Responsabilidade aparente | Principais funções, estruturas, dependências | Relação com outros módulos | Situação | Achados (`AUD-CORE-APP-`) | Limitações |
|---|---|---|---|---|---|---|
| `App/alarmStore.c` | persistência de limites | `alarmRecord_t`, `isPlausible` | calAlarms, splash | Revisado integralmente | 011, 028 | backend só RAM |
| `App/alarmStore.h` | contrato | `alarmBackend_t`, resultados | idem | Revisado integralmente | nenhum identificado | — |
| `App/alarms.c` | motor de alarmes, pausa, padrão sonoro | `evaluate`, `driveTone`, `measuringPatient`, `alarmsReportConfigSave` | examFlow, audio, calibration | Revisado integralmente | 011, 019, 024, 029, 043 | sem som no alvo (P-03) |
| `App/alarms.h` | contrato | enums de prioridade e condição | idem | Revisado integralmente | 021, 029 | — |
| `App/app.cpp` | Barra de status, arranque da aplicação, relógio e fuso, `beep`, `main_app` | `appInit`, `appTask`, `alarmTask`, `appNowEpoch`, `appLocalTimeFromEpoch`, `appFormatClock`, `main_app`, `PowerDown`; objeto `Rtc rtc` | Chamado por `main.c` e pelo simulador; chama `alarms`, `examFlow`, `SplashInit`, `PowerInit`, `settingsStorePeekTheme`, `themeInstallLvgl` | Revisado integralmente | 010, 019, 022, 023, 024, 025, 043, 048 | `Rtc`, `BatteryStats` e `themeInstallLvgl` não lidos aqui (Revisor 4) |
| `App/app.h` | Tipos globais, `system_t hmbl`, constantes de produto, API de relógio | `system_t`, `testMode_t`, `examType_t`, `sensor_t`; inclui `lvgl.h`, `time.h`, `main.h` | Incluído por 14 módulos sem tela: é por ele que o domínio depende do LVGL | Revisado integralmente | 022, 028, 036, 044, 046, 048 | — |
| `App/appDefaults.c` | valores de fábrica de `hmbl.settings` | `resetSettings()`; `alarms.h` | `splash.c:319`, `calService.c:208` | Revisado integralmente | 022, 046 | nenhuma |
| `App/audio.c` | fachada do som | contadores, backend | alarms, calService | Revisado integralmente | nenhum identificado | sem backend (P-03) |
| `App/audio.h` | contrato | `audioBackend_t` | idem | Revisado integralmente | 024 | — |
| `App/calStore.c` | persistência da calibração | `calRecord_t` | calCalib, testFlow | Revisado integralmente | 026, 028 | backend só RAM |
| `App/calStore.h` | contrato | resultados | idem | Revisado integralmente | §5 | — |
| `App/calibration.c` | fatores, predicado de medida | `calFactorsIsMeasurable` | sensors, stores | Revisado integralmente | 026 | nenhuma conta lê os fatores |
| `App/calibration.h` | contrato | `calFactorDef_t` | idem | Revisado integralmente | 026 | — |
| `App/civilTime.c` | calendário | Hinnant | app.cpp | Revisado integralmente | 045 | — |
| `App/civilTime.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/crc32.c` | CRC-32 | bit a bit | stores | Revisado integralmente | nenhum identificado | — |
| `App/crc32.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/examDaily.c` | resumo por dia | `examDailyAdd` | examFlow, calorimeter | Revisado integralmente | nenhum identificado | — |
| `App/examDaily.h` | contrato | `examDay_t` | idem | Revisado integralmente | nenhum identificado | — |
| `App/examFlow.c` | Máquina de estados do exame, amostragem, teto de 24 h, marcador e nota, nitrogênio do exame | `examFlowInit`, `forgetPreviousExam`, `examFlowStartRecording`, `examFlowFinish`, `examFlowAbort`, `examFlowTick`, `examFlowWhyInvalid` | Chama `examStore`, `examDaily`, `mag`, `alarms`, `sensors`, e também `gui/calorimeter` e `gui/testFlow` | Revisado integralmente | 001, 005, 006, 008, 009, 010, 011, 014, 016, 017, 028, 030, 032, 033, 035, 050 | — |
| `App/examFlow.h` | Contrato da máquina, contexto único, teto, ERU | `examState_t`, `examContext_t`, `EXAM_MAX_DURATION_MS`, `EXAM_CAP_RETRY_MS` | Incluído pelas telas, `alarms`, `sensors` indireto | Revisado integralmente | 001 ; (texto) | — |
| `App/examResults.c` | média, CV, melhores N min, exportação | `computeRange`, `examResultsExportCsv` | calResults, examList | Revisado integralmente | 007, 013, 015, 020 | — |
| `App/examResults.h` | contrato | `examAverage_t` | idem | Revisado integralmente | nenhum identificado | — |
| `App/examStore.c` | formato, escrita, releitura, CSV | `readHeader`, `examStoreSetUrineN`, `csvTexto`, `examStoreExportCsv` | examFlow, examResults, calCharts | Revisado integralmente | 013, 014, 015, 020, 030, 031, 032, 045, 051 | backend de produto não existe (RS-ARM-07) |
| `App/examStore.h` | layout e travas | `examHeader_t`, `examSample_t`, `examBackend_t` | idem | Revisado integralmente | 013, 014, 015, 051 | — |
| `App/gui/Resouces/Logo.c` | imagem RGB565A8 202×61 | `Logo`, `Logo_map` | sem referência real | Parcial: todas as linhas fora do vetor lidas; 36.966 bytes contados por script, sem inspeção do conteúdo | 054 | bitmap não visualizado |
| `App/gui/Resouces/battery.c` | imagem RGB565A8 56×95 | `battery_img`, `battery_map` | zero referências | Parcial: idem, 15.960 bytes contados | 054 | idem |
| `App/gui/calAlarms.c` | tela de limites | `stepEvent`, `normalize` | alarmStore, alarms | Revisado integralmente | 011 | — |
| `App/gui/calAlarms.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/gui/calCalib.c` | tela de fatores | `refEvent`, `defaultsEvent` | calibration, calStore | Revisado integralmente | 026, 039, 045 | — |
| `App/gui/calCalib.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/gui/calCharts.c` | gráficos ampliados | `fillFromFile`, `fillFromLive`, `mirrorTick`, `usingFile` | calorimeter, examStore | Revisado integralmente | 002, 003, 013, 015 | — |
| `App/gui/calCharts.h` | contrato | — | idem | Revisado integralmente | 002 | — |
| `App/gui/calHome.c` | Tela inicial: três destinos, painel de estado, retomar | `refreshState`, `stateTask`, `resumeEvent`, `newExamEvent`, `setMetric`, `refreshCal` | `examFlow`, `examStore`, `sensors`, `alarms`, `testFlow` | Revisado integralmente | 001, 009, 010, 018, 033, 038, 045 | — |
| `App/gui/calHome.h` | Contrato acima | getters para a bateria | `splash`, `i18n`, bateria | Revisado integralmente | nenhum identificado | — |
| `App/gui/calLicenses.c` | tela de licenças | texto `licencas`, `calLicensesInit`, `loadCalLicensesScreen` | `calService`, `guiNav`, `i18n` | Revisado integralmente | 047 | texto não comparado palavra a palavra com os originais (há `tools/ufl-verbatim.py` para a UFL) |
| `App/gui/calLicenses.h` | interface e justificativa | `calLicensesText` só para teste | idem | Revisado integralmente | 047 | nenhuma |
| `App/gui/calPatients.c` | Busca de paciente no arquivo | `refreshList`, `rowEvent`, `backEvent`, `loadCalPatientsScreen` | `patientArchive`, `examFlow`, `guiNav` | Revisado integralmente | 018 | Comentário do topo envelhecido (§5) |
| `App/gui/calPatients.h` | Contrato acima | getters | `testFlow`, `splash`, bateria | Revisado integralmente | nenhum identificado | — |
| `App/gui/calResults.c` | tela de resultado | `refreshValues`, `loadCalResultsScreenFor` | examResults, calCharts | Revisado integralmente | 002, 003, 007, 012, 045 | — |
| `App/gui/calResults.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/gui/calService.c` | tela de serviço | `confirmResetEvent`, `refresh` | stores, sensors, audio | Revisado integralmente | 039 | — |
| `App/gui/calService.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/gui/calSettings.c` | tela de ajustes | `predEvent`, `backEvent` | settingsStore, predicted | Revisado integralmente | 011, 012, 022 | — |
| `App/gui/calSettings.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/gui/calorimeter.c` | Tela de monitoração **e** modelo da monitoração: plausibilidade, janela de 5 min, CV, energia, tendências, painéis de Info, nota e abortar | `calorimeterStep`, `calorimeterInit`, `calorimeterTranslateWidgets`, `recordEvent`, `abortEvent`, `markerEvent`, `protTapEvent`, `updateSubstrates`, `valuesPlausible`, `calorimeterIsSteady`, `calorimeterRestartHistory` | Chamado por `examFlow` e `sensors`; chama `examFlow`, `examStore`, `examDaily`, `sensors`, `alarms`, `substrates`, `nitroPanel`, `calResults`, `calCharts` | Revisado integralmente (linhas 1 a 3514) | 002, 005, 006, 007, 009, 010, 016, 017, 028, 032, 033, 034, 035, 040, 045 | Gráficos: li a montagem, não conferi a renderização LVGL |
| `App/gui/calorimeter.h` | Contrato acima, com muitos getters para a bateria | `calTrendId_t`, `CAL_TREND_POINTS_MAX` | `examFlow`, `sensors`, `calCharts`, `i18n` | Revisado integralmente | nenhum identificado | — |
| `App/gui/examList.c` | Lista paginada, abrir, exportar, apagar com confirmação | `fillPage`, `deleteAskEvent`, `deleteDoEvent`, `examListFormatDuration`, `examSeconds` | `examStore`, `examResults`, `calResults` | Revisado integralmente | 007, 033 | — |
| `App/gui/examList.h` | Contrato acima | getters | `calorimeter`, `calHome`, bateria | Revisado integralmente | nenhum identificado | — |
| `App/gui/general.c` | Idioma, formatos, tema, data e hora; herdada do capnógrafo | `event_handler`, `syncRollersToClock`, `syncDayRollerToMonth`, `syncDropdownsToModel`, `loadGeneralScreen` | `settingsStore`, `updateDateTime`, `guiNav`; é a única tela sem `guiShowPage` | Revisado integralmente | 036, 045, 046 | — |
| `App/gui/general.h` | Contrato acima | `wd_general`; declara `generaltranslateWidgets()`, que não existe (Revisor 5) | `i18n`, `calSettings`, bateria | Revisado integralmente | nenhum identificado | — |
| `App/gui/guiNav.c` | Troca de página, fade, deslizes, pilha de retorno, chrome por página | `guiShowPage`, `guiEnter`, `guiEnterRoot`, `guiBack`, `applyChrome`, `guiSlideIn/Out/AbortOut`; pilha de 6 | Todas as telas | Revisado integralmente | 018 | — |
| `App/gui/guiNav.h` | Contrato acima | `guiLoader_t`, `GUI_NAV_MS`, `GUI_SLIDE_MS` | idem | Revisado integralmente | nenhum identificado | — |
| `App/gui/lucide.c` | 4 ícones A8 de 18 px | `lucideIcon`, `map_*`, `dsc_*` | `calorimeter.c:1334`, `:1621`, `:2178-2243` | Revisado integralmente | 042, 055 | bytes dos bitmaps não comparados com os SVG |
| `App/gui/lucide.h` | interface dos ícones | `lucide_info/flag/square/save` | idem | Revisado integralmente | 055 | nenhuma |
| `App/gui/mdiTheme.c` | Valores de cor dos temas, acessor, tema da LVGL | `s_temas`, `themeCol`, `themeSet`, `themeSetPending`, `themeInstallLvgl`, `aplicaMdi`, `themeName` | Toda tela; `settingsStore.c` (tema gravado); `app.cpp` (arranque) | Revisado integralmente | 052 | Valores de cor e contraste não são da minha lente |
| `App/gui/mdiTheme.h` | Tokens, listas X-macro, contrato do tema | `THEME_TOKENS`, `THEME_LIST`, `themeColorId_t`, `themeId_t`, macros `COL_*`, `TOUCH_*` | Idem | Revisado integralmente | Nenhum identificado | Comentários com contagens antigas ("doze"), ver §5 |
| `App/gui/nitroPanel.c` | painel do nitrogênio | `nitroParse`, `nitroFormat` | calorimeter, calResults | Revisado integralmente | 005, 033, 041 | toque real no painel não refeito |
| `App/gui/nitroPanel.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/gui/power.c` | tela e caminho de desligar | `PowerInit`, `powerOff`, `powerOn`, `PowerTask` | `app.cpp:436`; HAL PWR | Revisado integralmente | 025 | polaridade do pino só se prova na placa |
| `App/gui/screenTemplate.c` | molde vazio de tela | `ScreenTemplateInit`, `screenTemplateTask` | sem chamador | Revisado integralmente | 054 | nenhuma |
| `App/gui/screenTemplate.h` | declaração do molde | `ScreenTemplateInit` | só `screenTemplate.c` | Revisado integralmente | 054 | nenhuma |
| `App/gui/splash.c` | Abertura; constrói as 15 telas, uma por tique; restaura ajustes | `SplashInit`, `SplashRestoreSaved`, `SplashTask`, `buildSplashVisual` | Chama todos os `*Init`, `settingsStoreLoad`, `alarmStoreLoad`, `examFlowCheckInterrupted`, `examFlowInit`, `calStoreLoad` | Revisado integralmente | 001, 024 | — |
| `App/gui/splash.h` | Contrato acima | `wd_splashPage` | `main.c`, bateria | Revisado integralmente | nenhum identificado | — |
| `App/gui/testFlow.c` | Cadastro e calibração cenográfica; guarda o registro da última calibração | `commitPatientForm`, `flagMissing`, `fillFormFromModel`, `continueEvent`, `searchEvent`, `patientBackEvent`, `calRestart`, `calRunTick`, `refreshCalibration`, `calLastEpoch` | `examFlow`, `mag`, `calStore`, `patientArchive`, `calPatients`; `calStore.c` depende dele | Revisado integralmente | 008, 017, 018, 028, 041, 054 | A aprovação sempre positiva é P-14, conhecida |
| `App/gui/testFlow.h` | Contrato acima | `calStatus_t` | `examFlow`, `calStore`, `splash` | Revisado integralmente | nenhum identificado | `testFlowTranslateWidgets` declarada duas vezes (linhas 36 e 37), inócuo |
| `App/i18n.c` | Tabela central de textos nos três idiomas, e retradução | `str[STR_COUNT]`, `TXT()`, `txtExams()`, `i18nRetranslateAll()`; depende de `hmbl.settings.general.idiom` | Toda tela; `alarms.c` (mensagens); `i18nRetranslateAll` chama 13 `*TranslateWidgets` | Revisado integralmente | 009 ; Nenhum identificado | Conferi por script (script fora do repositório, só leitura): 303 ids, 303 entradas, 3 colunas não vazias em todas, sem duplicata. Só `STR_ANTHRO_FROM_EXAM` e `STR_DAILY_PRED_NOTE` têm especificador (`%s`, igual nas três colunas) e são os únicos usados como formato (`testFlow.c:520`, `calorimeter.c:759`). `STR_PRED_HINT` tem `'% d...'`, que seria especificador, mas vai por `lv_label_set_text` (`calSettings.c:355`): seguro. Não conferi cobertura de glifo das fontes. `TXT()` não confere `IDIOM` (só corrupção de memória o tiraria da faixa; `settingsStore.c:117` valida na leitura) |
| `App/i18n.h` | Enum `strId_t`, contrato de `TXT` | `strId_t`, `TXT`, `txtExams`, `i18nRetranslateAll` | Incluído por toda tela | Revisado integralmente | Nenhum identificado | Enum curto no alvo (2 bytes com `-fshort-enums`, padrão do arm-none-eabi); não é persistido |
| `App/mag.c` | comandos C1/CB/CF | `enviaCmd`, `magTick` | examFlow, testFlow, main | Revisado integralmente | 017, 023 | sem MAG |
| `App/mag.h` | contrato | `magEstado_t` | idem | Revisado integralmente | §4 (dependências do R-7) | — |
| `App/patientArchive.c` | lista derivada dos exames | `patientArchiveScan`, `patientArchiveSelect` | testFlow, calPatients | Revisado integralmente | 020 | — |
| `App/patientArchive.h` | contrato | `patientEntry_t` | idem | Revisado integralmente | nenhum identificado | — |
| `App/powerManager.cpp` | medidor e carregador de bateria | `initPowerManager`, `BatteryStats`; `BQ27441`, `BQ24295_IC`, `String batt` | `app.cpp:245`, `:657`; simulador usa stub | Revisado integralmente | 044 | não entra no simulador, e o kit não tem os CIs |
| `App/predicted.c` | seis equações, idade | `predictedREEFor`, `predictedAgeAt` | calorimeter, calResults | Revisado integralmente | 012, 037, 040 | coeficientes conferidos de memória, sem o artigo |
| `App/predicted.h` | contrato | `predictedSubject_t` | idem | Revisado integralmente | 037 | — |
| `App/sensors.c` | único escritor de `hmbl.sensorData`; Weir, RQ; enlace | `derive`, `leituraFinita`, `sensorsTick`, `sensorsReadingCurrent` | alarms, calorimeter, examFlow | Revisado integralmente | 016, 028, 043, 048 | backend real não existe |
| `App/sensors.h` | contrato do backend | `sensorReading_t`, `sensorBackend_t` | idem | Revisado integralmente | 016, 029 | — |
| `App/settingsStore.c` | persistência de ajustes | `settingsRecord_t` | calSettings, splash | Revisado integralmente | 012, 022 | backend só RAM |
| `App/settingsStore.h` | contrato | — | idem | Revisado integralmente | nenhum identificado | — |
| `App/substrates.c` | composição da energia | `substratesCompute` | calorimeter, calResults, examStore | Revisado integralmente | nenhum identificado (ver §3 e §5) | constantes são da equipe clínica |
| `App/substrates.h` | constantes D-20 | `substrates_t` | idem | Revisado integralmente | nenhum identificado | — |
| `Core/Inc/gt911_conf.h` | Configuração do GT911 | 800×480, sem autocalibração | BSP de toque | Revisado integralmente | nenhum identificado | modelo da ST |
| `Core/Inc/lvgl_port.h` | Contrato do driver LTDC futuro | `lvgl_port_init`, sem chamador | `lvgl_port.c`, `main.c` | Revisado integralmente | nenhum identificado | só documenta |
| `Core/Inc/mag_uart.h` | Interface da UART do MAG | init, drena, contadores | `main.c`, `mag_uart.c` | Revisado integralmente | 023 | — |
| `Core/Inc/main.h` | Costura de plataforma | `bootStep_t`, `falta_t`, handles, PRH_EN/LTDC_EN | toda a aplicação | Revisado integralmente | 048 ; divergência §5 | — |
| `Core/Inc/mx66uw1g45g_conf.h` | Configuração da flash externa | dummy cycles | BSP HSPI, fora do ELF | Revisado integralmente | nenhum identificado | sem efeito no binário |
| `Core/Inc/stm32u5g9j_discovery_conf.h` | Configuração do BSP | endereços de camada, COM desligado | BSP | Revisado integralmente | nenhum identificado | — |
| `Core/Inc/stm32u5xx_hal_conf.h` | Módulos e constantes da HAL | HSE 16 MHz, tick 15, LSE 5000 ms, callbacks do LTDC em 0 | HAL, BSP | Revisado integralmente | nenhum identificado | — |
| `Core/Inc/stm32u5xx_it.h` | Protótipos de exceções | 10 protótipos | `stm32u5xx_it.c` | Revisado integralmente | nenhum identificado | — |
| `Core/Inc/usbd_cdc_if.h` | Interface CDC | init, pronto, envia | `mag_uart.c`, `main.c` | Revisado integralmente | 023 ; (acoplamento) | andaime |
| `Core/Inc/usbd_conf.h` | Configuração da pilha USB | alocador estático | middleware USB | Revisado integralmente | nenhum identificado | andaime |
| `Core/Inc/usbd_desc.h` | Descritores | `HM_BL_Desc` | `usbd_desc.c` | Revisado integralmente | nenhum identificado | andaime |
| `Core/Src/board_shim.c` | Símbolos de placa, GPU, RTC | `BoardShim_*`, `HAL_GPU2D_ErrorCallback` | `main.c`, `Rtc.hpp`, cola NemaGFX | Revisado integralmente | 023, 024, 025, 048 ; divergência §5; R16-34 | efeito elétrico só na placa |
| `Core/Src/demo_backends.c` | Sensores e persistência sintéticos | backends, semeadura, `demoPumpSensors` | `sensors`, `examStore`, stores | Revisado integralmente | 004, 027, 043, 053 ; (contexto) | fluxo clínico é do Revisor 1 |
| `Core/Src/lvgl_port.c` | Driver LTDC futuro | compila vazio com `LV_USE_ST_LTDC 0` | `lv_conf.h` | Revisado integralmente | 049 | fora do ELF |
| `Core/Src/mag_uart.c` | UART4 do MAG | ISR, anel SPSC, drena, transporte | `mag.c`, `usbd_cdc_if.c` | Revisado integralmente | 023 ; R16-35; R-7 | sem bancada |
| `Core/Src/main.c` | Arranque, laço, flush, clock, falha | `main`, `flush_cb`, `SystemClock_Config`, `Error_Handler` | todos | Revisado integralmente | 004, 020, 021, 022, 023, 043, 053, 057, 058 ; R16-17, R16-32; rasgo | temporização só na placa |
| `Core/Src/stm32u5xx_hal_msp.c` | MSP global | PWR e SYSCFG | HAL | Revisado integralmente | nenhum identificado | — |
| `Core/Src/stm32u5xx_it.c` | Exceções e IRQ | `FaltaFatal`, SysTick, GPU2D, OTG_HS, DMA2D | `main.h`, HAL | Revisado integralmente | R16-31; R-1 | — |
| `Core/Src/syscalls.c` | Stubs da libc | `_close` a `_write` | newlib | Revisado integralmente | divergência §5 | — |
| `Core/Src/system_stm32u5xx.c` | CMSIS de sistema | `SystemInit`, `SystemCoreClockUpdate` | startup | Revisado integralmente | nenhum identificado | gerado pela ST |
| `Core/Src/usbd_cdc_if.c` | Porta serial virtual | envia, ganchos CDC | `mag_uart.c`, USB | Revisado integralmente | corrida do `DIEPEMPMSK` (conhecida) | andaime |
| `Core/Src/usbd_conf.c` | Cola HAL_PCD | MspInit, FIFO, LL | USB, HAL | Revisado integralmente | nenhum identificado | andaime |
| `Core/Src/usbd_desc.c` | Descritores USB | strings, serial por UID | USB | Revisado integralmente | nenhum identificado | VID/PID só do kit, como o arquivo avisa |
| `Core/Startup/startup_stm32u5g9xx.s` | Vetores e reset | `Reset_Handler`, 157 entradas | linker, `SystemInit` | Revisado integralmente | nenhum identificado | gerado pela ST |

## 5. Visão da arquitetura e dos fluxos entre módulos

### 5.1 Camadas, como estão de fato

```text
Core/ (main.c)            arranque, laço único, flush, toque, clock, falhas
  ├─ demo_backends.c      só DEMO=1: sensores sintéticos, persistência em RAM
  ├─ mag_uart.c           UART4, anel SPSC; espelho USB do kit
  └─ main_app() ──────────────────────────────────────────┐
Application/App/                                          ▼
  domínio    sensors · alarms · examFlow · examStore · examResults · examDaily
             substrates · predicted · calibration · *Store · mag · patientArchive
  telas      gui/calorimeter · testFlow · calCharts · calResults · calHome · ...
```

O desenho sugere camadas, e as dependências não as respeitam: `examFlow` navega e dirige o modelo pela tela, `sensors` pergunta à tela se o sinal presta (`calorimeterSignalOk()`), `calStore` depende de `gui/testFlow`, e 14 módulos sem tela incluem `lvgl.h` por `app.h` (AUD-CORE-APP-028). Plausibilidade, janela de 5 min, estado estacionário e energia moram em `gui/calorimeter.c`, presos à existência de um widget. Isso não produz defeito hoje, mas impede testar regra clínica sem LVGL.

### 5.2 Fluxo do exame, transição por transição

| De → para | Quem dispara | Guarda | Tela | Alarmes | Armazenamento | MAG e sensores |
|---|---|---|---|---|---|---|
| (boot) → IDLE | `SplashTask` passo 4 | nenhuma | tela inicial | contexto NONE | apaga o aviso (AUD-CORE-APP-001) | — |
| IDLE/READY/FINISHED → SETUP | cartão "Novo exame" | nenhuma; descartaria RECORDING, inalcançável | cadastro com o paciente anterior (AUD-CORE-APP-008) | PREP: sem fisiológico | nada | não encerra o MAG (N-3); história zera |
| SETUP → IDLE | Voltar do cadastro | `state == SETUP` | pilha ou inicial | NONE | nada | `magEncerraExame` inócuo |
| SETUP → (inicial, ainda SETUP) | Voltar da busca | — | **AUD-CORE-APP-018** | PREP | nada | — |
| SETUP → CALIBRATING | Continuar (segundo toque se houver pendência) | `state == SETUP` | calibração, `calRestart` | PREP | carimba calibração no fim | `0xC1`; recusa descartada |
| CALIBRATING → SETUP | Voltar | não gravando | cadastro do modelo | PREP | nada | autocal segue |
| CALIBRATING → READY | "Iniciar teste", só com 3 aprovados (sempre, P-14) | `state == CALIBRATING` | monitoração | LIVE: fisiológico e plausibilidade | nada | história recebe |
| READY → RECORDING | botão gravar | READY ou FINISHED; `examStoreBegin` | Coletando | LIVE; apaga `STORAGE_FAIL` | abre arquivo, cabeçalho com N | `0xCB` antes do arquivo (AUD-CORE-APP-017); intervalo congela; história zera |
| FINISHED → RECORDING | mesmo botão, "Novo exame" (AUD-CORE-APP-009) | idem; trava de 1 s | idem | idem | idem | sem calibrar |
| RECORDING → RECORDING | `examFlowTick` | intervalo | cronômetro | motivos na amostra | `examStoreAppend`; falha vira alarme | — |
| RECORDING → FINISHED | Salvar / Finalizar | `examStoreEnd` ok | resultado; raiz na inicial | DONE: inibe (D-1) | fecha, tira o bit aberto | `0xCF` antes de fechar (J); pendente perdido (AUD-CORE-APP-006) |
| RECORDING → FINISHED (teto) | `examFlowTick` | 24 h; repete a 1 Hz | aviso próprio, sem navegar | segue ligado (D-10) | idem | idem |
| RECORDING → IDLE | abortar + "Descartar Exame" | `state == RECORDING` | inicial | NONE | apaga o arquivo | `0xCF`; esquece o exame |
| FINISHED/READY → (mesmo) | "Retomar" | `ctx == LIVE/DONE` | monitoração | mantém | nada | — |

Estado inalcançável: nenhum dos seis. Ramos inalcançáveis pela interface:
`examFlow.c:196`, `gui/calHome.c:494-500` e o `else` de `gui/calPatients.c:119`.

### 5.3 Contextos de execução

| Contexto | Prioridade | O que roda | O que toca |
|---|---|---|---|
| Laço principal | thread | `demoPumpSensors`, `magTick`, `examTimerTick`, `magUartDrena`, `lv_timer_handler` (timers, indev, eventos, desenho, `nema_wait_irq_cl`, flush) | `hmbl` e toda a aplicação. **`hmbl` não é tocado por ISR nenhuma** |
| GPU2D / GPU2D_ER | 5 | `HAL_GPU2D_IRQHandler` e callbacks | `last_cl_id` (`volatile int`), `g_gpu2dErro` |
| UART4 | 6 | `UART4_IRQHandler` | `s_anel`, `s_escreve`, contadores; só lê `s_le` |
| OTG_HS | 7 | `HAL_PCD_IRQHandler`, USBD | `hpcd_USB_OTG_HS`, `s_usbd`, `TxState` (`__IO`). Partilha com o laço: `usbCdcEnvia` e `dev_state` (corrida do `DIEPEMPMSK` já registrada) |
| SysTick | 15 | `HAL_IncTick` | `uwTick` (leitura atômica de 32 bits) |
| Falhas | fixas | `FaltaFatal` | `g_falta`, LEDs |

Nada de 64 bits nem struct é partilhado entre ISR e laço. Nenhum `HAL_Delay` alcançável de ISR. Nenhuma ISR chama LVGL (`lv_thread_sync_signal_isr` não faz nada com `LV_OS_NONE`). A LVGL não é reentrada: `lv_timer_handler` tem dois pontos de chamada, ambos no laço (`main.c:391`, `:450`).

### 5.4 O que está correto e merece ser preservado

Cada item foi conferido no código por pelo menos um revisor.

- **Relógio único do exame, de tempo real, fora da tela:** `main.c:421-431` → `examTimerTick` (R-4). Nada anda ao entrar na tela.
- **Alarme puxado do contexto, e não empurrado:** `measuringPatient()` pergunta a `examFlowPatientConnected()`, e D-1, D-10 e D-12 convergem ali.
- **Falha ao fechar mantém a gravação e permite repetir** (`examStore.c:237-250`). **Teto de 24 h sem volta**, com repetição a 1 Hz (`examFlow.c:521-531`).
- **Sem medida, `--`** em todos os números, com janela reiniciada, energia parada e ponto vazio na curva (R16-02).
- **Formato em disco:** travas de `sizeof` e `offsetof`, nenhum enum em disco, `memcpy` em vez de cast, v1/v2/v3 com os 100 primeiros bytes idênticos travados em compilação, bit de aberto mascarado em toda comparação.
- **Stores:** magic, versão, tamanho, CRC e plausibilidade, nessa ordem, e só aplicam depois de aprovar tudo. Guardas de backend nulo em todos: `DEMO=0` não tem ponteiro nulo.
- **Anel da UART:** SPSC sem seção crítica, escrita do dado antes do índice, `ORE` limpo antes de ler.
- **Sem alocação própria:** nenhum `malloc` em `App` nem `Core`. Widgets nascem no arranque; só o painel do nitrogênio nasce e morre.
- **Limites de cópia e conversões:** `csvTexto`, `formatBR`, `fmtBR`, `syncDayRollerToMonth`, `line[512]` do CSV, entrada limitada a 1e6 em `sensors.c`.
- **Tempo:** subtrações `uint32_t` que atravessam os 49,7 dias; tempo civil em 64 bits.
- **Separação de demonstração:** o `#if HM_BL_DEMO` é limpo; só 48 símbolos mudam, nenhum em lógica de exame.
- **Hardware:** PLL1 de 160 MHz, 157 vetores idênticos ao `stm32u5g9xx.h`, só quatro IRQ habilitadas e nenhuma caindo no `Default_Handler`, UART4 em PC10/PC11 conferida contra a base do CubeMX.
- **Confirmação de apagar** captura o id no momento de perguntar; a pergunta de abortar fecha com a mudança de estado e revalida antes de descartar. São o modelo que o painel do nitrogênio deveria seguir.
- **Rigor de processo:** `tools/controle-negativo.py`, travas de compilação, o `$(error)` contra `NEMA=`.

## 6. Achados críticos e altos

**Críticos:** nenhum achado novo. Ver o resumo executivo para os riscos maiores já registrados.

**Altos:** quatro. Os três primeiros foram reproduzidos em execução.

### AUD-CORE-APP-001 — `examFlowInit()` roda depois de `examFlowCheckInterrupted()` e zera o que ela achou.

- **ID:** AUD-CORE-APP-001
- **Título:** `examFlowInit()` roda depois de `examFlowCheckInterrupted()` e zera o que ela achou.
- **Arquivo e localização:** `gui/splash.c:299` (a checagem, dentro de `SplashRestoreSaved`), `:323` (chamada síncrona em `SplashInit`), `:317` (cria o timer), `:375` (`case EXAM_FLOW_INIT: examFlowInit();`); `examFlow.c:54-65` (zera, linhas 63 e 64), `:67-84`; `gui/calHome.c:518-537` (o aviso). Bateria: `Simulador/lvglsimulator.cpp:6135-6142`, `:12370`, `:12403`.
- **Módulo:** arranque, `splash` + `examFlow`.
- **Evidência:** ordem real, conferida no fonte e no ELF:
  1. `main_app()` → `appInit()` → `SplashInit()`: `lv_timer_create(SplashTask, 20, NULL)` e, ainda na mesma chamada, `resetSettings()` → `SplashRestoreSaved()` → `examFlowCheckInterrupted()`, que grava `interruptedId` e `interruptedLastEpoch`.
  2. Só depois, dentro de `lv_timer_handler()`, `SplashTask` percorre as telas e no passo 4 chama `examFlowInit()`, cujas duas últimas atribuições são `interruptedId = 0; interruptedLastEpoch = 0;`.

  No ELF: `SplashInit` termina em `bl SplashRestoreSaved`; `SplashRestoreSaved` termina em `b.w examFlowCheckInterrupted`; `SplashTask` contém `bl examFlowInit`. `examFlowCheckInterrupted` escreve em `0x201cedc4` e `0x201cedc0`, e `examFlowInit` zera exatamente essas duas palavras, por último. `grep` no repositório: `examFlowCheckInterrupted` só tem esse chamador.

  A bateria inverte a ordem: `itReinicia()` faz `examStoreInit(); examFlowInit(); SplashRestoreSaved(); loadCalHomeScreen();`, e o comentário diz que isso é "a restauracao que o SplashInit faz". Os casos `R16-07:` passam por essa sequência, que o aparelho nunca executa. As sabotagens G11 a G13 de `tools/controles/gravacao.py` provam a regra dentro da mesma ordem invertida.

  No simulador há um segundo motivo: `examStoreInstallSimBackend()` vem depois de `main_app()` (`:12403` contra `:12370`), então no arranque normal a checagem nem encontra armazenamento.
- **Cenário:** produto com memória não volátil (RS-ARM-07). Exame contínuo gravando; falta energia ou o aparelho reinicia. Ao religar, o arquivo fica aberto no disco, `examFlowCheckInterrupted` acha o exame, e cerca de 100 ms depois (quinto tique de 20 ms do `SplashTask`) `examFlowInit` esquece.
- **Comportamento atual:** a tela inicial cai no ramo seguinte e diz "Pronto"; nada avisa que um exame foi cortado. A marca "interrompido" na lista e no CSV sobrevive, porque vem do arquivo. O firmware de hoje não manifesta, porque o armazenamento nasce vazio (P-18).
- **Comportamento esperado:** RS-ARM-10 e D-14: "a tela inicial avisa até começar outro exame". DOC-SW-03 marca ✅, e a Revisão de 16/10 dá R16-07 por corrigido.
- **Impacto potencial:** é o defeito original do R16-07, de volta: "o aparelho voltava parado e esta tela dizia Pronto". A própria revisão anotou que ele "vira alta quando entrar o R-1": o watchdog torna o reinício no meio da gravação um evento esperado. O controle do perigo P-30 está registrado como verificado e não atua.
- **Classificação:** Alto (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** caso de bateria que arranque pelo `SplashTask` de verdade, com o armazenamento já instalado e um exame aberto, e rode os tiques até `wd_splashPage == NULL`, conferindo o rótulo da tela inicial. Controle negativo: inverter a ordem. Sem simulador: ler `interruptedId` (`0x201cedc4`) por SWD depois do arranque, com um backend não volátil.
- **Recomendação:** separar "zerar a sessão" de "iniciar o módulo": `examFlowInit` não deve tocar no que veio do disco, ou `EXAM_FLOW_INIT` sai do `SplashTask` e a inicialização vai antes de `SplashRestoreSaved`. Ajustar a bateria para atravessar o arranque real. Note que `examFlowStartSetup()` também passa por `examFlowInit()` (`examFlow.c:199`): tocar em "Novo exame" e voltar apaga o aviso, antes de "começar outro exame" no sentido da D-14, enquanto o `examFlowStartRecording()` só o limpa de novo (`:314`). Decidir qual dos dois é o marco.
- **Origem:** Revisor 1 (R1-01); fundido com R2-14 (Revisor 2).
- **Consolidação:** Divergência resolvida por execução: o Revisor 2 listava o R16-07 como corrigido; o Revisor 1 mostrou que não. Reproduzido em execução na cópia do simulador (ver §15.2). Arranque real pelo `SplashTask`, com um exame aberto no disco e o backend instalado antes do `main_app()`, como em `main.c`: logo depois do `main_app()`, `examFlowInterruptedId` = 1; depois do splash, 0, e a tela inicial diz "Equipamento pronto"; a lista segue com `interrompido` = 1. Controle: chamar `examFlowCheckInterrupted()` de novo põe o aviso na tela. A variante em que o aviso também some ao tocar em "Novo exame", sem começar exame nenhum, veio do Revisor 2 e foi fundida aqui.

### AUD-CORE-APP-002 — a fonte dos gráficos (`viewExamId`, `viewSpanIdx`, `viewBack`) não é refeita ao abrir pela monitoração, e o gráfico afastado mostra as curvas de outro exame, de outro paciente.

- **ID:** AUD-CORE-APP-002
- **Título:** a fonte dos gráficos (`viewExamId`, `viewSpanIdx`, `viewBack`) não é refeita ao abrir pela monitoração, e o gráfico afastado mostra as curvas de outro exame, de outro paciente.
- **Arquivo e localização:** `gui/calCharts.c:79-80`, `:110`, `:1137-1155`, `:1157-1163`, `:238-241`, `:674-678`; `gui/calorimeter.c:1426-1429`; `gui/calResults.c:152-158`.
- **Módulo:** gráficos ampliados.
- **Evidência:** `viewExamId` só é escrito em dois lugares: `calChartsSetSource()`, cujo único chamador de produto é `trendsEvent` do resultado, e `if(viewExamId == 0u) viewExamId = examStoreRecordingId();` em `loadCalChartsScreen`. `chartTapEvent` da monitoração chama só `loadCalChartsScreen(...)`. Nada volta o `viewExamId` a zero. A bateria só não vê porque chama `calChartsSetSource(0)` à mão (`lvglsimulator.cpp:168`, `:421`, `:5539`, `:9305`, `:9588`, `:9902`), chamada que o firmware não faz.
- **Cenário:** (a) gravando o exame X, o operador toca no gráfico: `viewExamId = X`. X termina. Paciente novo, exame Y gravando. Toca no gráfico: `viewExamId` continua X. Toca no botão de janela ("1 h"): `usingFile()` fica verdadeiro, `viewTotal()` é o de X, e `fillFromFile()` desenha X. (b) Lista → resultado do exame A → Tendências: `viewExamId = A`, janela "tudo". Volta. Na monitoração do paciente B, toque no gráfico: abre direto nas curvas de A.
- **Comportamento atual:** curvas, marcas e faixas de invalidez do exame X ou A sob a monitoração de Y ou B. A tela de gráficos não diz de quem é. O rótulo diz "1 h" e o botão "ao vivo" nem aparece com `viewBack` 0.
- **Comportamento esperado:** a tela aberta pela monitoração mostra o exame da monitoração (RS-FLX-11, RS-IHM-04; `calCharts.h:33`: "0 (ou nunca chamado) = o exame em gravacao"). Mesma família de P-25 e R3-03.
- **Impacto potencial:** tendência de outro paciente lida como a do paciente no leito, durante a decisão de se o sinal presta ou se o paciente estabilizou.
- **Classificação:** Alto (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** caso de bateria sem `calChartsSetSource` manual: gravar X, abrir gráfico, finalizar, gravar Y com VO2 diferente, abrir pelo `chartTapEvent`, afastar, conferir `calChartsGasesArray()`.
- **Recomendação:** a abertura pela monitoração passa a dizer a fonte (exame da monitoração, janela e `viewBack` iniciais), e a função que recebe "0" deixa de ser opcional. Trocar o id guardado pela pergunta na hora ao `examFlow`.
- **Origem:** Revisor 2 (R2-01); fundido com R3-01 (Revisor 3).
- **Consolidação:** Reproduzido em execução na cópia do simulador (ver §15.2). Fonte zerada, grava A com VO2 200, abre pelo mesmo caminho do toque, afasta para 60 min; encerra; grava B com VO2 300; abre: último ponto **200**, de A. Controle: com `calChartsSetSource(0)` antes de abrir, **300**. Do Revisor 3: a fonte não pode ser definida dentro de `loadCalChartsScreen`, que também é a entrada do `guiBack()` (`calCharts.c:1176`); e mesmo em "10 min" o arrasto (`panBy`) anda no arquivo do exame velho.

### AUD-CORE-APP-003 — ao rever um exame salvo, o primeiro toque no botão de janela troca a curva dele pelo buffer da monitoração; o tile de energia nunca é do exame aberto.

- **ID:** AUD-CORE-APP-003
- **Título:** ao rever um exame salvo, o primeiro toque no botão de janela troca a curva dele pelo buffer da monitoração; o tile de energia nunca é do exame aberto.
- **Arquivo e localização:** `gui/calCharts.c:238-241`, `:619-636`, `:674-683`, `:685-714`, `:315-316`, `:1153-1154`, `:1054-1055`.
- **Módulo:** gráficos ampliados.
- **Evidência:** `usingFile()` é `viewBack > 0u || viewSpanIdx > 0u`, sem olhar se o exame é o ao vivo. Exame salvo abre com `viewSpanIdx = SPAN_LEVELS`; `spanEvent` faz `(idx + 1) % (SPAN_LEVELS + 1)`, ou seja, **o primeiro toque vai a 0**. Aí `mirrorTick` cai em `copySeries(...)`, que copia o buffer de `calorimeter`. No modo arquivo, `mirrorTick` retorna antes do bloco da energia: `lb_energyNow` e a curva ficam com o que o último espelho ao vivo deixou. O comentário da linha 1054 diz que "quem prescreve dieta le o total".
- **Cenário:** paciente B em monitoração. Operador abre o exame de A pela lista → Tendências → toca na janela: o gráfico passa a ser o de B, com o rótulo "10 min", sem nada dizer. Ou desliza até a energia do exame de A: lê "N kcal acumulados" do último exame visto ao vivo.
- **Comportamento atual:** dado de outro exame na tela de revisão de um exame salvo.
- **Comportamento esperado:** `usingFile()` verdadeiro sempre que o exame mostrado não é o que está gravando; o tile de energia reconstruído do arquivo, ou indisponível (`--`). RS-IHM-04: "lendo o arquivo".
- **Impacto potencial:** o total de kcal ou a curva de um paciente lidos como de outro, numa tela que não identifica o paciente.
- **Classificação:** Alto (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** gravar B com VO2 300, abrir exame salvo com VO2 200, um clique em `calChartsSpanButton()`, conferir `calChartsGasesArray()`; abrir o tile de energia e ler `lb_energyNow`.
- **Recomendação:** distinguir na fonte "exame ao vivo" de "exame salvo"; energia no modo salvo vem de soma do arquivo, ou o tile fica fora. Vale identificar paciente e exame no cabeçalho da tela.
- **Origem:** Revisor 2 (R2-02).
- **Consolidação:** Reproduzido em execução na cópia do simulador (ver §15.2). Exame salvo A (VO2 200) aberto: último ponto 200. Um toque no botão de janela: rótulo "10 min", último ponto **300**, o buffer ao vivo. O tile de energia não foi exercitado na reprodução: esse trecho segue por leitura.

### AUD-CORE-APP-004 — Não há configuração de produção; inventário do que `DEMO=0` tem e não tem (conhecido: DT-1, N-7, P-18, RS-ARM-07)

- **ID:** AUD-CORE-APP-004
- **Título:** Não há configuração de produção; inventário do que `DEMO=0` tem e não tem (conhecido: DT-1, N-7, P-18, RS-ARM-07)
- **Arquivo e localização:** `HM_BL/.cproject:43-44`, `:73-74`; `Makefile:230`; `Core/Src/main.c:323-328`, `:360-396`, `:403-405`, `:440-447`; `Core/Src/demo_backends.c:309-324`.
- **Módulo:** configuração de build.
- **Evidência:** `nm` dos dois ELF: **48 símbolos só em DEMO=1 (330.575 B), 0 só em DEMO=0**. Somem `sensorsTick`, `sensorsInit`, `sensorsSetBackend`, `examStoreInit`, `examStoreSetBackend`, `settingsStoreInstall`, `calStoreInstall`, `alarmStoreInstall`, além dos `demo*`. Tabela completa no Anexo C.
- **Cenário:** gravar `make DEMO=0`.
- **Comportamento atual:** ver Anexo C. O acréscimo aos IDs conhecidos: (a) nada valida a configuração. `#if HM_BL_DEMO` com a macro ausente vale 0, sem `#error`, e `.cproject` e Makefile têm `DEMO=1` por padrão; (b) o build oficial (DOC-SW-09 §3) não sabe gerar `DEMO=0`; quem gera é o Makefile, cujo cabeçalho diz "ESTE ARQUIVO NAO E O BUILD DO PROJETO"; (c) nenhum ponteiro nulo foi achado: todos os acessos a `be->` em `examStore`, `settingsStore`, `calStore` e `alarmStore` têm guarda antes, ou só rodam depois de `examStoreBegin` aceitar (`examStore.c:104`, `:215`).
- **Comportamento esperado:** DT-1.
- **Impacto potencial:** DOC-SW-03 RS-ARM-07, DOC-SW-11 (linhas 53-54) e N-7 já descrevem. `DEMO=0` não é um firmware de produto incompleto: é uma interface sem nenhuma entrada de dado, sem alarme de enlace.
- **Classificação:** Alto (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código (já registrado: DT-1, N-7, P-18, RS-ARM-07).
- **Como verificar:** comparar `nm -S` dos dois ELF (scripts em `D:\arquivo-capnografo\trabalho\aud-2026-10-30\guardado\r5\`).
- **Recomendação:** DT-1, somando uma guarda de compilação que exija as macros definidas e proíba `HM_BL_DEMO=1` numa configuração de liberação.
- **Origem:** Revisor 5 (R5-02).
- **Consolidação:** Conferido: `size` e `nm` dos dois ELF. Não é achado novo: entra aqui porque responde "o que impede a evolução segura". O acréscimo é a falta de guarda de compilação e o inventário do Anexo A.3.

## 7. Achados médios e baixos

### 7.1 Médios

### AUD-CORE-APP-005 — `nitroPanelClose()` não tem chamador fora de `nitroPanel.c`; a monitoração fecha Info, nota e abortar ao abrir, e não este.

- **ID:** AUD-CORE-APP-005
- **Título:** `nitroPanelClose()` não tem chamador fora de `nitroPanel.c`; a monitoração fecha Info, nota e abortar ao abrir, e não este.
- **Arquivo e localização:** `gui/nitroPanel.c:94`, `:121`, `:148` (únicos chamadores), `:153-173` (véu e caixa na PÁGINA), `:201-205` (campo já vem preenchido); `gui/calorimeter.c:3488-3499`, `:2214` (botão na `StatusBar`), `:1573-1584`, `:2626-2633`; `examFlow.c:177`.
- **Módulo:** `gui/nitroPanel`, `gui/calorimeter`, D-20.
- **Evidência:** véu e caixa são filhos de `wd_calorimeterPage`, que começa em y=40; `bt_avgToggle` e `bt_info` são filhos da barra de status, fora do véu. `loadCalorimeterScreen` tem um comentário dizendo por que fecha a nota ("metade da monitoracao coberta por um pedido de texto que ninguem mais lembra ter comecado") e não fecha este painel. `grep`: nenhuma chamada a `nitroPanelClose` em `calorimeter.c`, `calResults.c` ou `examFlow.c`. Nos casos `D-20:` da bateria não há navegação com o painel aberto.
- **Cenário:** exame A encerrado, N = 12,5. Na monitoração o operador toca no arco PROT, o painel abre com "12,5". Toca no ícone de casa da barra, sem fechar. Na tela inicial, "Novo exame": `forgetPreviousExam()` zera `urineN_dg`. Cadastra B, calibra, cai em "Pronto": o painel continua lá, com "12,5" e teclado, por cima da monitoração de B, e `saveCb` segue em `protSave`. Tocar em Salvar grava 12,5 em `hmbl.monitor.urineN_dg`, e `examStoreBegin` leva ao cabeçalho de B. O mesmo vale ao abortar pela barra com o painel aberto durante a gravação.
- **Comportamento atual:** o valor de um paciente reaparece, editável e pronto para salvar, no exame de outro, depois de o modelo já o ter esquecido.
- **Comportamento esperado:** RS-MED-12: "O nitrogênio é do exame: zera no exame novo e no cadastro novo (D-20)". O que a tela oferece tem de seguir o modelo.
- **Impacto potencial:** composição de energia (PROT) e CSV de B calculados com a urina de A, número de aparência plausível; é o perigo P-39. Pede um toque do operador, mas o campo pré-preenchido induz.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** pela bateria: abrir o painel em FINISHED, disparar `calorimeterHomeButton()`, `examFlowStartSetup()`, chegar a READY e conferir `nitroPanelIsOpen()` falso.
- **Recomendação:** `nitroPanelClose()` em `loadCalorimeterScreen`, e também em `abortEvent` e no caminho que sai para a tela inicial. Considerar cobrir a barra com o véu não é opção: a faixa de alarme mora nela.
- **Origem:** Revisor 1 (R1-03); fundido com R3-09 (Revisor 3).
- **Consolidação:** Divergência resolvida por execução: o Revisor 2 "não achou caminho" para o nitrogênio passar de um exame a outro porque olhou o modelo, que zera certo; o painel é que guarda o valor. Reproduzido em execução na cópia do simulador (ver §15.2). Exame encerrado com N 12,0; painel aberto; toque em Início: painel segue aberto; cadastro do paciente C: modelo com N = 0; ao chegar em Pronto, painel aberto, visível, com "12,0"; um toque em Salvar: modelo com 120 dg, e o cabeçalho do exame de C grava **120 dg**. É o único achado de D-20 que suja arquivo. Ficou em Médio porque exige deixar o painel aberto e confirmar; um segundo olhar pode querer subir.

### AUD-CORE-APP-006 — `examFlowFinish()` e o teto de 24 h não descarregam `markerPending` nem `pendingNote`.

- **ID:** AUD-CORE-APP-006
- **Título:** `examFlowFinish()` e o teto de 24 h não descarregam `markerPending` nem `pendingNote`.
- **Arquivo e localização:** `examFlow.c:419-439` (`examFlowFinish`, sem tratar o pendente), `:569-580` (único lugar que consome), `:351`, `:364-380` (`examFlowMarkerNote` devolve true sem gravar), `:325-327` (a gravação seguinte descarta), `:532` (teto), `:577` (retorno de `examStoreNote` descartado); `gui/calorimeter.c:1193-1195`, `:1595`.
- **Módulo:** `examFlow`, com `gui/calorimeter`.
- **Evidência:** `markerEvent` mostra `STR_MARKER_NEXT` e abre a nota. `noteSaveEvent` chama `examFlowMarkerNote(txt)`; com `markerPending` verdadeiro o texto só vai para `pendingNote` e a função devolve `true`, e a tela escreve `STR_NOTE_SAVED`, "Nota registrada". Quem grava é `examFlowTick`, na próxima amostra. `examFlowFinish` não olha nenhum dos dois.

  Variante no teto: com o painel da nota aberto, o `calorimeterStep` fecha o de abortar ao mudar de estado (`:3026-3027`), e o da nota não. O texto digitado encontra `state != EXAM_RECORDING` e cai em `STR_NOTE_FAILED`.

  Variante da R16-23: em `:371`, se a primeira nota já ocupa o espaço, a segunda é descartada inteira e a função ainda devolve `true`.

  Busca na bateria: nenhum caso marca e finaliza antes da amostra seguinte. Os casos R16-23 e R16-25 fazem `smPasso(24)` antes de `examFlowFinish()`, e os de `lvglsimulator.cpp:9057` e `:9129` dão um `examFlowTick(10000)` antes de fechar.
- **Cenário:** intervalo de 60 s. Perto do fim do exame o operador marca "paciente agitado, encerrando", digita a nota em 20 s, lê "Nota registrada" e toca em Salvar / Finalizar antes de vencer o minuto.
- **Comportamento atual:** o arquivo sai sem a marca e sem a nota. `examFlowMarkerCount()` não anda. Nenhuma mensagem. O estado pendente fica até a gravação seguinte o zerar.
- **Comportamento esperado:** RS-FLX-04: marcar um evento na próxima amostra, com nota que sai no CSV. Sem amostra seguinte, o evento confirmado na tela tem de ir ao arquivo ou a tela tem de dizer que não foi.
- **Impacto potencial:** perde-se a anotação clínica de um evento depois de confirmação positiva. O comentário de `examFlow.c:38-42` descreve exatamente o risco ("a nota se perderia calada") e cobre só dois dos três casos.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** caso de bateria: gravar, `examFlowMarker()`, `examFlowMarkerNote("x")`, `examFlowFinish()` sem tique, e procurar a nota no CSV. Repetir pelo teto.
- **Recomendação:** antes de `examStoreEnd()`, gravar uma amostra final marcada, ou ao menos `examStoreNote(elapsedMs/1000, pendingNote)`, lendo o retorno. O painel da nota fecha com a mudança de estado, como o de abortar. Em `:371`, devolver falso quando nada coube.
- **Origem:** Revisor 1 (R1-02).
- **Consolidação:** Reproduzido em execução na cópia do simulador (ver §15.2). `examFlowMarkerNote` devolveu verdadeiro, a nota não saiu no CSV, marcadores = 0. Ressalva ao R16-23: duas notas se juntam, mas a que não cabe ainda é descartada devolvendo sucesso.

### AUD-CORE-APP-007 — com `examResultsLoad` falso, a tela de resultado aparece com os números e o nome do exame de antes.

- **ID:** AUD-CORE-APP-007
- **Título:** com `examResultsLoad` falso, a tela de resultado aparece com os números e o nome do exame de antes.
- **Arquivo e localização:** `gui/calResults.c:817-831`; `examResults.c:78-86`; `gui/calorimeter.c:1408`; `gui/examList.c:229-234`.
- **Módulo:** resultado.
- **Evidência:** `if(examResultsLoad(id)) { ...; refreshAll(); }` seguido de `guiShowPage` incondicional. `examResultsLoad` recusa `sampleCount == 0`, e nada limpa os rótulos.
- **Cenário:** a memória recusa toda escrita de amostra e aceita a do cabeçalho (cheia, por exemplo), ou o aparelho caiu antes da primeira amostra. Exame com zero amostras na lista. Abrir ele, ou finalizar ele, mostra REE, RQ, % do predito e `lb_who` do último exame aberto.
- **Comportamento atual:** valores de outro exame, em cor normal, sob o resultado pedido. O botão Nitrogênio some em silêncio (`id == 0`).
- **Comportamento esperado:** o estado "sem amostras", como RS-MED-08 faz com "sem trecho válido".
- **Impacto potencial:** laudo com o número de outro paciente, com o nome dele na tela: o nome ajuda a perceber, mas só quem compara.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** abrir o exame A, depois um exame forjado com `sampleCount = 0`, e ler `calResultsReeLabel()`.
- **Recomendação:** no ramo de falha, limpar todos os campos e dizer por quê.
- **Origem:** Revisor 2 (R2-05); fundido com R1-11 (Revisor 1).
- **Consolidação:** Reproduzido em execução na cópia do simulador (ver §15.2). Com o exame A aberto, abrir o exame Z, sem amostras: a tela segue "Paciente A", REE 1390. Severidade divergente (Revisor 2 Médio, Revisor 1 Baixo): mantido Médio, porque o exame sem amostras se alcança por queda de energia antes da primeira amostra ou por memória recusando.

### AUD-CORE-APP-008 — nome, nascimento, sexo, peso e altura do paciente anterior preenchem o cadastro de um exame novo.

- **ID:** AUD-CORE-APP-008
- **Título:** nome, nascimento, sexo, peso e altura do paciente anterior preenchem o cadastro de um exame novo.
- **Arquivo e localização:** `gui/testFlow.c:847-875` (`fillFormFromModel`), `:445-471`, `:483-532`; `examFlow.c:192-206`.
- **Módulo:** cadastro, contaminação entre pacientes.
- **Evidência:** `examFlowStartSetup` esquece resumo, marcadores, nitrogênio e curvas, mas não `hmbl.patient`, que não é zerado em lugar nenhum do produto. O comentário ali diz que peso e altura "trazidos de exame para outro paciente, nao podem aparecer aqui"; `fillFormFromModel` os escreve no formulário. O aviso âmbar só existe para o que veio de `patientArchiveSelect`, e `patientArchiveForgetRestored()` acabou de ser chamado. A bateria admite o comportamento: `lvglsimulator.cpp:1632-1633`.
- **Cenário:** exame de A encerrado. "Novo exame" para B. O operador troca só o nome e toca em Continuar. Todos os campos são válidos, `flagMissing()` devolve falso, e não há aviso.
- **Comportamento atual:** o exame de B é gravado com nascimento, sexo, peso e altura de A, no cabeçalho, no CSV e no arquivo de pacientes.
- **Comportamento esperado:** cadastro novo vazio, ou com conferência como a do RS-ARM-06. O próprio comentário do `examFlow.c` pede isso. RS-FLX-11 não cita o cadastro: a regra precisa ser escrita.
- **Impacto potencial:** "% do predito" e laudo com a antropometria de outra pessoa, gravados para sempre. O REE medido não muda.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código; a regra depende de decisão de produto ou clínica.
- **Como verificar:** pelo fluxo real, dois exames seguidos, trocando só o nome; ler o cabeçalho do segundo.
- **Recomendação:** ou zerar os campos do paciente em `examFlowStartSetup`, ou, se a repetição do mesmo paciente for o caso comum, tratar o preenchido como "trazido", com a conferência que já existe.
- **Origem:** Revisor 2 (R2-03); fundido com R1-07 (Revisor 1).
- **Consolidação:** Lido. Há uso legítimo possível, repetir o mesmo paciente: por isso é decisão. O comentário de `examFlow.c:201-202` diz o contrário do que acontece.

### AUD-CORE-APP-009 — o da tela inicial leva ao cadastro; o da monitoração começa a gravar na hora, com o paciente anterior e sem calibrar.

- **ID:** AUD-CORE-APP-009
- **Título:** o da tela inicial leva ao cadastro; o da monitoração começa a gravar na hora, com o paciente anterior e sem calibrar.
- **Arquivo e localização:** `i18n.c:35`, `:271`; `gui/calHome.c:135-141`; `gui/calorimeter.c:1413`, `:2377-2380`; `examFlow.c:262-271`.
- **Módulo:** fluxo do exame, D-12.
- **Evidência:** `STR_NEW_EXAM` e `STR_NEW_EXAM_BTN` são o mesmo texto nos três idiomas. `examFlowStartRecording` aceita FINISHED, e o exame herda `hmbl.patient`, `testMode` e `examType`.
- **Cenário:** paciente A encerrado, monitoração aberta por "Retomar". Chega o paciente B. O operador conecta B e toca em "Novo exame", esperando o cadastro.
- **Comportamento atual:** a gravação começa com um toque, em nome de A, sem cadastro nem calibração. A trava da D-17 não atua: abrir a tela não conta como troca.
- **Comportamento esperado:** a D-12 pede o botão, e isto não é desvio da decisão. O que falta decidir é se ele fica com esse nome e sem pedir confirmação de paciente.
- **Impacto potencial:** exame de B gravado sob a identificação de A, com o predito de A; na busca de pacientes ele entra no histórico de A.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Depende de decisão de produto ou clínica; o comportamento está confirmado no código.
- **Como verificar:** avaliação de usabilidade (IEC 62366-1 é o que o DOC-SW-07 cita como pendente).
- **Recomendação:** rótulo distinto ("Repetir exame", "Novo exame deste paciente") ou passar pelo cadastro; decisão do RT.
- **Origem:** Revisor 1 (R1-06).

### AUD-CORE-APP-010 — a tela inicial é inalcançável em RECORDING, e o código e os documentos contam o contrário.

- **ID:** AUD-CORE-APP-010
- **Título:** a tela inicial é inalcançável em RECORDING, e o código e os documentos contam o contrário.
- **Arquivo e localização:** `gui/calorimeter.c:1573-1584`; `gui/calHome.c:17-20`, `:494-500`; `app.cpp:204-208`, `:365-370`; `examFlow.c:286-293`, `:196`; `Documentacao-SW-FW/04-ARQUITETURA.md:272-273`.
- **Módulo:** navegação e fluxo.
- **Evidência:** saídas da monitoração gravando: abortar (pergunta), finalizar, gráficos (voltam). `abortEvent` só vai à tela inicial fora da gravação. A revisão de 24/09 (§`StartSetup`) já notou que o caminho é "inalcançável gravando", mas tratou como proteção, sem olhar o que se perde. `loadCalSettingsScreen` só tem a tela inicial como origem, e `loadExamListScreen`, a tela inicial e o resultado, que só abre depois de finalizar (`grep`).
- **Cenário:** exame contínuo de 20 h. O médico quer mudar um limite de FiO2 ou o brilho.
- **Comportamento atual:** não dá sem finalizar ou descartar.
- **Comportamento esperado:** RS-ALM-04: limites "ajustáveis em tela", sem restrição de estado. O comentário de `calHome.c` descreve a saída para "consultar uma configuracao" com o exame gravando por trás; o de `examFlow.c:292` fala de "mexer no dropdown durante a gravacao"; o de `app.cpp:206` diz que o nome fica na barra porque o cabeçalho "some quando se abre ajustes ou a lista". Nada disso é alcançável.
- **Impacto potencial:** limite de alarme inadequado ao paciente fica valendo por até 24 h, ou o operador para o exame para ajustar. Em contrapartida, o isolamento elimina vários estados (intervalo mudando, relógio mudando, apagar exame). Abrir a navegação pede rever essas guardas, que hoje nunca rodam.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Depende de decisão de produto ou clínica; a inalcançabilidade está confirmada no código.
- **Como verificar:** percorrer o grafo de `guiEnter`/`load*Screen`; decisão do RT.
- **Recomendação:** decidir. Se a restrição fica, corrigir comentários e ramos mortos (`calHome.c:494-500`, `examFlow.c:196`). Se sai, um acesso só à tela de limites, sem Service nem apagar.
- **Origem:** Revisor 1 (R1-08).

### AUD-CORE-APP-011 — o limite persistido não tem vínculo com o paciente, e nada avisa na troca.

- **ID:** AUD-CORE-APP-011
- **Título:** o limite persistido não tem vínculo com o paciente, e nada avisa na troca.
- **Arquivo e localização:** `alarmStore.c:85-109`, `:157-192`; `gui/calAlarms.c:5-8`; `gui/calSettings.c:278-279`; `examFlow.c:171-190`.
- **Módulo:** alarmes.
- **Evidência:** `calAlarms.c:7`: "a gravidade e do equipamento, a fronteira e do paciente"; `calSettings.c:278`: "e ajuste por paciente". `forgetPreviousExam` não toca em `hmbl.settings.Alarms`. Não há tela, aviso ou regra de retorno ao padrão no paciente novo.
- **Cenário:** limites abertos para o paciente A, de propósito. Paciente B herda, depois de reiniciar inclusive.
- **Comportamento atual:** B é vigiado com os limites de A, sem nada dizer.
- **Comportamento esperado:** não há requisito. É decisão (D-6 não cobre).
- **Impacto potencial:** alarme que não toca para o paciente seguinte, ou que toca sem parar.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Depende de decisão de produto ou clínica; o comportamento está confirmado no código.
- **Como verificar:** leitura; ensaio de usabilidade.
- **Recomendação:** registrar a decisão: voltar ao padrão no paciente novo, mostrar os limites no cadastro, ou declarar que o limite é do serviço, e corrigir os comentários.
- **Origem:** Revisor 2 (R2-10).

### AUD-CORE-APP-012 — a escolha da equação vive numa `static` em RAM, e volta a Harris-Benedict em todo arranque, em silêncio.

- **ID:** AUD-CORE-APP-012
- **Título:** a escolha da equação vive numa `static` em RAM, e volta a Harris-Benedict em todo arranque, em silêncio.
- **Arquivo e localização:** `predicted.c:15-17`; `settingsStore.c:29-54`; `gui/calSettings.c:142-145`, `:380-400`; `gui/calResults.c:342-357`.
- **Módulo:** predito, persistência.
- **Evidência:** `settingsRecord_t` não tem campo para ela, e `predictedSelected()` não aparece em store nenhum. O comentário de `predicted.c:15` ainda a compara aos ajustes e à calibração, que têm store desde 14/08. A linha do resultado escreve "`%d%% %s`" sem o nome da equação; o CSV não traz predito.
- **Cenário:** o serviço usa ESPEN. O aparelho reinicia. O exame de ontem, aberto hoje, sai com "% do predito" por Harris-Benedict, ou "predito indisponível" se faltar dado.
- **Comportamento atual:** o mesmo exame mostra percentuais diferentes antes e depois de reiniciar, sem aviso.
- **Comportamento esperado:** RS-ARM-05 ("Ajustes... persistem entre reinícios"); `calSettings.c:213` a chama de "ajuste de EXAME".
- **Impacto potencial:** "% do predito" de equação diferente da escolhida orienta a prescrição.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** no simulador, ESPEN, sair dos ajustes, reiniciar, ler `predictedSelected()`.
- **Recomendação:** usar um byte de `pad` do `settingsRecord_t` sem mudar `sizeof`, como foi feito com o tema; mostrar o nome da equação no resultado. Decidir se a equação fica no cabeçalho do exame.
- **Origem:** Revisor 2 (R2-04).

### AUD-CORE-APP-013 — só o cabeçalho tem CRC; e o R16-28, dado por corrigido, cobre a média e a curva do resultado, mas não `calCharts` nem o CSV.

- **ID:** AUD-CORE-APP-013
- **Título:** só o cabeçalho tem CRC; e o R16-28, dado por corrigido, cobre a média e a curva do resultado, mas não `calCharts` nem o CSV.
- **Arquivo e localização:** `examStore.h:160-180`; `examStore.c:482-497`, `:874-881`; `gui/calCharts.c:413-436`, `:474-478`; `examResults.c:126`, `:163-164`.
- **Módulo:** integridade do arquivo.
- **Evidência:** `fillFromFile` soma `s->VO2`, `s->RQ`, `s->REE` sem `calFactorsIsMeasurable`, e faz `(int32_t)` da média. `fmtBR` faz `(uint32_t)(v * mult + 0.5f)`. Medido no arnês, amostra com VO2 NaN, RQ infinito e REE 3e9: a linha do CSV sai `0;3000000000;0,00;0;...`, com Motivo vazio. Sem marca de suspeita, um VO2 corrompido dentro de `±1e6` passa em qualquer conferência.
- **Cenário:** setor estragado ou bit trocado no meio do arquivo.
- **Comportamento atual:** o resultado desconta a amostra; o gráfico ampliado desenha a média contaminada, e o CSV a escreve como zero, número que parece medido. Conversão de NaN para inteiro é comportamento indefinido em C (no x86 e no ARM os valores diferem).
- **Comportamento esperado:** DOC-SW-07 P-38 diz controlado, "amostra com NaN ou infinito, que ia para a média e para a curva". O CSV deveria deixar o campo vazio com motivo, como RS-PLT-05 faz com o CV.
- **Impacto potencial:** laudo e arquivo com valor corrompido sem marca.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** o exame forjado do R16-28 aberto em `loadCalChartsScreen` e exportado.
- **Recomendação:** predicado único na leitura de amostra, em `examStoreReadSamples` ou num auxiliar, para os três leitores. CRC por amostra ou por bloco é decisão de formato: registrar para a próxima versão.
- **Origem:** Revisor 2 (R2-08); fundido com R3-05 (Revisor 3).
- **Consolidação:** R16-28 e P-38 estão dados por controlados; o controle cobre só a média e a curva do resultado. Severidade divergente (Revisor 2 Médio, Revisor 3 Baixo): mantido Médio pelo CSV, que é o que sai do aparelho. No alvo, a conversão de NaN dá 0 e a de infinito dá `INT32_MAX`, que é o valor de ponto vazio do gráfico; no PC, `INT32_MIN`: comportamento indefinido, com resultado diferente nas duas plataformas.

### AUD-CORE-APP-014 — 108 bytes reescritos em cima dos únicos 108 bytes, sem cópia; CRC que falha pula o exame em silêncio.

- **ID:** AUD-CORE-APP-014
- **Título:** 108 bytes reescritos em cima dos únicos 108 bytes, sem cópia; CRC que falha pula o exame em silêncio.
- **Arquivo e localização:** `examStore.c:84-88`, `:163`, `:204`, `:240`, `:358`, `:433-435`; `examFlow.c:75-76`; `examStore.h:296-320`.
- **Módulo:** persistência.
- **Evidência:** todo `be->write(id, 0, ...)` é no lugar. `readHeader` devolve falso com CRC errado, e `examStoreList` faz `continue` ("corrompido ou incompativel: pula"). `examFlowCheckInterrupted` pede `examStoreList(info, 1, 0)`: o exame mais recente ilegível dá zero linhas e nenhum aviso. **O caminho fechado de `examStoreSetUrineN` (D-20) é a primeira escrita depois do fechamento:** até 27/10, exame encerrado não era mais tocado.
- **Cenário:** queda de energia durante o flush de cada 60 amostras, durante `examStoreEnd`, ou ao digitar o nitrogênio num exame de ontem, com setor que fica pela metade.
- **Comportamento atual:** um exame inteiro some da lista, sem alarme e sem o aviso da D-14, com todas as amostras no arquivo. `examStoreCount()` ainda o conta, então a tela inicial e a lista divergem, e ele não pode ser apagado. Medido no arnês para corte abaixo de 108 bytes: `hdr=0`, `naLista=0`.
- **Comportamento esperado:** RS-FLX-07 ("interrompido continua legível"), RS-ARM-10. O comentário de `examStore.c:160-162` diz que perder a contagem é recuperável; perder o CRC do cabeçalho não é.
- **Impacto potencial:** perda de um exame clínico, e do aviso de que ele existiu.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Depende de hardware; a estrutura está confirmada no código.
- **Como verificar:** ensaio de corte de energia no backend de produto; no simulador, forjar cabeçalho com CRC ruim e olhar lista, contagem e arranque.
- **Recomendação:** definir no contrato do backend a atomicidade e a durabilidade exigidas; duas cópias do cabeçalho alternadas, ou reconstrução mínima a partir das amostras; contar "ilegíveis" e dizer na lista.
- **Origem:** Revisor 2 (R2-06).
- **Consolidação:** Medido pelo Revisor 2 em arnês com cópias, para corte abaixo de 108 bytes. A D-20 acrescenta a primeira escrita em exame já fechado.

### AUD-CORE-APP-015 — a recuperação pelo tamanho só sobe a contagem; arquivo menor que o cabeçalho diz parece inteiro.

- **ID:** AUD-CORE-APP-015
- **Título:** a recuperação pelo tamanho só sobe a contagem; arquivo menor que o cabeçalho diz parece inteiro.
- **Arquivo e localização:** `examStore.c:313-320`, `:407-412`, `:857`; `examResults.c:53-69`, `:154-155`; `gui/calCharts.c:410-411`; `examStore.h:296-320`.
- **Módulo:** persistência, compatibilidade v3.
- **Evidência:** `if(n > h->sampleCount) h->sampleCount = n;`. Medido no arnês, exame v3 de 130 amostras:

| corte | cabeçalho lê | contagem | ler [0..63] | ler [70..133] | exporta | na lista |
|---|---|---|---|---|---|---|
| no meio das amostras (100 inteiras) | sim | **130** | 64 | **0** | **não** | sim |
| 16.492 B, sem amostras | sim | **130** | 0 | 0 | não | sim |
| 5.000 B, nas notas | sim | **130** | 0 | 0 | não | sim |
| 108 B | sim | **130** | 0 | 0 | não | sim |
| 107, 104 ou 50 B | não | — | — | — | não | não |
- **Cenário:** backend FAT cujo cabeçalho chegou ao disco antes do tamanho do arquivo. `examBackend_t` não tem `sync`, nem diz o que `write` garante. A recuperação pelo tamanho depende disso.
- **Comportamento atual:** a lista mostra duração de 130 amostras que não existem. A média conta só o que leu, e as que faltam não entram em "descartadas". A leitura em bloco que passa do fim devolve 0 e não o pedaço (o comentário de `examStore.c:404-406` promete o contrário), então `calCharts` para no `got == 0` e perde até 59 amostras legíveis. O CSV falha inteiro: certo não dizer "Exportado" (R16-08), mas as 100 amostras boas ficam sem saída.
- **Comportamento esperado:** contagem igual ao mínimo entre cabeçalho e tamanho, num exame v2 ou v3, e o corte dito na tela e no CSV.
- **Impacto potencial:** duração e amostras mostradas sem base; exame parcial não exportável.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código; a ocorrência depende de hardware.
- **Como verificar:** cortar o arquivo no simulador, abrir a lista, o resultado, os gráficos e exportar.
- **Recomendação:** recortar a contagem pelo tamanho nas versões em que a conta vale; documentar a durabilidade exigida do `write`.
- **Origem:** Revisor 2 (R2-07).
- **Consolidação:** Medido pelo Revisor 2 em arnês com cópias.

### AUD-CORE-APP-016 — sensor que declara não confiar no que mediu continua alimentando números, curvas, janela de 5 min e energia.

- **ID:** AUD-CORE-APP-016
- **Título:** sensor que declara não confiar no que mediu continua alimentando números, curvas, janela de 5 min e energia.
- **Arquivo e localização:** `sensors.c:168-171`, `:196`; `sensors.h:53-55`, `:87-92`; `gui/calorimeter.c:2760`, `:2773-2783`, `:2910-2911`, `:2981-2989`; `examFlow.c:469-472`.
- **Módulo:** validade da medida.
- **Evidência:** `sensorsReadingCurrent()` é `linkUp && ultimaLeituraFinita`; `fault` só levanta `ALARM_TECH_SENSOR_FAIL`. Toda a regra do R16-02 pergunta a `sensorsReadingCurrent()`. A amostra sai certa, porque `examFlowWhyInvalid` olha o alarme.
- **Cenário:** o MAG entrega quadros finitos com `fault = true` por minutos.
- **Comportamento atual:** a monitoração mostra os números em cor normal e a energia soma. "Estável" é gravado na amostra se a janela encher, junto com o motivo "sensor". A faixa de alarme alta está de pé.
- **Comportamento esperado:** RS-MED-11 trata só de enlace e quadro recusado. Pela razão do requisito, e por `sensors.h:53`, quadro com `fault` também "não é medida".
- **Impacto potencial:** kcal acumulado somando valores que o sensor renega; arquivo com "Estavel = sim" e "Motivo = sensor" na mesma linha.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código; o efeito depende do contrato do MAG4.
- **Como verificar:** com o `fakeFault` da bateria (`lvglsimulator.cpp:8552`), ligar `fault` em exame e olhar `calorimeterEnergyKcal()` e a tela.
- **Recomendação:** decidir com o contrato do MAG se `fault` entra em `sensorsReadingCurrent()`; registrar em RS-MED-11. A soma da energia em amostra implausível (só `medidaAtual` a barra) é a mesma pergunta.
- **Origem:** Revisor 2 (R2-09).

### AUD-CORE-APP-017 — `magIniciaExame()` e `urineN_dg = 0` vêm antes de `examStoreBegin()`, e a falha não desfaz nenhum dos dois.

- **ID:** AUD-CORE-APP-017
- **Título:** `magIniciaExame()` e `urineN_dg = 0` vêm antes de `examStoreBegin()`, e a falha não desfaz nenhum dos dois.
- **Arquivo e localização:** `examFlow.c:271`, `:284`, `:300-304`; `mag.c:72-83`, `:85-99`; `gui/testFlow.c:1040-1044`; `gui/calorimeter.c:1413`.
- **Módulo:** `examFlow`, `mag`.
- **Evidência:** o comentário de `:273-283` conta que até 29/08 o comando saía antes da guarda de estado, e que "o analisador ficava iniciado enquanto a tela mostrava falha ao gravar". A guarda subiu, e `examStoreBegin` ficou depois do comando: o mesmo sintoma, por outra guarda.
- **Cenário:** armazenamento recusando (`be->create` ou escrita do cabeçalho). O operador toca em Iniciar. `magIniciaExame` vai a `MAG_EM_EXAME` e manda `0xCB`. `examStoreBegin` falha, a tela diz "Falha ao gravar", estado segue READY ou FINISHED. Quem desiste e vai a "Novo exame" passa por `examFlowStartSetup`, que não fecha o MAG (N-3). Na calibração, `magAutoCal()` recusa por estar em exame, `(void)` descarta, e a tela aprova sem `0xC1` ter saído.
  De FINISHED há ainda o nitrogênio: `urineN_dg` zera, e a monitoração passa a mostrar PROT `--` para um exame que tem o valor no arquivo.
- **Comportamento atual:** analisador "em exame" sem exame do lado de cá; autocalibração omitida sem aviso, até um Voltar do cadastro passar por `examFlowAbort`.
- **Comportamento esperado:** ou o exame começa inteiro, ou nada muda. RS-MAG-02: comandos emitidos "ao calibrar, iniciar, finalizar e abortar".
- **Impacto potencial:** com o MAG real, exame seguinte sem autocalibração, com a tela dizendo "aprovada". É a família J da revisão de 23/09 e o P-14, por um caminho que eles não citam.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código a sequência; depende de hardware o efeito no analisador.
- **Como verificar:** na bateria, `examStoreSimFailWrites(true)` com o MAG em PRONTO, tocar em Iniciar e conferir `magEstado()`. Na bancada com MAG, sniffer na UART4.
- **Recomendação:** abrir o arquivo primeiro; só depois `magIniciaExame()` e a limpeza do nitrogênio. Fechar o N-3 no mesmo gesto.
- **Origem:** Revisor 1 (R1-05); fundido com R2-16 (Revisor 2).

### AUD-CORE-APP-018 — o cadastro não entra na pilha de navegação, e a busca volta para a tela anterior a ele.

- **ID:** AUD-CORE-APP-018
- **Título:** o cadastro não entra na pilha de navegação, e a busca volta para a tela anterior a ele.
- **Arquivo e localização:** `gui/calPatients.c:114-120`, `:228`; `gui/testFlow.c:877-905` (sem `guiEnter`), `:544-552`, `:847-875`; `gui/guiNav.c:124-140`, `:153-161`; `gui/calHome.c:624-632`.
- **Módulo:** navegação.
- **Evidência:** tela inicial: `guiEnterRoot` deixa `s_current = loadCalHomeScreen`, profundidade 0. `loadPatientSetupScreen` não chama `guiEnter`. "Buscar paciente" → `loadCalPatientsScreen` → `guiEnter`: empilha a tela inicial. `backEvent`:
  ```c
  if(guiCanGoBack()) guiBack();
  else               examFlowEnterSetup();
  ```
  `guiCanGoBack()` é sempre verdadeiro aqui, e `guiBack` chama `loadCalHomeScreen`. O `else`, que é o caminho que o autor queria, nunca roda. Na bateria, `navExpect` cobre "cadastro → buscar" e "escolher paciente → cadastro"; o botão Voltar da busca não tem getter nem caso.
- **Cenário:** "Novo exame", digita nome e nascimento, toca em "Buscar paciente", não acha, toca em "Voltar".
- **Comportamento atual:** vai para a tela inicial, com `examFlowState() == EXAM_SETUP`. O digitado se perde, porque o formulário só vai ao modelo no Continuar e a tela é repreenchida do modelo. O painel diz "Pronto", e o estado SETUP fica sem tela. Sair por "Novo exame" recupera.
- **Comportamento esperado:** RS-IHM-05: voltar à tela anterior, o cadastro, com o que foi digitado, como `searchEvent` tenta preservar para peso e altura.
- **Impacto potencial:** retrabalho à beira do leito e cadastro refeito com pressa; combinação incoerente de estado e tela. Nada de dado clínico gravado.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** expor o botão e disparar o evento real na bateria, exigindo `visiblePageIs("paciente")`, com controle negativo.
- **Recomendação:** o cadastro e a calibração entram na pilha, ou `backEvent` chama `examFlowEnterSetup()` direto. Conferir o efeito colateral: hoje `calPatients` fica na pilha depois de escolher o paciente (`[Home, calPatients]` ao chegar na monitoração), o que é inócuo só porque a monitoração não usa `guiBack`.
- **Origem:** Revisor 1 (R1-04).
- **Consolidação:** Conferido no fonte: `guiCanGoBack()` decide, e o `else` que chamaria o cadastro não roda. Sequência não executada.

### AUD-CORE-APP-019 — o motor de alarmes foi desenhado com tempos que o tique de produção não alcança, e a verificação usa outro tique.

- **ID:** AUD-CORE-APP-019
- **Título:** o motor de alarmes foi desenhado com tempos que o tique de produção não alcança, e a verificação usa outro tique.
- **Arquivo e localização:** `Application/App/alarms.c:156-163`, `:186-187`, `:463-470`, `:491-494`; `Application/App/app.cpp:46`, `:74`, `:429-432`; `Simulador/lvglsimulator.cpp:3231-3232`, `:3343`, `:3347`.
- **Módulo:** alarmes.
- **Evidência:** `alarmTask` chama `alarmsTick(ALARM_TICK_MS)` com 100 fixo. Em `driveTone`: `step = toneOn ? PULSE_ON_MS : PULSE_OFF_MS; if(toneAccMs < step) return; toneAccMs = 0;`. Com passo de 100, 120 e 150 só são vencidos em 200. Em `alarmsTick`: `flashAccMs += dtMs; if(flashAccMs >= half) { flashAccMs = 0; ...`, sem carregar o resto, então 250 vira 300. A bateria faz `for(t = 10; ...; t += 10) alarmsTick(10);` e confere `mn == 250 && mx == 250`.
- **Cenário:** qualquer alarme de prioridade alta ou média, com o laço sem atraso nenhum.
- **Comportamento atual:** pulso de 200 ms e intervalo de 200 ms nas três prioridades (código: 150 e 120); rajada alta de 10 pulsos em cerca de 4,0 s (código implica 2,7 s); pisca de alta com meio período de 300 ms, 1,67 Hz (comentário: "~2 Hz"). Sobre isso soma-se o atraso do R16-14, que estica tudo. O comentário de `app.cpp:429-431` afirma que 100 ms basta para conduzir os dois tempos.
- **Comportamento esperado:** RS-ALM-01 exige padrão distinto e cita IEC 60601-1-8; os valores do código são 150, 120 e 250 ms. Conferir os valores resultantes contra a tabela da norma é trabalho do RT: não afirmo conformidade nem não conformidade. O que afirmo é que o número verificado não é o número que o produto produz.
- **Impacto potencial:** padrão sonoro diferente do projetado, no dia em que houver áudio (hoje "Sem backend de áudio", aberto, e o kit não tem buzzer). O pisca já está na tela hoje, e a bateria dá 250 ms para um caminho que o firmware não percorre.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código; o desvio em relação à norma depende de decisão.
- **Como verificar:** na bateria, medir com `alarmsTick(ALARM_TICK_MS)`, e não com 10. Na bancada, cronometrar o LED ou um GPIO de teste com o painel desenhando.
- **Recomendação:** tratar junto com o R16-14 (aberto): passar o delta real a `alarmsTick`, como a D-4 fez com o relógio do exame, e dar tique menor à sequência de pulsos, ou conduzi-la do laço principal, que roda a cada poucos ms. Fazer a bateria usar o mesmo tique do produto.
- **Origem:** Revisor 3 (R3-02).
- **Consolidação:** Reproduzido em execução na cópia do simulador (ver §15.2). Tique de 10 ms (o da bateria): meio período 250 ms. Tique de 100 ms (o do produto): **300 ms**. A parte do som segue por aritmética.

### AUD-CORE-APP-020 — a busca dos melhores minutos, a exportação CSV e a varredura de pacientes são síncronas no contexto do laço, e o custo cresce com o exame.

- **ID:** AUD-CORE-APP-020
- **Título:** a busca dos melhores minutos, a exportação CSV e a varredura de pacientes são síncronas no contexto do laço, e o custo cresce com o exame.
- **Arquivo e localização:** `Application/App/examResults.c:136-204` (`computeRange`, em `double`, que no M33 é por software), `:297-320`, `:322-370`, comentário em `:335-341`; `Application/App/examStore.c:609-902`, laços em `:801-834` e `:855-896`; `Application/App/patientArchive.c:50-108`; `Core/Src/main.c:402-465`.
- **Módulo:** resultado, exportação, temporização.
- **Evidência:** `for(a = 0; a + need <= nSamples; a++) { computeRange(a, a + need - 1, &t); ... }`, O(n × janela), e nada limita a duração de um exame pontual além do teto de 24 h. O tipo padrão é pontual (`hmbl.monitor.examType` zerado). `examResultsDefaultWindow` só pula a busca no contínuo. O comentário diz "no MCU sao alguns milissegundos de flash", escrito antes de existirem somas em `double`. `-Wdouble-promotion` aponta `examResults.c:166-168`.
- **Cenário:** exame pontual longo aberto na lista; ou exportação, inclusive do exame em gravação, que o código prevê (`examStore.c:696`). O operador pode abrir a lista durante uma gravação.
- **Comportamento atual:** o laço fica preso no callback. Nesse tempo não rodam `sensorsTick`, `alarmTask`, `examTimerTick`, `magUartDrena` nem desenho. O relógio do exame recupera depois (D-4), mas alarme e tela congelam, e o `alarmsTick` perde o tempo (R16-14).
  **Estimativa, não medida**, com 900 ciclos por amostra e 6.000 por janela (somas, conversões e `sqrt` em `double` por software, a 160 MHz):

  | Exame pontual a 10 s | Janela | Tempo estimado |
  |---|---|---|
  | 720 amostras (2 h) | 5 min | ~0,14 s |
  | 1.487 amostras (teto do DEMO) | 10 min | ~0,5 s |
  | 8.640 amostras (24 h) | 5 min | ~1,8 s |
  | 8.640 amostras (24 h) | 10 min | ~3,2 s |

  Exportação: no DEMO recusa em `demoExportOpen`, então não é alcançável hoje. Com pendrive ou FatFS são duas passadas com uma leitura por amostra, mais uma escrita por linha, em milhares de amostras, tudo bloqueante.
- **Comportamento esperado:** a aquisição e o alarme de um equipamento sem RTOS não podem depender de quanto dura um callback de tela. Não encontrei requisito numérico de latência; o R-4 e a D-4 mostram a intenção.
- **Impacto potencial:** segundos de alarme congelado com paciente em monitoração. Hoje limitado pelo tamanho dos exames do DEMO; cresce quando entrar o backend real (P-18), que multiplica o custo por I/O.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Hipótese a reproduzir: o custo é estimativa; a estrutura está confirmada no código.
- **Como verificar:** medir na placa com `g_perf.max_render_us`, ou um par `perf_start`/`perf_stop_us`, abrindo um exame longo semeado. Para o backend real, medir exportação com gravação em curso.
- **Recomendação:** fatiar em passos por `lv_timer` com progresso na tela, ou fazer a janela deslizante incremental, e recusar ou adiar exportação durante gravação. É decisão de arquitetura para quando existir o backend, e deve entrar nos requisitos dele.
- **Origem:** Revisor 3 (R3-03).

### AUD-CORE-APP-021 — sem toque, o aparelho segue desenhando e nada na tela diz que ele parou de aceitar comandos.

- **ID:** AUD-CORE-APP-021
- **Título:** sem toque, o aparelho segue desenhando e nada na tela diz que ele parou de aceitar comandos.
- **Arquivo e localização:** `HM_BL/Core/Src/main.c:274-279` (arranque), `:554-557` e `:563-573` (execução); `HM_BL/Application/App/alarms.h:53-60`.
- **Módulo:** arranque e entrada de toque.
- **Evidência:** no arranque, `s_toqueOk = (BSP_TS_Init(0, &ts) == BSP_ERROR_NONE);` e, falhando, só `BSP_LED_On(LED_GREEN)`. A bandeira não é reavaliada. Em execução, `lido != BSP_ERROR_NONE` cai no mesmo ramo de `RELEASED` que "nenhum dedo". Não há contador de erro. A lista `ALARM_TECH_*` não tem condição de toque.
- **Cenário:** (a) o GT911 não responde ao `BSP_TS_Init`, por falha transitória; ou (b) o cabo do toque falha com um exame gravando e um alarme ativo.
- **Comportamento atual:** a tela continua atualizando, normal. O operador não consegue silenciar, finalizar nem navegar, e a única indicação é um LED da placa, que no caso (b) nem acende. Em (a), só o reinício tenta outra vez.
- **Comportamento esperado:** decidir e documentar. Hoje a tolerância foi escolhida para acender a tela na bancada (`main.c:276-277`), e não como comportamento clínico.
- **Impacto potencial:** a perda da única entrada do aparelho, sem aviso, parece travamento e impede agir sobre alarmes.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código quanto à ausência de aviso e de nova tentativa; o efeito de uso depende de decisão.
- **Como verificar:** na bancada, soltar o flat do toque com a interface aberta e ler `g_perf.touch_us`; simular `s_toqueOk` falso por gravação de teste. A bateria do simulador não alcança este caminho.
- **Recomendação:** contar falhas consecutivas de leitura e expor o estado à aplicação; um alarme técnico próprio, se o RT assim decidir; nova tentativa limitada de inicialização. A escolha da mensagem é do RT.
- **Já registrado?** Não como risco. `ESTADO_DO_PROJETO.md:7766` registra só a tolerância. O timeout de 1000 ms do I2C está na revisão de 23/09 como candidato a trava do laço.
- **Origem:** Revisor 4 (R4-02); fundido com R3-07 (Revisor 3).
- **Consolidação:** Fundidos: o Revisor 4 viu a falha silenciosa, e o Revisor 3, a temporização. `lvgl_port.h` diz "degrada para sem toque", e o que acontece é o laço em câmera lenta: `HAL_I2C_Mem_Read` com timeout de 1000 ms por leitura (`stm32u5g9j_discovery_bus.c:846`, `:865`).

### AUD-CORE-APP-022 — o slider de brilho grava e mostra um valor que nenhum código aplica.

- **ID:** AUD-CORE-APP-022
- **Título:** o slider de brilho grava e mostra um valor que nenhum código aplica.
- **Arquivo e localização:** `HM_BL/Application/App/gui/calSettings.c:124`, `:375`, `:393`, `:395`; `HM_BL/Application/App/settingsStore.c:84`, `:171`; `HM_BL/Application/App/appDefaults.c:34`; `HM_BL/Application/App/app.h:205`, `:276`; `HM_BL/Core/Src/main.c:257`; `HM_BL/Application/App/app.cpp:642`.
- **Módulo:** ajustes, com plataforma (`main.c`, `app.cpp`).
- **Evidência:** `git grep` no commit acha `backLigth` só em `app.h`, `appDefaults.c`, `calSettings.c` e `settingsStore.c`: guardar, restaurar e mostrar. Nenhum desses usos chega a periférico. O brilho real é fixo em dois pontos: `BSP_LCD_SetBrightness(0, 100)` e `TIM15->CCR1 = 800`.
- **Cenário:** o operador abre Ajustes, leva o brilho de 70 % a 20 % e sai. O valor é gravado e volta depois do reinício.
- **Comportamento atual:** a tela diz 20 %. No kit a luz segue em 100 %. No caminho do produto, o TIM15 seguiria em 80 % de um período de 1000 e o slider tampouco o alteraria. O padrão mostrado é 70 %, que também não corresponde ao que está aplicado.
- **Comportamento esperado:** `RELATORIO_SW_FW.md:289` (SW05) lista brilho entre os ajustes oferecidos. Ajuste oferecido tem de agir, ou sair da tela. A família "ajuste que a interface oferece e o sistema ignora" está em `DOC-SW-10` §1.
- **Impacto potencial:** a tela informa um estado falso. Sem dimerização, a tela fica forte num quarto escuro, o que é questão de uso a julgar. Não afeta medida nem alarme.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** no kit, mover o slider e medir a luz ou ler `TIM3->CCR4` por SWD. Na bateria, um caso não enxerga o periférico; é preciso uma função de plataforma observável.
- **Recomendação:** criar um ponto único de aplicação do brilho, com backend por placa: `BSP_LCD_SetBrightness` no kit, que só escreve o CCR do canal 4, e TIM15 no produto. Aplicar ao carregar os ajustes e ao mover o slider.
- **Já registrado?** Parcialmente. `ESTADO_DO_PROJETO.md:7727` e `demo_backends.c:35-36` dizem que o brilho não responde no kit, e o ESTADO diz que "no produto é PWM por TIM15". O acréscimo é que esse caminho do produto também não existe no código. Não achei item no DOC-SW-10.
- **Origem:** Revisor 4 (R4-01); fundido com R5-05 (Revisor 5).

### AUD-CORE-APP-023 — `HM_BL_BOARD_DK2` promete uma configuração de produto que não existe, e sem ela o transporte do MAG some calado

- **ID:** AUD-CORE-APP-023
- **Título:** `HM_BL_BOARD_DK2` promete uma configuração de produto que não existe, e sem ela o transporte do MAG some calado
- **Arquivo e localização:** `HM_BL/Makefile:232-238`; `Core/Src/mag_uart.c:5`, `:67`, `:301`; `Core/Src/main.c:17-19`, `:20-23`, `:330-355`, `:433-438`; `Application/App/app.cpp:710-713`; `Core/Src/board_shim.c:238-239`, `:242-252`; `Application/App/mag.c:46`.
- **Módulo:** configuração de build, arranque, MAG.
- **Evidência:** o Makefile manda: "Quem criar o projeto da placa definitiva NAO define isto". O `mag_uart.c:5` diz "ESTE E O CAMINHO DO PRODUTO", mas o arquivo inteiro está sob `#if defined(HM_BL_BOARD_DK2) && !HM_BL_DIAG_LCD` (`:67`). Compilei sem a macro: **0 erro e 0 aviso** nos 11 fontes, e `mag_uart.o`, `usbd_cdc_if.o`, `usbd_conf.o`, `usbd_desc.o` saem com 0 byte. O `main.o` continua pedindo `BSP_LCD_InitEx`, `BSP_TS_Init` e `BSP_LED_*` do kit, e não referencia mais nenhum `magUart*`. Em `mag.c:46`, `if(s_tx && !s_tx(...)) s_falhasEnvio++`: sem transporte, nada é contado.
- **Cenário:** alguém cria o projeto da placa seguindo o comentário e tira a macro. O build passa limpo. `magAutoCal()`, `magIniciaExame()` e `magEncerraExame()` devolvem sucesso e o estado anda, sem um byte sair. `magFalhasEnvio()` fica em 0, e nem existe no ELF. Com `DEMO=1` a tela ainda mostra dados sintéticos.
- **Comportamento atual:** a macro liga e desliga, junto, o andaime do kit (USB) e o caminho do produto (UART do MAG), e não tira o BSP do kit. O `mag_uart.c` depende do andaime (`usbCdcPronto`, `usbCdcEnvia`, `:146`, `:210`, `:220`).
- **Comportamento esperado:** a chave de placa separa o que é do kit do que é do produto, e a falta do transporte do analisador é erro de compilação ou condição visível.
- **Impacto potencial:** na migração, um firmware que não fala com o analisador e não diz isso. Hoje está latente, porque só existe build de kit.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código (compilação sem a macro; não linkada).
- **Como verificar:** repetir `arm-none-eabi-gcc -c` sem a macro em cópia fora do repositório e `size` nos objetos; `nm main.o | grep -i mag` mostra só `magTick`.
- **Recomendação:** antes de criar o projeto da placa, separar a chave em duas (andaime × placa), tirar a dependência de USB do transporte serial, e acrescentar `#error` para placa sem transporte. `mag_uart.*` é protegido: depende de autorização.
- **Origem:** Revisor 5 (R5-01); fundido com R4-03 (Revisor 4).
- **Consolidação:** Severidade divergente, sem divergência de fato: o Revisor 5 pôs Alto (o build passa sem aviso, e o caminho do produto some); o Revisor 4 pôs Baixo (falha total, vista na primeira integração). Mantido Médio, como leitura de engenharia: é latente, mas o custo cai na integração. O que resolve a divergência é criar o projeto da placa. `magFalhasEnvio()` nem existe no ELF.

### AUD-CORE-APP-024 — `beep()` não é o alarme do produto, mas comentários e documentos dizem que é (acréscimo a "sem backend de áudio", N-5)

- **ID:** AUD-CORE-APP-024
- **Título:** `beep()` não é o alarme do produto, mas comentários e documentos dizem que é (acréscimo a "sem backend de áudio", N-5)
- **Arquivo e localização:** `Application/App/app.cpp:664-725`, em especial `:710-713`; `HM_BL/Makefile:234-237`; `Core/Src/board_shim.c:26-28`; `Application/App/audio.h:5-7`; `Application/App/alarms.c:468-469`; `Application/App/gui/splash.c:353`, `:357`, `:414`; `Documentacao-SW-FW/04-ARQUITETURA.md:45`, `:127`; `13-INTERFACE-HARDWARE.md:66`, `:106`.
- **Módulo:** alarmes, áudio.
- **Evidência:** o motor chama só `audioPulseOn/Off` (`alarms.c:468-469`). `audioSetBackend` não tem nenhum chamador no firmware nem no simulador. `beep()` só é chamado pelo splash. Ainda assim `app.cpp:710-712`: "guardar por STM32U5G9xx calaria o alarme do produto"; o Makefile repete. O `audio.h:5-7` diz que no calorímetro há um DAC e que PWM não serve; DOC-SW-04:45 e DOC-SW-13:66 dizem buzzer no TIM3 CH2; DOC-SW-04:127 diz "buzzer ou DAC".
- **Cenário:** na placa do produto, sem `HM_BL_BOARD_DK2`, o buzzer soa no bipe de arranque. Quem testa conclui que o som funciona. Nenhum alarme soa, porque o motor não passa pelo `beep()`.
- **Comportamento atual:** dois caminhos de som sem ligação. O ramo `#else` de `board_shim.c:243-251` ainda configura TIM3 com PSC=0 e ARR=999 (cerca de 160 kHz a 160 MHz, fora do audível) e não há `HAL_TIM_PWM_MspInit` nem função alternativa para o pino (`stm32u5xx_hal_msp.c` só tem `HAL_MspInit`).
- **Comportamento esperado:** um único caminho documentado para RS-ALM-01; o bipe de arranque, se existir, passa pelo mesmo backend.
- **Impacto potencial:** alarme mudo escondido por um teste de bancada que parece bom. Vale registrar junto da decisão DAC × buzzer.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** `git grep -n "beep(" `; `nm` sem `audioSetBackend`.
- **Recomendação:** decidir o hardware de som, ligar `audioSetBackend` no arranque, tirar o `beep()` ou fazê-lo usar o backend, e corrigir os comentários e os DOC-SW-04/13.
- **Origem:** Revisor 5 (R5-03).

### AUD-CORE-APP-025 — O caminho de desligar é inalcançável desde o porte, e não fecharia o exame

- **ID:** AUD-CORE-APP-025
- **Título:** O caminho de desligar é inalcançável desde o porte, e não fecharia o exame
- **Arquivo e localização:** `Application/App/gui/power.c:50-57`, `:59-67`, `:79-133`, `:91`, `:103-109`, `:111-127`; `Application/App/app.cpp:450-454`, `:436`; `Core/Src/board_shim.c:291-306`.
- **Módulo:** energia.
- **Evidência:** `powerOff`, `powerOn` e `PowerDown` descartados no linker e sem nenhuma referência (a menção em `app.cpp` é ao campo `hmbl.powerOn`). No H7 a chamada vinha do `HAL_GPIO_EXTI_Callback` (ESTADO:12019-12024), que não veio para o U5. `PowerTask` fica no ELF porque `PowerInit` cria o timer, mas ele nasce pausado e só `powerOff` o retoma. `PowerDown()` tem corpo vazio com `// TODO`.
- **Cenário:** chega o botão de energia da placa, e alguém religa `powerOff()`. Com exame gravando: nada chama `examFlowFinish`, porque `PowerDown` é vazio. Ainda: `HAL_EnableDBGStandbyMode()` (`:91`) fica no caminho de produção, e `PWR_WAKEUP_PIN2_LOW_1` usa polaridade baixa em PC13, enquanto o BSP trata o botão como ativo em nível alto (`GPIO_PULLDOWN`, `stm32u5g9j_discovery.c:361`): no kit o aparelho tenderia a acordar na hora. E `board_shim.c:291` proíbe mexer em PC13 com o LSE em uso (errata).
- **Comportamento atual:** o aparelho não tem desligamento por software. Cortar a energia cai no exame interrompido (R16-07), só útil com memória não volátil.
- **Comportamento esperado:** RS-PLT-06 (hoje 🟡 "código herdado") com desligamento que fecha o exame antes.
- **Impacto potencial:** perda do fim do exame ao desligar. Código com aparência de pronto, nunca exercitado no U5 nem coberto pelo simulador (`#ifdef QT_SIM` só zera a variável, `:83-85`).
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código (sem chamador). A polaridade errada está confirmada no UM3223 §8.4; o despertar depende de hardware.
- **Como verificar:** `git grep -n "powerOff\|PowerDown"`; na placa, entrar em Standby e medir corrente e despertar.
- **Recomendação:** tratar como trabalho novo do módulo de energia. Antes de religar: flag por ISR (o defeito de LVGL em interrupção do H7 está no ESTADO), fechar o exame, tirar o modo de depuração, rever pino e polaridade. O ramo H7 (`:111-127`) não tem mais uso.
- **Origem:** Revisor 5 (R5-04); fundido com R1-16 (Revisor 1).

### AUD-CORE-APP-026 — Fatores e referências do cilindro são editáveis e não entram em conta nenhuma; o código afirma o contrário

- **ID:** AUD-CORE-APP-026
- **Título:** Fatores e referências do cilindro são editáveis e não entram em conta nenhuma; o código afirma o contrário
- **Arquivo e localização:** `Application/App/calibration.c:187-189`; `calibration.h:30-31`; `gui/calCalib.c:176-177`, `:221-222`; `calStore.c:93-97`, `:179-184`; DOC-SW-03 RS-IHM-12 (linha 157); DOC-SW-05:236.
- **Módulo:** calibração.
- **Evidência:** `calFactorsRefO2/CO2` e `calFactorsValue` só têm leitores em `calCalib.c` (tela) e `calStore.c` (gravar). `calFactorsSet` só é chamada por `calStore.c:179`, restaurando o que foi salvo; "quem os escrever é o driver" (`calibration.h:30`) não existe. Mesmo assim `calibration.c:187-189`: "a referencia do cilindro e o DIVISOR de toda medida seguinte -- um NaN aqui contamina cada resultado do exame". O DOC-SW-05:236 acerta: "Nenhuma conta lê os fatores".
- **Cenário:** o técnico ajusta a referência de O2 na tela de serviço para o cilindro em uso, vê o valor mudar e gravar, e acredita ter calibrado. Nada muda na medida. Os 12 fatores mostram os padrões de fábrica com "dentro da faixa" para sempre.
- **Comportamento atual:** tela e persistência sem produtor nem consumidor; RS-IHM-12 consta ✅.
- **Comportamento esperado:** o estado "sem efeito até existir o MAG" dito na tela ou no requisito, como RS-IHM-02 já faz com 🟡 "cenográfica".
- **Impacto potencial:** falsa confiança numa etapa que parece metrológica. O comentário induz quem mexe a tratar esse valor como crítico para a conta, que não existe.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** `git grep -n "calFactorsRefO2\|calFactorsValue\|calFactorsSet"`.
- **Recomendação:** rebaixar RS-IHM-12 para 🟡, corrigir o comentário, e decidir com o contrato do MAG quem produz e quem consome.
- **Origem:** Revisor 5 (R5-06).

### AUD-CORE-APP-027 — `demo_backends.c` afirma ser "byte a byte" a conta do simulador; é falso desde 17/09, e a frase é uma instrução de diagnóstico para a bancada

- **ID:** AUD-CORE-APP-027
- **Título:** `demo_backends.c` afirma ser "byte a byte" a conta do simulador; é falso desde 17/09, e a frase é uma instrução de diagnóstico para a bancada
- **Arquivo e localização:** `Core/Src/demo_backends.c:18-20`, `:58-60`, `:12-13`; `Simulador/sim_stubs.cpp:36-45`, `:47-54`, `:195-204`.
- **Módulo:** demonstração.
- **Evidência:** `demo_backends.c:58-60`: "A conta e a MESMA do simulador (QtLvgl/sim_stubs.cpp) [...] se a curva no painel nao parecer a do simulador, a diferenca esta no desenho ou no painel, e nao no dado." O simulador reproduz um exame real de 56 amostras desde 22/09 (gerador até 17/09), e sem exame entrega o ar (VO2 0, CO2 0,03 %). A demonstração segue com senoide em VO2 250 o tempo todo, inclusive na tela inicial sem exame. `:12-13` ainda diz que sem ele "o enlace de sensores cai em alarme tecnico em poucos segundos", o que não vale em `DEMO=0` (o Makefile:212-215 já corrigiu; aqui não).
- **Cenário:** primeira sessão com o dev kit: o painel difere do simulador, e quem lê o comentário vai procurar defeito de desenho ou LTDC.
- **Comportamento atual:** comentário falso em arquivo protegido.
- **Comportamento esperado:** dizer que as duas fontes de dado são diferentes.
- **Impacto potencial:** tempo de bancada perdido, e comparação "painel × simulador" sem validade para curvas.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** ler os dois trechos.
- **Recomendação:** corrigir só o comentário, com a autorização que o arquivo pede; incluir o aviso no `ROTEIRO-BANCADA-1-DEVKIT.md`.
- **Origem:** Revisor 5 (R5-07).
- **Consolidação:** Arquivo protegido: corrigir só com a autorização que ele pede. Vale avisar no roteiro da bancada antes de a placa chegar.

### AUD-CORE-APP-028 — plausibilidade, janela de 5 min, estado estacionário, energia e tendências estão em `gui/calorimeter.c`, presos à existência de um widget.

- **ID:** AUD-CORE-APP-028
- **Título:** plausibilidade, janela de 5 min, estado estacionário, energia e tendências estão em `gui/calorimeter.c`, presos à existência de um widget.
- **Arquivo e localização:** `gui/calorimeter.c:2731-2735` (`if(wd_calorimeterPage == NULL) return;`), `:2762-2783`, `:2808-2811`, `:2910-2911`, `:2982-2989`, `:3131-3149`; `examFlow.c:12-13`, `:205`, `:220`, `:227`, `:241`, `:259`, `:456`, `:497`, `:564`; `sensors.c:9`, `:192`; `calStore.c:13`; `alarmStore.c:11`; `gui/testFlow.c:980-981`; `app.h:19-21`.
- **Módulo:** arquitetura.
- **Evidência:** dependências medidas por `grep`:
  - `examFlow` → `gui/calorimeter`, `gui/testFlow`, e as chamadas de navegação estão dentro da máquina de estados.
  - `sensors` → `gui/calorimeter` (`calorimeterSignalOk()` decide `ALARM_TECH_SIGNAL_BAD`).
  - `calStore` → `gui/testFlow` (o registro da última calibração é variável estática da tela).
  - `alarmStore` → `gui/calAlarms`; `settingsStore` → `gui/mdiTheme`.
  - 14 módulos sem tela incluem `app.h`, que inclui `lvgl.h` e `main.h`.

  Um bit do registro clínico, `EXAM_FLAG_STEADY`, e dois motivos de invalidez saem de estado de tela. As séries de VO2, VCO2, RQ e REE vivem no vetor do `lv_chart`.
- **Cenário:** qualquer teste de `examFlow`, `sensors` ou `calStore` sem LVGL. Ou o firmware de amanhã sem a página montada: `demoSeedExams` já contorna isso chamando `examFlowTick` sem `calorimeterModelTick`, e a semeadura grava sem janela nem plausibilidade atualizadas.
- **Comportamento atual:** não há como linkar a regra de negócio sem o LVGL e sem as telas. A bateria só existe dentro do simulador completo. Hoje isso não produz defeito funcional.
- **Comportamento esperado:** DOC-SW-01 §11.1, citado no `ESTADO`, pede teste de unidade com cobertura "nos arquivos que controlam perigo". É o que esta estrutura impede.
- **Impacto potencial:** P-05, P-06 e P-26 passam por código que só se testa por tela; 3.514 linhas misturando layout e critério clínico; revisão e mudança mais caras; o R-7 vai escrever `hmbl.sensorData` num caminho que lê de volta a GUI.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** tentar linkar `examFlow.c`, `sensors.c` e `examStore.c` num alvo de host sem LVGL: a lista de `undefined reference` é a medida da dívida.
- **Recomendação:** extrair um `monitorModel.c` sem LVGL com janela, CV, plausibilidade, energia e buffers próprios, e a tela como leitora; a navegação sai de `examFlow` para um observador de estado; `calLastEpoch` vai para `calStore` ou `calibration`; `system_t` num cabeçalho sem `lvgl.h`. Fazer antes do R-7, e em passos com a bateria verde.
- **Origem:** Revisor 1 (R1-09); fundido com R5-08 (Revisor 5).
- **Consolidação:** Recomendações divergentes: o Revisor 1 quer extrair **antes** do R-7; o Revisor 5, **depois**, para não mover duas coisas de uma vez. Não arbitrei: ver §12.3.

### AUD-CORE-APP-057 — a HAL trata como erro um BERR que a ES0595 §2.14.2 diz ser inofensivo, e o firmware transforma a falha em "dedo solto".

- **ID:** AUD-CORE-APP-057
- **Título:** a HAL trata como erro um BERR que a ES0595 §2.14.2 diz ser inofensivo, e o firmware transforma a falha em "dedo solto".
- **Arquivo e localização:** `HM_BL/Drivers/STM32U5xx_HAL_Driver/Src/stm32u5xx_hal_i2c.c:7566-7575`, `:7598-7612`; `HM_BL/Drivers/BSP/STM32U5G9J-DK2/stm32u5g9j_discovery_bus.c:865`; `HM_BL/Drivers/BSP/STM32U5G9J-DK2/stm32u5g9j_discovery_ts.c:353-355`; `HM_BL/Core/Src/main.c:563-573`.
- **Módulo:** toque, integração com a HAL.
- **Evidência:** a ES0595 rev 4 §2.14.2 diz que, em modo controlador, um bus error pode ser detectado espuriamente, que isso "has no effect on the I2C-bus transfer" e que basta limpar o BERR. A HAL faz o contrário: `I2C_IsErrorOccurred` põe `status = HAL_ERROR`, executa `I2C_RESET_CR2`, devolve o estado a READY e abandona a leitura, sem STOP e sem desligar o `PE`. A função roda em toda espera do `HAL_I2C_Mem_Read`. O RM0456 §65 define BERR como START ou STOP fora de múltiplo de nove pulsos de SCL, só proíbe mudar `NBYTES` com `START` ligado, e não define o que acontece ao zerá-lo no meio de uma leitura. O erro sobe como `BSP_ERROR_BUS_FAILURE`, depois `BSP_ERROR_COMPONENT_FAILURE`, e `touchpad_read` cai no ramo de `RELEASED`, sem contar nada.
- **Cenário:** dedo na tela, numa leitura do GT911 surge o BERR espúrio. Na hipótese mais branda, uma leitura perdida. Na pior, o periférico segue a transferência que a HAL abandonou, com o `CR2` zerado no meio e dado sem leitor no `RXDR`, e `BUSY` fica ligado.
- **Comportamento atual:** um soltar falso, que no LVGL encerra o toque em curso: arrasto interrompido, ou clique antes da hora. Com `BUSY` preso, cada leitura seguinte falha depois de esperar até 25 ms (`I2C_TIMEOUT_BUSY`), para sempre: nada reinicia o periférico.
- **Comportamento esperado:** ES0595: limpar o flag e seguir. Na aplicação, falha isolada de leitura não pode valer como soltar: repetir o último estado por uma leitura ou duas.
- **Impacto potencial:** toque que falha sem causa física, ou perda definitiva da única entrada do aparelho sem aviso. Soma-se a AUD-CORE-APP-021, e seria um gatilho que não exige dano.
- **Classificação:** Médio (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Hipótese a reproduzir: a cadeia até o `RELEASED` está confirmada no código; a frequência e o efeito no barramento dependem de hardware.
- **Como verificar:** na bancada, contar `HAL_I2C_GetError(&hbus_i2c2) & HAL_I2C_ERROR_BERR` e `BUSY` em `g_perf`, com o dedo arrastando por minutos. A frequência do erro não está na errata.
- **Recomendação:** antes de mudar qualquer coisa, medir. Se ocorrer: filtrar falha isolada em `touchpad_read`, contar falhas (como no AUD-CORE-APP-021) e recuperar o barramento pelo reset de software do I2C (`PE` em 0 por pelo menos três ciclos de APB, RM0456 §65.4.6), que `HAL_I2C_DeInit`/`Init` fazem, sem tocar na HAL, que é terceira.
- **Origem:** Revisor 4 (R4-05).
- **Consolidação:** Acrescentado na conferência contra a ES0595 rev 4. Numerado depois dos demais para não mudar os IDs já entregues.

### 7.2 Baixos

### AUD-CORE-APP-029 — sem medida de agora, `evaluate()` segue comparando o último aceito.

- **ID:** AUD-CORE-APP-029
- **Título:** sem medida de agora, `evaluate()` segue comparando o último aceito.
- **Arquivo e localização:** `alarms.c:253-266`, `:398-409`; `alarms.h:23-24`; `sensors.h:87-92`.
- **Módulo:** alarmes.
- **Evidência:** `alarms.c` não consulta `sensorsReadingCurrent()`. Em empate de prioridade vence a técnica, porque vem primeiro; sem empate, não.
- **Cenário:** FiO2 fora do limite, e então o MAG passa a mandar quadros recusados.
- **Comportamento atual:** `SIGNAL_BAD` é média, e FiO2 é alta: a faixa diz "FiO2 ..." de um valor que não existe mais, e o "+N" o conta. O alarme não cala: fica preso ao número velho.
- **Comportamento esperado:** "os últimos aceitos NÃO SÃO LEITURA" (`sensors.c:163`). É a resposta à causa errada que o P-05 descreve.
- **Impacto potencial:** operador reage ao parâmetro, e não ao sinal. Nenhum alarme some.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** caso com FiO2 baixa e quadro NaN; ler `alarmsTopMessage()`.
- **Recomendação:** decidir com a análise de risco se fisiológico é inibido sem medida, ou se a técnica sobe.
- **Origem:** Revisor 2 (R2-11).

### AUD-CORE-APP-030 — a nota entra no arquivo antes da amostra; se a amostra falha, o casamento por `t_s` para nela.

- **ID:** AUD-CORE-APP-030
- **Título:** a nota entra no arquivo antes da amostra; se a amostra falha, o casamento por `t_s` para nela.
- **Arquivo e localização:** `examFlow.c:576-579`, `:593`; `examStore.c:817-833`, `:865-872`.
- **Módulo:** CSV.
- **Evidência:** `examStoreNote(s.t_s, pendingNote)` vem antes de `examStoreAppend(&s)`. No CSV, `consumir = temNota && nt.t_s == sv.t_s`, e o cursor só anda ao casar. Medido no arnês: amostra t=50 recusada com nota pendente; notas de t=80 e t=110 **ausentes** do CSV, em "EVENTOS MARCADOS" e na coluna Nota. Também, `examStoreNote` tem o retorno ignorado ali, e a tela já disse "Nota gravada".
- **Cenário:** falha passageira de escrita com nota pendente.
- **Comportamento atual:** todas as notas seguintes saem do CSV, e os marcadores ficam sem texto; `STORAGE_FAIL` sobe pela amostra, mas nada liga a isso.
- **Comportamento esperado:** RS-FLX-04; "o que foi digitado não se engole" (`examStore.h:340-342`).
- **Impacto potencial:** anotações clínicas fora do laudo.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** como no arnês, com `examStoreSimFailWrites`.
- **Recomendação:** cursor que pula nota com `t_s` menor que o da amostra; gravar a nota depois da amostra; ler o retorno.
- **Origem:** Revisor 2 (R2-12).
- **Consolidação:** Medido pelo Revisor 2 em arnês com cópias.

### AUD-CORE-APP-031 — a exportação com setor ruim na área de notas diz "Exportado", sem as notas.

- **ID:** AUD-CORE-APP-031
- **Título:** a exportação com setor ruim na área de notas diz "Exportado", sem as notas.
- **Arquivo e localização:** `examStore.c:500-509`, `:585-591`, `:797`, `:832`, `:852`, `:894`.
- **Módulo:** CSV.
- **Evidência:** `readNote` devolve falso nos dois casos, fim e erro, e não mexe em `exportOk`.
- **Cenário:** `be->read` falha numa nota.
- **Comportamento atual:** CSV completo na aparência, sem as notas daquele ponto em diante, e `true` na saída.
- **Comportamento esperado:** RS-ARM-09: "falha no meio, na escrita ou na leitura, devolve falha".
- **Impacto potencial:** laudo sem as notas, tido por inteiro.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** `examStoreSimFailReadsFrom(id, 108)` numa exportação com notas.
- **Recomendação:** separar fim de erro.
- **Origem:** Revisor 2 (R2-13).

### AUD-CORE-APP-032 — o id do exame fechado é relido da lista, e 0 tem dois significados.

- **ID:** AUD-CORE-APP-032
- **Título:** o id do exame fechado é relido da lista, e 0 tem dois significados.
- **Arquivo e localização:** `examFlow.c:434-438`, `:532`, `:112-125`; `gui/calorimeter.c:1389-1395`; `examStore.c:433-435`.
- **Módulo:** `examFlow`.
- **Evidência:** depois de `examStoreEnd()` ter dado certo, `lastExamId = (examStoreList(info, 1, 0) > 0) ? info[0].id : 0;`, e `examStoreList` pula cabeçalho ilegível. O estado já vai a FINISHED, e a função devolve 0, "falha" pelo contrato do `.h`.
- **Cenário:** leitura falha logo depois da escrita (memória instável, a mesma condição que dispara o alarme).
- **Comportamento atual:** manual: `STR_SAVE_FAIL`, "Falha ao salvar - não saia desta tela", com o exame salvo, e o comentário "o estado continua RECORDING" fica falso. No teto: `autoFinished` não sobe, então os alarmes fisiológicos da D-10 e o aviso do P-23 somem com o paciente ligado. Com `lastExamId == 0`, `examFlowSetUrineN` grava só em RAM e devolve verdadeiro.
- **Comportamento esperado:** o id é conhecido: `examStoreRecordingId()` antes de fechar.
- **Impacto potencial:** raro, mas no pior momento; mensagem falsa e perda da D-10.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código (o caminho); hipótese a reproduzir (o efeito no teto).
- **Como verificar:** backend do simulador com leitura falhando depois do `End`.
- **Recomendação:** guardar o id antes de `examStoreEnd()`; `autoFinished` vir de "fechou", e não do id.
- **Origem:** Revisor 1 (R1-10); fundido com R2-19 (Revisor 2).

### AUD-CORE-APP-033 — `deleteDoEvent` não conversa com `examFlow`, e `lastExamId` fica pendurado.

- **ID:** AUD-CORE-APP-033
- **Título:** `deleteDoEvent` não conversa com `examFlow`, e `lastExamId` fica pendurado.
- **Arquivo e localização:** `gui/examList.c:390-417`; `examFlow.c:112-117`; `gui/calHome.c:504-516`; `gui/calorimeter.c:2630-2631`, `gui/nitroPanel.c:218`.
- **Módulo:** lista, `examFlow`.
- **Evidência:** `examStoreDelete` só recusa o exame gravando. Em FINISHED, o exame da monitoração pode ser apagado.
- **Cenário:** finaliza, volta, "Exames", apaga o último. Tela inicial segue "Teste finalizado" com "Retomar"; toque no PROT abre dizendo "Exame em formato antigo", porque `examStoreHasUrineN` falha; `interruptedId` também pode apontar para um exame apagado.
- **Comportamento atual:** estado e tela afirmam um exame que não existe; mensagem enganosa.
- **Comportamento esperado:** apagar o exame corrente leva a máquina a IDLE, ou limpa `lastExamId` e `interruptedId`.
- **Impacto potencial:** confusão, sem dado perdido além do que o operador pediu.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** sequência acima, na bateria.
- **Recomendação:** `examFlowNotifyDeleted(id)` chamado depois do `examStoreDelete`.
- **Origem:** Revisor 1 (R1-12).

### AUD-CORE-APP-034 — "agora", CV e "Estável · Sinal ok" não atualizam enquanto o painel está aberto.

- **ID:** AUD-CORE-APP-034
- **Título:** "agora", CV e "Estável · Sinal ok" não atualizam enquanto o painel está aberto.
- **Arquivo e localização:** `gui/calorimeter.c:861-892`, `:781-808`, `:734-736`; nenhuma chamada a `dailyShow` em `calorimeterStep`.
- **Módulo:** `gui/calorimeter`.
- **Evidência:** `dailyShow` só roda em `infoRefresh` (abertura) e `dailyPickEvent`.
- **Cenário:** Info aberto e esquecido por cima da monitoração durante uma gravação. O véu a 70 % cobre os números; o enlace cai ou o exame chega ao teto.
- **Comportamento atual:** segue escrito "Estável · Sinal dentro da faixa" em verde e "agora 1.850 kcal/d". A faixa de alarme, na barra, continua acesa: é ela que salva.
- **Comportamento esperado:** R16-02 tirou o valor velho de quem se diz de agora. A mesma regra vale aqui.
- **Impacto potencial:** informação velha rotulada como atual; o alarme mitiga.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** abrir Info, derrubar o enlace, conferir `calorimeterDailyStatus()`.
- **Recomendação:** chamar `dailyShow` no passo de tela enquanto visível, sem refazer a seleção do dia.
- **Origem:** Revisor 1 (R1-13).

### AUD-CORE-APP-035 — em FINISHED o histórico segue recebendo o ar, e mudar o intervalo apaga tudo.

- **ID:** AUD-CORE-APP-035
- **Título:** em FINISHED o histórico segue recebendo o ar, e mudar o intervalo apaga tudo.
- **Arquivo e localização:** `gui/calorimeter.c:2753-2754`, `:2964-2973`; `examFlow.c:186-187`, `:152-155`; `lvglsimulator.cpp:4462-4470`.
- **Módulo:** `gui/calorimeter`.
- **Evidência:** `semExame` é falso em `EXAM_CTX_DONE`, então janela e tendências andam. O caso "P-25: com o exame encerrado o historico segue recebendo, como antes" exige `lo == 0`, isto é, o ar ocupando a curva. A D-9 diz "voltar a um exame finalizado mantém as curvas dele", e o caso do P-25 só confere isso sem tempo passar.

  Segundo caminho: `examFlowSampleIntervalMs()` fora da gravação devolve o ajuste corrente; trocar o intervalo nos Ajustes em FINISHED dispara `calorimeterResetTrends()`.
- **Cenário:** finaliza às 10:00, a máscara sai, o operador volta às 10:15.
- **Comportamento atual:** a 10 s por ponto, em 10 min a janela já é só ar, sob "Teste finalizado".
- **Comportamento esperado:** D-9, RS-FLX-11. O texto pode ser o que precisa mudar.
- **Impacto potencial:** curva que não é do exame ao lado do rótulo do exame. O arquivo não muda, e a tela de resultado está certa.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código a conduta; depende de decisão qual texto vale.
- **Como verificar:** ler a decisão com o RT.
- **Recomendação:** congelar o histórico em FINISHED não encerrado pelo teto, ou reescrever a D-9.
- **Origem:** Revisor 1 (R1-14).

### AUD-CORE-APP-036 — `updateDateTime()` devolve falso e ninguém lê.

- **ID:** AUD-CORE-APP-036
- **Título:** `updateDateTime()` devolve falso e ninguém lê.
- **Arquivo e localização:** `gui/general.c:536-537`; `app.h:476-485`.
- **Módulo:** tela geral.
- **Evidência:** `hmbl.time = mktime(&new_time); updateDateTime(&new_time);`. `hmbl.time` só é escrito, nunca lido.
- **Cenário:** RTC recusa a escrita. Os seletores mostram a data pedida e a barra mostra outra; o alarme `CLOCK_UNSET` segue aceso sem explicação.
- **Comportamento atual:** silêncio. É a família "retorno de falha descartado" do DOC-SW-10.
- **Comportamento esperado:** dizer que não gravou (RS-IHM-09, RS-ALM-15).
- **Impacto potencial:** exame com hora errada ou sem data.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código; a recusa do RTC depende de hardware.
- **Como verificar:** stub de `Rtc::set_time` devolvendo falso.
- **Recomendação:** Mensagem na tela quando `updateDateTime()` falhar. Tirar o campo `hmbl.time`, mantendo a chamada a `mktime`, que preenche o `tm_wday`.
- **Origem:** Revisor 1 (R1-15).
- **Consolidação:** Recomendação corrigida na consolidação: o `mktime` **não** pode sair. Ele preenche o `tm_wday` que `Rtc::set_time` grava (`Rtc.hpp:48`). Morto é só o campo `hmbl.time`.

### AUD-CORE-APP-037 — `ageYears == 0` significa as duas coisas.

- **ID:** AUD-CORE-APP-037
- **Título:** `ageYears == 0` significa as duas coisas.
- **Arquivo e localização:** `predicted.c:57-78`, `:155`; `predicted.h:110-117`.
- **Módulo:** predito.
- **Evidência:** `if(s->ageYears > 0u && s->ageYears < PRED_AGE_MIN) return 0.0f;`. `predictedAgeAt` devolve 0 para quem tem 0 ano completo, e para nascimento no futuro (`dobValid` aceita até 2100).
- **Cenário:** nascimento há 6 meses, equação ESPEN ou Owen.
- **Comportamento atual:** sai predito de adulto.
- **Comportamento esperado:** D-18: "com a idade conhecida e abaixo de 18 anos, nenhuma das seis dá predito".
- **Impacto potencial:** "% do predito" sem sentido num caso raro para o produto.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** `predictedSelect(PRED_ESPEN)`, nascimento de seis meses atrás.
- **Recomendação:** representar "desconhecida" à parte.
- **Origem:** Revisor 2 (R2-15).
- **Consolidação:** Junto com AUD-CORE-APP-040, o R16-26 fica parcial.

### AUD-CORE-APP-038 — o R16-02 estendeu a regra à monitoração, e a origem dela ficou para trás.

- **ID:** AUD-CORE-APP-038
- **Título:** o R16-02 estendeu a regra à monitoração, e a origem dela ficou para trás.
- **Arquivo e localização:** `gui/calHome.c:573-582`.
- **Módulo:** tela inicial.
- **Evidência:** `bool up = sensorsLinkUp();`. O comentário fala em "valor velho como se fosse de agora".
- **Cenário:** enlace de pé, quadros recusados.
- **Comportamento atual:** FiO2, FeCO2 e VE do último aceito em cor normal.
- **Comportamento esperado:** `sensorsReadingCurrent()`.
- **Impacto potencial:** pequeno: fora de exame, e com alarme técnico de pé.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** quadro NaN com a tela inicial à frente.
- **Recomendação:** trocar a pergunta.
- **Origem:** Revisor 2 (R2-17).

### AUD-CORE-APP-039 — sem confirmação, ao contrário da restauração de fábrica.

- **ID:** AUD-CORE-APP-039
- **Título:** sem confirmação, ao contrário da restauração de fábrica.
- **Arquivo e localização:** `gui/calCalib.c:227-240`; `gui/calService.c:219-235`.
- **Módulo:** calibração.
- **Evidência:** `defaultsEvent` restaura e grava na hora. `calService.c` exige confirmação para limites, e diz que a calibração é "a unica coisa que so um tecnico com cilindro de gas refaz".
- **Cenário:** toque acidental na tela de fatores.
- **Comportamento atual:** fatores, data e referências voltam ao padrão, em disco.
- **Comportamento esperado:** a regra de confirmação do próprio projeto.
- **Impacto potencial:** latente: nenhuma conta lê os fatores hoje.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** leitura.
- **Recomendação:** confirmação nomeando o que se perde, antes de o driver do MAG usar os fatores.
- **Origem:** Revisor 2 (R2-18).

### AUD-CORE-APP-040 — `calorimeter.c:750` faz a conta crua do "% do predito", sem `predictedPercent()`.

- **ID:** AUD-CORE-APP-040
- **Título:** `calorimeter.c:750` faz a conta crua do "% do predito", sem `predictedPercent()`.
- **Arquivo e localização:** `Application/App/gui/calorimeter.c:746-750`; `Application/App/predicted.c:213-223`.
- **Módulo:** painel de informações da monitoração.
- **Evidência:** `(int)(med / pred * 100.0f + 0.5f)`. `predictedPercent()` existe porque "com predito de fracao de kcal o quociente nao cabe num int (D-18)", e é usado em `calorimeter.c:2884` e `calResults.c:346`. O registro de fechamento do R16-26 cita "na monitoração e no resultado".
- **Cenário:** adulto com cadastro absurdo dentro das faixas aceitas, que leve o predito a uma fração de kcal. Abre o Info.
- **Comportamento atual:** mostra o percentual absurdo que a D-18 tirou das outras duas telas ("800000 %"). Com predito ainda menor, a conversão de float para `int` sai da faixa, o que é comportamento indefinido em C (no alvo satura; no PC, não).
- **Comportamento esperado:** `--` acima de `PRED_PCT_MAX`, como em todo o aparelho.
- **Impacto potencial:** número sem sentido num painel de consulta; duas telas discordando.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** caso com o cadastro do R16-26 conferindo o texto de `lb_dEnergy`.
- **Recomendação:** usar `predictedPercent()` e omitir o `%` quando devolver -1. Vale procurar o padrão antigo em toda a árvore, o que fiz: não há outra ocorrência.
- **Origem:** Revisor 3 (R3-04).
- **Consolidação:** Conferido no fonte: linha 750. Fora dos caminhos da bateria com o verificador de comportamento indefinido.

### AUD-CORE-APP-041 — `lv_keyboard_set_map` grava em tabela global por modo, e dois teclados usam `LV_KEYBOARD_MODE_USER_1`.

- **ID:** AUD-CORE-APP-041
- **Título:** `lv_keyboard_set_map` grava em tabela global por modo, e dois teclados usam `LV_KEYBOARD_MODE_USER_1`.
- **Arquivo e localização:** `Application/App/gui/nitroPanel.c:25-30`, `:243-244`; `Application/App/gui/testFlow.c:146-151`, `:241`, `:741`; `Application/Library/lvgl/src/widgets/keyboard/lv_keyboard.c:190`, `:287-288`, `:467`.
- **Módulo:** D-20, cadastro.
- **Evidência:** `static const char * const * kb_map[10]` é único no binário; `kb_map[mode] = map;`. `testFlow.c` só instala o mapa uma vez, no `patientSetupInit`. `lv_keyboard_set_mode` relê `kb_map[mode]` em toda troca de modo.
- **Cenário:** abre o painel do nitrogênio uma vez. Depois, em Novo exame, toca em Nome e em seguida na data de nascimento.
- **Comportamento atual:** o teclado da data mostra a vírgula no lugar da barra até reiniciar. A troca só não acontece se o teclado do cadastro já estiver em `USER_1`, porque `lv_keyboard_set_mode` sai cedo com o mesmo modo. A máscara `dobMaskEvent` descarta o que não é dígito (`testFlow.c:198`), então a data continua correta; o efeito é só a tecla errada.
- **Comportamento esperado:** cada teclado com o seu mapa.
- **Impacto potencial:** visual. O mesmo mecanismo com mapas de formato diferente seria pior.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** abrir o painel, depois o cadastro, e ler `lv_buttonmatrix_get_button_text` na posição da barra. A bateria confere tamanho de tecla em `USER_1` (`lvglsimulator.cpp:5083`), não o conteúdo depois do painel.
- **Recomendação:** usar `LV_KEYBOARD_MODE_USER_2` no painel. Não há ordem de chamada que resolva bem o caso com `USER_1`.
- **Origem:** Revisor 3 (R3-06).

### AUD-CORE-APP-042 — A correção pendente de alinhamento não alcança as únicas imagens do firmware

- **ID:** AUD-CORE-APP-042
- **Título:** A correção pendente de alinhamento não alcança as únicas imagens do firmware
- **Arquivo e localização:** `Application/App/gui/lucide.c:34`, `:55`, `:76`, `:97`; `Application/Library/lv_conf.h:442`, `:446`; DOC-SW-10:88.
- **Módulo:** imagens, NemaGFX.
- **Evidência:** DOC-SW-10:88 manda ligar `LV_ATTRIBUTE_MEM_ALIGN` em 4 (lvgl#9975). Esse atributo só aparece em `Logo.c` e `battery.c`, que o linker descarta. Os únicos quatro bitmaps do ELF são `static const uint8_t map_*[324]`, sem o atributo. No ELF atual estão em `0x0806bccc`, `0x0806be10`, `0x0806bf54`, `0x0806c098`, alinhados em 4 **por coincidência**: 324 é múltiplo de 4 e vêm logo depois dos `dsc_*`.
- **Cenário:** fazer a correção, olhar os ícones, ver certo e dar o item por verificado, sem que a mudança tenha tocado neles; ou mudar o tamanho de um ícone e a coincidência acabar.
- **Comportamento atual:** alinhado sem garantia.
- **Comportamento esperado:** alinhamento declarado nos dados que vão para a GPU.
- **Impacto potencial:** cores erradas nos ícones depois de uma mudança sem relação.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código (endereços); o efeito visual depende de hardware.
- **Como verificar:** `nm` dos `map_*`; olhar os ícones com o vetor deslocado de propósito.
- **Recomendação:** usar `LV_ATTRIBUTE_MEM_ALIGN` nos quatro vetores, e passar isso no `gen.py`.
- **Origem:** Revisor 5 (R5-12).

### AUD-CORE-APP-043 — No alvo, `alarmsInit()` apaga o alarme de enlace que `sensorsInit()` acabou de levantar

- **ID:** AUD-CORE-APP-043
- **Título:** No alvo, `alarmsInit()` apaga o alarme de enlace que `sensorsInit()` acabou de levantar
- **Arquivo e localização:** `Core/Src/main.c:327`, `:358`; `Core/Src/demo_backends.c:318`; `Application/App/sensors.c:49-52`; `Application/App/app.cpp:428`; `Application/App/alarms.c:223`.
- **Módulo:** arranque, alarmes.
- **Evidência:** ordem no alvo: `demoInstallBackends()` → `sensorsInit()` → `alarmsSetCondition(ALARM_TECH_SENSOR_LINK, true)` → `main_app()` → `appInit()` → `alarmsInit()`, que zera `techActive[]`. O simulador faz o inverso: `main_app()` em `lvglsimulator.cpp:12370` e `simulateSensorsStart()`, que chama `sensorsInit()`, em `:12405` (`sim_stubs.cpp:339-358`). A bateria nunca vê a ordem do alvo. `splash.c:283-287` conhece esse risco para `LIMITS_LOST`.
- **Cenário:** hoje o efeito é nulo: `demoPumpSensors` chama `sensorsTick` e reacende em 500 ms. Com o R-7 seguindo `demo_backends.c:328` (N-7), um MAG que nunca responde não acende alarme nenhum, porque `sensorsTick` não roda.
- **Comportamento atual:** a promessa de `sensors.c:49-51` ("comeca com o enlace declarado caido") não vale no alvo.
- **Comportamento esperado:** a condição inicial sobrevive ao arranque.
- **Impacto potencial:** soma-se a N-7.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** ler `techActive` por SWD antes do primeiro tique.
- **Recomendação:** ao fazer o R-7, chamar `sensorsInit()` depois de `alarmsInit()` e rodar `sensorsTick` por relógio.
- **Origem:** Revisor 5 (R5-13).
- **Consolidação:** Conferido no fonte: `demoInstallBackends()` antes do `main_app()`, `alarmsInit()` em `app.cpp:428`.

### AUD-CORE-APP-044 — `String` e BQ: acréscimos ao item do DOC-SW-06 de 23/10

- **ID:** AUD-CORE-APP-044
- **Título:** `String` e BQ: acréscimos ao item do DOC-SW-06 de 23/10
- **Arquivo e localização:** `Application/App/powerManager.cpp:21`, `:36-58`; `Application/Library/String/String.cpp:122-128`, `:243-259`; `Documentacao-SW-FW/06-SOUP.md:134`; `Application/App/app.h:357`.
- **Módulo:** energia, dependências.
- **Evidência:** o `.map --cref` mostra `__aeabi_atexit` puxado por `powerManager.o`, e `malloc/realloc/free` por `String.o`. `String batt;` é global: o construtor faz `copy("", 0)` → `reserve(0)` → `realloc(NULL, 1)`, **antes do `main`, em todo build**, inclusive no kit. O DOC-SW-06:134 limita o problema a "só na placa do produto". `volts`, `fullCapacity`, `capacity`, `power` e `health` só são escritos (o `volts` só serve à guarda); `batt.Charging` nunca é escrito; `batt` nunca é lida. Peso no ELF: 1.376 B de código e dado, com ~7,2 KB das bibliotecas descartados pelo linker.
- **Cenário:** na placa do produto, a 1 Hz, oito ou mais transações I2C de até 100 ms dentro de `appTask`, das quais quatro alimentam campos que ninguém lê, mais a `String`.
- **Comportamento atual:** o único uso real do módulo na tela é `soc`, `current` e `valido`.
- **Comportamento esperado:** ler só o consumido.
- **Impacto potencial:** alocação dinâmica sem necessidade antes do `main` (ver `_sbrk` sem limite, P-20) e bloqueio do laço na placa.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código (o bloqueio é conta, não medida).
- **Como verificar:** ponto de parada em `_sbrk` antes do `main`.
- **Recomendação:** o item 5 da lista (tirar a `String`), mais tirar as leituras sem consumidor. Sem a `String`, conferir no cref se `malloc` sai do ELF: `mprec`, `tzset_r` e `nano-svfprintf` também o referenciam.
- **Origem:** Revisor 5 (R5-11).

### AUD-CORE-APP-045 — Cinco formatadores decimais e duas tabelas de calendário

- **ID:** AUD-CORE-APP-045
- **Título:** Cinco formatadores decimais e duas tabelas de calendário
- **Arquivo e localização:** `Application/App/examStore.c:482`; `gui/calorimeter.c:2475`; `gui/calResults.c:70`; `gui/calCalib.c:81`; `gui/calHome.c:111-116`; `gui/general.c:384`; `civilTime.c:16`, `:24`.
- **Módulo:** apresentação.
- **Evidência:** `calHome.c:111` diz "E A TERCEIRA COPIA"; hoje são cinco. O arredondamento `v * mult + 0.5f` é igual em todas (a família está coerente), com duas diferenças: `formatBR` põe milhar e `fmt1` não, então o mesmo REE sai "1.850" na monitoração e "1850" no resultado (`calResults.c:304`); `fmt1` não trata negativo. `general.c:384` reimplementa o `civilDaysInMonth` que `testFlow.c:410` já usa. O CV duplicado é o conhecido M-3.
- **Cenário:** valor igual, grafia diferente entre telas do mesmo exame. Negativo em `fmt1` exigiria amostra válida negativa, que a plausibilidade não deixa passar: não achei caminho real.
- **Comportamento atual:** inconsistência visual; correção de arredondamento teria de ser feita em cinco lugares.
- **Comportamento esperado:** uma função, com opção de milhar (o CSV não usa, de propósito).
- **Impacto potencial:** pequeno; custo de manutenção.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** capturas de monitoração e resultado com REE acima de 1.000.
- **Recomendação:** um formatador comum em `App/`, com caso de bateria que compare tela e CSV. A grafia do resultado é decisão de interface.
- **Origem:** Revisor 5 (R5-14).

### AUD-CORE-APP-046 — Campos do modelo que não fazem o que o nome e o comentário dizem

- **ID:** AUD-CORE-APP-046
- **Título:** Campos do modelo que não fazem o que o nome e o comentário dizem
- **Arquivo e localização:** `Application/App/app.h:316-317`, `:232-235`, `:237`, `:242-243`, `:306-312`, `:357`, `:76`, `:582`; `appDefaults.c:22`, `:38-41`; `gui/general.c:536`.
- **Módulo:** modelo (`system_t`).
- **Evidência:** `monitor.recording` ("Gravacao em curso") e `monitor.showAverage` nunca lidos nem escritos; `EtCo2`, `Spo2`, `*Wave`, `PR`, `iginore*` idem; `sensorSpO2`/`sensorCO2` só escritos, e o argumento de `appDefaults.c:38-41` ("ler lixo deles seria pior") não se sustenta: ninguém lê, e `hmbl` está em `.bss`. `STR_PATIENT_NAME_SIZE` (64) sem uso, ao lado de `name[50]`.
- **Cenário:** quem precisa saber se há gravação lê `hmbl.monitor.recording`, documentado, e recebe sempre `false`: o tipo de erro que o R-2 tirou.
- **Comportamento atual:** campos mortos com aparência de contrato.
- **Comportamento esperado:** uma fonte só (`examFlowState`).
- **Impacto potencial:** decisão errada em código novo.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** apagar numa cópia e compilar firmware e simulador.
- **Recomendação:** remover. Antes: `sensor_t` indexa `Alarms[]`, e `appDefaults.c:22` depende da ordem do enum para o FR máximo ligado (DOC-SW-05:108). Mudar o enum muda esse padrão, que é decisão do RT. O `alarmStore` grava por linha da tabela (`alarmStore.c:102-105`), a conferir se o id vai no registro.
- **Armadilha na remoção:** `hmbl.time = mktime(&new_time)` parece morto, e o campo é. **A chamada não é:** o `mktime` preenche `tm_wday`, que `Rtc::set_time` usa em `sDate.WeekDay` (`Rtc.hpp:49`). Tirar a linha grava dia da semana 0.
- **Origem:** Revisor 5 (R5-15); fundido com R1-17 (Revisor 1).
- **Consolidação:** Fundidos. A tabela de donos do `hmbl` veio do Revisor 1: a suspeita de divergência entre `hmbl.monitor.recording`, `examFlow` e `examStore` **não se confirma**: o campo está morto, e os dois "gravando" reais andam juntos. Armadilha: `hmbl.time` é morto, a chamada ao `mktime` não é.

### AUD-CORE-APP-047 — A tela de licenças não cobre tudo o que o ELF leva, e rotula o CMSIS errado

- **ID:** AUD-CORE-APP-047
- **Título:** A tela de licenças não cobre tudo o que o ELF leva, e rotula o CMSIS errado
- **Arquivo e localização:** `Application/App/gui/calLicenses.c:125-128`, `:28-29`; `calLicenses.h:5-10`; DOC-SW-03 RS-IHM-10; `06-SOUP.md:33`, `:35`, `:36`.
- **Módulo:** licenças.
- **Evidência:** `calLicenses.h:7-9` afirma que sem o aviso a distribuição está em desacordo. Estão no ELF e fora da tela: STM32 USB Device Library (S-09, "licença do pacote"; em `usbd_*`), newlib-nano (S-10), TLSF (`lv_tlsf_*`, BSD, `lv_tlsf.h:18`), o printf embutido do LVGL (MIT, `LV_USE_STDLIB_SPRINTF` = `LV_STDLIB_BUILTIN`, com `lv_vsnprintf_inner` no ELF), e a fonte Montserrat 14 (`lv_font_montserrat_14`, fallback em `tt_font.c:209`, de licença própria). O bloco "STM32Cube HAL / CMSIS" diz BSD-3 para tudo, mas `core_cm33.h` é Apache-2.0 (o S-07 registra isso). Montserrat e TLSF também não constam do DOC-SW-06.
- **Cenário:** verificação de conformidade da distribuição.
- **Comportamento atual:** lista incompleta, com RS-IHM-10 em ✅.
- **Comportamento esperado:** lista igual ao que o binário leva; escopo decidido pelo jurídico.
- **Impacto potencial:** legal, não clínico.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Fortemente sustentado; a obrigação depende de análise jurídica.
- **Como verificar:** cruzar `nm` com os cabeçalhos de licença.
- **Recomendação:** incluir no escopo do DT-3 e atualizar o DOC-SW-06.
- **Origem:** Revisor 5 (R5-16).

### AUD-CORE-APP-048 — Comentários de arranque e de placa que afirmam o contrário do código

- **ID:** AUD-CORE-APP-048
- **Título:** Comentários de arranque e de placa que afirmam o contrário do código
- **Arquivo e localização:** `Core/Src/board_shim.c:18-20`, `:30-34`, `:192-198`, `:235-236`, `:281-282`; `Core/Inc/main.h:125-126`; `Application/Library/lv_conf.h:1037`; `Application/Drivers/Rtc/Rtc.hpp:31-32`; `Application/App/app.cpp:548-550`, `:553-557`, `:643`; `Application/App/app.h:191-195`; `HM_BL/Makefile:277-278`, `:298-303`; `Application/App/sensors.c:84-86`.
- **Módulo:** transversal.
- **Evidência:** 1. `board_shim.c:18` e `main.h:125`: PRH_EN e LTDC_EN seriam "pinos livres"; `board_shim.c:164-173` e `main.h:128` dizem que PD0 e PD1 são LCD_B4 e LCD_B5.
  2. `board_shim.c:30-34`: `hi2c1/hi2c4` "inicializados vazios" (ninguém os inicializa, e `hi2c1` nem está no ELF); `huart4/huart7` "sensores de gas", com o dado simulado em "App/sensors.c" (os dois foram descartados pelo linker, o MAG usa `s_uart` próprio, e o dado sintético está em `demo_backends.c`).
  3. `board_shim.c:195-197` diz que TIM15 e TIM3 rodam, e no kit o TIM3 não é configurado ali; `:235` diz que no kit "nao e tocado por ninguem", mas `app.cpp:643` escreve `TIM3->CCR2 = 200` sem guarda (inofensivo: o canal 2 não está habilitado).
  4. `lv_conf.h:1037`: "ele nunca rodou em silicio"; o NeoChrom rodou (`GRAVAR-3-COM-GPU.bat`, 02/09, ESTADO:4044-4045; DOC-SW-13 §4). Afirmação velha que a família do DOC-SW-10 §5 descreve.
  5. `Rtc.hpp:31-32` e `app.cpp:548`: struct zerada seria o que o RTC entrega ao perder o domínio de backup; R16-11 e `app.cpp:553-557` dizem 01/01/2000, com struct zerada só com LSE em falha. O `board_shim.c:281-282` repete o texto antigo.
  6. `app.h:191-195`: cita `setAlarms.c`, que não existe, e diz que a tela só expõe EtCO2/SpO2/FR/PR; `calAlarms.c:61-67` expõe as de calorimetria.
  7. `Makefile:277-278` manda editar `lv_conf.h` também; `:298-303` diz que um flag só basta.
  8. `sensors.c:84-86`: "a coleta de urina de 24 h nao acontece a beira do leito" convive com o D-20; o ponto aberto está no DOC-SW-10:111.
- **Cenário:** quem porta a placa ou faz a bancada confia no comentário. O item 4 pode desviar o diagnóstico de GPU; o item 5 confunde a análise de R16-11.
- **Comportamento atual:** texto divergente, sem efeito em execução.
- **Comportamento esperado:** comentário igual ao código.
- **Impacto potencial:** erro de diagnóstico.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** ler cada par citado.
- **Recomendação:** corrigir em lote, procurando o valor antigo, como o processo do projeto já pede.
- **Origem:** Revisor 5 (R5-09).

### AUD-CORE-APP-049 — DOC-SW-05 descreve um `lvgl_port.c` que compila vazio, e contradiz a si mesmo

- **ID:** AUD-CORE-APP-049
- **Título:** DOC-SW-05 descreve um `lvgl_port.c` que compila vazio, e contradiz a si mesmo
- **Arquivo e localização:** `Documentacao-SW-FW/05-PROJETO-DETALHADO.md:307`, `:308`, `:71-74`, `:106` × `:117`, `:109-110`, `:205`, `:253`; `04-ARQUITETURA.md:93`; `13-INTERFACE-HARDWARE.md:104`, `:107`; `Core/Src/lvgl_port.c:24`.
- **Módulo:** documentação.
- **Evidência:** `:307` "`lvgl_port.c` | ligação do LVGL ao LTDC (flush, dois framebuffers)", mas `lvgl_port.c` está sob `#if LV_USE_ST_LTDC` e o `flush_cb` mora em `main.c:476`; `:71` dá por aberto o R-5 que `:64-66` descreve corrigido; `:117` "a FR é julgada em qualquer modo" contra `:106` e D-2; referências de linha velhas (`alarms.c:87-94`, hoje `techRule`; `examFlow.c:208-212`, hoje `:284`; `examStore.c:223-229`). DOC-SW-13:104 mantém "pinos livres".
- **Cenário:** quem estuda o desenho procura o flush no arquivo errado, ou reabre R2-02.
- **Comportamento atual:** documento desalinhado, com "Base: c556901" e texto de 27/10 misturados.
- **Comportamento esperado:** documento igual ao código, com a base declarada correta.
- **Impacto potencial:** erro de manutenção; fragilidade como registro de projeto.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** comparar os trechos.
- **Recomendação:** corrigir, e citar função em vez de número de linha, que envelhece (`app.cpp:447` também cita `:96` e `:331`).
- **Origem:** Revisor 5 (R5-10).

### AUD-CORE-APP-058 — nada espera a recarga do quadro anterior antes de escrever no registrador sombra, regra explícita do manual.

- **ID:** AUD-CORE-APP-058
- **Título:** nada espera a recarga do quadro anterior antes de escrever no registrador sombra, regra explícita do manual.
- **Arquivo e localização:** `HM_BL/Core/Src/main.c:502-507`, `:303`; `HM_BL/Application/Library/lv_conf.h:137`; `HM_BL/Drivers/STM32U5xx_HAL_Driver/Src/stm32u5xx_hal_ltdc.c:1518-1530`.
- **Módulo:** display, LTDC.
- **Evidência:** RM0456 §43.4 e §43.7.6: "The shadow registers must not be modified again before the reload is done", e o `VBR` é limpo só pelo hardware, depois da recarga. O `flush_cb` faz `Reload(NONE)`, `SetLayerAddress`, `Reload(VERTICAL_BLANKING)` e `lv_display_flush_ready`, sem ler `LTDC->SRCR`. `HAL_LTDC_Reload` escreve o `SRCR` e volta sem esperar. O LVGL redesenha a cada 16 ms (`LV_DEF_REFR_PERIOD`), e o painel faz um quadro a cada 15,98 ms: não há folga entre os dois.
- **Cenário:** quadro pesado seguido de quadro leve. O primeiro desenha por 12 ms e faz o flush em t = 12 ms. O segundo começa em t = 16 ms, desenha por 1 ms e faz o flush em t = 17 ms. Os dois ficam a 5 ms um do outro: se o apagamento vertical não cair entre eles, o segundo escreve com a recarga do primeiro pendente.
- **Comportamento atual:** o registrador sombra é reescrito com a recarga pendente. O manual proíbe e não define o resultado. O provável é um quadro que nunca aparece, somado ao rasgo já registrado: o LVGL recebe `flush_ready` e passa a desenhar no buffer que o LTDC ainda varre.
- **Comportamento esperado:** não escrever antes de o `VBR` baixar.
- **Impacto potencial:** só visual: quadro pulado ou rasgo. Sem efeito em dado nem em alarme. Fica mais provável quanto mais perto dos 60 quadros, que é a meta da bancada.
- **Classificação:** Baixo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código a falta de espera; depende de hardware o efeito na tela.
- **Como verificar:** contar em `g_perf` quantas vezes `LTDC->SRCR & LTDC_SRCR_VBR` já está ligado ao entrar no `flush_cb`, alternando tela cheia e tela parada.
- **Recomendação:** chamar `lv_display_flush_ready` na interrupção de recarga do LTDC, o que resolve também o rasgo: `HAL_LTDC_Reload` já liga `LTDC_IT_RR` no periférico, e falta o `LTDC_IRQn` no NVIC. Esperar o `VBR` dentro do `flush_cb` é mais simples, mas prende o laço até 16 ms. Decidir junto com o roteiro dos 60 quadros.
- **Origem:** Revisor 4 (R4-06).
- **Consolidação:** Acrescentado na conferência contra o RM0456 rev 7. É o mesmo mecanismo do rasgo do backlog, agora com uma regra explícita do manual.

### 7.3 Informativos

### AUD-CORE-APP-050 — `examFlowEnterSetup`, `EnterCalibration` e `EnterMonitoring` aceitam qualquer origem que não seja RECORDING.

- **ID:** AUD-CORE-APP-050
- **Título:** `examFlowEnterSetup`, `EnterCalibration` e `EnterMonitoring` aceitam qualquer origem que não seja RECORDING.
- **Arquivo e localização:** `examFlow.c:208-242`; `Documentacao-SW-FW/04-ARQUITETURA.md:259-274`.
- **Módulo:** `examFlow`.
- **Evidência:** o DOC-SW-04 §6 já declara isso (conhecido; item I da revisão de 23/09). Acréscimo desta auditoria: de FINISHED, `EnterCalibration` + `CalibrationPassed` leva a READY sem zerar nitrogênio nem curvas; `EnterMonitoring` de SETUP pula a calibração. Nenhum dos dois é alcançável pelas telas hoje, e `resumeEvent` guarda o segundo.
- **Cenário:** só por chamada nova, atalho do simulador ou tela futura.
- **Comportamento atual:** RS-FLX-01 fala das transições do diagrama; a função aceita mais.
- **Comportamento esperado:** Ver o comportamento atual.
- **Impacto potencial:** o AUD-CORE-APP-010, se reaberto, muda exatamente isso.
- **Classificação:** Informativo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** tabela de transição contra chamadas.
- **Recomendação:** guarda na função, por tabela, com `LV_LOG`/contador em vez de silêncio.
- **Origem:** Revisor 1 (R1-18).

### AUD-CORE-APP-051 — o campo que "permite crescer o cabeçalho sem quebrar leitores" não é consultado.

- **ID:** AUD-CORE-APP-051
- **Título:** o campo que "permite crescer o cabeçalho sem quebrar leitores" não é consultado.
- **Arquivo e localização:** `examStore.h:187`; `examStore.c:116`, `:50-54`.
- **Módulo:** formato.
- **Evidência:** `headerSize` só é gravado; o tamanho sai da versão.
- **Cenário:** um exame v3 com `headerSize` errado e CRC certo é lido igual.
- **Comportamento atual:** a versão manda, e funciona. A promessa do comentário não existe: foi preciso subir a versão.
- **Comportamento esperado:** comentário fiel, ou conferência.
- **Impacto potencial:** nenhum hoje.
- **Classificação:** Informativo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** leitura.
- **Recomendação:** ajustar o comentário.
- **Origem:** Revisor 2 (R2-20).

### AUD-CORE-APP-052 — a trava da matriz de temas é tautológica.

- **ID:** AUD-CORE-APP-052
- **Título:** a trava da matriz de temas é tautológica.
- **Arquivo e localização:** `Application/App/gui/mdiTheme.c:233`, `:239-243`.
- **Módulo:** temas.
- **Evidência:** `s_temas` é declarada `[THEME_COUNT][T_COUNT]`, e o assert compara `sizeof(s_temas)` com o mesmo produto. Tabela escrita à mão com linha faltando passa, com `{0,0,0}`, que é o defeito que o comentário `:239-241` diz cercar.
- **Cenário:** alguém volta a escrever a tabela à mão.
- **Comportamento atual:** a proteção real é a X-macro (valor ausente não compila); o assert não acrescenta nada.
- **Comportamento esperado:** ou uma trava que distinga, ou nenhum comentário dizendo que ela existe.
- **Impacto potencial:** nenhum hoje. É uma afirmação de verificação que não verifica.
- **Classificação:** Informativo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** apagar uma célula numa cópia e compilar: passa.
- **Recomendação:** remover o assert ou reescrever o comentário.
- **Origem:** Revisor 3 (R3-08).

### AUD-CORE-APP-053 — posição dos framebuffers e do pool muda com o build.

- **ID:** AUD-CORE-APP-053
- **Título:** posição dos framebuffers e do pool muda com o build.
- **Arquivo e localização:** `HM_BL/Core/Src/main.c:76-77`; `HM_BL/STM32U5G9ZJTXQ_FLASH.ld:127-149`; `.map` e `nm` dos dois ELF; `HM_BL/Docs/ROTEIRO-BANCADA-1-DEVKIT.md:59-68`.
- **Módulo:** linker e memória.
- **Evidência:** | Símbolo | `DEMO=1` | SRAM | `DEMO=0` | SRAM |
|---|---|---|---|---|
| FB2 | `0x20050BC0` | 1, 2 e 3 | `0x20000880` | 1 |
| FB1 | `0x2010C3C0` | 3 e 5 | `0x200BC080` | 1, 2 e 3 |
| pool LVGL | `0x201D9AE4` | 5 | `0x20189798` | 3 e 5 |
| `_ebss` | `0x2025A1FC` | | `0x20209EB4` | |
| RAM livre | 613.892 B | | 942.412 B | |
- **Cenário:** a bancada mede B0 a B7 em `DEMO=1`, e o DT-1 cria o build de produção depois.
- **Comportamento atual:** a posição é consequência da ordem de link. O ROTEIRO já suspeita que o arranjo de RAM mudou o desempenho do pacote A, e compara Makefile com CubeIDE, mas não `DEMO=0`.
- **Comportamento esperado:** arranjo fixo ou, ao menos, medido na configuração que será entregue.
- **Impacto potencial:** um número de quadros aprovado na bancada pode não valer para o binário de produção. Não é defeito de funcionamento.
- **Classificação:** Informativo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código por `nm`; o efeito no desempenho depende de hardware.
- **Como verificar:** repetir os cenários C2, C3 e C7 no `DEMO=0`, ou fixar as seções e comparar.
- **Recomendação:** ao tratar o DT-1, fixar FB1, FB2 e pool em seções do linker. O `.proposto` em `Docs/hardware` já cobre FB1.
- **Origem:** Revisor 4 (R4-04).

### AUD-CORE-APP-054 — Recursos e módulos sem uso (já apontados em parte no ESTADO:11200)

- **ID:** AUD-CORE-APP-054
- **Título:** Recursos e módulos sem uso (já apontados em parte no ESTADO:11200)
- **Arquivo e localização:** Anexo A, com evidência e o que conferir antes de remover. Destaques: `gui/Resouces/Logo.c`, `battery.c`, `Fonts/Monitor_val.c`, `gui/screenTemplate.*`, `Library/Library.*`, `Commons/fifo/fifo.hpp`, `Devices/FT5xx6/*`, `testFlow.c:109` (`lb_continue`).
- **Módulo:** transversal.
- **Evidência:** 74.596 B de seções próprias e legadas descartadas pelo linker, sendo 63.364 B só de `Logo`, `battery` e `Monitor_val`. Sem custo no binário: o ESTADO:11205 dizia "provavelmente já os descarta", e o `--print-gc-sections` agora prova.
- **Cenário:** alguém religa o `Logo`. `Logo.c:140` e `battery.c:209` declaram `stride = w * 3`, mas para RGB565A8 o LVGL usa o stride do plano RGB565 (`lv_draw_sw_img.c:260-267`): o plano alfa seria procurado depois do fim do vetor, leitura fora do dado.
- **Comportamento atual:** inerte. Avisos fixos no build (`screenTemplateTask`, `lb_continue`) acostumam a ignorar aviso.
- **Comportamento esperado:** só entra no build o que é usado.
- **Impacto potencial:** ruído para quem audita; armadilha do stride.
- **Classificação:** Informativo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** Anexo A.
- **Recomendação:** remover em lote, com ELF igual byte a byte antes e depois, salvo informação de depuração.
- **Origem:** Revisor 5 (R5-17).

### AUD-CORE-APP-055 — O gerador dos ícones está fora do controle de configuração

- **ID:** AUD-CORE-APP-055
- **Título:** O gerador dos ícones está fora do controle de configuração
- **Arquivo e localização:** `Application/App/gui/lucide.c:5-8`, `:19-21`; `lucide.h:8`; DOC-SW-09 §1.
- **Módulo:** gerência de configuração.
- **Evidência:** "para mudar tamanho ou desenho, roda-se o script de novo". SVGs e `gen.py` estão em `C:/dev/icons/`, fora do repositório, e `git ls-files` não acha nada deles.
- **Cenário:** trocar de máquina, ou pedir um ícone novo.
- **Comportamento atual:** os dados compilados não têm fonte versionada.
- **Comportamento esperado:** fonte e gerador em `tools/`.
- **Impacto potencial:** pequeno; afeta a reprodutibilidade.
- **Classificação:** Informativo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** `git ls-files | grep -i svg`.
- **Recomendação:** versionar `C:/dev/icons/` em `tools/`.
- **Origem:** Revisor 5 (R5-18).

### AUD-CORE-APP-056 — 167 funções existem só para a bateria; algumas têm um contrato sem consumidor no firmware

- **ID:** AUD-CORE-APP-056
- **Título:** 167 funções existem só para a bateria; algumas têm um contrato sem consumidor no firmware
- **Arquivo e localização:** Anexo B.
- **Módulo:** teste.
- **Evidência:** 167 funções descartadas no alvo e usadas pelo simulador. **Não são código morto:** são dívida de teste, com custo zero no binário. A maioria é acessor de widget. As que merecem atenção: `magFalhasEnvio` (`mag.c:41-43` diz "quem quiser saber [...] le magFalhasEnvio()", e ninguém no firmware lê, nem a tela de serviço); `examDailyOverflow` (`examDaily.h:37-38`, sem tela; com o teto de 24 h, os 31 dias nem são alcançáveis, ver P-23); `magPedeAmostra` (só a bateria); `appSetUtcOffsetMin` (fuso fixo, RS-IHM-09); `loadCalChartsMetab/FiO2/Energy` (entradas só do roteiro).
- **Cenário:** a falha de envio ao analisador só seria vista por SWD.
- **Comportamento atual:** a bateria prova que o contador conta; nada no aparelho o mostra.
- **Comportamento esperado:** contador com consumidor, ou documentado como só de bancada.
- **Impacto potencial:** verde na bateria que não corresponde a função do produto.
- **Classificação:** Informativo (preliminar de engenharia, não é classificação de risco clínico).
- **Confiança:** Confirmado no código.
- **Como verificar:** `D:\arquivo-capnografo\trabalho\aud-2026-10-30\guardado\r5\cross.txt`.
- **Recomendação:** ligar `magFalhasEnvio` e os contadores da UART à tela de serviço no R-7.
- **Origem:** Revisor 5 (R5-19).

## 8. Problemas de memória, concorrência e temporização

**Veredito:** nenhum estouro de buffer, uso após liberação ou corrida de ISR novo. Os problemas desta família são de **temporização** e de **tempo de vida de estado estático**, e não de memória.

| Tema | Achados | Conhecidos que seguem abertos, confirmados no código |
|---|---|---|
| Temporização do laço único | AUD-CORE-APP-019, AUD-CORE-APP-020, AUD-CORE-APP-021 | R16-14 (`alarmsTick` com delta fixo), R16-05 (`nema_wait_irq_cl` sem teto) |
| Tempo de vida de estado estático | AUD-CORE-APP-002, AUD-CORE-APP-003, AUD-CORE-APP-005, AUD-CORE-APP-041 | — |
| Conversão de ponto flutuante | AUD-CORE-APP-013, AUD-CORE-APP-040 | R16-16 (FMA, `assert` do rasterizador) |
| Pilha e heap | §8.2 | P-20: sem `MSPLIM`, sem MPU, `_sbrk` sem limite |
| Concorrência | nenhum novo | corrida do `DIEPEMPMSK`, só no andaime USB |
| Falhas de CPU | nenhum novo | R16-31: sem `SHCSR`, tudo vira HardFault |

### 8.1 Análise mecânica

| Ferramenta | Alcance | Resultado |
|---|---|---|
| `arm-none-eabi-gcc -fanalyzer` | 51 fontes C próprios | nenhum aviso. Ferramenta limitada: isto prova pouco |
| Avisos rigorosos (`-Wconversion`, `-Wshadow`, `-Wformat-truncation=2`, `-Wstringop-overflow=4`, `-Wnull-dereference`, `-Wswitch-enum` e outros) | 53 fontes próprios | 424 avisos, quase todos `-Wundef`, `-Wswitch-enum` e `-Wsign-conversion`; lidos os dos fontes próprios, nenhum virou achado por si |
| `-fsanitize=undefined` e `float-cast-overflow`, em armadilha | 42 fontes de `App`, no simulador x86-64, nos caminhos da bateria | **1310 ok / 0 falhas, 0 deteções**. Instrumentação conferida (7 a 522 armadilhas por objeto, 0 no LVGL) e controle positivo feito: deslocamento inválido plantado foi detectado com arquivo, linha e pilha |
| `-fstack-usage` | 53 fontes próprios | §8.2 |

`cppcheck` e `clang-tidy` não estavam instalados. AddressSanitizer não existe no MinGW do Qt: **memória não teve verificação dinâmica**, só leitura.

### 8.2 Pilha e heap

- Link: `_Min_Stack_Size` 8 KiB e `_Min_Heap_Size` 1 KiB são só verificação. No ELF: `end` em 0x2025A200, `_estack` em 0x202F0000, **~599 KiB** livres, compartilhados por pilha e `_sbrk`, sem `MSPLIM` nem MPU (P-20, aberto; confere com a revisão de 23/09).
- Maiores quadros (`.su`, todos `static`, nenhum dinâmico): `fillFromFile` 2.920; `patientArchiveScan` 2.464; `examStoreExportCsv` 1.392; `dailyRefreshOptions` 488; `calorimeterInit` 464; `refreshValues` 400. Desmontando o ELF, nas bibliotecas: `draw_main` ~2.616, `lv_chart_event` ~656, `lv_obj_redraw` ~352 por nível.
- Sem recursão própria.
- **Pior caminho, estimativa:** arrasto no gráfico ~4 KiB; exportação ~2,5 KiB; desenho (`lv_obj_redraw` × ~7 níveis, `draw_main`, rasterizador) ~8 a 9 KiB, mais ISR aninhada com contexto de FPU. Passa dos 8 KiB "reservados" e está longe dos 599 KiB reais. Não é risco hoje; é por isso que a guarda de pilha é dívida (P-20) e não defeito.
- `malloc` da newlib: só a `String` e `__assert_func`; `_sbrk` vem de `libnosys.a(sbrk.o)` (cruzado no `.map`). LVGL: pool de 512 KiB, `work_mem_int`, fim em `while(1)` (P-02, P-20).

### 8.3 Simulador em 64 bits × alvo em 32 bits

| Item | Situação |
|---|---|
| `sizeof(enum)` | 4 no PC, 1 ou 2 no alvo. Inofensivo: nada persistido |
| `char` | com sinal no PC, sem sinal no alvo. Busquei comparação com `< 0`, ctype: nenhum uso; `dobMaskEvent`, `nitroParse`, `contemSemCaso` e `monthAbbrev` se comportam igual nos dois |
| `size_t`, ponteiro | 8 × 4. Nenhum formato depende disso; `(uint32_t)px_map` é só do alvo; `intptr_t` em `user_data` está certo |
| `uint32_t` | `unsigned int` × `unsigned long`. Formatos usam cast para `unsigned` |
| `time_t` | 64 bits nos dois; só `hmbl.time`, que ninguém lê |
| `printf` | `%f` não é usado em lugar nenhum; `lv_snprintf` é o mesmo código nos dois |
| float fora de faixa | satura no alvo, outro resultado no PC (AUD-CORE-APP-040, AUD-CORE-APP-013) |
| FMA | o alvo contrai `a*b+c`, o PC não (já em R16-16): arredondamentos `+ 0.5f` podem diferir na última unidade |
| `assert` do rasterizador | R16-16 |

## 9. Problemas de lógica e integridade dos dados

| Tema | Achados |
|---|---|
| Contaminação entre pacientes e exames | AUD-CORE-APP-002, AUD-CORE-APP-003, AUD-CORE-APP-005, AUD-CORE-APP-007, AUD-CORE-APP-008, AUD-CORE-APP-011, AUD-CORE-APP-009 |
| Dado perdido ou calado | AUD-CORE-APP-006, AUD-CORE-APP-030, AUD-CORE-APP-031, AUD-CORE-APP-015 |
| Valor inválido ou velho aceito | AUD-CORE-APP-013, AUD-CORE-APP-016, AUD-CORE-APP-029, AUD-CORE-APP-038, AUD-CORE-APP-034, AUD-CORE-APP-035 |
| Recuperação depois de reinício | AUD-CORE-APP-001, AUD-CORE-APP-014, AUD-CORE-APP-015, AUD-CORE-APP-043 |
| Ordem de efeitos colaterais | AUD-CORE-APP-017, AUD-CORE-APP-032 |
| Persistência incompleta | AUD-CORE-APP-012, AUD-CORE-APP-022 |
| Cálculo | AUD-CORE-APP-037, AUD-CORE-APP-040 |

**Cálculos conferidos sem defeito:** Weir abreviada e RQ (`sensors.c:82-92`), energia em `double`, CV, as seis equações de predito (contra as equações publicadas como o revisor as conhece, sem os artigos à mão, e **nenhum documento do repositório traz os coeficientes**), a tabela de Lusk da D-19, CRC-32, calendário civil.

### 9.1 A D-20, por cenário

Pedida em especial. **A conta está certa. O defeito é de tela** (AUD-CORE-APP-005). Testado pelo Revisor 2 em arnês com cópias de `substrates.c` e `nitroParse`, e pelo coordenador nas reproduções:

- **`substrates.c`:** varredura com VO2 de 1 a 1.200, RQ de 0,30 a 1,60 e N de 0,5 a 60 g: nenhuma soma diferente de 100, nenhum valor negativo, NaN e sinal negativo recusados. Sem descontinuidade relevante entre "sem N" e N mínimo: até 2 pontos com VO2 ≥ 100.
- **`nitroParse`/`nitroFormat`:** `0,` `0,0` `00012` `60,1` `60,00` `1000` `,` `.` e vazio recusados; `,5` `.5` `012` `60,0` `60,` `000,5` aceitos com o valor certo. Sem estouro.
- **`examStoreSetUrineN`:** o caminho fechado não regride nada: contagem atrasada fica como estava e `readHeader` a recupera, bit de aberto preservado, recusa v1 e v2 antes de escrever. A exceção é a própria escrita no lugar (AUD-CORE-APP-014), a primeira em exame já fechado.
- **Resultado × arcos × CSV:** mesma função; resultado e CSV usam a mesma média do exame aberto; a linha é refeita em toda troca de janela e ao gravar o N.
- **Formatos antigos:** v1 e v2 leem N = 0, e o CSV sai com "nao informado" e a composição da D-19.
- **Dado novo para a equipe clínica:** numa grade de VO2 150-400, RQ 0,70-1,00 e N 5-25 g, **28,5 % das combinações** dão RQ não proteico fora de 0,707-1,00 e caem no limite sem aviso. Não é caso de canto. Efeito colateral do painel: ele usa `USER_1` do teclado e troca a tecla da barra na data de nascimento (AUD-CORE-APP-041).

| Situação | Resultado |
|---|---|
| Teto de 24 h com o painel aberto | correto: `exameDaMonitoracao()` passa a `lastExamId`, e o valor vai ao exame fechado (`examFlow.c:112-117`, `examStore.c:346-358`) |
| Finalizar com o painel aberto | inalcançável: o véu cobre o botão |
| Reinício | `hmbl` zera; o que estava gravando fica no cabeçalho, e o resultado o edita sem mexer no bit de aberto |
| Abortar gravando; cadastro novo | zera (`:177`) |
| `Novo exame` da monitoração, de FINISHED | zera (`:271`), mas antes de saber se o arquivo abriu: ver AUD-CORE-APP-017 |
| Voltar a Pronto pela tela inicial | mantém, e é o mesmo exame: correto |
| `examFlowEnterSetup`/`EnterCalibration` de FINISHED | não zeram e levariam o valor a READY; **inalcançável pela navegação** (só pelos atalhos do simulador) |
| `examFlowSetUrineNOf` no resultado | sincroniza a monitoração só se for o exame dela: correto (`:134`) |
| Falha de `examStoreSetUrineN` | modelo e tela seguem no valor antigo: correto (`:124`, `examStore.c:338-344`) |

## 10. Problemas específicos da migração H7 → U5

**O registro destas conferências, com o SHA-1 de cada PDF, está no DOC-SW-14.** Fontes usadas nesta seção: datasheet DS14102 rev 5 (maio/2026), manual do kit UM3223 rev 2 (novembro/2025), errata ES0595 rev 4 (julho/2026, silício rev. Z) e manual de referência RM0456 rev 7 (março/2026), fornecidos pelo Thiago depois da primeira entrega.

### 10.1 Conferido contra os documentos da ST

| Item | Documento | Resultado |
|---|---|---|
| UART do MAG no CN1 | UM3223 tabela 12 | **Confirmado:** PC10 no pino 16, PC11 no pino 18 |
| Limites do PLL | DS14102 tabela 87 | **Confirmado:** entrada de 4 a 16 MHz, VCO de 128 a 544 MHz, saída até 160 MHz em Range 1. PLL1: 4 MHz e VCO 320. PLL3: 4 MHz e VCO 500. A entrada de 4 MHz é exatamente o piso |
| 160 MHz, tensão e alimentação | DS14102 §3.9, código de pedido | **Confirmado:** Range 1 até 160 MHz; `Q` é pinagem com SMPS, e `main.c:612-613` pede os dois. Falta conferir os retornos (R16-32) |
| Mapa de SRAM | DS14102 §3.5.2 | **Confirmado:** 768 + 64 + 832 + 832 + 512 = 3008 KB. Com ECC, 256 KB da SRAM3 têm ECC e 512 KB ficam sem |
| SRAM4 no linker script | DS14102 §3.5.2 | **Divergência resolvida:** é a memória do LPBAM; `.ld:38` está certo e `.ld:18` ("domínio de backup") errado. Quem fica em VBAT é a BKPSRAM |
| Relógio do LTDC | DS14102 §5.3 | **Confirmado:** até 100 MHz; usamos 25 MHz |
| Encapsulamento do kit | DS14102 código de pedido | `T` = LQFP: o kit está sujeito à errata do PC13. UFBGA não está |
| Cristais | UM3223 §7.6 | **Confirmado:** HSE 16 MHz (X2), LSE 32,768 kHz (X1) |
| Display | UM3223 tabela 10 | **Confirmado:** DISP em PE4, BL em PE6 (`TIM3_CH4`, DS14102 tabela 27), `PD0` e `PD1` são LCD_B4 e LCD_B5. "Pinos livres" (AUD-CORE-APP-048) está errado |
| Toque | UM3223 §8.5 | **Confirmado:** I2C2 em PF0/PF1, endereço 0x5D (0xBA em 8 bits, como no BSP), interrupção em PE5 |
| LEDs | UM3223 §8.4 | **Confirmado:** vermelho em PD2, verde em PD4 |
| Botão do usuário | UM3223 §8.4 | **Pressionado = ALTO.** `PWR_WAKEUP_PIN2_LOW_1` (`power.c:109`) acorda com o botão solto: AUD-CORE-APP-025 passa de suspeita a confirmado por documento |
| Wait states da flash | RM0456 tabela 54 | **Confirmado:** 4 WS até 160 MHz em Range 1 (`FLASH_LATENCY_4`) |
| Wait states da SRAM | RM0456 tabela 47 | **Confirmado:** 0 WS até 160 MHz em Range 1; o firmware não mexe em `WSC` |
| Booster (EPOD) | RM0456 §10.5 | **Confirmado:** a HAL desliga, configura e espera o `BOOSTRDY` (`stm32u5xx_hal_rcc.c:1441`) |
| Ordem VOS e SMPS | RM0456 §10.5 | **Sem problema:** o aviso de reduzir a frequência antes de trocar de regulador só vale de 85 a 125 °C, e a troca é feita a 4 MHz |
| Buraco da ECC da SRAM3 | RM0456 figura 22 | **Confirmado:** `0x19 0000` a `0x19 FFFF`, dentro do FB1 em `DEMO=1` e do pool em `DEMO=0`. O texto do RM cita `0xB0000`, que é o desenho do U575 |
| Faixa do PLL3 (R16-33) | RM0456 §11.8.11 | **Defeito confirmado:** 00, 01 e 10 = 4 a 8 MHz; 11 = 8 a 16 MHz. `RCC_PLLVCIRANGE_1` vale 11, e a entrada é de 4 MHz. O erro é do BSP da ST (`lcd.c:412`), e o PLL1 está certo. Corrige-se sem mexer no BSP: `MX_LTDC_ClockConfig` é fraca (`lcd.c:391`). O efeito elétrico continua por medir, e o painel rodou assim |
| Tolerância de baud da UART4 | RM0456 tabela 680 | **3,33 %** no total dos erros dos dois lados: BRR 1389 tem nibble baixo diferente de zero, 8N1, `OVER8 = 0`, `ONEBIT = 0`. Ver §10.2 |
| Sombra do LTDC | RM0456 §43.4 | **Regra não respeitada:** AUD-CORE-APP-058 |

### 10.2 O MSI em números (R16-17)

O PLL1 sai do MSI em 4 MHz, sem modo PLL. Limites do DS14102 tabela 83:

| Parcela | Limite |
|---|---|
| Calibração de fábrica, 30 °C e 3 V | 3,98 a 4,06 MHz (−0,5 a +1,5 %) |
| Deriva com a temperatura, TJ de −40 a 130 °C | −4 a +2 % |
| Deriva com VDD de 2,4 a 3,6 V | −1 a +1 % |
| **Soma, pior caso dos limites** | **cerca de −5,5 a +4,5 %** |

Os 0,34 % do DOC-SW-13 são uma medida de uma placa, na bancada: não são garantia. **A faixa inteira de TJ é maior do que o uso à beira do leito, e a tabela não dá valor intermediário.** Dá a ordem de grandeza do que entra em `t_s`, energia acumulada, janela de 5 min e teto de 24 h (até cerca de 1 h em 24 h), enquanto o início do exame vem do RTC, a cristal.

**E entra no baud da UART4,** que sai do PCLK1. O RM0456 §66.5.9 dá **3,33 %** para a soma do transmissor, da quantização, do receptor e da linha. A quantização é desprezível (115.191 bps), mas o limite de pior caso do MSI (−5,5 a +4,5 %) passa do orçamento, e a deriva de temperatura sozinha chega a −4 %, antes de contar o relógio do MAG. Isso não quer dizer que a UART vai falhar a 25 °C: quer dizer que o projeto não tem margem garantida, e que falha por temperatura apareceria como quadro ruim esporádico, difícil de atribuir. **Pesa a favor de resolver o R16-17 antes do R-7.** O caminho já existe: o port de referência roda o PLL1 do HSE. **Não trocar por modo PLL do MSI sem tratar a §2.2.12 abaixo.**

### 10.3 Errata ES0595 × firmware

**A errata não lista nenhuma limitação de LTDC, GPU2D, ICACHE, DCACHE, GPDMA, OTG_HS nem do PLL do RCC.** Logo, R16-05 e o rasgo no `flush_cb` não têm explicação conhecida no silício: o defeito, se houver, é de software. Não é prova de ausência.

| Seção | Limitação | Situação no firmware |
|---|---|---|
| 2.2.1 | LSE perturbado por transições no PC13, em LQFP, sem contorno | **Aplica-se ao kit.** O código não usa o pino, mas o botão azul é físico: apertá-lo gera a transição, com ou sem `BSP_PB_Init`. Não apertar durante medida de RTC. Na placa do produto: não usar PC13, ou UFBGA |
| 2.2.5 | MSI até 25 % baixo por 200 µs ao sair de Standby | Só se o caminho de Standby voltar (AUD-CORE-APP-025). Dura no máximo 200 µs depois de acordar |
| 2.2.8 | Programação de flash travada em erro de sequência | Só se a persistência usar a flash interna (RS-ARM-07) |
| 2.2.10 | Flags de ECC da SRAM só com a interrupção habilitada | Só com a ECC da SRAM3 ligada |
| 2.2.11 | Backup domain sem reset quando VBAT passa por 100 a 700 mV | **Entra no fio do VBAT (R16-11).** A falha só ocorre com `MONEN = 0`, que é o valor de reset (RM0456 §10.10.9), e o firmware não liga esse bit. Os registradores ficam imprevisíveis, e o RTC pode parecer válido: D-15 depende de ler o relógio. Decidir `MONEN = 1` ou a rotina de CRC da errata |
| 2.2.12 | MSI em modo PLL perde a trava sem causa, mais em frio e VCORE baixa (nova na rev 4) | Não se aplica hoje: nenhum `MSIPLL` no código. **Armadilha** para quem quiser resolver R16-17 travando o MSI no LSE |
| 2.5 | HSPI: deadlocks, leitura corrompida, escrita indireta até 256 MB | **Entra no backend da MX66UW1G45G** (RS-ARM-07): ler a seção inteira antes de projetar |
| 2.12.1 | IWDG para enquanto `BDRST` estiver ligado | **Entra no R-1**, e a rotina da 2.2.11 usa `BDRST` |
| 2.13.4 | Leitura do calendário com `BYPSHAD = 0` | **Contorno aplicado:** `BYPSHAD` em `board_shim.c:367` e dupla leitura. A errata manda repetir até coincidir; o código tem teto de 3, escolha do projeto |
| 2.14.1 | Amostragem errada com setup menor que um período do relógio do I2C | Não se aplica: 160 MHz, contra os 10 MHz exigidos em Fast mode |
| 2.14.2 | Bus error espúrio em modo controlador | **Achado novo: AUD-CORE-APP-057** |
| 2.15.2 | Dado corrompido ao limpar `ABREN` | Não se aplica: auto-baud não usado |
| 2.15.3 | `NE` com `ONEBIT` | Não se aplica: `mag_uart.c:284` desliga |
| 2.2.6, 2.13.5 | Falhas em depuração (Stop, tamper) | Atenção na bancada; sem efeito no produto |

### 10.4 O que resta do porte

**O porte em si está bem feito.** Clock, vetores, memória, caches, RTC e GPU foram refeitos para o U5, e não copiados. O que resta divide-se em quatro grupos.

**1. Abertos, com efeito possível na placa** (conhecidos; conferidos, com o que esta auditoria acrescenta):

| ID | Situação no código | Acréscimo |
|---|---|---|
| R-1 | aberto; nenhum `HAL_IWDG_*` no ELF | Dependências para quando for feito: a causa do reset não é lida (nenhum `__HAL_RCC_GET_FLAG` em `Core`), e `g_falta` é zerado com o `.bss` no reinício, então a evidência se perde. Trechos longos sem laço: zeragem de `.bss` a 4 MHz (estimo ~1 s: 616.399 voltas × ~7 ciclos; não medido), LSE até 5 s, splash até 15 s, semeadura. `nema_sys_init` também trava em laço em `0x0802C556` e `0x0802C570` se o pool falhar |
| R16-05 | aberto; `lv_draw_nema_gfx_stm32_hal.c:144` igual. **Em 02/12/2026: corrigido em 18/11/2026** (`4e0fca8`, junto em `9c4291e`) e provado no kit forçando o contador (DOC-SW-06 S-04); sem contraprova do defeito sem a correção | nada novo |
| R16-17 | aberto; `main.c:632-646` usa `RCC_PLLSOURCE_MSI` | O port de referência roda PLL1 do HSE com M=4, N=80, R=2 (`Docs/port-ricardo/Core/Src/main.c:244-255`), a mesma conta de 160 MHz, e rodou na placa do Ricardo em 10/09. Serve de ponto de partida para o teste de bancada. O DOC-SW-13 já registra 0,34 % de erro em 60 s; AN5676, por trecho de busca, dá ±0,6 % a 30 °C para o MSI. Os limites do DS14102 estão na §10.2 |
| R16-31 | aberto; nenhum `SHCSR` em `Core` | confirmado |
| R16-32 | aberto; `main.c:612-613` | O port de referência confere os dois retornos (`main.c:237`, `:293`) |
| R16-33 | aberto; BSP `lcd.c:406-412` | **A pergunta "conferir no RM0456" está respondida:** `stm32u5xx_hal_rcc.h:4498-4499` diz 4–8 MHz para `_0` e 8–16 MHz para `_1`, e `RCC_PLLVCIRANGE_1` vale `0b11`. Com 16/4 = 4 MHz, a faixa programada é a errada. O `MX_LTDC_ClockConfig` linkado é o fraco do BSP (`W` no `nm`). O RM0456 §11.8.11 confirma: 00, 01 e 10 = 4 a 8 MHz; 11 = 8 a 16 MHz. Falta só o efeito elétrico |
| R16-34 | aberto; sem CSS | nada novo |
| R16-35 | aberto; linhas iguais. **Em 02/12/2026:** os comentários foram refeitos em 26/11/2026 (`b440bbf`, protocolo B01.40) e descrevem o RX lido, o ORE e o resistor externo; fica a parte de hardware (RX e TX sem resistor de puxada) | comentários em `mag_uart.c:256-260` e `:271-276` seguem contradizendo a ISR de `:158` |
| Rasgo do `flush_cb` (DOC-SW-10) | aberto; `main.c:502-507`. **Em 02/12/2026: corrigido em 12/11/2026** (`2a3e333` e `9686731`, com o AUD-CORE-APP-058), medido no kit | Mecanismo conferido em `lv_refr.c:1401-1412`, `:418`, `:657-684`: o buffer troca logo depois do flush, e `refr_sync_areas` escreve no buffer que o LTDC ainda varre. O painel faz 15,98 ms por quadro. Com desenho de D ms, o quadro seguinte começa ~(16 − D) ms depois do flush, enquanto a recarga leva de 0 a 16 ms. Quanto mais pesado o desenho, maior a chance. Efeito limitado às áreas alteradas, por um quadro; só visual |
| ECC da SRAM3, pilha sem guarda, `_sbrk` | abertos; sem `MSPLIM`, `_sbrk` da libnosys em `0x08061B44`. **Em 02/12/2026:** o `_sbrk` é o de `syscalls.c` desde 26/11/2026 e recusa todo pedido (`g_falta` 8); a ECC e a guarda da pilha seguem abertas (a pilha mínima passou de 8 para 16 KB em 02/12/2026, sem guarda) | Com a ECC ligada, o buraco cairia em `0x20190000-0x2019FFFF`, dentro do FB1 no `DEMO=1` e do pool no `DEMO=0`. Maior quadro em `.su`: `fillFromFile`, 2.920 B, contra 613.892 B livres |
| Corrida do `DIEPEMPMSK` | aberta; só andaime | nada novo |
| `LV_ATTRIBUTE_MEM_ALIGN`, `40a64b3` | abertos; `lv_conf.h:442`, `:446` | nada novo |

**Corrigidos conferidos e de fato corrigidos:** HSE ligado (`main.c:632-633`); guarda `s_toqueOk`; RTC sem veto, com `Rtc.hpp` barrando por `hrtc.Instance`; `HAL_GPU2D_ErrorCallback` forte (`T` no `nm`); relógio da DCACHE2; terceira FIFO da USB (`usbd_conf.c:227`); contadores saturados da UART; `magTick` e `examTimerTick` no laço, nos dois builds; aborto do Makefile com `NEMA=`; `USE_HAL_LTDC_REGISTER_CALLBACKS` em 0.

**2. Herdado sem caminho no U5:**
- **Standby** (AUD-CORE-APP-025): no H7 a chamada vinha do `HAL_GPIO_EXTI_Callback`, que não veio para o U5. `PowerTask` fica no ELF e nunca roda. O ramo H7 de `power.c:111-127` nunca é compilado. `HAL_EnableDBGStandbyMode()` está no caminho de produção.
- **`Devices/FT5xx6`:** fonte excluído dos builds, `.h` ainda puxado. A placa do produto usa esse toque: é decisão de hardware, e não limpeza.
- **Capnografia no modelo:** `EtCo2`, `Spo2`, `*Wave`, `PR`, `sensorSpO2`, `sensorCO2`, `iginore*` (AUD-CORE-APP-046).
- **Comentários de plataforma:** `perf_measure.h` fala em Cortex-M7 a 480 MHz; `board_shim.c` em sensores de gás na `huart4`; `main.c:601-603` diz que o clock foi copiado do exemplo da ST, e `main.c:626-627` admite a troca de HSE para MSI (AUD-CORE-APP-048).

**3. Falta no U5 para virar produto:** causa do reset não é lida (nenhum `__HAL_RCC_GET_FLAG` em `Core`) e `g_falta` zera com o `.bss`, então a evidência de uma falha se perde: pré-requisito do R-1. `MSPLIM` e MPU, que o M33 oferece, não são usados (P-20). Com a ECC da SRAM3 ligada, o buraco cairia dentro do FB1 no `DEMO=1` e do pool do LVGL no `DEMO=0`.

**4. Hipóteses testadas e derrubadas pelo Revisor 4,** para ninguém reabrir:

**Hipóteses que testei e derrubei:**

- `nemagfx_pool_mem` em `0x201D72E4` não é múltiplo de 8, e a lista de comandos exige 8 (`nema_cmdlist.h:49`). Não é defeito: `tsi_malloc_init_pool_aligned` força alinhamento 16 e arredonda a base para cima (`0x0805DF54`, `0x0805DF72-84`).
- Timeout do `HAL_UART_Transmit` desligando o RXNEIE, como em HALs antigas: esta versão só devolve `HAL_TIMEOUT`.
- `TIM3->CCR2 = 200` no kit apagar a luz: o BSP usa o canal 4. Inofensivo, mas ver §5.
- VDDIO2 faltando: o LTDC não usa a porta G.

**Limite desta seção:** os quatro documentos foram consultados nos pontos que tocam o firmware, por busca e extração de texto. O RM0456 tem 3.651 páginas e não foi lido inteiro; `PLL3` com a faixa errada e os efeitos elétricos seguem por medir na placa.


## 11. Código legado, duplicado ou possivelmente obsoleto

**Método:** `--print-gc-sections`, `nm` dos dois ELF e `grep` no repositório inteiro, incluindo o simulador. **Seção descartada não prova código morto:** função chamada dentro do próprio arquivo e embutida aparece na lista, e `PowerTask` mostra o caso contrário, no ELF e inalcançável. Grafo de chamadas completo não foi feito.

Nada aqui deve ser removido sem as conferências indicadas. Custo no binário: zero (74.596 B de seções próprias e legadas descartadas, 63.364 B só de `Logo`, `battery` e `Monitor_val`).

### 11.1 Classe (a): não entra em build nenhum, ou sem uso real

| Item | Evidência | Conferir antes de remover |
|---|---|---|
| `gui/Resouces/Logo.c` (36.994 B) | descartado; só `LV_IMAGE_DECLARE(Logo)` em `splash.c:38` | tirar a declaração; simulador compila `gui/*.c` por curinga |
| `gui/Resouces/battery.c` (15.988 B) | descartado; zero referências | idem |
| `Fonts/Monitor_val.c` (10.404 B) | descartado; `extern` em `app.h:441` | tirar o `extern` |
| `ubuntu_16`, `ubuntu_60` | fora do ELF; só `extern` em `app.h` | `tt_font.c:28-29`, `:262-281` |
| `gui/screenTemplate.c/.h` | sem chamador; `.text.ScreenTemplateInit` descartado | `QtLvgl.pro` cita o `.h` |
| `powerOff`, `powerOn`, `PowerDown` | sem chamador | AUD-CORE-APP-025: decidir antes; não é só limpeza |
| `alarmsSilenceRemainingMs`, `patientArchiveCount` | sem chamador em nenhum lugar | só API |
| `calCalibRowValue`, `calHomeStateIcon`, `calResultsEndMinus/Plus`, `examListPageLabel` | acessores sem caso na bateria | conferir `tools/controles/` |
| `audioSetBackend` | sem chamador | **manter:** é o ponto do backend pendente |
| `magUartRecebidos/Perdidos/ErrosRx` | sem chamador | **manter até o R-7**; `mag_uart.c` protegido |
| `SystemCoreClockUpdate`, `USBD_LL_DeInit/Stop/FlushEP`, `HAL_PCD_MspDeInit` | descartados | **manter:** API CMSIS e da pilha USB |
| `htim3`, `huart4`, `huart7`, `hi2c1` em `board_shim.c:57-62` | `.bss` descartado | `htim3` é usado no ramo não-DK2 de `beep()`; `huart4/7` e `hi2c1` só em comentário |
| `Library/Library.cpp/.hpp` | excluído no `.cproject`, fora do Makefile e do `.pro` | nenhum `#include` além do próprio |
| `Library/Memory/Memory.hpp` | incluído em `String.cpp:24`, sem uso aparente (`String` usa `malloc`) | tirar o include e compilar |
| `Commons/fifo/fifo.hpp` | nenhum `#include` | nenhuma |
| `Devices/FT5xx6/*` | fonte excluído nos dois builds; `.h` puxado por `Devices.hpp:13` | placa do produto usa esse toque: **decisão de hardware** |
| `statePageStyle` | inicializado, nunca aplicado (`app.cpp:339`) | tirar de `app.h:421` |
| `lb_continue`, `appTimer`, `displayInit` | sem uso; `displayInit` nem definida | nenhuma |
| 7 `STR_*` (`HOME`, `SUBSTRATES`, `INFO_PATIENT`, `INFO_PRED_NOTE`, `INFO_EXAM`, `INFO_QUALITY`, `DATETIME_LANG`) | sem uso em firmware nem simulador | `tools/i18n-*.py` podem contar |
| 34 de 52 macros `ICON_*` | sem uso | os glifos vêm da fonte |
| ramo H7 de `power.c:111-127`, fallback H7 em `commons.hpp:46`, `perf_measure.h:28` | nunca compilados | nenhuma |
| `lvgl_port.c/.h`, `st_ltdc` | compilam vazios (`LV_USE_ST_LTDC` 0) | **manter:** troca planejada para a bancada |
| `Simulador/Drivers/DRV_*`, `QT += serialport`, `returnCode_t` | compilados; nenhum uso fora de `drivers.hpp` e deles mesmos | conferir `mainwindow.cpp` e os includes do `Rtc` |

### 11.2 Classe (b): descartado no alvo, usado só pelo simulador

**Não é código morto: é dívida de teste.** São 167 funções, de custo zero no binário.

| Módulo | N | Observação |
|---|---|---|
| `calorimeter` | 45 | acessores de widget e `calorimeterTaskForTest` |
| `testFlow` | 19 | acessores, `patientSetFieldsForTest`, `calibrationDebugStep` |
| `examList` | 15 | acessores |
| `calCharts` | 14 | acessores, `*ForTest`, `loadCalChartsMetab/FiO2/Energy` |
| `calResults` | 14 | acessores, `refreshResultsForTest` |
| `nitroPanel` | 8 | acessores |
| `general` | 7 | acessores |
| `app` | 5 | 3 acessores; `appUtcOffsetMin`, `appSetUtcOffsetMin` |
| `calCalib` | 5 | acessores |
| `mag` | 5 | `magReset`, `magFalhasEnvio`, `magEstado`, `magFaltaCalibracaoMs`, `magPedeAmostra` |
| `audio` | 4 | contadores de verificação |
| `calHome`, `calSettings` | 4 + 4 | acessores |
| `examStore` | 3 | `examStoreIsRecording`, `examStoreNoteAt`, `examStoreIsInterrupted` |
| `calAlarms`, `calPatients`, `calibration`, `mdiTheme` | 2 cada | `themeActive` é usada dentro do arquivo, embutida; não é só de teste |
| `alarmStore`, `calStore`, `calLicenses`, `calService`, `examDaily`, `predicted`, `splash` | 1 cada | `examDailyOverflow`, `predictedMissingFields` etc. |

### 11.3 Classe (c): depende de chave de compilação

| Chave | Onde | Com a chave | Sem a chave |
|---|---|---|---|
| `HM_BL_DEMO` | `main.h:109`, `main.c:27`, `:323`, `:360`, `:403`, `:440`, `demo_backends.c:41` | sensores sintéticos, 3 blocos e piscina de 320 KB em RAM, semeadura, `g_perf.stress` | **sem** `sensorsTick`, `sensorsInit`, `examStoreInit`, instaladores; sem alarme de enlace (N-7); sem armazenamento (RS-ARM-07); `examFlowStartRecording` falha |
| `HM_BL_BOARD_DK2` | `main.c:20`, `:330`, `:433`, `mag_uart.c:67`, `usbd_*.c`, `stm32u5xx_it.c:111`, `board_shim.c:218`, `app.cpp:669` | USB, UART do MAG, `beep` mudo, TIM3 do BSP | sem transporte do MAG, sem aviso (AUD-CORE-APP-023); `beep` no TIM3 sem pino (AUD-CORE-APP-024); BSP do kit continua |
| `HM_BL_DIAG_LCD` | `main.c:82`, `:259`, e as guardas com DK2 | para em `diagLcdPuro()` | laço normal |
| `HM_BL_NO_NEMA` | `lv_conf.h:1027`; Makefile `LV_NEMA=0` | sem GPU, sem biblioteca | GPU ligada |
| `QT_SIM` | `app.cpp:579`, `:639`, `:666`, `calorimeter.c:2275`, `power.c:83`, `testFlow.c:941`, `lv_conf.h`, `commons.hpp`, `perf_measure.h` | sem HAL | caminho do alvo |
| `HM_BL_MAG_BAUD` | `mag_uart.c:81` | outro baud | 115200 |

**DEMO=1 × DEMO=0, por `nm`:** 515.708 × 513.532 B de texto; 2.474.816 × 2.146.296 B de `.bss`. Os 48 símbolos só em DEMO=1 incluem `demoExams` (327.712 B), `sensorsTick`, `sensorsInit`, `examStoreInit`, `sensorsSetBackend`, `examStoreSetBackend`, `settingsStoreInstall`, `calStoreInstall`, `alarmStoreInstall`, `lastSeq`, `haveSeq` e os `demo*`. Nenhum símbolo existe só em DEMO=0: **`DEMO=0` não traz nenhum código de produto; é o mesmo firmware menos a demonstração.** As configurações sem DK2, `DIAG` e sem NeoChrom compilam sem erro nos 11 fontes testados.

**Interferência da demonstração na produção:** não achada. Com `DEMO=0` nada de demonstração sobra no ELF. O risco é o inverso: `DEMO=1` é o padrão nos dois builds (P-01).

### 11.4 Duplicações

Cinco formatadores decimais e duas tabelas de calendário (AUD-CORE-APP-045); CV populacional na monitoração e amostral no resultado (M-3, conhecido); regra do predito e do "% do predito" repetida à mão no painel Info (AUD-CORE-APP-040); `testFlowTranslateWidgets` e `examStoreRecordingId` declaradas duas vezes.


## 12. Divergências entre implementação, documentação e requisitos

### 12.1 Código × texto

| Onde | Diz | Código ou realidade | Achado |
|---|---|---|---|
| DOC-SW-03 RS-ARM-10 ✅; DOC-SW-07 l.107; DOC-SW-05 §5; Revisão 16/10 §7; `examFlow.h:87-90` | a tela inicial avisa no arranque | apagado pelo `SplashTask` (AUD-CORE-APP-001) | — |
| `examFlow.h:89`, RS-ARM-10 | aviso "até começar outro exame" | `examFlowStartSetup` o apaga antes (AUD-CORE-APP-001) | — |
| DOC-SW-03 RS-MED-12 | nitrogênio zera no exame novo | modelo sim; painel aberto não (AUD-CORE-APP-005) | — |
| DOC-SW-03 D-9, `examFlow.c:186-187` | mantém as curvas do finalizado | ar substitui em minutos (AUD-CORE-APP-035) | — |
| `gui/calHome.c:17-20`, `app.cpp:204-208`, `examFlow.c:292` | sair da monitoração com exame gravando | não há saída (AUD-CORE-APP-010) | — |
| DOC-SW-04 l.272-273 | cartão "Retomar" em READY, RECORDING ou FINISHED | RECORDING inalcançável, e o painel está sempre visível, só muda o clique | — |
| `gui/calorimeter.c:1389-1391` | falhou = continua RECORDING | não se o fechamento deu certo e a lista falhou (AUD-CORE-APP-032) | — |
| `examFlow.c:273-278` | comando do MAG só depois da guarda, para não ficar iniciado com "falha ao gravar" | ainda fica, por `examStoreBegin` (AUD-CORE-APP-017) | — |
| `gui/calPatients.c:5-7` | peso e altura ficam em branco | vêm do exame mais recente desde 21/09 | — |
| `app.h:194` | cita `setAlarms.c`, que expõe só quatro variáveis | a tela é `calAlarms.c` | — |
| DOC-SW-04 l.268-270, DOC-SW-05 §8 | `examFlow.c:301-329`, `:106-120`, `:208-212` | as linhas andaram: 389-417, 192-206, 284 | — |
| Revisão 23/09 N-3 | `StartSetup` descarta sem encerrar o MAG | **segue no código** (`examFlow.c:196`), inalcançável pela interface; não está no DOC-SW-07. *Em 02/12/2026: corrigido em 31/10/2026 com o AUD-CORE-APP-017 (DOC-SW-10 §3)* | — |
| Revisão 23/09 item J | `examFlowFinish` encerra o MAG antes de confirmar | **corrigido em 02/12/2026**: o 0xCF só sai depois de salvar; com a escrita falhando, o MAG e o exame seguem gravando (caso "MAG zerando: finalizar com a escrita falhando …", controle P3 de `tools/controles/pendencias-0212.py`). A justificativa antiga, "nada lê isso", deixou de valer com o B01.40, em que o 0xCF faz o MAG parar de mandar quadros | — |
| `syscalls.c:32-33` | "O [`_sbrk`] do linker script ja e usado" e o heap "carrega o pool de 512 KB do LVGL" | O `.map` mostra `libnosys.a(sbrk.o)`; o linker script não define `_sbrk`, e o pool do LVGL é vetor estático, fora do heap | — |
| `examStore.h:336` | `examStoreNote` "Guarda em RAM; o bloco so vai para o arquivo em examStoreEnd()" | Grava na hora, `examStore.c:195` | — |
| `examStore.h:101` | "EXAM_FORMAT_VERSION continua 2" | É 3 | — |
| `examStore.h:197` | Notas "seguem os registros de amostra" | Na v2 em diante vêm antes | — |
| `examStore.h:365-373` |  | Declaração e comentário de `examStoreRecordingId` duplicados | — |
| `examStore.c:309` | "So vale para a v2" | Vale para v2 e v3 | — |
| `examStore.c:620-622` | "63 de motivo" comportaria a coluna | Os 5 motivos somam 76 caracteres, e 4 deles podem somar 67 (sem ventilação, FiO2 alta, implausível, calibração vencida). `motivo[64]` corta a última palavra; `whyText` não estoura, e o sentido se mantém | — |
| `app.cpp:429-431` | 100 ms conduz os dois tempos | AUD-CORE-APP-019 | — |
| `examResults.c:339` | "alguns milissegundos de flash" | AUD-CORE-APP-020 | — |
| `stm32u5xx_it.c:33` | "g_falta diz qual dos seis foi" | Sem `SHCSR`, tudo vira HardFault (R16-31, aberto; busca confirma que não há `SHCSR`, `MSPLIM`, `SCB->CCR` nem MPU) | — |
| `lvgl_port.h:12-13` | Toque "degrada para sem toque" | AUD-CORE-APP-021 | — |
| `board_shim.c:33-34` | `huart4` são sensores de gás e o dado é simulado em `sensors.c` | O MAG está em `s_uart`; o dado simulado está em `demo_backends.c` | — |
| `i18n.h:17` | Tabela "SEM ACENTOS" | A tabela é acentuada | — |
| `mdiTheme.h:205`, `mdiTheme.c:10-12` | "doze tokens" | Vinte | — |
| `perf_measure.h:3`, `:82` | Cortex-M7, 480 MHz | M33, 160 MHz; a conta usa `SystemCoreClock`, certa | — |
| `board_shim.c:235` | ninguém toca no `htim3` no kit | `app.cpp:643` escreve `TIM3->CCR2`; inofensivo | — |
| `main.c:601-603` | clock copiado do exemplo da ST | `main.c:626-627` admite a troca de HSE para MSI | — |
| `lv_conf.h:1012`, `:1037` | GPU nunca gravada nem rodada em silício | rodou em 29/08 (`PORTE_U5.md:14`) | — |
| `lv_conf.h:1019-1020` | RAM em 69 % | 80,4 % em `DEMO=1` pelo `size` (2.475.516 B de 3.008 KB) | — |
| `lv_conf.h:1191` | LTDC "Ligado em 04/09/2026" | `LV_USE_ST_LTDC 0` desde 05/09 | — |
| `lv_conf.h:3` | v9.1.0 | LVGL 9.5.0 | — |
| `.ld:18` | SRAM4 no domínio de backup | `.ld:38` diz outra coisa; sem RM, não arbitro. Fora do mapa de qualquer modo | — |
| `mag_uart.c:256-258`, `:271-276` | ninguém lê o RX | a ISR lê (R16-35) | — |
| `DOC-SW-13:75-76` | 500.172 B e `.bss` 2.474.928 | 515.708 B e 2.474.816 no `size`, somando a reserva de pilha e heap; base antiga | — |
| Docs diversos | "Octo-SPI" | a referência usa HSPI1 com XSPI; o BSP é `*_hspi.c` | — |
| `Makefile:235-237`, `app.cpp:710-713` | `beep()` é o alarme do produto | alarme passa por `audioPulseOn`; `beep()` só no splash | AUD-CORE-APP-024 |
| `audio.h:5-7` × DOC-SW-04:45, DOC-SW-13:66 | DAC × buzzer no TIM3 | nenhum dos dois ligado | AUD-CORE-APP-024 |
| RS-IHM-12 ✅, `calibration.c:187-189` | referência é divisor de toda medida | nenhuma conta lê (DOC-SW-05:236 acerta) | AUD-CORE-APP-026 |
| RS-PLT-06 🟡 "herdado" | código a adaptar | sem chamador desde o porte | AUD-CORE-APP-025 |
| RELATORIO:289 (SW05), ESTADO:7727 | brilho ajustável; PWM no produto | sem efeito em build nenhum | AUD-CORE-APP-022 |
| `demo_backends.c:18`, `:58` | mesma conta do simulador | exame real desde 17-22/09 | AUD-CORE-APP-027 |
| `demo_backends.c:149-174` | 104 B, 16.488 | 108 B, 16.492; 1.487 × 44 + 16.492 = 81.920, folga zero (conhecido, ESTADO:385-388) | conferido |
| DOC-SW-05:307 | `lvgl_port.c` faz o flush | compila vazio; flush em `main.c` | AUD-CORE-APP-049 |
| DOC-SW-05:117 × :106 | FR em qualquer modo × só Ventilador | só Ventilador (`alarms.c:397`) | AUD-CORE-APP-049 |
| DOC-SW-13:104, `main.h:125` | pinos livres | LCD_B4 e LCD_B5 | AUD-CORE-APP-048, AUD-CORE-APP-049 |
| DOC-SW-06:134 | `String` só na placa do produto | aloca antes do `main` em todo build | AUD-CORE-APP-044 |
| DOC-SW-10:88 | `LV_ATTRIBUTE_MEM_ALIGN` resolve | não alcança `lucide.c` | AUD-CORE-APP-042 |

**Do formato e dos stores** (Revisor 2): `examStore.h:197-203` diz notas "DEPOIS das amostras", o que só vale na v1; `examStore.h:190` diz `sampleCount` "Preenchido no fechamento"; `predicted.c:15-16` fala de limitação "dos ajustes gerais", que já têm store; `calStore.h:64-66` cita linhas que mudaram e diz que `EXAM_WHY_CALIB` impede começar o exame, quando só marca a amostra; DOC-SW-05 §2 lista como conhecido o RQ infinito corrigido em 08/10, e §3 diz que a FR é julgada em qualquer modo, o que a D-2 mudou; muitos comentários falam em exame de quatro dias e 34.560 amostras, e o teto de 24 h limita a 8.640.

**Nota de escopo:** as regras de proteção do projeto citam `Aplicacao/`. A pasta não existe mais; o conteúdo está em `Application/` (`Makefile:24`).

### 12.2 Dado por corrigido ou ✅, conferido no código

A coluna "Registro diz" é o que os documentos diziam na data da auditoria; depois foram corrigidos.

| Item | Registro diz | Conferência | Achado |
|---|---|---|---|
| R16-07 / D-14 / RS-ARM-10 / P-30 | ✅ corrigido | **Não funciona no arranque real.** A marca na lista e no CSV funciona; o aviso, não | AUD-CORE-APP-001 |
| R16-28 / P-38 | 🟢 controlado | **Parcial:** média e curva do resultado sim; gráfico ampliado e CSV não | AUD-CORE-APP-013 |
| R16-08 / RS-ARM-09 | ✅ | **Parcial:** falha de leitura de nota passa por "não há nota" | AUD-CORE-APP-031 |
| R16-26 / D-18 | ✅ | **Parcial:** o painel Info ficou de fora, e idade 0 passa | AUD-CORE-APP-040, AUD-CORE-APP-037 |
| R16-02 | ✅ | **Parcial:** a tela inicial segue com a pergunta antiga | AUD-CORE-APP-038 |
| R16-23 | ✅ | **Com ressalva:** a nota que não cabe é descartada devolvendo sucesso | AUD-CORE-APP-006 |
| RS-IHM-12 | ✅ | Tela e persistência sem produtor nem consumidor | AUD-CORE-APP-026 |
| RS-MED-12 (D-20) | ✅ | Conta certa; "zera no exame novo" não vale para o painel aberto | AUD-CORE-APP-005 |
| RS-IHM-04 | ✅ | Exame salvo espelha o buffer ao vivo | AUD-CORE-APP-003 |
| D-9 | decidida | As curvas do encerrado não ficam | AUD-CORE-APP-035 |

**Confirmados de verdade no código, por pelo menos um revisor:** R-2, R-3, R-4, R-8, P-23 (aviso), P-24, R16-01, R16-03, R16-04, R16-06, R16-09, R16-10, R16-11, R16-12, R16-13, R16-15, R16-18, R16-19, R16-20, R16-21, R16-22, R16-24, R16-25, R16-27, R16-29, R16-36; HSE ligado, guarda `s_toqueOk`, callback de erro da GPU, relógio da DCACHE2, terceira FIFO USB, contadores saturados da UART.

**Conhecidos que seguem abertos, sem acréscimo:** N-3, N-5, N-7, R16-14, R16-16, R16-34, RS-ALM-12, M-3, sequencial repetido. O **N-7 continua fora do DOC-SW-07 e do DOC-SW-10**, como a R16 já dizia. O N-3 e o item J da revisão de 23/09 também seguem no código. *(Em 02/12/2026: o N-3 foi corrigido em 31/10/2026, com o AUD-CORE-APP-017, e o item J em 02/12/2026, §12.1.)*

### 12.3 Divergências entre revisores

| Tema | Posições | Situação |
|---|---|---|
| R16-07 está corrigido? | Revisor 2 listou como corrigido; Revisor 1 mostrou que não | **Resolvida por execução:** Revisor 1 certo (AUD-CORE-APP-001). O Revisor 2 conferiu o código de cada função, e não a ordem do arranque |
| O nitrogênio pode passar de um exame a outro? | Revisor 2 "não achou caminho"; Revisores 1 e 3 acharam | **Resolvida por execução:** existe (AUD-CORE-APP-005). O modelo zera certo; o painel guarda o valor |
| Tirar a linha do `mktime` em `general.c:536`? | Revisor 1 sim; Revisor 5 não | **Resolvida por leitura:** não. `Rtc.hpp:48` usa `tm_wday` (AUD-CORE-APP-036) |
| Severidade do transporte do MAG | Revisor 5 Alto; Revisor 4 Baixo | Fatos iguais. Ficou Médio como leitura de engenharia. **Em aberto:** só se resolve criando o projeto da placa (AUD-CORE-APP-023) |
| Severidade de amostra corrompida | Revisor 2 Médio; Revisor 3 Baixo | Médio, pelo CSV (AUD-CORE-APP-013) |
| Severidade de exame sem amostras | Revisor 2 Médio; Revisor 1 Baixo | Médio, reproduzido (AUD-CORE-APP-007) |
| Extrair o modelo da tela antes ou depois do R-7? | Revisor 1 antes; Revisor 5 depois | **Em aberto, sem escolha arbitrária.** Antes: o R-7 nasce num caminho limpo. Depois: não se movem duas coisas de uma vez. Falta saber o tamanho do parser, que depende do formato do MAG4 (AUD-CORE-APP-028) |


## 13. Itens que dependem de hardware

### 13.1 O que pode falhar no U5 real, e como comprovar

Complementa `HM_BL/Docs/ROTEIRO-BANCADA-1-DEVKIT.md`. Nada desde 24/09 rodou na placa.

| Item | Por que só a placa responde | Origem |
|---|---|---|
| Faixa da PLL3 errada para 4 MHz | a HAL mostra a faixa errada; falta o efeito elétrico no LTDC | R16-33, §10 |
| Deriva do MSI como relógio do sistema | medir contra o HSE; o port de referência rodou com HSE | R16-17 |
| Espera da GPU sem teto, volta da numeração | só em silício | R16-05 |
| Rasgo no `flush_cb` e escrita com recarga pendente | depende do tempo real de desenho; contar `VBR` ligado na entrada do flush | backlog, AUD-CORE-APP-058 |
| Painel a 60 quadros, em `DEMO=1` **e** `DEMO=0` | o arranjo de RAM muda entre os builds | AUD-CORE-APP-053 |
| Pisca e pulsos de alarme | cronometrar com o painel desenhando | AUD-CORE-APP-019, R16-14 |
| Toque preso, flat solto, `BSP_TS_Init` falhando | segurar SCL, soltar o flat | AUD-CORE-APP-021 |
| Bus error espúrio no I2C do toque | contar `BERR` e `BUSY` com o dedo arrastando por minutos | AUD-CORE-APP-057 |
| UART4 no extremo da deriva do MSI | orçamento de 3,33 %: medir o baud real, de preferência em temperatura, ou rodar o PLL1 do HSE | R16-17, §10.2 |
| Custo real de `computeRange` em `double` por software | medir com `g_perf` | AUD-CORE-APP-020 |
| Ícones com alinhamento | olhar com o vetor deslocado | AUD-CORE-APP-042, lvgl#9975 |
| Brilho | medir, ou ler `TIM3->CCR4` por SWD | AUD-CORE-APP-022 |
| Polaridade e despertar do Standby | medir corrente e despertar | AUD-CORE-APP-025 |
| Heap do LVGL com o painel do nitrogênio em exame gravando | `LV_ASSERT_HANDLER` é `while(1)`, sem watchdog | P-02, P-20 |
| Corte de energia na escrita do cabeçalho | pede o backend de produto | AUD-CORE-APP-014, AUD-CORE-APP-015 |
| Efeito de comandos com o MAG | sniffer na UART4 | AUD-CORE-APP-017, AUD-CORE-APP-016 |
| Som | não existe hoje | P-03, AUD-CORE-APP-024 |

**Dependências do R-7, sem proposta de fazer agora:** parser e `sensorBackend_t` real; `sensorsTick` periódico mesmo sem quadro (N-7); `sensorsInit` e backend em `DEMO=0`, depois de `alarmsInit` (AUD-CORE-APP-043); ler `MAG_RSP_*` no lugar do relógio de 40 s (RS-MAG-06); veto ou não de `magIniciaExame`; recusa de sinal negativo; significado de `fault` (AUD-CORE-APP-016); unidades e STPD/ATPS (D-7); o que sai em SETUP e CALIBRATING; quem chama `calFactorsMarkDone`; CF no arranque depois de exame interrompido (`magReset` não tem chamador); consumir o anel fora de `usbCdcPronto()`; byte com erro de quadro, que hoje entra como dado; `EXAM_WHY_NO_FLOW` não olha o modo, e se o MAG não entregar VE no Espontâneo toda amostra sai suspeita.

**Dependências do R-1:** ler a causa do reset; `g_falta` fora do `.bss`; trechos longos sem laço (zeragem do `.bss`, LSE até 5 s, splash até 15 s, semeadura); `nema_sys_init` também trava em laço se o pool falhar.

### 13.2 O que funciona só por causa do simulador

| Mascaramento | Efeito | Achado |
|---|---|---|
| `itReinicia()` chama `examFlowInit` antes de `SplashRestoreSaved` | D-14 verde, e quebrada no arranque real. Mesma família do `HM_BL_THEME`, que aplicava o tema antes do `main_app()` | AUD-CORE-APP-001 |
| No simulador o backend de exames entra depois do `main_app()`; no firmware, antes | as plataformas não atravessam o arranque do mesmo jeito | AUD-CORE-APP-001 |
| `calChartsSetSource(0)` à mão, em `monitoracaoParaOGrafico()` e outros | gráficos certos só no teste | AUD-CORE-APP-002 |
| Tique de 10 ms no alarme; 100 ms no produto | pisca de 250 ms só no teste | AUD-CORE-APP-019 |
| `examFlowEnterMonitoring()` de IDLE, caminho que a tela bloqueia | `R16-07: comecar outro exame apaga o aviso` testa outro fluxo | AUD-CORE-APP-001 |
| `sensorsInit` depois de `alarmsInit`; no alvo, o inverso | alarme inicial de enlace só existe no teste | AUD-CORE-APP-043 |
| Navegação por `lv_obj_send_event` e `loadXScreen`, pulando a pilha real | "Voltar" da busca nunca testado | AUD-CORE-APP-018 |
| Casos D-20 sempre fecham o painel antes de sair | painel órfão nunca visto | AUD-CORE-APP-005 |
| Dado do simulador é um exame real; o do alvo, senoide | comparar curva entre os dois não vale | AUD-CORE-APP-027 |
| `demo_backends.c` não roda no simulador | reciclagem de vaga, teto de 1.487 amostras e recusa de exportação sem caso | — |
| Backend abre e fecha arquivo a cada escrita, ou é RAM | durabilidade e corte de energia sem exercício | AUD-CORE-APP-014 |
| `powerManager.cpp`, `Rtc` real, `beep`, `PowerTask` | não entram, ou são no-op | AUD-CORE-APP-044, AUD-CORE-APP-025 |
| Calibração de 3 s; modo padrão Espontâneo | outro comportamento do aparelho | — |

**Recomendação que resolve a família:** um caso de arranque real na bateria, e uma regra: preparação de teste não pode chamar o que o produto não chama.


## 14. Itens que dependem de decisão clínica ou de produto

Nada aqui foi decidido pela auditoria.

| # | Pergunta | Achado |
|---|---|---|
| 1 | "Novo exame" abre vazio, ou com o paciente anterior e conferência? | AUD-CORE-APP-008 |
| 2 | Os limites de alarme voltam ao padrão no paciente novo? São do paciente ou do serviço? Os comentários dizem paciente | AUD-CORE-APP-011 |
| 3 | O "Novo exame" da monitoração muda de nome, pede confirmação de paciente? | AUD-CORE-APP-009 |
| 4 | Ajustes e limites ficam inalcançáveis com exame gravando? | AUD-CORE-APP-010 |
| 5 | A equação do predito vai no cabeçalho do exame? O resultado diz qual usou? | AUD-CORE-APP-012 |
| 6 | Quadro com `fault` conta como medida? | AUD-CORE-APP-016 |
| 7 | Fisiológico é inibido sem medida de agora, ou a técnica sobe de prioridade? | AUD-CORE-APP-029 |
| 8 | Padrão de alarme: valores contra a IEC 60601-1-8 | AUD-CORE-APP-019 |
| 9 | Falha do toque vira alarme técnico? Com que mensagem? | AUD-CORE-APP-021 |
| 10 | D-9: as curvas do encerrado ficam, ou o texto muda? | AUD-CORE-APP-035 |
| 11 | Qual é o marco que apaga o aviso da D-14: tocar em "Novo exame" ou começar a gravar? | AUD-CORE-APP-001 |
| 12 | Desligar com exame gravando pede confirmação e finaliza? | AUD-CORE-APP-025 |
| 13 | Som do produto: DAC ou buzzer? | AUD-CORE-APP-024 |
| 14 | D-20: constantes, faixa, RQ não proteico fora de 0,707-1,00 em 28,5 % da grade, REE pela Weir completa (já registrados no DOC-SW-03) | §9.1 |
| 15 | Grafia do REE: "1.850" ou "1850" entre telas | AUD-CORE-APP-045 |

Seguem pendentes, de antes: D-6, D-7, D-8, classe de segurança, severidades, desempenho essencial, Owen na D-18, autorização para `demo_backends.*` e `mag_uart.c`. Licenças: DT-3 (AUD-CORE-APP-047).


## 15. Limitações da auditoria

### 15.1 O que foi usado

Leitura integral do escopo por agentes de IA; `git`, `nm`, `objdump`, `size`; builds de evidência numa cópia do commit fora do repositório (`DEMO=1` com `--print-gc-sections`, `DEMO=0`, varredura de avisos, `-fanalyzer`, `-fstack-usage`); simulador instrumentado em cópia. O build normal reproduziu os 515.708 B de código do commit. ELF, mapas e registros dos dois builds estão em `D:\arquivo-capnografo\trabalho\aud-2026-10-30\guardado\`; as cópias de trabalho foram apagadas ao fim.

### 15.2 Reproduções em execução, pelo coordenador

Simulador compilado de uma cópia do commit, com casos temporários acrescentados só na cópia. Plataforma `offscreen`, sem tela. Nada disso voltou ao repositório. Registros em `D:\arquivo-capnografo\trabalho\aud-2026-10-30\guardado\`: `repro-boot.txt`, `repro-casos.txt`, `repro-r201.txt`, com os scripts `repro.py` e `repro2.py`.

| Achado | Resultado medido | Controle |
|---|---|---|
| AUD-CORE-APP-001 | `interruptedId` 1 logo depois do `main_app()`, 0 depois do splash; tela "Equipamento pronto"; lista com `interrompido` = 1 | chamar a checagem de novo acende o aviso |
| AUD-CORE-APP-002 | exame B com VO2 300 mostra 200, de A | `calChartsSetSource(0)` antes: 300 |
| AUD-CORE-APP-003 | exame salvo 200; um toque: rótulo "10 min", 300 | antes do toque: 200 |
| AUD-CORE-APP-005 | N zerado no modelo, painel com "12,0"; Salvar: 120 dg no cabeçalho de outro paciente | antes de salvar: modelo com 0 |
| AUD-CORE-APP-006 | `examFlowMarkerNote` verdadeiro; nota fora do CSV; 0 marcadores | — |
| AUD-CORE-APP-007 | exame Z sem amostras mostra "Paciente A", REE 1390 | — |
| AUD-CORE-APP-019 | meio período de 300 ms com tique de 100 ms | 250 ms com tique de 10 ms |

Primeira rodada do AUD-CORE-APP-002 saiu sem valor de prova: as duas aberturas deram 250, de um exame de casos anteriores, porque a fonte vinha suja. Foi refeita com a fonte zerada.

O Revisor 2 mediu AUD-CORE-APP-014, AUD-CORE-APP-015, AUD-CORE-APP-013 (parte do CSV) e AUD-CORE-APP-030 em arnês com cópias de `examStore.c` e `crc32.c`, gcc do PC, backend em RAM e `app.h` de mentira: isso não é o simulador nem a placa.

### 15.3 O que não foi feito

- **Nada rodou na placa.** Tudo sobre temporização, LTDC, GPU, I2C e USB é leitura, conta ou estimativa. Os tempos do AUD-CORE-APP-020 são estimativas.
- **O `Core` não teve execução nenhuma**, nem verificação dinâmica. Não roda no simulador.
- **Sem verificação dinâmica de memória:** sem ASan no MinGW do Qt. Comportamento indefinido só em x86-64, em `App`, nos caminhos da bateria.
- **Documentos da ST:** DS14102, UM3223, ES0595 e RM0456 foram consultados nas partes que tocam o firmware, e não linha a linha; as tabelas foram lidas por extração de texto, sem ver a página. Coeficientes e constantes clínicas comparados com o que os revisores conhecem, sem os artigos.
- **Lentes secundárias parciais:** o Revisor 3 leu por trechos as telas fora da lista de prioridade; o Revisor 5, as telas grandes, por busca dirigida. Cada arquivo teve leitura integral do seu responsável.
- **Grafo de chamadas completo não feito.** Configurações alternativas compiladas em 11 fontes, sem linkar.
- Cobertura de glifos nos três idiomas, conteúdo do `.ioc` e texto das licenças contra os originais não foram conferidos.
- **Achados sem execução:** "Confirmado no código" é caminho seguido à mão. Podem existir erros de leitura; o "Como verificar" de cada um é a prova.
- Revisores foram instruídos a cruzar com revisões e backlog, mas a busca é por palavra-chave: pode haver registro antigo com outras palavras.
- A bateria normal não foi repetida com janela nesta auditoria, para não usar a tela do PC.
- **Desvio registrado:** o Revisor 4 gravou por engano `/tmp/irqn_u5.txt`, fora do repositório, e apagou. Sem efeito.


## 16. Recomendações ordenadas por prioridade

Direção, sem implementar. A ordem pesa dado de paciente, custo e o que destrava o resto. Marcar **antes de corrigir** o caso de bateria que falha hoje: os "Como verificar" já dizem qual.

**Prioridade 1: dado de paciente e controles que não atuam. Tudo verificável no simulador.**
1. AUD-CORE-APP-001: separar "zerar a sessão" de "iniciar o módulo", e pôr na bateria um caso que atravesse o arranque real. Corrigir o estado do R16-07 e do P-30 nos documentos.
2. AUD-CORE-APP-002 e AUD-CORE-APP-003: um dono só para "qual exame esta tela mostra"; `usingFile()` verdadeiro sempre que o exame mostrado não é o ao vivo; tile de energia do arquivo, ou `--`. Identificar paciente e exame na tela de gráficos.
3. AUD-CORE-APP-005: `nitroPanelClose()` em `loadCalorimeterScreen` e nos caminhos de saída, como a nota e a pergunta de abortar.
4. AUD-CORE-APP-007: ramo de falha que limpa a tela.
5. AUD-CORE-APP-006: gravar o pendente antes de fechar, ou dizer que não gravou.
6. AUD-CORE-APP-013: um predicado único na leitura de amostra, para os três leitores.
7. **Processo:** revisar os `calChartsSetSource` e os atalhos da bateria contra o caminho do produto, e medir alarme com o tique real (AUD-CORE-APP-019).

**Prioridade 2: decisões do RT**, §14, itens 1 a 7. Baratas agora, caras depois de haver exames reais.

**Prioridade 3: antes do R-7.**
8. AUD-CORE-APP-017: abrir o arquivo primeiro, e só então falar com o MAG; fechar o N-3 junto.
9. AUD-CORE-APP-043 e N-7: `sensorsTick` por relógio, alarme inicial sobrevivendo ao arranque.
10. AUD-CORE-APP-023: separar andaime de placa, com `#error` para placa sem transporte. Mexe em `mag_uart.c`, protegido: depende de autorização.
11. AUD-CORE-APP-027: avisar no roteiro da bancada já, antes de a placa chegar. Não depende de código.
12. Decidir a ordem do AUD-CORE-APP-028 frente ao R-7 (§12.3).

**Prioridade 4: antes do backend de armazenamento.**
13. Definir no contrato do backend a atomicidade e a durabilidade exigidas (AUD-CORE-APP-014, AUD-CORE-APP-015); `sync` no `examBackend_t`.
14. AUD-CORE-APP-020: fatiar busca, exportação e varredura.
15. AUD-CORE-APP-012, AUD-CORE-APP-030, AUD-CORE-APP-031.

**Prioridade 5: bancada** (§13), com os itens somados ao roteiro existente. Na primeira sessão: conferir o `BERR` do toque (AUD-CORE-APP-057), contar o `VBR` pendente (AUD-CORE-APP-058), corrigir a faixa do PLL3 por `MX_LTDC_ClockConfig` (R16-33) e decidir o PLL1 do HSE (R16-17, §10.2).

*Situação em 02/12/2026:* o AUD-CORE-APP-058 foi corrigido em 12/11/2026 (`2a3e333` e `9686731`, medido no kit). O 057, o R16-33 e o R16-17 seguem abertos; o R16-17 foi medido no kit em 25/11 (+0,954 %, P-45), sem mudança feita. *Em 03/12/2026* o R16-17 foi corrigido: PLL1 do HSE, com +0,001 % medido no kit. O R16-34 também foi corrigido em parte, com o CSS ligado, mas a reação não foi provocada.

*Situação das outras prioridades em 02/12/2026:* a prioridade 2 foi decidida e feita no simulador em 18/11/2026 (`87bc6e0`); o AUD-CORE-APP-022 (brilho), que não tinha prioridade numerada, foi corrigido em 14/11/2026 (`548c7f9`). A prioridade 6 segue aberta: o `DEMO=0` do Makefile instala o MAG desde 26/11/2026, mas a memória continua em RAM, não há guarda de liberação nem configuração de produção no CubeIDE (004), nem som (024), nem desligamento (025).

*Situação em 03/12/2026, à tarde, sem kit e sem MAG (sem commit enviado):* o AUD-CORE-APP-015 foi corrigido no simulador (PEN-111): o arquivo menor que o cabeçalho conta só as amostras que existem, a leitura em bloco devolve o que há e o CSV diz quantas se perderam no fim. A prioridade 10 (AUD-CORE-APP-023) foi feita em parte (PEN-112): as chaves de placa passaram a `Core/Inc/placa.h`, separando o andaime USB do transporte do MAG, com `#error` para placa sem transporte; compila nas três configurações, e falta ver no kit. O AUD-CORE-APP-050 virou tabela explícita de origens em `examFlow.c` (`trocaEstadoDe[]`, PEN-169), com o comportamento de antes; fechar algum caminho é decisão do RT (pergunta 62 da folha de 03/12).

**Prioridade 6: configuração de produção** (AUD-CORE-APP-004, AUD-CORE-APP-024, AUD-CORE-APP-025): guarda de compilação que proíba `HM_BL_DEMO=1` em liberação, hardware de som decidido e ligado ao motor, desligamento que feche o exame, causa do reset lida.

**Prioridade 7: limpeza**, com ELF igual antes e depois: §11, comentários (AUD-CORE-APP-048), documentos (AUD-CORE-APP-049), e pôr o N-7 no DOC-SW-07 e no DOC-SW-10.


## 17. Arquivos ainda não revisados ou parcialmente revisados

**Nenhum arquivo próprio ficou sem revisão.**

**Parciais (2):** `Application/App/gui/Resouces/Logo.c` e `Application/App/gui/Resouces/battery.c`: todas as linhas fora do vetor foram lidas, e os bytes foram contados por script, sem inspeção do conteúdo do bitmap. São imagens descartadas pelo linker, sem efeito no binário.

**Revisados com ressalva:** `gui/lucide.c` (bytes dos ícones não comparados com os SVG, que estão fora do repositório); `gui/calLicenses.c` (texto não comparado com os originais); arquivos gerados pela ST e modelos adaptados (lidos inteiros, sem comparação linha a linha com o pacote original).

**Fora do escopo, lidos só por interface:** ver a nota da §3.

### Critério de conclusão

| Critério | Situação |
|---|---|
| Todos os arquivos próprios inventariados | ✅ 105 de 105 |
| Cada arquivo com status explícito | ✅ §4 |
| Todos os achados com localização e evidência | ✅ 58 de 58 |
| Duplicações entre revisores consolidadas | ✅ 72 brutos em 58 |
| Hardware separado do verificável por código | ✅ §13 e coluna da tabela |
| Confirmado distinto de hipótese | ✅ campo Confiança e §15.2 |
| Nenhum arquivo de implementação modificado | ✅ conferido por `git status` ao fim da auditoria |

**A auditoria está concluída dentro dos limites da §15.** Isso não quer dizer que o firmware esteja livre de defeitos: quer dizer que os dois diretórios foram percorridos por inteiro e que o que se achou está aqui.

## Anexo: IDs provisórios dos revisores

Os relatórios originais, com as tabelas completas, estão em `D:\arquivo-capnografo\trabalho\aud-2026-10-30\guardado\revisor-1.md` a `revisor-5.md`. Cuidado: os IDs `R2-01`, `R3-03` e parecidos também existem nas revisões antigas do projeto, com outro significado. Nesta tabela, são os desta auditoria.

| ID final | IDs dos revisores |
|---|---|
| AUD-CORE-APP-001 | R1-01, R2-14 |
| AUD-CORE-APP-002 | R2-01, R3-01 |
| AUD-CORE-APP-003 | R2-02 |
| AUD-CORE-APP-004 | R5-02 |
| AUD-CORE-APP-005 | R1-03, R3-09 |
| AUD-CORE-APP-006 | R1-02 |
| AUD-CORE-APP-007 | R2-05, R1-11 |
| AUD-CORE-APP-008 | R2-03, R1-07 |
| AUD-CORE-APP-009 | R1-06 |
| AUD-CORE-APP-010 | R1-08 |
| AUD-CORE-APP-011 | R2-10 |
| AUD-CORE-APP-012 | R2-04 |
| AUD-CORE-APP-013 | R2-08, R3-05 |
| AUD-CORE-APP-014 | R2-06 |
| AUD-CORE-APP-015 | R2-07 |
| AUD-CORE-APP-016 | R2-09 |
| AUD-CORE-APP-017 | R1-05, R2-16 |
| AUD-CORE-APP-018 | R1-04 |
| AUD-CORE-APP-019 | R3-02 |
| AUD-CORE-APP-020 | R3-03 |
| AUD-CORE-APP-021 | R4-02, R3-07 |
| AUD-CORE-APP-022 | R4-01, R5-05 |
| AUD-CORE-APP-023 | R5-01, R4-03 |
| AUD-CORE-APP-024 | R5-03 |
| AUD-CORE-APP-025 | R5-04, R1-16 |
| AUD-CORE-APP-026 | R5-06 |
| AUD-CORE-APP-027 | R5-07 |
| AUD-CORE-APP-028 | R1-09, R5-08 |
| AUD-CORE-APP-029 | R2-11 |
| AUD-CORE-APP-030 | R2-12 |
| AUD-CORE-APP-031 | R2-13 |
| AUD-CORE-APP-032 | R1-10, R2-19 |
| AUD-CORE-APP-033 | R1-12 |
| AUD-CORE-APP-034 | R1-13 |
| AUD-CORE-APP-035 | R1-14 |
| AUD-CORE-APP-036 | R1-15 |
| AUD-CORE-APP-037 | R2-15 |
| AUD-CORE-APP-038 | R2-17 |
| AUD-CORE-APP-039 | R2-18 |
| AUD-CORE-APP-040 | R3-04 |
| AUD-CORE-APP-041 | R3-06 |
| AUD-CORE-APP-042 | R5-12 |
| AUD-CORE-APP-043 | R5-13 |
| AUD-CORE-APP-044 | R5-11 |
| AUD-CORE-APP-045 | R5-14 |
| AUD-CORE-APP-046 | R5-15, R1-17 |
| AUD-CORE-APP-047 | R5-16 |
| AUD-CORE-APP-048 | R5-09 |
| AUD-CORE-APP-049 | R5-10 |
| AUD-CORE-APP-050 | R1-18 |
| AUD-CORE-APP-051 | R2-20 |
| AUD-CORE-APP-052 | R3-08 |
| AUD-CORE-APP-053 | R4-04 |
| AUD-CORE-APP-054 | R5-17 |
| AUD-CORE-APP-055 | R5-18 |
| AUD-CORE-APP-056 | R5-19 |
| AUD-CORE-APP-057 | R4-05 |
| AUD-CORE-APP-058 | R4-06 |
