# 05 — Projeto detalhado dos itens de software

| | |
|---|---|
| **Documento** | DOC-SW-05, Projeto detalhado |
| **Cláusula** | IEC 62304 §5.4 (detalhamento em unidades), §5.4.2 a §5.4.4 (interfaces e verificação do projeto) |
| **Base** | código no commit `c556901`, com as correções registradas até 31/10/2026; cita função, e não número de linha |
| **Situação** | rascunho técnico |

Para cada item: o que ele garante, a interface que os outros usam, as constantes
que decidem comportamento e o que se sabe de errado nele. As constantes estão
aqui porque várias são decisões clínicas provisórias, e quem audita precisa
achá-las sem ler o código.

---

## 1. Fluxo do exame — `examFlow.c/.h`

**Garante:** uma fonte de verdade só para o estado do exame; as telas não
guardam estado próprio (cabeçalho de `examFlow.h`).

| Função | Transição | Chamada por |
|---|---|---|
| `examFlowStartSetup` | → SETUP; se gravava, encerra o MAG e descarta; esquece resumo, marcadores e a falha de gravação do exame anterior; zera o cadastro (`hmbl.patient`, decisão 1 de 18/11); volta os limites de alarme aos de fábrica e os grava (decisão 2, RS-ALM-17) | cartão "Novo exame" (`calHome.c`) |
| `examFlowSetupDone` | SETUP → CALIBRATING | tela de cadastro |
| `examFlowCalibrationPassed` | CALIBRATING → READY, zera o tempo | tela de calibração |
| `examFlowEnterMonitoring` | IDLE, SETUP, CALIBRATING ou READY → READY; RECORDING e FINISHED ficam (D-12, 16/10) | "Retomar", semeadura de demonstração |
| `examFlowStartRecording` | READY ou FINISHED → RECORDING; abre o arquivo, zera o resumo diário e os marcadores, e zera a história da monitoração (R-3, D-3) | botão "Iniciar gravação" |
| `examFlowContext` | não muda estado: diz se há exame, preparação, exame ao vivo ou encerrado (R-2). É a única definição de "exame ativo" | alarmes, monitoração, tela inicial, simulador |
| `examFlowFinish` | RECORDING → FINISHED; fecha e salva; manda `CF` ao MAG | botão "Finalizar" |
| `examFlowAbort` | → IDLE; se gravava, **apaga** o arquivo e esquece o resumo; manda `CF` ao MAG | botão da barra (gravando), voltar do cadastro |
| `examTimerTick(deltaMs)` | o relógio do exame: avança o modelo da monitoração e depois o exame, com o tempo real (R-4) | laço principal (`main.c`; `LvglSimulator::tick` no simulador) |
| `examFlowTick(dt)` | avança o tempo e grava uma amostra por intervalo; depois de atraso, uma só; no teto de 24 h, finaliza e salva | `examTimerTick` |
| `examFlowMarker` / `examFlowMarkerNote` | marca a próxima amostra e prende uma nota; duas notas para a mesma amostra se juntam (R16-23) | botão "Marcar evento" |

**Constantes:** intervalo de amostra de 10, 30 ou 60 s (ajuste do operador),
congelado no início do exame; piso de segurança de 10 s
(`SAMPLE_INTERVAL_FALLBACK_MS`).

**Motivo de invalidez gravado em cada amostra** (`examFlowWhyInvalid`): sinal
implausível, enlace ou sensor em falha, FiO2 acima de 60 %
(`FIO2_RELIABLE_MAX_PCT`), calibração vencida, sem ventilação
(`VE_DISCONNECT_LPM`).

**Teto de sessão:** 24 h (`EXAM_MAX_DURATION_MS`); `examFlowAutoFinished()` diz se
o exame foi encerrado por ele. Com o armazenamento falhando no teto, o
fechamento é tentado de novo uma vez por segundo (`EXAM_CAP_RETRY_MS`, R16-20).

**Conhecido:** o tempo real só foi verificado no simulador, com o delta
injetado; a recusa do MAG a um comando é descartada. O encerramento pelo teto
avisa o operador desde 13/10 (P-23); até 17/10 este parágrafo dizia que não.

