# 03 — Especificação de requisitos de software

| | |
|---|---|
| **Documento** | DOC-SW-03, Requisitos de software (SRS) |
| **Cláusula** | IEC 62304 §5.2 (requisitos), §5.2.3 (requisitos de controle de risco), §5.2.6 (verificação dos requisitos) |
| **Base** | código no commit `c556901` e os documentos de origem listados abaixo |
| **Situação** | rascunho. **Reconstruído a partir do que foi implementado**, porque a especificação clínica de origem não chegou. Precisa de revisão e aprovação pela equipe clínica e pela qualidade |

## Como ler

Cada requisito tem:
- **origem**: item da proposta (SW01–SW06, FW01–FW08), código do documento
  "Sugestão de telas — Calorímetro hospitalar UTI" (ERU-…), norma, ou decisão do
  responsável técnico (RT);
- **onde**: o arquivo que o implementa;
- **verifica**: a seção da bateria do simulador
  (`Simulador/lvglsimulator.cpp`) que o cobre, pelo título do comentário da
  seção. A matriz completa está no DOC-SW-08;
- **situação**: ✅ implementado e verificado no simulador; 🟡 parcial; ⛔
  pendente.

**Documentos de origem:**
1. Proposta *Orçamento Calorímetro Hospitalar (IHM)*: itens SW01–SW06 e
   FW01–FW07, com o texto literal na tabela abaixo. O FW08 (interface serial
   com o MAG) entrou depois, em 29/08/2026. **O arquivo da proposta não está no
   repositório**: o texto foi transcrito da página 2, enviada como imagem pelo
   RT em 25/09/2026.
2. "Sugestão de telas — Calorímetro hospitalar UTI": origem dos códigos
   ERU-R02, R03, R04, M01, M02, K01, K02, K03, P01, P06 e P07, citados no código.
   **Não está no repositório.**
3. Planilha `ERU_Minimas_Calorimetro_UTI.xlsx`, com os limiares clínicos:
   **nunca chegou.** Todo requisito numérico de alarme está pendente dela.
4. IEC 60601-1-8, para o sistema de alarmes.

**Itens da proposta, texto literal:**

| Item | Texto da proposta | Requisitos deste documento |
|---|---|---|
| SW01 | Desenvolver simulador para criação de telas com LVGL e Qt | RS-PLT-04 |
| SW02 | Desenvolver telas de cadastro de paciente | RS-IHM-01, RS-FLX-08; RS-ARM-06 além do escopo |
| SW03 | Desenvolver telas de calibração de sensores | RS-IHM-02, RS-FLX-02, RS-ALM-12 |
| SW04 | Desenvolver telas de monitoramento | RS-IHM-03, RS-IHM-04, RS-MED-04, RS-MED-06, RS-MED-09; RS-MED-08 com parte além do escopo |
| SW05 | Desenvolver telas de configurações | RS-IHM-07, RS-IHM-09, RS-IHM-12, RS-FLX-03; RS-MED-07 além do escopo |
| SW06 | Desenvolver telas de serviço | RS-IHM-11, RS-ARM-04; RS-IHM-10 além do escopo |
| FW01 | Integrar telas desenvolvidas no simulador | RS-IHM-05, RS-PLT-04 |
| FW02 | Desenvolver sistema de monitoramento e gerenciamento de energia | RS-PLT-06 |
| FW03 | Desenvolver sistema de alarmes em conformidade com a norma aplicável | RS-ALM-01 a RS-ALM-12 |
| FW04 | Desenvolver sistema de armazenamento de dados de exames | RS-ARM-01, RS-ARM-02, RS-ARM-05, RS-ARM-07, RS-FLX-07 |
| FW05 | Desenvolver sistema para exportação de exames em formato .CSV via USB | RS-ARM-03, RS-ARM-08 |
| FW06 | Integrar comunicação com o hardware de aquisição de dados (sensores) | RS-MED-01, RS-MED-02, RS-ALM-09, RS-MAG-05 |
| FW07 | Desenvolver a aplicação principal (integração de todos os sistemas e implementação da regra de negócio) | RS-FLX-01 a RS-FLX-15 |
| FW08 | (fora da proposta, 29/08/2026) interface serial com o analisador de gases | RS-MAG-01 a RS-MAG-04, RS-MAG-06 |

11 requisitos não saem de item da proposta; são **derivados** (do RT, da norma
ou das revisões), e a coluna "origem" de cada um diz de onde: RS-MED-03, RS-MED-05, RS-MED-10, RS-IHM-06, RS-IHM-08, RS-PLT-01, RS-PLT-02, RS-PLT-03, RS-PLT-05, RS-PLT-07, RS-PLT-08. Os marcados
"além do escopo" são funções que o `RELATORIO_SW_FW.md` §10 registra como
acrescentadas além do contratado.

> ⚠️ Nenhum requisito numérico clínico deste documento foi validado por
> profissional da área. Os números que aparecem (faixas de plausibilidade, 10 %
> de CV, 24 h de validade, limites sugeridos) são **provisórios** e estão
> marcados como tal.

---

## 1. Fluxo do exame

| ID | Requisito | Origem | Onde | Verifica | Sit. |
|---|---|---|---|---|---|
| RS-FLX-01 | O exame segue seis estados: IDLE, SETUP, CALIBRATING, READY, RECORDING e FINISHED, com as transições do DOC-SW-04 §6 | FW07 | `examFlow.c` | runAuditoriaTests ("RS-FLX-01: …", as transições uma a uma, com controle negativo) | ✅ |
| RS-FLX-02 | Iniciar a monitoração só com todos os sensores aprovados na calibração | ERU-K03 | `gui/testFlow.c` | **sem caso**: nenhum caso confere que o botão só libera com todos aprovados | 🟡 a aprovação é encenada (sempre aprova) até haver MAG4 |
| RS-FLX-03 | Gravar uma amostra a cada intervalo escolhido pelo operador (10, 30 ou 60 s), congelado no início do exame | FW07, SW05 | `examFlow.c` | "cadencia das series de tendencia", "o passo do mais/menos acompanha o exame" | ✅ |
| RS-FLX-04 | Marcar um evento na próxima amostra, com nota de texto opcional que sai no CSV; duas notas para a mesma amostra marcada se juntam (R16-23) | ERU-R02 | `examFlow.c`, `gui/calorimeter.c` | "marcador de evento", "nota do marcador", "O ✓ DO TECLADO TEM DE SALVAR"; o painel da nota pelo dedo: toque real `--nota` (08/10, com controle negativo); runBaixosTecnicosATests ("R16-23: …", com controle negativo) | ✅ 31/10: a marca e a nota pendentes vão ao arquivo ao finalizar e no teto; texto ainda em digitação no teto diz que não gravou (AUD-CORE-APP-006) |
| RS-FLX-05 | Iniciar e finalizar a gravação; ao finalizar, salvar e mostrar o resultado antes da lista | ERU-R04, FW07 | `examFlow.c`, `gui/calResults.c` | "resultado do exame: janela de media e melhores 5 minutos" | ✅ |
| RS-FLX-06 | Abortar a gravação descarta o exame **depois de uma confirmação**: o primeiro toque abre a pergunta "Deseja realmente cancelar este exame?", com "Manter Exame" e "Descartar Exame"; o exame segue gravando enquanto ela está aberta (D-5) | FW07; derivado pelo RT | `gui/calorimeter.c`, `examFlow.c`, `examStore.c` | runFase1Tests (R8-02); runFase1R8Tests ("R-8: …", com controle negativo); toque real `--abortar` (07/10, com controle negativo) | ✅ desde 07/10, no simulador. Guardar o exame abortado como "interrompido" fica como débito (D-5) |
| RS-FLX-07 | Um exame interrompido por falta de energia continua legível | FW04 | `examStore.c` | "o exame sobrevive a interrupcao" | ✅ |
| RS-FLX-08 | O exame é pontual ou contínuo, escolhido no cadastro e gravado no cabeçalho | SW02 | `gui/testFlow.c`, `examStore.c` | "tipo de exame: pontual ou continuo" | ✅ |
| RS-FLX-09 | Dois modos, Ventilador e Espontâneo; VT, VE e RF só aparecem com ventilador | ERU-M01, M02, P07 | `gui/calorimeter.c` | runAuditoriaTests ("RS-FLX-09: …": os rótulos e a caixa da RF em cada modo, com controle negativo) | ✅ |
| RS-FLX-10 | O cronômetro da monitoração mostra o tempo do exame em curso | FW07; derivado pelo RT (24/09) | `gui/calorimeter.c` | runFase1Tests (R3-05), "o relogio do exame conta dias" | ✅ |
| RS-FLX-11 | Nada do exame anterior (resumo diário, marcadores, curvas e janela de 5 min) aparece no exame seguinte: a história da monitoração zera ao começar um exame novo e de novo ao começar a gravar, e o cadastro e a calibração não a alimentam | FW07; derivado pelo RT (24/09) | `examFlow.c`, `gui/calorimeter.c` | runDailyTests (R3-04); runFase1R2R3Tests ("R-3: …", com controle negativo); runP25Tests ("P-25: …", com controle negativo) | ✅ desde 25/09 na gravação (D-3) e desde 12/10 em "Pronto" (D-9, P-25), no simulador |
| RS-FLX-12 | O tempo do exame é tempo real: entra por `examTimerTick(deltaMs)`, chamado do laço principal, e não depende de qual tela está aberta. Depois de um atraso grava-se **uma amostra só**, com o tempo real decorrido (D-4) | FW07; derivado pelo RT | `examFlow.c`, `gui/calorimeter.c`, `Core/Src/main.c` | runFase1Tests (R4-02); runFase1R4Tests ("R-4: …", com controle negativo) | ✅ no simulador, com o delta injetado. No alvo o delta vem de `HAL_GetTick`, que desde 03/12/2026 sai do cristal: +0,001 % em 605 s no kit (bancada 12) |

