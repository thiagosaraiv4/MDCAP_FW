> **O que é este arquivo.** O relatório, na íntegra, da auditoria independente
> **da própria documentação** de software e firmware, pedida pelo RT em
> 25/09/2026: um agente Opus **sem o contexto do projeto**, no papel de auditor
> externo de software de dispositivo médico (IEC 62304, ISO 14971,
> IEC 60601-1-8, IEC 62366-1). Auditou os 14 documentos desta pasta e a emissão
> de 24/09 do `RELATORIO_SW_FW.md`, no HEAD `56ea46c` (código no `c556901`).
>
> Só leitura no repositório. Ele recompilou o firmware e rodou a bateria e a
> captura numa cópia em `D:\`, apagada ao terminar.
>
> **Conferido à parte pelo Claude, no código e no ELF, em 25/09:**
> - DOC-01: `String` (LGPL 2.1), `BQ24295` (LGPL) e `BQ27441` (SparkFun) estão
>   no ELF, com 12, 4 e 14 símbolos;
> - DOC-02: `LV_USE_THORVG_INTERNAL 0` e `LV_USE_SVG 0`, sem símbolo `tvg` no ELF;
> - DOC-05: `appSetUtcOffsetMin` só é chamada pelos testes; não há tela de fuso;
> - DOC-10: o `Makefile` aborta com `NEMA=0` desde o `9a577fc` (02/09);
> - DOC-16: `examFlow.c:179` faz `(void)magIniciaExame();`, sem bloquear.
>
> **Situação: nenhum achado foi aplicado ainda.** O plano de correção e o que
> depende de decisão estão no `ESTADO_DO_PROJETO.md`, seção "AUDITORIA DA
> DOCUMENTAÇÃO". Os números de linha valem para o `c556901`.
>
> **Posto em dia em 02/12/2026:** a frase acima valia na tarde de 25/09. Na
> noite do mesmo dia os achados foram aplicados, nas frentes 1 e 2 autorizadas
> pelo RT (`ESTADO_DO_PROJETO.md`, entrada de 25/09/2026, noite): SOUP completa,
> com as três bibliotecas que faltavam e o ThorVG fora; build oficial é o do
> CubeIDE; LGPL registrada como risco de conformidade legal; cadeia perigo →
> requisito → teste, gerada por `tools/gera-rastreabilidade.py`; registro de
> mudanças reconstituído; e 34 casos novos (`runAuditoriaTests`). Ficaram as
> lacunas de processo da norma e as decisões da empresa (DOC-SW-01 §11). O
> relatório abaixo segue como foi escrito.

# Auditoria da documentação de SW/FW do Metabolix M1 (HM_BL), base `c556901`

## 1. Veredito

**A documentação não pode ir para o auditor como está.** Ela é franca sobre os limites do produto, e muitos fatos técnicos conferem com o código. Mas há quatro problemas que um auditor de organismo notificado apontaria logo:

1. **A lista de SOUP está incompleta.** Três bibliotecas de terceiros estão ligadas no ELF e não aparecem no DOC-SW-06. Duas são LGPL. Ao mesmo tempo, a lista inclui o ThorVG, que não está no binário.
2. **Vários requisitos marcados como verificados citam casos da bateria que não verificam o que dizem.** Entre eles: o estado estacionário, a busca dos melhores 5 min, os sinais distintos por prioridade de alarme, o fuso horário (a função não existe) e o travamento dos limites. O relatório repete dois desses como "verificados" (§8.1 e §4.1/§10).
3. **O relatório marca como prontos "no alvo" itens cuja versão atual nunca foi gravada na placa.**
4. **Não há rastreabilidade perigo → controle → requisito → teste** (§5.2.3 e §7.3.3). E o processo de mudança com efeito sobre risco é descrito como prática, mas o próprio registro mostra que não foi seguido.

**Ordem do que corrigir antes:** (a) SOUP (DOC-01, DOC-02); (b) rebaixar para parcial, ou cobrir com casos, os requisitos e controles de DOC-03 a DOC-05, e corrigir o relatório (DOC-06, DOC-07); (c) matriz de risco com a coluna de requisito e o registro do §7.4 (DOC-08, DOC-09); (d) definição única do build (DOC-10); (e) os demais itens.

**Cobertura.** Conferi cerca de 130 afirmações:
- **Fontes lidos:** `examFlow.c`, `sensors.c`, `alarms.c`, `mag.c` inteiros; `main.c` (arranque e laço); trechos de `calorimeter.c`, `examStore`, `board_shim.c`, `stm32u5xx_it.c`, `lv_conf.h` e `Makefile`.
- **Matriz:** as 50 referências existem no fonte; o conteúdo de 18 delas foi lido.
- **Build:** `size`, `nm`, mapa e vetor de interrupções. Recompilei o firmware a partir de `git archive c556901`.
- **Simulador:** rodei a bateria (932), a bateria do pacote 1.0.13 (913) e a captura (38 telas).
- **Limpeza:** a cópia em `D:\auditoria-docs-2026-09-25` foi apagada. O repositório ficou intocado (`git status` vazio).

---

## 2. Achados

### DOC-01 — BLOQUEADOR — DOC-SW-06 §1 e §2; relatório §3.1 (avisos de licença) e §8.2
- **O documento afirma:** "lista conferida no código". No §2, o único código herdado no binário seria `SensorSpo2`/`EtCO2`. As licenças a mostrar seriam "MIT e BSD-3-Clause".
- **O que o código e o build mostram:** três bibliotecas de terceiros estão ligadas no ELF e fora da lista.
  - `Application/Library/String/String.cpp/.hpp`: é o "WString.h – String library for Wiring & Arduino" (Paul Stoffregen), sob **LGPL 2.1** (`String.hpp:1-20`). O ELF tem 12 símbolos `String::`. [CÓDIGO][BUILD]
  - `Application/Devices/BQ24295/BQ24295.cpp`: biblioteca daumemo/VIDI-X, **LGPL**, com v3 recomendada (`:34-40`). O ELF tem `BQ24295_IC::`. [CÓDIGO][BUILD]
  - `Application/Devices/BQ27441/BQ27441.cpp`: SparkFun BQ27441 Arduino Library (`:1-5`), sem licença no arquivo. O ELF tem 14 símbolos `BQ27441::`. [CÓDIGO][BUILD]
  - Nenhuma das três é compilada no simulador (`QtLvgl.pro:89-111`), então a bateria não as exercita. [CÓDIGO]
- **Correção:** incluí-las como SOUP, com versão, origem, licença e requisitos (§5.3.3 e §8.1.2), com avaliação jurídica da LGPL ligada estaticamente. Ou tirá-las do build.

### DOC-02 — MÉDIO — DOC-SW-06 S-02 e §1; DOC-SW-04 §3 (diagrama); relatório §8.2
- **O documento afirma:** que o ThorVG 0.15.3 "entra no binário do firmware" para "desenho vetorial (SVG)".
- **O que o código e o build mostram:**
  - `lv_conf.h:834` tem `LV_USE_THORVG_INTERNAL 0` e `:838` tem `LV_USE_SVG 0`; o ELF tem 0 símbolos `tvg`. [CÓDIGO][BUILD]
  - O BSP da Octo-SPI (`MX66UW1G45G`), citado no §8.2 do relatório, também não está no ELF. [BUILD]
  - Identificadores de versão que existem e não são citados: NemaGFX API 1.4.11, implementação de 2024-06 (`nema_version.h:41-44`); CMSIS-Core 6.1 (`cmsis_version.h:33-34`). [CÓDIGO]
  - O §8.2 do relatório tem uma linha "STM32 HAL | CubeIDE 2.2.0" que não corresponde a nada, e não traz USB Device, CMSIS nem Lucide, que o DOC-SW-06 traz.
- **Correção:** tirar o ThorVG e a Octo-SPI da lista de "entra no binário", citar os designadores e fazer o §8.2 igual ao DOC-SW-06.

### DOC-03 — ALTO — relatório §8.1; DOC-SW-03 RS-ALM-01
- **O documento afirma:** "O que já está implementado e verificável: três prioridades, com intermitência visual e padrão sonoro distintos… verificado na aplicação, em simulador".
- **O que o código mostra:**
  - A implementação existe: meio-período do pisca de 250, 800 e 0 ms; rajadas de 10, 3 e 1 pulsos; intervalo de 4 s e 12 s (`alarms.c:141-169`). [CÓDIGO]
  - A bateria só confere "alta emite pulsos" (`lvglsimulator.cpp:3267-3268`).
  - Nenhum caso lê `alarmsFlashOn()` (zero ocorrências) nem compara rajada ou cadência entre prioridades. [CÓDIGO]
- **Correção:** criar casos por prioridade, medindo o meio-período e o número de pulsos, ou dizer "implementado, não verificado".

### DOC-04 — ALTO — DOC-SW-03 RS-MED-04 e RS-MED-08 (marcados verificados)
- **O documento afirma:** que o estado estacionário ("janela cheia e CV de VO2 **e** VCO2 ≤ 10 %") e a busca dos melhores 5 min estão verificados.
- **O que o código mostra:**
  - **Estado estacionário:** o caso "estado estacionario" (`lvglsimulator.cpp:5119-5139`) só enche a janela com dado estável. Não há caso com CV > 10 %, nem com só uma das duas grandezas instável. O primeiro teste é condicional (`? … : true`, `:5127-5129`). `calorimeterIsSteady` só aparece nessas linhas. [CÓDIGO]
  - **Melhores 5 min:** o caso usa sinal constante ("CV de sinal constante e zero", `:6358-6360`), e com sinal constante qualquer janela é a "melhor". Nenhum caso obriga o critério a escolher entre janelas (`examResults.c:288-292`). [CÓDIGO]
  - São os dois cálculos que produzem o número da prescrição (DOC-SW-02 §2; P-06).
- **Correção:** criar casos que discriminem (janela instável, uma grandeza instável, uma janela estável no meio de instáveis) ou marcar os dois como parciais.

### DOC-05 — ALTO — DOC-SW-03 (outros verificados) e DOC-SW-07 §2
- **RS-IHM-09, ajuste de "fuso":** a função não existe na interface. Fora dos testes, ninguém chama `appSetUtcOffsetMin` (`git grep`). `app.cpp:418-427` diz que o fuso está fixo em UTC-3 "porque ainda não existe tela de fuso". `gui/general.c` tem só idioma, formato de data, formato de hora, tema e relógio. [CÓDIGO]
- **RS-FLX-09 (VT, VE e FR só com ventilador):** o caso citado (`:3304-3363`) confere a leitura do arquivo em loop. Nenhum caso depende do modo. [CÓDIGO]
- **RS-ALM-04 ("não se cruzam") e o controle do DOC-SW-07 §2 "Limites travados":** a trava existe (`calAlarms.c:193-201`), mas o caso "limites de alarme (FW03)" (`:3813-3852`) não a exercita, e nenhum outro caso exercita. [CÓDIGO]
- **RS-IHM-06 e relatório §4.2, "38 telas, 0 inalcançável":** a varredura pula as telas modais (`:6700`) e a mensagem imprime o tamanho do tour (`:6778-6779`). Na minha rodada, o caso vizinho diz "nas **34** telas varridas". [SIMULADOR][CÓDIGO]
- **RS-ALM-07 ("visível em qualquer tela"):** os casos citados conferem a string traduzida (`:5491-5498`) e os botões da barra. A visibilidade da faixa de alarme é conferida em uma tela só (`:4509-4513`). [CÓDIGO]
- **RS-FLX-01 (seis estados e as transições):** os casos citados cobrem duas transições de "voltar" (`:5391-5427`), e o primeiro confere `!= EXAM_SETUP` em vez de `== EXAM_IDLE`. [CÓDIGO]
- **Correção:** rebaixar cada um para parcial ou criar o caso. No RS-IHM-09, tirar "fuso" ou implementar.

### DOC-06 — ALTO — relatório §3.1, §3.2 e §10
- **O documento afirma:** SW02, SW04, SW05, SW06 e FW07 aparecem como prontos "No alvo (kit)", e o §10 diz "sete prontos… 'Pronto no alvo' quer dizer que roda no kit".
- **O que o registro mostra:**
  - O próprio §3.1 diz que "a versão de hoje não foi gravada na placa". O §3.5 e o DOC-SW-11 §2 dizem "Gravado na placa: não". [REGISTRO]
  - A conta "sete" inclui o SW01, que está como "não se aplica": são seis prontos mais um que não se aplica.
- **Correção:** trocar por "rodou na versão de 28/08 a 02/09; versão atual não gravada" e refazer a conta.

### DOC-07 — ALTO — relatório §4.1 e §10
- **O documento afirma:** que a bateria cobre "persistência de configuração, calibração e limites de alarme".
- **O que o código mostra:**
  - Com `HM_BL_NAVTEST`, o simulador não instala os backends de ajustes e de limites (`lvglsimulator.cpp:7337-7344`).
  - A bateria não chama `settingsStore*` nem `alarmStore*`. Só a calibração tem caso (REV-30, `:6990+`). [CÓDIGO]
  - O DOC-SW-03 (RS-ARM-05, RS-ALM-11) e o DOC-SW-08 §4 dizem o contrário do relatório, e têm razão.
- **Correção:** alinhar o relatório ao DOC-SW-08.

### DOC-08 — ALTO — DOC-SW-03, DOC-SW-07 e DOC-SW-08 (rastreabilidade de risco)
- **O documento afirma:** que a matriz requisito → teste é a rastreabilidade (DOC-SW-02 §5).
- **O que os documentos mostram:** o DOC-SW-03 tem **0** referências a perigos P-xx. O DOC-SW-07 cita só 2 requisitos (RS-ARM-05, RS-MAG-06). Os controles do DOC-SW-07 §2 não têm ID de requisito, e a matriz não tem coluna de controle de risco. [REGISTRO]
- **Correção:** criar a coluna "controle de risco de P-xx" no DOC-SW-03 e o ID de requisito no DOC-SW-07 §2, e gerar a cadeia perigo → controle → requisito → teste (exigida pelos §5.2.3 e §7.3.3).

### DOC-09 — ALTO — DOC-SW-01 §9 e DOC-SW-09 §4.2 contra DOC-SW-07 §3
- **O documento afirma:** "Toda mudança que mexe em alarme, cálculo ou formato gravado **é registrada** no DOC-SW-07 §3 antes de ser liberada."
- **O que o registro mostra:**
  - O §3 tem só as mudanças de 22/09 e 24/09.
  - As de 22/09 entraram no 1.0.13, liberado em 22/09, e estão marcadas "⚠️ não formalmente".
  - Mudanças anteriores com efeito em alarme ou dado não constam, por exemplo a barreira contra NaN de 06/09 (`sensors.c:77-84`) e a prioridade média da falha de gravação. [CÓDIGO][REGISTRO]
- **Correção:** descrever como "vigente a partir de <data>" e reconstituir o registro a partir do ESTADO e do relatório §5.

### DOC-10 — MÉDIO — DOC-SW-09 §3, DOC-SW-08 §1, DOC-SW-06 §3; relatório §2.1 e §6.4
- **Os documentos afirmam coisas diferentes sobre o build do firmware:**
  - O DOC-SW-09 dá `make` como o build a reproduzir.
  - O relatório diz que o Makefile é "conferência independente, não é mais o build", e que o build é o gerenciado do CubeIDE (`.cproject`).
- **O que o build mostra:** existem duas definições de build, sem prova de equivalência. Os 500.172 B vêm do Makefile. [BUILD]
- **Afirmação velha no DOC-SW-09:** "`make NEMA=0` é ignorado sem aviso… também pede `LV_USE_NEMA_GFX 0`" é falso no `c556901`. `Makefile:291-293` aborta com `$(error …)`, e `LV_NEMA=0` sozinho já basta: gera `-DHM_BL_NO_NEMA=1` (`:294-304`), que o `lv_conf.h:1022-1033` respeita. [CÓDIGO]
- **Correção:** declarar qual build gera o binário liberado e como se prova a equivalência com o outro, e corrigir o parágrafo do NEMA.

### DOC-11 — MÉDIO — DOC-SW-04 §5.1, §6 e §7 (diagramas)
- **Fluxo de dados (§7):** o alarme aparece só como consumidor de `sensorData`. O diagrama esconde três ligações:
  - `sensors.c:152-153` lê `calorimeterSignalOk()`, da tela, para levantar `SIGNAL_BAD`;
  - `examFlow.c:324-340` lê `alarmsTechActive()` para gravar o motivo de invalidez em cada amostra, ou seja, o alarme alimenta o arquivo;
  - o relógio do exame vem da tarefa da tela (`calorimeter.c:2574`) e só está dito em texto. [CÓDIGO]
- **Máquina de estados (§6):** o diagrama lê como se os estados de origem fossem guardas do `examFlow`, mas as funções não os impõem:
  - `EnterMonitoring` vai de qualquer estado ≠ RECORDING para READY (`examFlow.c:136-142`);
  - `Abort` vai de qualquer estado para IDLE (`:257-285`);
  - `StartSetup` apaga a gravação vindo de qualquer estado (`:106-120`).
  - Quem guarda é a navegação (`calHome.c:170-178`).
  - A semeadura do build DEMO=1 faz IDLE → READY e READY/FINISHED → IDLE (`demo_backends.c:358-398`), e essas transições não estão desenhadas. [CÓDIGO]
- **Arranque (§5.1):** faltam `demoInstallBackends`, onde os backends são escolhidos (`main.c:314-319`), e o laço de até 15 s antes do laço principal (`:379-386`). [CÓDIGO]
- **Correção:** acrescentar as arestas que faltam e uma nota dizendo que as transições são guardadas pela navegação, não pelo `examFlow`.

### DOC-12 — MÉDIO — relatório §2.2; DOC-SW-06 §1.1
- **O documento afirma:** "quadro em regime custa 247 µs… folga de 68×", como evidência do requisito de desempenho do LVGL.
- **O que o registro mostra:** o ESTADO (linha 4927) diz "quadro corrente, com a **tela parada**", "ninguém tocou em nada", no firmware de 01/09, antes das telas de setembro. O pior quadro medido foi de 155 ms, no arranque. O DOC-SW-08 §4 diz que o desempenho com as telas atuais não foi verificado. [REGISTRO]
- **Correção:** dizer as condições da medida e não usá-la como evidência do requisito.

### DOC-13 — MÉDIO — relatório §3.1, §3.2 e §7.4 (afirmações velhas que contradizem o código)
- §3.1 SW03 (linhas 207-209): "o documento diz 0xE2/0xEA/0xED… **Ficou o que está escrito**". O código usa `0xC1/0xCB/0xCF` (`mag.h:57-59`), e o próprio §3.2 e o §7.2 dizem isso. [CÓDIGO]
- §3.1 SW02: "peso e altura **não são trazidos**". O código os traz do exame mais recente (`patientArchive.c:81-104`), como dizem o §3.5 e o RS-ARM-06.
- §3.1 SW04 cita o "mesmo `SAMPLE_INTERVAL_MS`", e o §3.2 FW07 diz "amostragem a cada 10 s". A constante não existe mais, e o intervalo é 10, 30 ou 60 s (`calSettings.c:48`).
- §3.2 FW06 fala em `mdcap.sensorData`; o nome é `hmbl.sensorData`.
- §2.1 e §6.2 trazem contagens velhas: "11 telas", "32 hoje", "286 para 654".
- §7.4 diz que "o código do firmware ficou congelado", mas o `c556901` mudou o firmware.
- **Correção:** varrer o relatório inteiro contra o código.

### DOC-14 — MÉDIO — DOC-SW-03, "Itens da proposta" e coluna "Origem"; relatório §10
- **Contradição dentro do DOC-SW-03:** a tabela liga RS-FLX-06, -10, -11, -12, RS-MED-02, RS-ALM-08, -11 e RS-MAG-06 a itens da proposta, mas a coluna "Origem" desses requisitos diz "RT". A frase "nove requisitos são derivados" os ignora.
- **Contradição com o relatório:** o §10 diz que intervalo de média, predito, licenças e arquivo de pacientes foram "acrescentados além do escopo contratado", e o DOC-SW-03 os liga a SW04, SW05, SW06 e SW02. [REGISTRO]
- **Correção:** uma origem só por requisito.

### DOC-15 — MÉDIO — DOC-SW-08 §5 (matriz cita a seção errada)
- **RS-ALM-06 e o controle "Volume sem zero" do DOC-SW-07 §2** citam "os tres destinos da tela de ajustes" (`:6791+`), que confere o toque em botões. O caso que confere o volume está em "alarmes (FW03)" (`:3272-3290`).
- **RS-MED-01** cita um caso que aceita REE entre 1600 e 1900 (`:3700-3701`). Com VO2 250 e VCO2 212, trocar os coeficientes dá 1601 e passaria [INFERÊNCIA aritmética]. O caso justo, a ±1 kcal/d contra 2360, está em "os dados do simulador" (`:3339-3340`) e não é citado.
- **RS-FLX-02** cita "validade da calibracao", que trata do vencimento e não da aprovação dos sensores.
- **RS-ALM-08** cita um caso que só cobre IDLE; o caso dos dois sentidos (`:3854-3872`) está citado em outro requisito.
- **Correção:** citar os casos por um ID estável, e não pelo título do comentário.

### DOC-16 — MÉDIO — DOC-SW-07 §2 contra a linha P-14; DOC-SW-05 §8
- **O documento afirma:** que a "espera de 40 s obrigatória" (`mag.c`) é um controle implementado e verificado contra "exame com o analisador aquecendo".
- **O que o código mostra:** `examFlow.c:168-179` faz `(void)magIniciaExame();` com o comentário "EMITE, NÃO BLOQUEIA". O exame grava mesmo com o MAG recusando. A única barreira é a duração da tela de calibração no aparelho (`testFlow.c:931`, conferida em `:1128`). A P-14 marca a mesma situação como aberta. [CÓDIGO]
- **Correção:** descrever o controle como é e deixar o §2 coerente com a P-14.

### DOC-17 — MÉDIO — DOC-SW-10 §1 ("Tendência")
- **O documento afirma:** "as memórias do projeto agrupam famílias de erro".
- **O que o git mostra:** esse registro não está no repositório (`git ls-files`). Fica no perfil do assistente, fora da gerência de configuração (§9.6 e §8). [GIT]
- **Correção:** trazer o registro de tendência para o repositório.

### DOC-18 — BAIXO — pontos pequenos
- DOC-SW-04 §9: `LvglSimulator::tick` está na linha 7473, e não na 7346. [CÓDIGO]
- DOC-SW-04 §5.3: "Nenhuma interrupção chama o LVGL". A ISR da GPU2D chama `lv_thread_sync_signal_isr()`, de dentro do adaptador do LVGL (`lv_draw_nema_gfx_stm32_hal.c:78-87`). É de projeto, mas a frase é falsa ao pé da letra. [CÓDIGO]
- RS-ALM-12 diz "no firmware não dispara". Na verdade não dispara em build nenhum: `calFactorsMarkDone` só é chamado por `calStore.c:188`, que restaura o mesmo valor que salvou; a bateria fabrica a condição. O motivo "calibração vencida" do RS-MED-05 nunca ocorre. [CÓDIGO]
- Controle do documento no relatório: o cabeçalho diz "1ª emissão 09/08" e o rodapé diz "10/08". O §10 ("534 e 35 na 2ª") não bate com a lista de emissões anteriores. O §8 tem conteúdo de 25/09 numa emissão datada de 24/09 (`56ea46c`). [GIT]
- DOC-SW-01 §2 omite revisões citadas no código e no relatório: 11/08 (relatório §6.0), 27/08 (`main.c:370`) e 28/08 (`board_shim.c:88`, `lv_conf.h:956`).
- RS-PLT-01 e RS-PLT-02 estão marcados como verificados sem método de verificação, contra a legenda do próprio documento.
- DOC-SW-09 diz "375 commits": vale no `c556901`; o HEAD, que contém o documento, tem 376. [GIT]
- "Silenciar por configuração contraria a IEC 60601-1-8" (RS-ALM-06, relatório §3.1): a norma regula os estados AUDIO OFF e ALARM OFF, não os proíbe [INFERÊNCIA; texto da norma não consultado]. A origem desse requisito é decisão do RT.
- O ID P-4 do ESTADO colide com o P-04 do DOC-SW-07.

---

## 3. Lacunas frente à IEC 62304

| Cláusula | O que falta | Classe C | Classe B | Tipo |
|---|---|---|---|---|
| 4.1 / 5.1.8 | Plano de documentação: revisão, aprovação e controle de versão de documento; referência ao SGQ | sim | sim | exigido |
| 4.2 | Arquivo de risco ISO 14971 (o DOC-SW-07 é só entrada) | sim | sim | exigido |
| 4.3 | Classe atribuída | sim | sim | exigido |
| 4.4 / 8.1.2 | Código herdado e de terceiros (`Devices/`, `Library/String`, `Drivers/Uart`, `Commons`) tratado como SOUP ou como software legado | sim | sim | exigido |
| 5.1.5 | Plano de integração e de teste de integração | sim | sim | exigido |
| 5.1.4 | Padrões, métodos e ferramentas (padrão de codificação, análise estática) | sim | não | exigido só em C |
| 5.1.12 | Identificação e prevenção de defeitos comuns | sim | sim | exigido |
| 5.2.1 / 5.2.6 | Requisitos do sistema de origem; requisitos reconstruídos do código e sem registro de verificação | sim | sim | exigido |
| 5.2.2 | Requisitos de desempenho e tempo (atraso do alarme, latência), segurança da informação na CN2 | sim | sim | exigido (conteúdo) |
| 5.2.3 / 7.3.3 | Requisitos de controle de risco identificados; rastreabilidade perigo → controle → verificação (DOC-08) | sim | sim | exigido |
| 5.3.4 / 5.3.6 | Hardware e software exigidos por cada SOUP; registro de verificação da arquitetura | sim | sim | exigido |
| 5.4.1 | Unidades de software identificadas | sim | sim | exigido |
| 5.4.2–5.4.4 | Projeto e interfaces por unidade, e sua verificação | sim | não | exigido só em C |
| 5.5.2, 5.5.3, 5.5.5 | Processo, critérios e registros de verificação de unidade | sim | sim | exigido |
| 5.5.4 | Critérios adicionais: sequência, fluxo de dados, falhas, memória, limites | sim | não | exigido só em C |
| 5.6.7 / 5.7.5 | Registros de teste com procedimento e resultado esperado, configuração de hardware e ferramentas, e **quem executou** | sim | sim | exigido |
| 5.7.4 | Justificar a adequação do simulador como ambiente de teste do sistema, já que o alvo não é testado | sim | sim | exigido (avaliação) |
| 6.1 / 6.2.5 | Plano de manutenção aprovado; comunicação a usuários e reguladores | sim | sim | exigido |
| 7.1.1 | Item de software que contribui para cada perigo (sem coluna no DOC-SW-07) | sim | sim | exigido |
| 7.1.3 | Avaliação das listas de anomalias dos SOUP (declarada ausente) | sim | sim | exigido |
| 7.4 | Registro de mudanças com efeito sobre risco (DOC-09) | sim | sim | exigido |
| 8.2.1 / 8.2.4 | Pedido de mudança aprovado e rastreável (hoje só a mensagem de commit) | sim | sim | exigido |
| 9.1 / 9.6 | Criticidade em cada relatório de problema; registro de tendência sob controle (DOC-17) | sim | sim | exigido |
| — | Revisão por pessoa (a norma não exige independência), watchdog, MISRA, `-Wextra` | — | — | boa prática |

---

## 4. O que conferi e estava certo

| Afirmação | Onde conferi |
|---|---|
| Weir `(3,941·VO2+1,106·VCO2)·1,44` e RQ = VCO2/VO2 em `derive()` | `sensors.c:60-72` [CÓDIGO]; conta de 2359,5 kcal/d [SIMULADOR] |
| Recusa de leitura não finita e guarda contra `-ffast-math` | `sensors.c:85-93`; `calibration.c:31-32` |
| Enlace cai com 3 s sem quadro | `sensors.h:75` |
| Prioridades técnicas e fisiológicas (tabelas do DOC-SW-05 §3) | `alarms.c:39-78` |
| Pausa de 120 s, rearme ao subir de prioridade, piso de volume de 10 % | `alarms.h:67`; `alarms.c:200-204`, `:368`; `calSettings.c:82` |
| Fisiológicos só em READY, RECORDING e FINISHED | `alarms.c:266-276` |
| Máximo de FR ligado em 35 pela ordem do enum | `appDefaults.c:22`; `app.h:96`, `:183`; `alarms.c:93` |
| Faixas de plausibilidade, só com exame ao vivo | `calorimeter.c:172-177`, `:2414-2418` |
| Janela de 600 leituras (5 min), 10 %, energia em double | `calorimeter.c:161`, `:165`, `:2492` |
| Transições das funções `examFlow` descritas no DOC-SW-05 §1 | `examFlow.c` inteiro |
| Motivos de invalidez, FiO2 > 60 % e VE < 1 L/min | `examFlow.c:318-349`; `examFlow.h:69`, `:79` |
| Formato: 0x4D444341, versão 2, 104 B e 44 B com trava, recusa de versão mais nova, abortar apaga | `examStore.h:41`, `:73`, `:181`, `:189`; `examStore.c:223-235` |
| MAG: C1, CB e CF terminados em CR, 4 estados, 40 s | `mag.h:57-104`; `mag.c` |
| UART4 em PC10/PC11 AF8, 115200 8N1, anel de 1.024 B, vetor 80 | `mag_uart.c:99`, `:244-270` [CÓDIGO]; `.isr_vector` [BUILD] |
| Prioridades de interrupção 5, 6, 7 e SysTick a mais baixa | `board_shim.c:111-114`; `mag_uart.c:293`; `usbd_conf.c:103`; `hal_conf.h:180` |
| Ordem do arranque, `g_bootStep` 1 a 9 (8 = rodando), laço com espera de até 5 ms | `main.c:170-438`; `main.h:48-57` |
| Temporizadores do DOC-SW-04 §5.2 | 11 `lv_timer_create` |
| Calibração de 6 passos de 6.667 ms no aparelho e 500 ms no simulador | `testFlow.c:930-940` |
| LVGL 9.5.0, pool de 512 KiB, `LV_OS_NONE`, 16 ms, HAL 1.6.3, `.a` NemaGFX de 298.818 B sem licença, `_sbrk` do nosys | `lv_version.h`; `lv_conf.h:116`, `:137`, `:154`; `stm32u5xx_hal.c:57-59`; mapa [BUILD] |
| `SensorSpo2`/`EtCO2` no ELF; `audioSetBackend` fora; nada de H7 no repositório | `nm` [BUILD]; `git ls-files` |
| Flash 4 MB, RAM 3.008 KB, pilha de 8 KiB, cerca de 598 KiB livres | `.ld:27-46`; mapa (0x95DB0 B acima de `_ebss`) [BUILD] |
| 500.172 / 676 / 2.474.928 B, `make` sem erro, 7 avisos | recompilado de `git archive c556901` [BUILD] |
| 932 ok / 0 falhas; os 913 do 1.0.13 presentes pelo nome, mais 19 novos | as duas baterias rodadas e comparadas [SIMULADOR] |
| Captura de 38/38 telas mais `heap.csv`, código 0 | [SIMULADOR] |
| Pacote 1.0.13: SHA-1 `795c239b…`, 15.923.037 B, 27 arquivos, `.exe` `0ff26847…` | `sha1sum`, `unzip -l` |
| Tags, `v1.0.13` → `1807cff`, primeiro commit `bcd9de4` de 03/08 | [GIT] |
| A matriz do DOC-SW-08 §5 é idêntica ao DOC-SW-03 (66 de 66 linhas, verificação e situação); os 13 sem caso batem | comparação por script [REGISTRO] |
| Sem MPU nem `MSPLIM`; `HM_BL_VERSION "1.0.0"` | `git grep`; `app.h:564` |
| Navegação: 6 níveis, 180 ms; 20 papéis de cor e 3 temas | `guiNav.c:117`; `guiNav.h:28`; `mdiTheme.h` |

---

## 5. O que não consegui verificar

- **Controle negativo dos DOC-03 a DOC-05.** Tentei confirmar, numa cópia no D:, que sabotar o limiar de CV, a busca dos 5 min, a trava dos limites e as cadências de alarme deixa a bateria verde. O sistema de permissões bloqueou a edição da cópia, e não insisti. Esses achados estão provados por leitura [CÓDIGO]; com sua autorização, dá para fazer esse controle.
- **EVIDÊNCIA AUSENTE:**
  - o texto da proposta (a imagem da p. 2), a "Sugestão de telas" e a planilha de requisitos;
  - se o repositório no GitHub é privado;
  - as medidas em silício (28/08, 29/08, 01/09);
  - os resultados de toque real, fidelidade, cor e quiosque;
  - as contagens das sabotagens (4, 3, 3, 1 e 2);
  - os 81–100 % e o −1,3 %;
  - a UM3223 p. 19; o manual do COSMED; os coeficientes do predito; a contagem de glifos da fonte Ubuntu;
  - a equivalência entre o build gerenciado do CubeIDE e o Makefile;
  - se o LVGL tem mudanças locais: o git só mostra importação e renomeação;
  - o texto exato das normas: não tenho as edições, então as afirmações sobre cláusulas são minha leitura [INFERÊNCIA].