---

## 2. Sensores — `sensors.c/.h`

**Garante:** é o **único** escritor de `hmbl.sensorData`. Nada acima dele lê o
backend.

- `sensorBackend_t` com `init`, `poll` e `deinit`. O driver do MAG4 implementará
  essas três, e nada acima muda.
- **Leitura não finita é recusada na entrada** (`leituraFinita`, em `sensors.c`; o predicado recusa também módulo acima de 10⁶),
  com guarda de compilação contra `-ffast-math`.
- **Deriva** RQ = VCO2/VO2 e REE por Weir abreviado, num lugar só
  (`derive`, em `sensors.c`), e só com consumo medido: abaixo de 1 mL/min de
  VO2, ou com VCO2 negativo, os dois valem zero (R-5).
- **Enlace:** sem quadro além da validade do último (`validoMs` do quadro, entre
  `SENSOR_TIMEOUT_MS`, 3 s, e `SENSOR_VALIDADE_MAX_MS`, 15 s; zero vale 3 s)
  levanta `ALARM_TECH_SENSOR_LINK`. O MAG manda um quadro por respiração, e o
  `magSensor.c` pede 2,5 respirações (decisão do RT, 30/11/2026). Ao iniciar o
  registro, `sensorsDescartaAnterior()` tira de cena o valor de antes; falha acusada pelo sensor levanta
  `ALARM_TECH_SENSOR_FAIL`.

**Conhecido:** o sinal dos valores não é conferido na entrada, à espera do
contrato do MAG4. Com o MAG (`magEsperaConfirmacao(true)`, só `DEMO=0`), o
`mag.c` segura o exame seguinte até o 0xF1 "0" e desfaz o início recusado
(`desfazInicio`, em `examFlow.c`), que devolve a tela do exame encerrado
(`calorimeterDevolveHistoria`, `examDailyDevolve`). O tempo sem quadro só conta se `sensorsTick` rodar
periodicamente (N-7, P-44). Sensor congelado (sequencial repetido) não renova o
enlace nem é aplicado, só contado; sequencial que volta ou salta mais que
`SENSOR_SALTO_MAX` ressincroniza sem somar perdidos (PEN-109, 03/12/2026). **Isso não protege o MAG4:** o firmware numera os quadros dele (`magSensor.c`, `++s_seq`), o número nunca repete, e um MAG congelado continua passando como vivo (PEN-175, segunda revisão de 04/12). Quadro com `fault` **não** é medida (decisão 6 de 18/11, RS-MED-13; a
confirmar com o contrato do MAG4): `sensors.c` só o aceita como leitura de agora se
for finito e sem `fault`. Até 18/11 contava como medida (AUD-CORE-APP-016).

---

## 3. Alarmes — `alarms.c/.h`, `audio.c/.h`

**Garante:** três prioridades, com sinal visual e padrão sonoro distintos;
técnico separado de fisiológico; pausa de áudio limitada a 120 s
(`ALARM_SILENCE_MS`); elevação de prioridade rearma o som; sinalizador na barra
de status, que a navegação nunca esconde. Com mais de uma condição ativa, a
faixa mostra a mais grave e "+N" (D-16, 17/10). **Exceção desde 18/11 (decisão 7,
RS-ALM-19):** sem medida de agora, a faixa mostra a causa técnica (enlace, falha
ou sinal), mesmo que haja fisiológico de prioridade maior ativo, que é de um
número que já não se mede.

| Condição técnica | Prioridade |
|---|---|
| `SENSOR_LINK`, sem comunicação com os sensores | alta |
| `SENSOR_FAIL`, sensor acusou falha | alta |
| `SIGNAL_BAD`, valores implausíveis | média |
| `STORAGE_FAIL`, gravação recusada | média |
| `CALIB_EXPIRED`, calibração vencida | baixa |
| `LIMITS_LOST`, limites gravados recusados | baixa |
| `CONFIG_SAVE`, limites, ajustes ou calibração não gravaram (D-13) | baixa |
| `CLOCK_UNSET`, relógio sem hora válida (D-15) | baixa |