## 2. Medida e cálculo

| ID | Requisito | Origem | Onde | Verifica | Sit. |
|---|---|---|---|---|---|
| RS-MED-01 | REE pela equação de Weir abreviada, `(3,941·VO2 + 1,106·VCO2)·1,44` kcal/dia, e RQ = VCO2/VO2, calculados num lugar só | FW06 | `sensors.c` | "os dados do simulador: o exame real em loop" (±1 kcal/d contra o valor calculado); "camada de sensores (FW06)" (faixa larga) | ✅ |
| RS-MED-02 | Leitura não finita (NaN, infinito) do sensor é recusada antes de chegar ao modelo, e a finita de módulo absurdo (acima de 10⁶) também | FW06; derivado pelo RT | `sensors.c` | "REV-35: leitura NAO-FINITA vinda do sensor"; runFase2R5Tests ("R-5: grandeza finita e absurda…") | ✅ |
| RS-MED-03 | Com o paciente ligado (exame ao vivo, READY ou RECORDING, e o encerrado pelo teto de 24 h, D-10; `examFlowPatientConnected`), valor fora da faixa plausível levanta "sinal implausível". Faixas provisórias: VO2 30–1.200 mL/min, RQ 0,60–1,30, FiO2 15–100 % | RT | `gui/calorimeter.c` | "sem exame, o sensor le o AR"; runPlausibilidadeTests ("RS-MED-03: …", com o teto da FiO2 desde 02/12/2026, com controle negativo) | ✅ números provisórios |
| RS-MED-04 | Estado estacionário: janela de 5 min cheia **da gravação em curso** e CV de VO2 **e** de VCO2 ≤ 10 %; a flag vai em cada amostra. O tempo em "Pronto" não conta (D-3). Janela sem dado (vazia, ou com média abaixo de 1 mL/min) não é estado estacionário (R-5) | SW04; número provisório | `gui/calorimeter.c` | "estado estacionario"; runAuditoriaTests ("RS-MED-04: …": o limiar de 10 % dos dois lados e as duas grandezas, com controle negativo); runFase2R5Tests ("R-5: janela cheia de zeros…") | ✅ número provisório |
| RS-MED-05 | Amostra com motivo de invalidez (sinal, enlace, quadro recusado do sensor, FiO2 > 60 %, calibração vencida, sem ventilação) é gravada com o motivo e fica fora das médias | RT | `examFlow.c` | "periodos invalidos" ("RS-MED-05: FiO2 de 61 % …" e "… 59 % nao", em número desde 02/12/2026, com controle negativo); runSemMedidaTests ("R16-01: …", com controle negativo) | ✅ o quadro recusado desde 16/10 (R16-01); o motivo "calibração vencida" nunca ocorre hoje (ver RS-ALM-12) |
| RS-MED-06 | Energia acumulada do exame, zerada a cada gravação nova, sem deriva por arredondamento | SW04 | `gui/calorimeter.c` | "FiO2 e energia acumulada", runFase1Tests (R4-03) | ✅ |
| RS-MED-07 | Predito por seis equações selecionáveis; a tela diz o que falta para cada uma. No resultado de um exame, o predito é o do paciente do exame, com a idade na data do exame (R16-06). Só de adulto: com a idade conhecida e abaixo de 18 anos, nenhuma das seis dá predito; percentual acima de 999 % sai "--" (D-18, R16-26) | SW05; a escolha da equação é **além do escopo** da proposta (RELATORIO §10) | `predicted.c`, `gui/calResults.c` | "equacoes de predito"; runLaudoTests ("R16-06: …", com controle negativo); runPreditoAdultoTests ("R16-26: …", "D-18: …", com controle negativo); runAuditoriaBaixosTests ("AUD-037: …", "AUD-040: …", com controle negativo) | 🟡 coeficientes não conferidos por profissional |
| RS-MED-08 | Resultado: média de um intervalo escolhido e busca automática dos melhores 5 min; exame mais curto que a janela é dito curto, e o sem trecho válido, sem trecho válido (R16-12). O contínuo abre e sai no CSV com o exame inteiro, por uma regra só (R16-04); sem amostra válida na média, `--`; a tela diz de quem é o exame e quando começou (R16-06); "estável" só com pelo menos 5 min de amostras válidas e CV ≤ 10 %, a regra do RS-MED-04, e o trecho mais curto sai "trecho curto" (D-11, R16-09); os tempos da janela, na tela e no CSV, são os instantes gravados nas amostras (R16-21); a exportação que falha devolve o exame que a tela mostrava (R16-36) | SW04; a escolha do intervalo com busca automática é **além do escopo** da proposta (RELATORIO §10) | `examResults.c` | runAuditoriaTests ("RS-MED-08: …": um trecho estável entre dois instáveis, com controle negativo); "resultado do exame: janela de media e melhores 5 minutos"; runLaudoTests ("R16-04: …", "R16-12: …", com controle negativo); runEstavelResultadoTests ("D-11: …", "R16-09: …", com controle negativo); runBaixosTecnicosATests ("R16-21: …", com controle negativo); "melhores minutos: …" (a 60 s por amostra, amostra ilegível, empate) e "resultado: amostra que nao foi lida", com os controles J1 a J3 de `resultado-janela.py` e M1 a M6 de `bancada-2.py` (D-13) | ✅ 31/10: exame sem amostras mostra "--" e "0 amostras", com o nome dele (AUD-CORE-APP-007) |
| RS-MED-09 | Resumo do exame por dia de calendário local: média do REE das amostras válidas, marcadores, fração estável | SW04 | `examDaily.c` | runDailyTests | ✅ |
| RS-MED-10 | Conferir o VO2 recebido contra FiO2, FeO2, FeCO2 e VE (Haldane) | RT, revisão de 23/09 | — | — | ⛔ R-6, Fase 3 |
| RS-MED-11 | Sem medida de agora (enlace caído ou último quadro recusado), o último valor aceito não passa por leitura: a monitoração mostra `--` nos números e, com o exame ao vivo, "Sem comunicação" no cabeçalho; a janela de 5 min recomeça; a energia não soma; as curvas recebem ponto vazio | revisão de 16/10 (R16-02) | `sensors.c`, `gui/calorimeter.c`, `gui/calCharts.c` | runSemMedidaTests ("R16-02: …", com controle negativo); runAuditoriaBaixosTests ("AUD-034: …", "AUD-038: …", com controle negativo) | 🟡 no simulador, 16/10 e 31/10 |
| RS-MED-12 | Composição da energia com a proteína: com o nitrogênio urinário de 24 h digitado pelo operador (0,5 a 60 g/24 h, uma casa decimal), a proteína sai do VO2 e do VCO2 antes da divisão entre gordura e carboidrato (5,92 L de O2 e 4,75 L de CO2 por grama de N, 4,485 kcal por litro de O2), e GORD, CARB e PROT somam 100 % da energia. Sem o nitrogênio, PROT é `--` e a composição é a da D-19, ponto por ponto; nitrogênio que não cabe no O2 ou no CO2 medidos não dá composição. O nitrogênio é do exame: zera no exame novo e no cadastro novo (D-20) | decisão D-20 do RT | `substrates.c`, `examFlow.c`, `gui/calorimeter.c`, `gui/calResults.c`, `gui/nitroPanel.c` | runProteinaTests ("D-20: …", com controle negativo) | ✅ no simulador, 27/10; constantes a conferir pela equipe clínica. 31/10: o painel fecha ao sair da tela (AUD-CORE-APP-005) |
| RS-MED-13 | Quadro em que o sensor acusa falha propria (`fault`) não é medida: vale a regra do quadro recusado (não é aplicado, `sensorsReadingCurrent()` fica falso, e daí o RS-MED-11 inteiro); o alarme é o de falha do sensor, e não o de sinal ruim | decisão 6 do RT, 18/11/2026 (DOC-SW-15, AUD-CORE-APP-016) | `sensors.c` | runDecisoesRtTests ("decisao 6: …", com controle negativo) | ✅ no simulador; **a confirmar com o contrato do MAG4** o que o `fault` dele quer dizer |
| RS-MED-14 | O "% do predito" do resultado diz qual equação usou, pela sigla (HB, ESPEN, Mifflin, Owen, Schofield, WHO) | decisão 5 do RT, 18/11/2026 (DOC-SW-15, AUD-CORE-APP-012) | `gui/calResults.c`, `predicted.c` | runDecisoesRtTests ("decisao 5: …", com controle negativo) | ✅ no simulador, com a largura medida: a sigla mais longa (Schofield) acaba antes da composição do RQ nos três idiomas; por isso, só nesta linha, "of pred." e "del pred." em vez de "of predicted" e "de lo predicho" (por extenso iam a x = 217 e 228, e a composição começa em x = 214). A equação no cabeçalho do exame fica para a próxima mudança de formato do arquivo |

## 3. Alarmes (IEC 60601-1-8)

| ID | Requisito | Origem | Onde | Verifica | Sit. |
|---|---|---|---|---|---|
| RS-ALM-01 | Três prioridades (alta, média, baixa), com sinal visual e padrão sonoro distintos | FW03, IEC 60601-1-8 | `alarms.c`, `audio.c` | runAuditoriaTests ("RS-ALM-01: …": meio período do pisca e pulsos por rajada de cada prioridade, com controle negativo); "D5: …" e "A-M1: …": a rajada recomeça a cada troca de prioridade (controles K2 e K4 de `alarmes-armazenamento.py`; revisão de 24/11/2026, D-13) | 🟡 o padrão está verificado no simulador; **não há som no firmware**. 31/10: com o tique de 100 ms do produto, a média é a do projeto, e cada fase oscila um tique (AUD-CORE-APP-019); valores contra a IEC 60601-1-8 seguem com o RT |
| RS-ALM-02 | Condições técnicas separadas das fisiológicas, com a prioridade da tabela do DOC-SW-05 §3 | FW03 | `alarms.c` | "alarmsHighestTech() ignora o fisiologico" | ✅ prioridades a confirmar na análise de risco |
| RS-ALM-03 | Pausa do som por no máximo 120 s, com retorno automático; alarme de prioridade maior rearma o som | IEC 60601-1-8 | `alarms.c` | "alarmes (FW03)"; "RS-ALM-03: a pausa ainda vale aos 119,9 s" e "… acaba sozinha aos 120 s" (em número desde 02/12/2026, com controle negativo) | ✅ |
| RS-ALM-04 | Limites mínimo e máximo por variável, independentes, que não se cruzam, ajustáveis em tela | FW03 | `alarms.c`, `gui/calAlarms.c` | "limites de alarme (FW03)"; runAuditoriaTests ("RS-ALM-04: …": a trava pelo botão de passo, com controle negativo); "C-B3: …": as duas pontas de VO2, VCO2, REE, RQ, FiO2 e FR, com mensagem e prioridade (VCO2, REE e FR desde 02/12/2026, com controle negativo) | ✅ |
| RS-ALM-05 | Os **valores** dos limites de fábrica | planilha de ERU | `appDefaults.c`, `alarms.c` | — | ⛔ planilha nunca chegou; os sugeridos são provisórios |
| RS-ALM-06 | O volume do alarme não desce a zero por configuração | RT, a partir da IEC 60601-1-8 (a norma regula os estados de áudio desligado; o projeto optou por não oferecê-los) | `gui/calSettings.c` | "alarmes (FW03)" ("volume zero ainda emite pulso") | ✅ |
| RS-ALM-07 | O sinalizador de alarme fica visível em qualquer tela | IEC 60601-1-8 | barra de status | runAlarmeVisivelTests ("RS-ALM-07: …", com controle negativo) | ✅ desde 13/10 em todas as telas do roteiro (43 em 03/12/2026), no simulador. O texto longo passa por baixo dos botões da própria barra: anomalia conhecida e aceita |
| RS-ALM-08 | Alarmes fisiológicos só com o exame ao vivo (READY, RECORDING), pelo contexto único do `examFlow`; em FINISHED ficam inibidos (D-1), salvo no exame encerrado pelo teto de 24 h, em que o paciente segue ligado: ali eles continuam, com a plausibilidade, até começar outro exame (D-10) | FW03; derivado pelo RT | `alarms.c` | "a guarda de estado, nos dois sentidos"; runFase1R2R3Tests ("D-1: …", com controle negativo); runD10Tests ("D-10: …", idem) | ✅ desde 25/09; o teto de 24 h desde 16/10 (D-10) |
| RS-ALM-09 | Sem quadro do sensor além da validade do último, alarme técnico de enlace. A validade é de 3 s em ritmo fixo; no MAG (um quadro por respiração), 2,5 respirações pela FR do quadro, nunca menos de 3 s nem mais de 15 s (decisão do RT, 30/11/2026). O registro novo não herda o valor de antes | FW06 | `sensors.c`, `magSensor.c`, `examFlow.c` | "camada de sensores (FW06)"; runMagValidadeTests ("validade MAG: …", com controle negativo) | 🟡 no simulador e cronometrado no kit com o MAG emulado em 30/11/2026; nunca com o MAG |
| RS-ALM-10 | Falha de gravação é alarme técnico e fica até a próxima gravação começar | FW04 | `examFlow.c` | "falha de armazenamento: os tres retornos que ninguem lia"; "RS-ALM-10: …" (fica acesa até a gravação seguinte, que a apaga) e "D1: …" (sai junto com o exame descartado), com os controles K1, K5 e K6 de `alarmes-armazenamento.py` (D-13) | ✅ |
| RS-ALM-11 | Limites gravados recusados na leitura voltam ao padrão e levantam alarme técnico | FW03; derivado pelo RT | `alarmStore.c`, `gui/splash.c` | runPersistenciaTests ("RS-ALM-11: …", com controle negativo) | ✅ desde 13/10, no simulador: limite corrompido volta ao padrão e o arranque levanta o alarme técnico; aparelho novo não alarma |
| RS-ALM-12 | Calibração vencida (24 h, provisório) levanta alarme técnico | SW03 | `alarms.c` | "validade da calibracao"; "RS-ALM-12: com 23 h …" e "… com 25 h …" (em horas escritas desde 02/12/2026, com controle negativo) | 🟡 **não dispara em build nenhum**: `calFactorsMarkDone` só é chamado ao restaurar o que foi salvo (`calStoreLoad`, `calStore.c`); a bateria fabrica a condição |
| RS-ALM-13 | A FR só é julgada contra os limites no modo Ventilador; no Espontâneo, que não mede FR, não (D-2) | FW03; decisão D-2 do RT (25/09) | `alarms.c` | runFase1R2R3Tests ("D-2: …", com controle negativo) | ✅ |
| RS-ALM-14 | Gravação de limites, ajustes ou calibração que falha é alarme técnico de prioridade baixa ("Ajustes não gravados - valem até desligar"), até aquele bloco gravar; o aviso de limites perdidos só se apaga com os limites gravados (D-13) | revisão de 16/10 (R16-13); decisão D-13 do RT | `alarms.c`, `alarmStore.c`, `settingsStore.c`, `calStore.c`, `gui/calAlarms.c` | runGravacaoConfigTests ("D-13: …", "R16-13: …", com controle negativo) | ✅ no simulador, 16/10 |
| RS-ALM-15 | Relógio sem hora válida (domínio de backup perdido, ou ano antes de 2026) é alarme técnico de prioridade baixa, "Relógio sem hora - acerte data e hora", até acertar; o exame começado sem hora fica sem data na lista, na confirmação de apagar, no resultado e no CSV; a idade do paciente fica indisponível, e a da calibração não é julgada (D-15) | revisão de 16/10 (R16-11); decisão D-15 do RT | `app.cpp`, `alarms.c`, `predicted.c`, `gui/examList.c`, `gui/calResults.c`, `gui/general.c` | runRelogioSemHoraTests ("R16-11: …", "D-15: …", com controle negativo) | ✅ no simulador, 16/10. No alvo falta o fio do VBAT (bancada) |
| RS-ALM-16 | Com mais de uma condição de alarme ativa, a faixa mostra a mais grave seguida de "+N" (as outras ativas); com "+N", a mensagem perde letras antes da contagem, que fica antes do sino (D-16) | revisão de 16/10 (R16-19); decisão D-16 do RT | `app.cpp`, `alarms.c` | runAlarmeContagemTests ("R16-19: …", "D-16: …", com controle negativo) | ✅ no simulador, 17/10 |
| RS-ALM-17 | Os limites de alarme são do paciente: o cadastro de paciente novo ("Novo exame") os volta aos de fábrica e já os grava; o ajuste feito depois do cadastro vale até o fim daquele exame | decisão 2 do RT, 18/11/2026 (DOC-SW-15, AUD-CORE-APP-011) | `examFlow.c`, `appDefaults.c` | runDecisoesRtTests ("decisao 2: …", com controle negativo) | ✅ no simulador |
| RS-ALM-18 | A tela de limites é alcançável da monitoração em qualquer estado, inclusive gravando (botão "Limites" do rodapé), sem passar pelos ajustes nem pelo Service; o Voltar dela devolve à monitoração e a gravação segue por trás | decisão 4 do RT, 18/11/2026 (DOC-SW-15, AUD-CORE-APP-010) | `gui/calorimeter.c`, `gui/calAlarms.c` | runDecisoesRtTests ("decisao 4: …", com controle negativo) | ✅ no simulador; **não visto no kit** |
| RS-ALM-19 | Sem medida de agora (enlace caído, quadro recusado ou com `fault`), a faixa de alarme mostra a condição técnica que diz por quê, à frente do fisiológico; o fisiológico continua ligado e contado, e a prioridade (cor e som) continua a mais alta das ativas | decisão 7 do RT, 18/11/2026 (DOC-SW-15, AUD-CORE-APP-029, P-05) | `alarms.c` | runDecisoesRtTests ("decisao 7: …", com controle negativo) | ✅ no simulador |
| RS-FLX-13 | Um contexto único de exame (`examFlowContext`: sem exame, preparação, ao vivo, encerrado) decide o que depende de "exame ativo": alarmes, plausibilidade, histórico, tela inicial e o paciente do simulador | FW07; derivado (R-2) | `examFlow.c/.h` | runFase1R2R3Tests ("R-2: …", com controle negativo) | ✅ |
| RS-FLX-14 | Uma sessão de exame tem teto de 24 h: ao chegar nele o exame é finalizado e salvo sozinho (D-4); a tela diz que foi o limite que encerrou, em texto e cor de aviso; com o armazenamento falhando no teto, o fechamento é tentado de novo uma vez por segundo (R16-20) | FW07; decisão D-4 do RT (25/09) | `examFlow.c`, `gui/calorimeter.c`, `gui/calHome.c` | runFase1R4Tests ("R-4: …", com controle negativo); runP23Tests ("P-23: …", com controle negativo); runBaixosTecnicosATests ("R16-20: …", com controle negativo) | ✅ no simulador. Desde 13/10 o encerramento pelo teto tem aviso próprio, na monitoração e na tela inicial (P-23). ⚠️ O exame contínuo de vários dias segue sem recomeço automático: a decidir |
| RS-FLX-15 | Com gravação em curso, o cadastro e a calibração não são alcançados: `examFlowEnterSetup` e `examFlowEnterCalibration` não trocam o estado | FW07; derivado (capturas de 06/10, P-24) | `examFlow.c` | runFase1R8Tests ("P-24: …", com controle negativo) | ✅ desde 07/10 |
| RS-FLX-16 | "Retomar" um exame encerrado abre a monitoração no exame encerrado: não volta a "Pronto", não religa alarmes fisiológicos nem plausibilidade e não apaga o aviso do teto; o exame novo começa pelo botão "Novo exame" (D-12) | revisão de 16/10 (R16-18); decisão D-12 do RT | `examFlow.c`, `gui/calHome.c` | runRetomarEncerradoTests ("R16-18: …", "D-12: …", com controle negativo); runAuditoriaTests ("RS-FLX-01: retomar mantem FINISHED (D-12)") | ✅ no simulador, 16/10 |
| RS-FLX-17 | O botão de gravar ignora toques no primeiro segundo depois de trocar de função (iniciar, finalizar, novo exame); abrir a tela não conta como troca (D-17) | revisão de 16/10 (R16-22); decisão D-17 do RT | `gui/calorimeter.c` | runToqueDuploTests ("R16-22: …", "D-17: …", com controle negativo) | ✅ no simulador, 17/10. O toque real no painel não foi refeito |
| RS-FLX-18 | O cadastro de exame novo ("Novo exame") abre vazio: nada do paciente anterior (nome, nascimento, sexo, peso, altura); repetir o mesmo paciente é pela busca, com a conferência do RS-ARM-06. Reabrir o cadastro do mesmo exame não apaga o que foi preenchido | decisão 1 do RT, 18/11/2026 (DOC-SW-15, AUD-CORE-APP-008) | `examFlow.c` | runDecisoesRtTests ("decisao 1: …", com controle negativo) | ✅ no simulador |
| RS-FLX-19 | No exame encerrado, o botão de gravar da monitoração diz "Repetir exame" e o primeiro toque só pergunta, com o nome do paciente; só a confirmação grava (D-12 mantida). A pergunta de descartar a gravação continua a sua | decisão 3 do RT, 18/11/2026 (DOC-SW-15, AUD-CORE-APP-009) | `gui/calorimeter.c`, `i18n.c` | runDecisoesRtTests ("decisao 3: …", "D-12: …", "R16-22: …", com controle negativo) | ✅ no simulador; **não visto no kit** |