| Regra fisiológica | Prioridade |
|---|---|
| FiO2 baixa ou alta | alta |
| VO2, VCO2, REE, RQ e FR, baixos ou altos | média |

**Quando vale:** as regras fisiológicas só são julgadas com o paciente ligado,
pelo `examFlowPatientConnected()`: exame ao vivo (READY ou RECORDING), ou
encerrado pelo teto de 24 h (D-10, 16/10). SETUP e CALIBRATING ficam de fora
de propósito (`alarms.c`, antes de `evaluate`), e o encerrado pelo operador desde 25/09
(D-1). **A FR só é julgada no modo Ventilador** (D-2).

**Limites:** de fábrica, os de calorimetria nascem desligados (sem indicação na
tela: achado C-A1 de 24/11, decisão do RT). Voltam aos de fábrica, e são
gravados, a cada "Novo exame" (decisão 2 de 18/11, RS-ALM-17). O **máximo de FR
nasce ligado em 35 irpm**, por causa da ordem do enum (`resetSettings`, em `appDefaults.c`). Os
valores sugeridos (`alarmsSuggestions`, em `alarms.c`) **não são limiares clínicos validados**:
derivam das faixas de plausibilidade, enquanto a planilha de requisitos clínicos
não chega.

**Conhecido:** sem histerese nem retenção; `CALIB_EXPIRED` não dispara em build
nenhum (`calFactorsMarkDone` só é chamado ao restaurar o que foi salvo, e a
bateria fabrica a condição); o relógio da pausa usa passo fixo; não há backend de áudio no
firmware.

---

## 4. Monitoração — `gui/calorimeter.c`

A tela de monitoração guarda também parte do modelo, e é por isso que ela
aparece aqui.

| Constante | Valor | O que decide |
|---|---|---|
| `CAL_TASK_MS` | 500 ms | período do redesenho e cadência das leituras da janela de 5 min |
| `VAR_WINDOW` | 600 leituras (5 min) | janela de variabilidade |
| `VAR_STEADY_PCT` | 10 % | limiar de estado estacionário (CV de VO2 **e** de VCO2) |
| `PLAUS_VO2` | 30 a 1.200 mL/min | plausibilidade |
| `PLAUS_RQ` | 0,60 a 1,30 | plausibilidade |
| `PLAUS_FIO2` | 15 a 100 % | plausibilidade |

- `calorimeterStep(dtMs, tela)`: com `dtMs` (o tempo real, vindo de
  `examTimerTick`) a janela, as tendências e a energia avançam; com `tela`, os
  widgets são atualizados. O temporizador da tela e a entrada na tela chamam com
  `dtMs` zero: só redesenham.
- **Confirmação de abortar** (R-8): gravando, `abortEvent` só abre o painel
  `wd_abort`, sobre um véu clicável que cobre a página; o exame segue andando.
  `abortDiscardEvent` só descarta se o estado ainda é `RECORDING`. O painel
  fecha sozinho se o exame acaba com ele aberto, e ao reentrar na tela.
  **No exame encerrado o mesmo painel é a pergunta do "Repetir exame"**
  (decisão 3 de 18/11, RS-FLX-19): com `dlgRepetir`, o botão grava um exame
  novo, e só se o estado ainda é `FINISHED`; a pergunta não fecha sozinha.
- **Plausibilidade só com o paciente ligado**: exame ao vivo (READY ou
  RECORDING), ou encerrado pelo teto de 24 h (D-10). Sem exame, o sensor lê o
  ar, e isso é o esperado.
- **RQ em âmbar** fora de 0,70 a 1,00, julgado pelo número que a tela mostra,
  arredondado em centésimos como o `formatBR` (R16-21).
- **Substratos:** três arcos, GORD, CARB e PROT, de uma conta só
  (`substrates.c`), a mesma do resultado e do CSV. São a fração da energia,
  pelos equivalentes da tabela de Lusk (5,047 e 4,686 kcal por litro de O2;
  D-19). Com o nitrogênio urinário de 24 h (D-20), a proteína sai do VO2 e do
  VCO2 antes (5,92 L e 4,75 L por grama de N; 4,485 kcal por litro de O2), e
  os três somam 100 %; sem ele, o PROT é `--`. O toque no arco PROT abre o
  painel do nitrogênio (`gui/nitroPanel.c`), criado ao abrir e apagado ao
  fechar, porque duas telas o usam; o resultado o abre pelo botão
  "Nitrogênio".