## 4. Armazenamento e exportação

| ID | Requisito | Origem | Onde | Verifica | Sit. |
|---|---|---|---|---|---|
| RS-ARM-01 | Formato binário versionado, com número mágico e travas de layout em compilação; o cabeçalho e as amostras relidos são conferidos (nome e nascimento terminados, sexo conhecido, amostra que não é medida como suspeita), e o arquivo criado sem cabeçalho é removido (R16-28, R16-29). Versão 3 desde 27/10 (D-20): cabeçalho de 108 bytes, com o nitrogênio urinário; exame v1 ou v2 lê o nitrogênio como não informado e não o guarda | FW04 | `examStore.h` | "exame gravado no formato ANTIGO continua legivel"; runBaixosTecnicosBTests ("R16-28: …", "R16-29: …", com controle negativo); runProteinaTests ("D-20: …": o cabeçalho v3 lido cru do arquivo, e um v2 forjado); "D6: …": o id de exame não se repete depois de apagar (controle K3 de `alarmes-armazenamento.py`; D-13) | ✅ 31/10: a conferência de amostra vale para resultado, gráfico ampliado e CSV (AUD-CORE-APP-013) |
| RS-ARM-02 | Formato antigo continua legível | FW04 | `examStore.c` | "cabecalho v1 continua validando", "a contagem v1 nao e inflada pelas notas", "amostra v1 sai do deslocamento antigo", "exportar exame v1" | ✅ |
| RS-ARM-03 | CSV em pt-BR (`;`, vírgula decimal, CRLF), com dados do paciente, data e hora do início e versão que exportou (R16-10), intervalo de média escolhido e resultado dele, vazio sem amostra válida (R16-12); nome e notas sem começo de fórmula nem coluna partida (R16-25); o nitrogênio urinário e a composição da energia do intervalo (gordura, carboidrato e proteína), vazia sem composição (D-20) | FW05 | `examStore.c` | "marcador de evento" (CSV), "periodos invalidos" (coluna Motivo); runLaudoTests ("R16-10: …", "R16-12: …"); runBaixosTecnicosATests ("R16-25: …", com controle negativo); runProteinaTests ("D-20: …", com controle negativo) | ✅ |
| RS-ARM-04 | Lista de exames com paginação e exclusão; a confirmação nomeia o exame; exame em gravação não se apaga | SW06 | `gui/examList.c` | "apagar exame", "paginacao" | ✅ |
| RS-ARM-05 | Ajustes, calibração e limites persistem entre reinícios, cada um com CRC; registro recusado volta ao padrão | SW05 | `settingsStore`, `calStore`, `alarmStore` | Calibração: "REV-30: o caminho de LEITURA do calStore". Ajustes: runPersistenciaTests, 8 casos "RS-ARM-05: …" (fábrica sem nada gravado, gravar, não regravar sem mudança, voltar depois de reiniciar, bloco corrompido e bloco cortado recusados, gravação que falha não conta como feita e entra na tentativa seguinte). Limites: na mesma função, os casos "RS-ALM-11: …" (gravar, voltar depois de reiniciar, corrompidos recusados com `LIMITS_LOST`), "B-7: …" (variável repetida), "B-4: …" (troca do bloco no disco) e "PEN-116: …" (mágico próprio MDCL; o antigo MDCA ainda carrega e é regravado; o de outro store é recusado; 03/12/2026). Controles negativos em `tools/controles/persistencia.py`, `limites-repetidos.py`, `gravacao-atomica.py` e `pendencias-0312b.py` (S116a/b). Equação do predito: runAuditoriaMediosTests ("AUD-012: …") | 🟡 na aplicação desde 13/10: gravar, reler, recusar bloco corrompido e não dar por gravado o que falhou, para ajustes e para limites, no simulador com backend em RAM. 🟡 No firmware de demonstração os backends continuam em RAM: nada persiste no alvo. 31/10: a equação do predito persiste com os ajustes (AUD-CORE-APP-012) |
| RS-ARM-06 | Lista de pacientes derivada dos exames, por nome e data de nascimento; peso e altura vêm do exame mais recente, com aviso de conferência | SW02; o arquivo de pacientes é **além do escopo** da proposta (RELATORIO §10) | `patientArchive.c`, `gui/calPatients.c` | "arquivo de pacientes", runPatientPersistTests; "D-15: a busca de paciente diz 'sem data' …" (02/12/2026, com controle negativo) | ✅ |
| RS-ARM-07 | Armazenamento de exames em memória não volátil no produto | FW04 | — | — | ⛔ não há backend no firmware com `DEMO=0` |
| RS-ARM-08 | Exportar os exames em CSV **via USB** | FW05 | — | — | ⛔ a CN2 do kit só é dispositivo e não hospeda pendrive. Pede USB host na placa do produto, ou a placa aparecer como disco no PC |
| RS-ARM-09 | Exportação que falha no meio, na escrita ou na leitura, devolve falha, e a tela não diz "Exportado" | revisão de 16/10 (R16-08) | `examStore.c`, `gui/examList.c` | runLaudoTests ("R16-08: …", com controle negativo); runAuditoriaBaixosTests ("AUD-031: …", com controle negativo) | 🟡 no simulador, 16/10 e 31/10 |
| RS-ARM-10 | Exame que um reinício interrompeu fica marcado no arquivo e sai "interrompido" na lista e no CSV; a tela inicial avisa até começar outro exame, e a gravação não recomeça sozinha (D-14) | revisão de 16/10 (R16-07); decisão D-14 do RT | `examStore.c`, `examFlow.c`, `gui/splash.c`, `gui/calHome.c`, `gui/examList.c` | runInterrompidoTests ("R16-07: …", "D-14: …", com controle negativo) | ✅ no simulador: corrigido no arranque real em 31/10 (AUD-CORE-APP-001). No alvo, só com memória não volátil (P-18) |

## 5. Interface com o operador

| ID | Requisito | Origem | Onde | Verifica | Sit. |
|---|---|---|---|---|---|
| RS-IHM-01 | Cadastro por sessão com teclado virtual; data `dd/mm/aaaa` com máscara; antropometria ausente é apontada com o que se perde, sem bloquear; o dia da data é conferido contra o mês e o ano (R16-36) | ERU-R03, SW02 | `gui/testFlow.c` | "validacao do cadastro", "barra automatica na data", "a tela sobe para o teclado nao cobrir o campo"; runBaixosTecnicosBTests ("R16-36: …", com controle negativo) | ✅ |
| RS-IHM-02 | Calibração com estado por sensor (OK, em andamento, falha) e veredito geral | ERU-K01, K02 | `gui/testFlow.c` | **sem caso do estado por sensor**; "voltar da calibracao para o cadastro" confere só a navegação (revisão de 24/11/2026, D-17) | 🟡 cenográfica |
| RS-IHM-03 | Monitoração com o REE em destaque, tendências, arcos de variabilidade e composição de substratos. A composição de substratos é a fração da energia, pelos equivalentes da tabela de Lusk (D-19, R16-27). O RQ fora de 0,70 a 1,00 sai em âmbar pelo número mostrado, arredondado (R16-21). O arco PROT abre, ao toque, o painel do nitrogênio urinário, e mostra `--` sem ele (D-20) | ERU-P01, SW04 | `gui/calorimeter.c`, `gui/nitroPanel.c` | "painel de informacoes", "a vista larga (desenho 01)"; runSubstratosEnergiaTests ("R16-27: …", "D-19: …", com controle negativo); runProteinaTests ("D-20: …", com controle negativo) | ✅ |
| RS-IHM-04 | Tendências com cinco níveis de janela (o primeiro tem 60 amostras: 10 min a 10 s, 30 min a 30 s, 1 h a 60 s; o último é o exame inteiro) e arrasto no tempo, lendo o arquivo; o botão e as legendas dizem o tempo que a janela cobre; num exame salvo, os rótulos de tempo usam o intervalo dele (R16-24) | SW04 | `gui/calorimeter.c`, `gui/calCharts.c` | "janela de dias: afastar a lente", "arrastar o grafico para ver o passado"; o arrasto pelo dedo: toque real `--arrasto` (08/10, com controle negativo); runEspelhoGraficosTests ("R16-15: …": o espelho do arquivo para ao sair da tela); runBaixosTecnicosATests ("R16-24: …", com controle negativo); "graficos: a 10/30/60 s o primeiro nivel diz …" (02/12/2026, com controle negativo) | ✅ 31/10: toda abertura diz de quem é o gráfico, exame salvo lê sempre o arquivo, e o rodapé mostra paciente e data (AUD-CORE-APP-002 e AUD-CORE-APP-003). O total de energia de exame salvo fica "--" |
| RS-IHM-05 | Navegação central com pilha de retorno | FW01 | `gui/guiNav.c` | "voltar do cadastro para a inicial" | ✅ 31/10: "Voltar" da busca volta ao cadastro, com o digitado (AUD-CORE-APP-018) |
| RS-IHM-06 | Todo elemento tocável tem pelo menos 44 px e recebe o próprio toque | RT | todas as telas | "todo clicavel das N telas recebe o proprio toque" e "todo comando tem alvo de 44 px", nas telas do roteiro que não são modais; nas três modais (27, 28 e 36), runTecladosTests ("RS-IHM-06: …"): cada tecla dos dois teclados, em todos os modos, pela área de clique que o LVGL usa; os controles do painel da nota com o teclado aberto; e o campo em edição do cadastro | ✅ desde 14/10, no simulador; a menor tecla tem 64×58 px de toque |
| RS-IHM-07 | Textos em português, inglês e espanhol; a troca alcança todas as telas | SW05 | `i18n.c` | "idiomas", "a troca de idioma alcanca TODAS as telas"; "plural: …" (a contagem de exames no singular, 14/10) | ✅ |
| RS-IHM-08 | Três temas de cor com contraste mínimo medido como o painel mostra | RT | `gui/mdiTheme.c` | runThemeTests | ✅ |
| RS-IHM-09 | Ajuste de data, hora e formato de hora (12 ou 24 h), gravado no relógio. **O fuso é fixo em UTC-3**: não há tela de fuso (`APP_UTC_OFFSET_MIN_DEFAULT`, `app.cpp`). O seletor de ano começa em 2026: ano anterior é relógio sem hora (D-15). Sem hora, hora, minuto, dia, mês e ano abrem em "--" e nada é gravado até os cinco serem escolhidos; com hora, só o campo mexido muda e os seletores andam com o relógio (01/12/2026, visto no kit) | SW05 | `gui/general.c`, `app.cpp`, `civilTime.c` | "ajustar o relogio muda o relogio", runCivilTimeTests; runRelogioSemHoraTests ("D-15: …": o seletor de ano); runTelaDoRelogioTests ("relogio: …", com controle negativo) | ✅ |
| RS-IHM-10 | Avisos de licença do software de terceiros | obrigação das licenças MIT e BSD; função **além do escopo** da proposta (RELATORIO §10) | `gui/calLicenses.c` | "avisos de licenca"; "RS-IHM-10: …" (5 casos: um confere na tela que a última linha aparece com a caixa rolada até o fim; outro, desde 13/11, que os blocos do texto, juntados, são a constante legal caractere a caractere); "licencas: o texto e dividido em blocos …"; controles `tools/controles/licencas.py` e `licencas-blocos.py` | ✅ desde 14/10: as três que faltavam (`String` e `BQ24295`, LGPL; `BQ27441`, MIT) citadas com o aviso de cada uma. ⚠️ O texto completo da LGPL não está na tela; se basta é da análise jurídica (DOC-SW-06 §1.1) |
| RS-IHM-11 | Tela de serviço: diagnóstico do enlace, identificação, teste do alto-falante, restauração de fábrica com confirmação | SW06 | `gui/calService.c` | "tela de servico (SW06)" | ✅ |
| RS-IHM-12 | Fatores de calibração dos analisadores, com faixas e referências do cilindro | SW05 | `gui/calCalib.c`, `calibration.c` | "fatores de calibracao dos analisadores" | 🟡 30/10: tela e persistência sem produtor nem consumidor: nenhuma conta lê os fatores (AUD-CORE-APP-026) |