- **Botão de gravar:** ignora toques no primeiro segundo depois de trocar de
  função (D-17).
- **Estado estacionário** exige a janela cheia e os dois CV dentro do limiar
  (`calorimeterIsSteady`). A flag vai gravada em cada amostra.
- **Energia acumulada** em double, zerada a cada gravação nova.
- **Tendências:** 60 pontos no passo do intervalo de amostra; cinco níveis de
  janela (10 min a exame inteiro); a de energia decima em vez de rolar.

**Corrigidos depois deste texto:** a janela de 5 min, as curvas e as marcas
zeram ao começar a gravar (D-3, 25/09) e no cadastro de outro exame (D-9,
12/10, P-25); sem dado, o CV é "sem dado" (`--`), e não 0 % em verde (R-5,
08/10). Até 17/10 este parágrafo os dava por abertos.

---

## 5. Armazenamento — `examStore.c/.h`

**Formato binário versionado:** número mágico `0x4D444341`, versão 3
(`EXAM_FORMAT_VERSION`, desde a D-20, 27/10/2026), cabeçalho de 108 B e
amostra de 44 B, travados em tempo
de compilação (`EXAM_STATIC_ASSERT`). Mudar um campo sem subir a versão tornaria
ilegíveis os exames gravados, sem erro visível; a trava impede.

- **Toda falha de escrita é reportada** e vira `ALARM_TECH_STORAGE_FAIL`, que
  fica até a gravação seguinte começar, ou até o exame sair de cena
  (`forgetPreviousExam`, achado D1 de 17/11; o texto do RS-ALM-10 ainda não diz
  isso: A-M3 de 18/11, espera o RT).
- **Encerrar reescreve o cabeçalho** com a contagem de amostras. Se falhar, o
  encerramento não é dado por concluído, e a tela permite repetir.
- **Exame interrompido** (queda de energia, travamento) continua legível, e
  desde 16/10 fica marcado: o cabeçalho é gravado com o bit alto de
  `formatVersion` (`EXAM_VERSION_OPEN`) e só o encerramento o desliga; no
  arranque a tela inicial avisa, e a lista e o CSV dizem "interrompido"; a
  gravação não recomeça sozinha (D-14). `examFlowInit` não toca no aviso, que
  veio do disco: quem o apaga é o início da gravação (AUD-CORE-APP-001).
- **Formato antigo** continua abrindo.
- **Nitrogênio urinário no cabeçalho** (v3, D-20): `urineN_dg`, em decigramas
  por 24 h, 0 = não informado. Os 100 primeiros bytes do cabeçalho são os
  mesmos da v2, e o tamanho dele no arquivo sai de `examHeaderBytes()`, pela
  versão. `examStoreSetUrineN` grava no exame que está gravando (o cabeçalho
  é reescrito na hora) ou num encerrado (só o cabeçalho, com o CRC refeito e o
  bit de aberto como estava), e recusa v1 e v2, que não têm o campo.
- **CSV em pt-BR:** separador `;`, vírgula decimal, CRLF, metadados e o
  intervalo de média escolhido antes da tabela. Nome e notas passam por
  `csvTexto()` na exportação: sem começo de fórmula nem coluna partida (R16-25).
- **Exame em gravação não pode ser apagado** pela lista.
- **O que vem do disco é conferido** (R16-28): nome e nascimento do cabeçalho
  terminados, sexo conhecido; amostra com valor que não é medida conta como
  suspeita na média e vira buraco na curva. Arquivo criado sem cabeçalho é
  removido (R16-29).