## 6. Comunicação com o analisador (MAG4)

| ID | Requisito | Origem | Onde | Verifica | Sit. |
|---|---|---|---|---|---|
| RS-MAG-01 | UART4 a 115200 8N1 em PC10/PC11 | FW08 | `Core/Src/mag_uart.c` | — (só no alvo) | 🟡 compila; nunca ligada a um analisador. Desde 26/11/2026 a recepção é lida (`magUartDrena` → `magProto`) e o byte com erro de quadro, ruído ou paridade não entra (vira corte) |
| RS-MAG-02 | Comandos `0xC1` (autocalibração), `0xCB` (inicia exame), `0xCF` (encerra), terminados em CR, emitidos ao calibrar, iniciar, finalizar e abortar | FW08 | `mag.c`, `examFlow.c` | runMagTests | ✅ no simulador |
| RS-MAG-03 | Iniciar exame é recusado antes de 40 s de autocalibração | FW08 | `mag.c` | runMagTests ("a espera de 40 s e uma REGRA") | ✅ |
| RS-MAG-04 | Transporte que falha não congela a máquina de estados | FW08 | `mag.c` | runMagTests ("TRANSPORTE QUE FALHA NAO PODE CONGELAR A MAQUINA") | ✅ |
| RS-MAG-05 | Interpretar os quadros de dados do analisador | FW06 | `App/magRx.c`, `App/magProto.c`, `App/magSensor.c` | runMagB0140Tests ("MAG B01.40: …", com controle negativo) | 🟡 desde 26/11/2026, pelo protocolo B01.40 (`ESPEC_INTERFACE_MAG4.md`): quadro de exame lido e convertido, no simulador; nunca com o MAG; FiO2 suposta (decisão do RT em aberto) |
| RS-MAG-06 | Tratar a recusa do analisador a um comando. No `DEMO=0`: depois de encerrar, o exame seguinte espera o 0xF1 "0" (teto de 60 s, com aviso); o início recusado (0xDB "1" até 5 s e sem quadro) desfaz a gravação, devolve a tela do exame encerrado (energia, curvas, marcas, dia e aviso de falha) e avisa; quadro de exame com o aparelho fora de exame reenvia o 0xCF (decisão do RT, 01/12/2026) | FW08; derivado (revisão de 23/09) | `mag.c`, `examFlow.c`, `gui/calorimeter.c` | runMagB0140Tests ("MAG B01.40: …") e runMagZeramentoTests ("MAG zerando: …"), com controle negativo | 🟡 no simulador e no kit (01/12/2026), com o MAG emulado; nunca com o MAG. A recusa do 0xC1 ainda é só contada: a calibração anda por relógio |

## 7. Plataforma e robustez

| ID | Requisito | Origem | Onde | Verifica | Sit. |
|---|---|---|---|---|---|
| RS-PLT-01 | Execução sem RTOS, em laço único cooperativo | RT | `main.c`, `lv_conf.h` | inspeção de código (`LV_USE_OS` = `LV_OS_NONE` no `lv_conf.h`, `main.c`) | ✅ por inspeção |
| RS-PLT-02 | Marcadores de arranque legíveis por SWD (`g_bootStep`) | RT | `main.c` | leitura por SWD na placa, em 01/09/2026 e de novo na bancada 9, 24 e 25/11/2026, com o `e9434ae` em `DEMO=1` e `DEMO=0` (`g_bootStep` = 8, `g_falta` = 0) | ✅ no alvo, no `e9434ae` |
| RS-PLT-03 | Detectar travamento e reagir (watchdog) | IEC 62304 §5.3, revisão de 23/09 | `stm32u5xx_it.c`, `main.c`, `lv_conf.h`, `lv_draw_nema_gfx_stm32_hal.c` | **sem caso na bateria** (o simulador não tem falta do núcleo nem GPU); no kit, por SWD, em 17/11/2026 (bancada 6): `g_falta` 1 e 7 e o bit 31 de `g_gpu2dErro`, tela vermelha e LEDs | 🟡 parcial: a parada por falta, assert, `Error_Handler` e espera da GPU fica visível (tela vermelha). Laço eterno fora disso e o watchdog continuam ⛔ R-1, Fase 3; mudar a classificação do P-02 é decisão do RT |
| RS-PLT-04 | O simulador compila a mesma árvore de aplicação do firmware | SW01 | `Simulador/QtLvgl.pro` | a própria bateria | ✅ |
| RS-PLT-05 | Proteções numéricas: com VO2 abaixo de 1 mL/min, ou VCO2 negativo, RQ e REE valem zero (nem RQ infinito, nem gasto sem consumo); leitura finita de módulo absurdo é recusada como a não finita; CV sem dado é "sem dado" (`--`), e não zero, na monitoração, no painel de Info, no resultado e no CSV; sem RQ, os arcos de substrato e o RQ da monitoração também mostram `--`, em cor neutra (14/10) | RT, revisão de 23/09 | `sensors.c`, `gui/calorimeter.c`, `examResults.c`, `gui/calResults.c`, `examStore.c` | runFase2R5Tests ("R-5: …", com controle negativo); runSubstratosTests ("P-12: …", idem) | ✅ desde 08/10, no simulador. ⚠️ O sinal negativo **não** é recusado na entrada, de propósito: um analisador lendo o ar pode entregá-lo, e a regra depende do contrato do MAG4 (R-6). Durante o exame quem o julga é a plausibilidade |
| RS-PLT-06 | Monitorar e gerenciar a energia do equipamento (carga, bateria, alimentação) | FW02 | `powerManager.cpp`, `gui/power.c` | — | 🟡 código herdado, não adaptado; o kit não tem os chips de carga e bateria. 30/10: `powerOff` não tem chamador, e o desligamento não fecharia o exame (AUD-CORE-APP-025) |
| RS-PLT-07 | Com o build de demonstração (`DEMO=1`), a tela diz que os dados são de demonstração | derivado (revisão de 23/09; controle de P-01) | `demo_backends.*` | — | ⛔ não implementado. Até 13/11/2026 esperava autorização para mexer em `demo_backends.*`; desde então o arquivo não é mais protegido (DOC-SW-09, regra 4) e o item depende só de ser priorizado |
| RS-PLT-08 | Memória protegida: pilha com guarda, heap com limite, nenhum vetor escrito fora do tamanho (inclusive no rasterizador de fontes); e nenhum valor passa do tipo em que é guardado: a cobertura do pixel do rasterizador tem teto de 255 (R16-30) | derivado (revisão de 23/09; controle de P-13 e P-20) | — | runFase2R9Tests ("R-9: …", com controle negativo); runBaixosTecnicosBTests ("R16-30: …", com controle negativo) | 🟡 desde 08/10 os vetores do rasterizador de fontes têm limite conferido (R-9), no simulador; a guarda de `MemVertex` tem caso desde 14/10 (a do glifo composto, não). Pilha com guarda e `MSPLIM` seguem na Fase 3; o heap da newlib tem limite zero desde 26/11/2026 (`_sbrk` de `syscalls.c` recusa e para com `g_falta` 8; conferido no mapa e na desmontagem, sem caso de bateria: o simulador não liga esse `_sbrk`) |

---

## 8. Decisões pendentes que viram requisito

| # | Decisão | Afeta | Com quem |
|---|---|---|---|
| D-1 | Em FINISHED, vale o alarme de sinal implausível, ou saem os fisiológicos? (R2-01) **Decidido em 25/09: inibir os fisiológicos em FINISHED.** | RS-ALM-08 | RT e análise de risco |
| D-2 | A FR vale no modo Espontâneo? (R2-02) **Decidido em 25/09: não julgar a FR no Espontâneo.** | RS-FLX-09, RS-ALM | RT, MAG |
| D-3 | O tempo em READY conta para o "estável"? Onde zerar a janela? (R3-01) **Decidido em 25/09: zerar ao começar a gravar; o tempo em Pronto não conta.** | RS-FLX-11, RS-MED-04 | equipe clínica |
| D-4 | O que gravar quando o sistema fica mais que um intervalo sem registrar; duração máxima de um exame (R-4) **Decidido em 25/09: uma amostra só com o tempo real; teto de 24 h; `examTimerTick(deltaMs)`.** | RS-FLX-12, formato | RT |
| D-5 | Gesto de abortar e retenção do exame abortado (R8-01) **Decidido em 25/09: confirmação de dois toques; o destino continua apagar. Implementado em 07/10.** | RS-FLX-06, formato | RT e usabilidade |
| D-6 | Limiares clínicos de alarme | RS-ALM-05 | equipe clínica (planilha de ERU) |
| D-7 | Condição do gás (STPD ou ATPS) e formato dos quadros do MAG4 | RS-MED-10, RS-MAG-05 | fornecedor do MAG |
| D-8 | Validade da calibração | RS-ALM-12 | fornecedor do MAG |
| D-9 | O que a tela de "Pronto" mostra antes de gravar: as curvas do exame anterior? (P-25) **Decidido em 12/10: a história zera ao começar um exame novo; cadastro e calibração não a alimentam; voltar a um exame finalizado mantém as curvas dele. Implementado em 12/10.** **30/10: as curvas do encerrado não ficam, porque o histórico segue recebendo o ar: o código ou o texto têm de mudar (AUD-CORE-APP-035).** | RS-FLX-11 | RT |
| D-10 | Depois do teto de 24 h (D-4), o exame encerrado sozinho segue com os alarmes do paciente? (R16-03) **Decidido em 16/10: sim. O teto não tira a máscara: os alarmes fisiológicos, a plausibilidade e o cabeçalho continuam até o operador começar outro exame; o encerramento pelo operador continua inibindo (D-1). Implementado em 16/10.** | RS-ALM-08 | RT |
| D-11 | Quando a tela de resultado diz "estável"? (R16-09) **Decidido em 16/10: só com pelo menos 5 min de amostras válidas e CV ≤ 10 % em VO2 e VCO2, a regra da monitoração; trecho mais curto não se diz estável nem instável. Implementado em 16/10; na tela, "trecho curto".** | RS-MED-08 | RT |
| D-12 | "Retomar" um exame encerrado: volta a "Pronto"? (R16-18) **Decidido em 16/10: não. Abre a monitoração no exame encerrado, sem religar alarmes nem plausibilidade e sem apagar o aviso do teto; exame novo pelo botão "Novo exame". Implementado em 16/10.** | RS-FLX-16 | RT |
| D-13 | Falha ao gravar limites, ajustes ou calibração: como avisar? (R16-13) **Decidido em 16/10: alarme técnico de prioridade baixa, até o bloco gravar. Implementado em 16/10.** | RS-ALM-14 | RT |
| D-14 | Reinício no meio da gravação: o que fazer no arranque? (R16-07) **Decidido em 16/10: marcar o exame "interrompido" e avisar na tela inicial, sem som e sem recomeçar a gravação. Implementado em 16/10.** **31/10: o aviso aparece no arranque real e vale até começar a gravar outro exame, como esta decisão diz; tocar em "Novo exame" e voltar não o apaga (AUD-CORE-APP-001).** | RS-ARM-10 | RT |
| D-15 | Relógio que perdeu a hora (lê 01/01/2000)? (R16-11) **Decidido em 16/10: antes de 2026 conta como sem hora válida, e um alarme técnico baixo pede para acertar. Implementado em 16/10 no simulador; o fio do VBAT, na bancada.** | RS-ALM-15, RS-IHM-09 | RT |
| D-16 | Mais de um alarme ativo: a faixa diz que há outros? (R16-19) **Decidido em 16/10: "+N" ao lado da mensagem do mais grave. Implementado em 17/10.** | RS-ALM-16 | RT |
| D-17 | Toque duplo no botão Iniciar/Finalizar? (R16-22) **Decidido em 16/10: toques no primeiro segundo depois de o botão trocar de função são ignorados. Implementado em 17/10.** | RS-FLX-17 | RT |
| D-18 | Predito em criança e com cadastro absurdo? (R16-26) **Decidido em 16/10: só de adulto, 18 anos ou mais; percentual absurdo vira "--". Implementado em 17/10, nas seis equações.** | RS-MED-07 | RT |
| D-19 | Os arcos GORD/CARB mostram a fração do O2 ou da energia? (R16-27) **Decidido em 16/10: da energia, pela tabela de Lusk do RQ não proteico. Implementado em 17/10.** | RS-IHM-03 | RT |
| D-20 | A proteína entra na composição da energia? Com que dado? **Decidido em 27/10: sim, pelo nitrogênio urinário de 24 h digitado pelo operador, tocando no arco PROT da monitoração, ou no botão "Nitrogênio" do resultado de um exame salvo; sem ele, PROT `--` e a composição da D-19. O valor vai no cabeçalho do exame (formato v3), no resultado e no CSV. Implementado em 27/10 no simulador.** A conferir pela equipe clínica: as constantes (5,92 L de O2, 4,75 L de CO2 e 4,485 kcal por litro de O2 por grama de N; Frayn, 1983, usa 6,04 e 4,89); a faixa aceita, de 0,5 a 60 g/24 h; o RQ não proteico fora de 0,707 a 1,00, que hoje é limitado como o RQ, sem aviso; e o REE, que continua pela Weir abreviada mesmo com o nitrogênio conhecido (a Weir completa tira 2,17 kcal por grama de N por dia) | RS-MED-12, RS-IHM-03, RS-ARM-01, RS-ARM-03 | RT e equipe clínica |