**Conhecido:** abortar a gravação **apaga** o arquivo (`examStoreAbort`),
depois de uma confirmação de dois toques (R-8, 07/10/2026); guardar como
"interrompido" fica como débito (D-5). Desde 03/12/2026 (PEN-115)
`examStoreAbort` devolve `bool` (falso se o arquivo não saiu) e `examStoreNote`
desfaz a nota se o cabeçalho não gravar. Desde 04/12 o remover é tentado duas
vezes, e o `examFlow` guarda o id do descarte que ficou
(`examFlowDescarteQueFicou`); o que mostrar ao operador é a pergunta 61 da
folha de 03/12. Arquivo menor que o cabeçalho conta só as
amostras que existem, e o CSV diz quantas se perderam (PEN-111); o exame que
grava não é cortado, porque a contagem em RAM é a verdade e o `size()` de um
arquivo aberto pode estar atrasado (04/12). `readHeader` recusa versão mais nova:
um exame v3 não abre num firmware anterior a 27/10/2026.

---

## 6. Resultados e resumo diário — `examResults.c`, `examDaily.c`

- **Resultado do exame:** média de um intervalo escolhido e busca automática dos
  melhores 5 min (menor soma dos CV de VO2 e VCO2; amostras suspeitas pesam
  contra). Exame mais curto que a janela pedida é dito curto, e não recebe um
  trecho menor com o mesmo nome. "Estável" só com pelo menos 5 min de amostras
  válidas e CV ≤ 10 % nos dois, a regra da monitoração (`APP_STEADY_CV_PCT`,
  `APP_STEADY_MIN_S`); trecho mais curto sai "trecho curto" (D-11, 16/10). Os
  tempos da janela são os instantes gravados nas amostras (R16-21).
- **Resumo diário:** o exame em curso agrupado por dia de calendário local, até
  31 dias (`EXAM_DAILY_MAX`); média do REE só das amostras válidas.

**Conhecido:** a busca dos melhores 5 min é O(n·janela), relevante para o
prazo de um futuro watchdog (R-1).

---

## 7. Calibração — `calibration.c/.h`, `calStore.c`, `gui/testFlow.c`

- Doze fatores com valor, faixa aceitável e situação; referências do cilindro de
  gás. Tabela, faixas e referências seguem o manual do COSMED Q-NRG (ed. 4.2).
- **Validade de 24 h** (`CAL_VALIDITY_H`), número provisório: o definitivo é a
  deriva declarada dos analisadores do MAG4.
- A tela de calibração **sempre aprova**: a progressão por sensor é cenografia
  temporizada enquanto não houver MAG4. Nenhuma conta lê os fatores.

---

## 8. Protocolo do MAG — `mag.c/.h`, `Core/Src/mag_uart.c`

| Estado | Entrada |
|---|---|
| `MAG_OCIOSO` | nada em andamento |
| `MAG_CALIBRANDO` | `C1` enviado; espera 40 s (`MAG_AUTOCAL_MS`) |
| `MAG_PRONTO` | a espera terminou |
| `MAG_EM_EXAME` | `CB` enviado |

Comandos de dois bytes terminados em CR (`0x0D`): `0xC1` autocalibração, `0xCB`
inicia exame, `0xCF` encerra. **A espera de 40 s é regra do `mag.c`:** antes dela,
`magIniciaExame()` recusa e nada é enviado. **Mas o exame não bloqueia pela
recusa:** `examFlowStartRecording` faz `(void)magIniciaExame();`
(comentário "emite, não bloqueia"), e grava mesmo com o MAG recusando. A
barreira efetiva hoje é a duração da tela de calibração: no aparelho, 6 passos de
6.667 ms, que não terminam antes dos 40 s (comentário dos passos de 6667 ms, em `testFlow.c`); no simulador,
3 s.

O transporte é trocável (`magSetTransport`). No firmware é a UART4 a 115200 8N1:
**a transmissão existe; a recepção guarda os bytes num anel de 1.024 B e não os
interpreta.** "MAG pronto" é só o fim dos 40 s, sem resposta do aparelho. O
formato dos quadros de dados não foi informado (`ESPEC_INTERFACE_MAG4.md`).

---

## 9. Persistência — `settingsStore`, `calStore`, `alarmStore`, `patientArchive`