---

## 9. Requisitos que são controle de risco

Gerada por `tools/gera-rastreabilidade.py` a partir do DOC-SW-07 §1 (coluna
"Requisito"). Um requisito aqui implementa, ou vai implementar, o controle de
risco dos perigos citados (§5.2.3). A cadeia completa, perigo → requisito →
verificação, está no DOC-SW-08 §7.

| Requisito | Perigos | Situação do requisito |
|---|---|---|
| RS-ALM-01 | P-03 | 🟡 o padrão está verificado no simulador; **não há som no firmware**. 31/10: com o tique de 100 ms do produto, a média é a do projeto, e cada fase oscila um tique (AUD-CORE-APP-019); valores contra a IEC 60601-1-8 seguem com o RT |
| RS-ALM-04 | P-43 | ✅ |
| RS-ALM-05 | P-16 | ⛔ planilha nunca chegou; os sugeridos são provisórios |
| RS-ALM-08 | P-04, P-05, P-28 | ✅ desde 25/09; o teto de 24 h desde 16/10 (D-10) |
| RS-ALM-09 | P-44 | 🟡 no simulador e cronometrado no kit com o MAG emulado em 30/11/2026; nunca com o MAG |
| RS-ALM-13 | P-17 | ✅ |
| RS-ALM-14 | P-29 | ✅ no simulador, 16/10 |
| RS-ALM-15 | P-19 | ✅ no simulador, 16/10. No alvo falta o fio do VBAT (bancada) |
| RS-ALM-16 | P-33 | ✅ no simulador, 17/10 |
| RS-ALM-17 | P-43 | ✅ no simulador |
| RS-ALM-18 | P-47 | ✅ no simulador; **não visto no kit** |
| RS-ALM-19 | P-05 | ✅ no simulador |
| RS-ARM-01 | P-38 | ✅ 31/10: a conferência de amostra vale para resultado, gráfico ampliado e CSV (AUD-CORE-APP-013) |
| RS-ARM-03 | P-27, P-37 | ✅ |
| RS-ARM-05 | P-18 | 🟡 na aplicação desde 13/10: gravar, reler, recusar bloco corrompido e não dar por gravado o que falhou, para ajustes e para limites, no simulador com backend em RAM. 🟡 No firmware de demonstração os backends continuam em RAM: nada persiste no alvo. 31/10: a equação do predito persiste com os ajustes (AUD-CORE-APP-012) |
| RS-ARM-07 | P-18 | ⛔ não há backend no firmware com `DEMO=0` |
| RS-ARM-09 | P-27 | 🟡 no simulador, 16/10 e 31/10 |
| RS-ARM-10 | P-30 | ✅ no simulador: corrigido no arranque real em 31/10 (AUD-CORE-APP-001). No alvo, só com memória não volátil (P-18) |
| RS-FLX-02 | P-14 | 🟡 a aprovação é encenada (sempre aprova) até haver MAG4 |
| RS-FLX-06 | P-11 | ✅ desde 07/10, no simulador. Guardar o exame abortado como "interrompido" fica como débito (D-5) |
| RS-FLX-11 | P-06, P-07, P-25 | ✅ desde 25/09 na gravação (D-3) e desde 12/10 em "Pronto" (D-9, P-25), no simulador |
| RS-FLX-12 | P-08, P-09, P-45 | ✅ no simulador, com o delta injetado. No alvo o delta vem de `HAL_GetTick`, que desde 03/12/2026 sai do cristal: +0,001 % em 605 s no kit (bancada 12) |
| RS-FLX-13 | P-05 | ✅ |
| RS-FLX-14 | P-23 | ✅ no simulador. Desde 13/10 o encerramento pelo teto tem aviso próprio, na monitoração e na tela inicial (P-23). ⚠️ O exame contínuo de vários dias segue sem recomeço automático: a decidir |
| RS-FLX-15 | P-24 | ✅ desde 07/10 |
| RS-FLX-16 | P-32 | ✅ no simulador, 16/10 |
| RS-FLX-17 | P-34 | ✅ no simulador, 17/10. O toque real no painel não foi refeito |
| RS-FLX-18 | P-42 | ✅ no simulador |
| RS-FLX-19 | P-46 | ✅ no simulador; **não visto no kit** |
| RS-IHM-01 | P-42 | ✅ |
| RS-IHM-03 | P-36 | ✅ |
| RS-IHM-04 | P-40 | ✅ 31/10: toda abertura diz de quem é o gráfico, exame salvo lê sempre o arquivo, e o rodapé mostra paciente e data (AUD-CORE-APP-002 e AUD-CORE-APP-003). O total de energia de exame salvo fica "--" |
| RS-IHM-09 | P-19 | ✅ |
| RS-MAG-05 | P-14 | 🟡 desde 26/11/2026, pelo protocolo B01.40 (`ESPEC_INTERFACE_MAG4.md`): quadro de exame lido e convertido, no simulador; nunca com o MAG; FiO2 suposta (decisão do RT em aberto) |
| RS-MAG-06 | P-14 | 🟡 no simulador e no kit (01/12/2026), com o MAG emulado; nunca com o MAG. A recusa do 0xC1 ainda é só contada: a calibração anda por relógio |
| RS-MED-02 | P-12 | ✅ |
| RS-MED-04 | P-06 | ✅ número provisório |
| RS-MED-05 | P-26 | ✅ o quadro recusado desde 16/10 (R16-01); o motivo "calibração vencida" nunca ocorre hoje (ver RS-ALM-12) |
| RS-MED-06 | P-10 | ✅ |
| RS-MED-07 | P-27, P-35 | 🟡 coeficientes não conferidos por profissional |
| RS-MED-08 | P-27, P-31, P-41 | ✅ 31/10: exame sem amostras mostra "--" e "0 amostras", com o nome dele (AUD-CORE-APP-007) |
| RS-MED-10 | P-15 | ⛔ R-6, Fase 3 |
| RS-MED-11 | P-26 | 🟡 no simulador, 16/10 e 31/10 |
| RS-MED-12 | P-39 | ✅ no simulador, 27/10; constantes a conferir pela equipe clínica. 31/10: o painel fecha ao sair da tela (AUD-CORE-APP-005) |
| RS-MED-13 | P-26 | ✅ no simulador; **a confirmar com o contrato do MAG4** o que o `fault` dele quer dizer |
| RS-PLT-03 | P-02 | 🟡 parcial: a parada por falta, assert, `Error_Handler` e espera da GPU fica visível (tela vermelha). Laço eterno fora disso e o watchdog continuam ⛔ R-1, Fase 3; mudar a classificação do P-02 é decisão do RT |
| RS-PLT-05 | P-12 | ✅ desde 08/10, no simulador. ⚠️ O sinal negativo **não** é recusado na entrada, de propósito: um analisador lendo o ar pode entregá-lo, e a regra depende do contrato do MAG4 (R-6). Durante o exame quem o julga é a plausibilidade |
| RS-PLT-07 | P-01 | ⛔ não implementado. Até 13/11/2026 esperava autorização para mexer em `demo_backends.*`; desde então o arquivo não é mais protegido (DOC-SW-09, regra 4) e o item depende só de ser priorizado |
| RS-PLT-08 | P-13, P-20 | 🟡 desde 08/10 os vetores do rasterizador de fontes têm limite conferido (R-9), no simulador; a guarda de `MemVertex` tem caso desde 14/10 (a do glifo composto, não). Pilha com guarda e `MSPLIM` seguem na Fase 3; o heap da newlib tem limite zero desde 26/11/2026 (`_sbrk` de `syscalls.c` recusa e para com `g_falta` 8; conferido no mapa e na desmontagem, sem caso de bateria: o simulador não liga esse `_sbrk`) |