Ajustes de conforto, calibração e limites de alarme vão cada um num registro
próprio, versionado e com CRC-32 (`crc32.c`). Registro recusado não quebra o
arranque: volta ao padrão de fábrica, e no caso dos limites acende
`ALARM_TECH_LIMITS_LOST`. Os limites gravam com mágico próprio (`MDCL`); o
antigo (`MDCA`, o mesmo do exame) ainda é lido e regravado (PEN-116, 03/12/2026). Gravação que falha acende `ALARM_TECH_CONFIG_SAVE`
(baixa, "Ajustes não gravados"), até aquele bloco gravar (D-13, 16/10). **No
firmware de demonstração os três backends são em RAM**, então nada disso
atravessa um reinício no kit (o tema, por exemplo, se perde).

O arquivo de pacientes é **derivado** dos cabeçalhos dos exames, agrupando por
nome e data de nascimento. Paciente sem exame não existe.

---

## 10. Predito — `predicted.c/.h`

A escolha é gravada com os ajustes, num byte do `settingsRecord_t`, sem mudar o
tamanho do registro (AUD-CORE-APP-012). Seis equações selecionáveis: Harris-Benedict (Roza & Shizgal), ESPEN, Mifflin-St
Jeor, Owen, Schofield e FAO/WHO/UNU. Cada uma exige um conjunto de dados do
paciente, e a tela diz o que falta. Só de adulto (`PRED_AGE_MIN`, 18 anos), e
percentual acima de 999 % sai "--" (`predictedPercent()`; D-18, 17/10). **Os coeficientes não foram conferidos
contra os artigos originais por profissional da área.**

---

## 11. Telas e navegação — `gui/`

- **Navegação central** (`guiNav.c`): troca de página com transição de 180 ms e
  pilha de retorno de seis níveis, que guarda a **função de carga** e não o
  objeto (reabrir relê o disco).
- **Tema** (`mdiTheme.c`): 20 papéis de cor em três temas (Ardósia, Claro, Alto
  contraste); contraste medido como o painel RGB565 mostra.
- **Alvo de toque mínimo de 44 px**, cobrado pela bateria em todas as telas.
- **Textos** em pt, en e es, numa tabela única (`i18n.c`).

---

## 12. Porte — `HM_BL/Core/Src`

| Arquivo | Papel |
|---|---|
| `main.c` | arranque, `g_bootStep`, laço, `Error_Handler` |
| `lvgl_port.c` | reservado ao driver LTDC do LVGL; compila vazio (`LV_USE_ST_LTDC` 0). O flush mora em `main.c` |
| `board_shim.c` | o que o kit não tem: TIM15 sem saída (no kit o **TIM3 é a luz do painel**, canal 4, PE6; o produto usa o TIM3 canal 2 no buzzer), `PRH_EN` e `LTDC_EN` sem efeito, RTC, GPU2D, com o teto de 2 s na espera da GPU |
| `mag_uart.c` | UART4, ISR por byte, anel de 1.024 B, contadores `recebidos`, `perdidos`, `erros` |
| `usbd_*` | porta serial virtual (CDC) na CN2 |
| `demo_backends.c` | sensores sintéticos e armazenamento em RAM, só com `DEMO=1` |
| `stm32u5xx_it.c` | vetores; `FaltaFatal` para as falhas do núcleo |

`mag_uart.*` e `demo_backends.*` foram **protegidos** até 13/11/2026: desde então
mudam como qualquer outro arquivo (DOC-SW-09, regra 4). As condições de bancada
do R-1 e do R-7 continuam (DOC-SW-10).

**Conhecido:** desde 17/11 (`aa4c7a4`, provado no kit na bancada 6), `Error_Handler`,
`FaltaFatal` e `LV_ASSERT_HANDLER` desligam a camada do LTDC e deixam o fundo
vermelho, com os LEDs piscando e `g_falta` dizendo qual (7 = assert); a espera da
GPU tem teto de 2 s (bit 31 de `g_gpu2dErro`). **Ainda congelam sem tela de
falha:** IRQ sem tratador (`Default_Handler`), a espera `nema_wait_irq_brk` da
GPU e o laço vivo. Não há watchdog (R-1).
