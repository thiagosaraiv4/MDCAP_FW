# 08 — Verificação e rastreabilidade

| | |
|---|---|
| **Documento** | DOC-SW-08, Plano e relatório de verificação, com a matriz de rastreabilidade |
| **Cláusula** | IEC 62304 §5.5 (unidade), §5.6 (integração), §5.7 (sistema), §5.7.4 (rastreabilidade), §5.7.5 (registro dos testes) |
| **Base** | código e bateria no commit `c556901`; resultados de 24/09/2026 |
| **Situação** | os instrumentos e os resultados são reais e reproduzíveis. A matriz foi gerada do DOC-SW-03 |

## 1. Instrumentos

| Instrumento | Como roda | O que verifica | Camada |
|---|---|---|---|
| **Bateria de navegação e lógica** | `HM_BL_NAVTEST=<arquivo> QtLvgl.exe`, com `HM_BL_EXAMS` numa pasta vazia; sai com 0 se tudo passa | máquina de estados, alarmes, sensores, armazenamento, calendário, persistência de calibração, temas, toque geométrico, textos | simulador |
| **Captura de telas** | `HM_BL_SHOTS=<pasta> QtLvgl.exe` | as 38 telas em PNG 800×480, mais `heap.csv` com o uso de memória | simulador |
| **Toque real do Windows** | `tools/toque-real-windows.py <exe> [modo]`, modos padrão, `--widgets`, `--saida`, `--barra`, `--nota`, `--usb`, `--arrasto` | o toque pela pilha do Windows (`InjectTouchInput`), com o mouse como controle | simulador no Windows |
| **Fidelidade ao desenho** | `tools/fidelidade-desenho.py` | geometria dos blocos contra os desenhos aprovados | captura |
| **Cor** | `tools/cor-de-curva.py`, `tools/tinta-sobre-preenchimento.py` | contraste WCAG e separação em daltonismo, com a cor como o painel RGB565 mostra | paleta |
| **Quiosque** | `tools/auditoria-quiosque.ps1 -Pacote <pasta>` | os `.bat` do pacote de apresentação | pacote extraído |
| **Compilação para o alvo** | `make` em `HM_BL/`, com o GCC do CubeIDE | que o firmware compila e liga, tamanho, warnings novos | ELF |
| **Leitura por SWD** | scripts em `HM_BL/Docs/` (`decodifica-estado.py`, `framebuffer-para-png.py`, `analisa-heap.py`) | estado de arranque, framebuffer e heap lidos da placa em execução | alvo |
| **Revisão independente** | agente sem o contexto do projeto, com prompt adversário | defeitos que os instrumentos não alcançam | código |

## 2. Método

1. **Controle negativo.** Todo caso novo só é aceito se **falhar** com a
   correção desfeita. Uma sabotagem por build: duas juntas escondem uma à
   outra.
2. **Comparação de nomes.** Depois de mexer na bateria, a lista ordenada de nomes
   dos casos é comparada com a da rodada anterior: antigos iguais, novos só os
   escritos. Em 24/09 isso achou um caso que tinha deixado de rodar sem falhar.
3. **Estado isolado.** A bateria roda com os exames numa pasta vazia; o simulador
   guarda estado no AppData, e um verde que depende de quem rodou antes não
   vale.
4. **Caso instável conta como reprovado.** Correção de caso instável é conferida
   com rodadas seguidas.
5. **O resultado vem da execução certa.** Conferir código de saída e data do
   binário antes de ler o registro.

A tabela dos modos em que casos passaram sem testar o que pretendiam está no
`RELATORIO_SW_FW.md` §4.3.

## 3. Resultados de 24/09/2026 (commit `c556901`)

| Instrumento | Resultado |
|---|---|
| Bateria | **932 ok / 0 falhas**, código 0. Os 913 casos anteriores conferidos pelo nome; 19 novos |
| Controles negativos da Fase 1 | 5 sabotagens, uma por build; cada uma derrubou só os casos do próprio item (4, 3, 3, 1 e 2 falhas); fontes restaurados com SHA-1 idêntico |
| Captura | **38/38 telas**, código 0 |
| Compilação para o alvo | **500.172 B** de código, `.data` 676 B, `.bss` 2.474.928 B; nenhum warning novo |
| Toque real, fidelidade, cor, quiosque | não refeitos em 24/09. Últimos resultados: pacote 1.0.13 (22/09), 7 modos de toque aprovados, quiosque 24/24 |

O histórico de resultados por emissão está no `RELATORIO_SW_FW.md` §4.2.

## 4. O que não está verificado

| Área | Por quê |
|---|---|
| **Qualquer medida real** | não há analisador ligado nem gás |
| Recepção da UART4 | nunca ligada a um analisador |
| Alarme sonoro | não há som no firmware nem buzzer no kit |
| Comportamento em falha no alvo | sem watchdog; nunca provocado na placa |
| Desempenho no alvo com as telas atuais | o firmware com as telas novas não foi gravado |
| Persistência no alvo | backends em RAM no firmware de demonstração |
| Persistência de ajustes e limites | a bateria não instala essa persistência (DOC-SW-03 RS-ALM-11, RS-ARM-05) |
| Relógio do exame em tempo real | só se mede na placa (R4-01) |

Provado em silício até hoje: tela e toque (28/08), GPU NeoChrom (29/08), porta
serial virtual USB (29/08), leitura do estado por SWD com o framebuffer baixado
em PNG (01/09), `HAL_GetTick` a 1 kHz e `SystemCoreClock` a 160 MHz.

## 5. Matriz de rastreabilidade

Requisito → verificação, gerada do DOC-SW-03. As seções da bateria são citadas
pelo título do comentário em `Simulador/lvglsimulator.cpp`; todas as 50
referências foram conferidas no código em 24/09.

| Requisito | Resumo | Verificação | Situação |
|---|---|---|---|
| RS-FLX-01 | O exame segue seis estados: IDLE, SETUP, CALIBRATING, READY, RECORDING e FINISHED, com… | "voltar do cadastro para a inicial", "voltar da calibracao para o cadastro" | ✅ |
| RS-FLX-02 | Iniciar a monitoração só com todos os sensores aprovados na calibração | "validade da calibracao" | 🟡 a aprovação é cenográfica (sempre aprova) até haver MAG4 |
| RS-FLX-03 | Gravar uma amostra a cada intervalo escolhido pelo operador (10, 30 ou 60 s),… | "cadencia das series de tendencia", "o passo do mais/menos acompanha o exame" | ✅ |
| RS-FLX-04 | Marcar um evento na próxima amostra, com nota de texto opcional que sai no CSV | "marcador de evento", "nota do marcador", "O ✓ DO TECLADO TEM DE SALVAR" | ✅ |
| RS-FLX-05 | Iniciar e finalizar a gravação; ao finalizar, salvar e mostrar o resultado antes da lista | "resultado do exame: janela de media e melhores 5 minutos" | ✅ |
| RS-FLX-06 | Abortar a gravação descarta o exame | runFase1Tests (R8-02) | 🟡 **decisão pendente** (R8-01): gesto e retenção |
| RS-FLX-07 | Um exame interrompido por falta de energia continua legível | "o exame sobrevive a interrupcao" | ✅ |
| RS-FLX-08 | O exame é pontual ou contínuo, escolhido no cadastro e gravado no cabeçalho | "tipo de exame: pontual ou continuo" | ✅ |
| RS-FLX-09 | Dois modos, Ventilador e Espontâneo; VT, VE e RF só aparecem com ventilador | "os dados do simulador: o exame real em loop" | ✅ |
| RS-FLX-10 | O cronômetro da monitoração mostra o tempo do exame em curso | runFase1Tests (R3-05), "o relogio do exame conta dias" | ✅ |
| RS-FLX-11 | Nada do exame anterior (resumo diário, marcadores) aparece no exame seguinte | runDailyTests (R3-04) | 🟡 a janela de 5 min e as curvas ainda atravessam (R3-01, **decisão pendente**) |
| RS-FLX-12 | O tempo do exame é tempo real, e não depende de qual tela está aberta | runFase1Tests (R4-02) | 🟡 entrar na tela não anda mais o exame; o passo fixo continua (R4-01, **decisão pendente**) |
| RS-MED-01 | REE pela equação de Weir abreviada, `(3,941·VO2 + 1,106·VCO2)·1,44` kcal/dia, e RQ =… | "camada de sensores (FW06)" | ✅ |
| RS-MED-02 | Leitura não finita (NaN, infinito) do sensor é recusada antes de chegar ao modelo | "REV-35: leitura NAO-FINITA vinda do sensor" | ✅ |
| RS-MED-03 | Com exame ao vivo (READY ou RECORDING), valor fora da faixa plausível levanta "sinal… | "sem exame, o sensor le o AR" | ✅ números provisórios |
| RS-MED-04 | Estado estacionário: janela de 5 min cheia e CV de VO2 **e** de VCO2 ≤ 10 %; a flag… | "estado estacionario" | ✅ |
| RS-MED-05 | Amostra com motivo de invalidez (sinal, enlace, FiO2 > 60 %, calibração vencida, sem… | "periodos invalidos" | ✅ |
| RS-MED-06 | Energia acumulada do exame, zerada a cada gravação nova, sem deriva por arredondamento | "FiO2 e energia acumulada", runFase1Tests (R4-03) | ✅ |
| RS-MED-07 | Predito por seis equações selecionáveis; a tela diz o que falta para cada uma | "equacoes de predito" | ✅ coeficientes não conferidos por profissional |
| RS-MED-08 | Resultado: média de um intervalo escolhido e busca automática dos melhores 5 min;… | "resultado do exame: janela de media e melhores 5 minutos" | ✅ |
| RS-MED-09 | Resumo do exame por dia de calendário local: média do REE das amostras válidas,… | runDailyTests | ✅ |
| RS-MED-10 | Conferir o VO2 recebido contra FiO2, FeO2, FeCO2 e VE (Haldane) | — | ⛔ R-6, Fase 3 |
| RS-ALM-01 | Três prioridades (alta, média, baixa), com sinal visual e padrão sonoro distintos | "alarmes (FW03)" | 🟡 **não há som no firmware**: sem backend de áudio |
| RS-ALM-02 | Condições técnicas separadas das fisiológicas, com a prioridade da tabela do DOC-SW-05 §3 | "alarmsHighestTech() ignora o fisiologico" | ✅ prioridades a confirmar na análise de risco |
| RS-ALM-03 | Pausa do som por no máximo 120 s, com retorno automático; alarme de prioridade maior… | "alarmes (FW03)" | ✅ |
| RS-ALM-04 | Limites mínimo e máximo por variável, independentes, que não se cruzam, ajustáveis em tela | "limites de alarme (FW03)", "a guarda de estado, nos dois sentidos" | ✅ |
| RS-ALM-05 | Os **valores** dos limites de fábrica | — | ⛔ planilha nunca chegou; os sugeridos são provisórios |
| RS-ALM-06 | O volume do alarme não desce a zero por configuração | "os tres destinos da tela de ajustes" | ✅ |
| RS-ALM-07 | O sinalizador de alarme fica visível em qualquer tela | "a faixa de alarme traduz?", "os dois botoes que a monitoracao poe na BARRA DE STATUS" | ✅ |
| RS-ALM-08 | Alarmes fisiológicos só com paciente medido (READY, RECORDING, FINISHED) | "o cartao da tela inicial contra alarme tecnico" | 🟡 em FINISHED falta o técnico de contexto (R2-01, **decisão pendente**) |
| RS-ALM-09 | Sem quadro do sensor por 3 s, alarme técnico de enlace | "camada de sensores (FW06)" | ✅ |
| RS-ALM-10 | Falha de gravação é alarme técnico e fica até a próxima gravação começar | "falha de armazenamento: os tres retornos que ninguem lia" | ✅ |
| RS-ALM-11 | Limites gravados recusados na leitura voltam ao padrão e levantam alarme técnico | **sem caso na bateria**: no modo de bateria a persistência não é instalada | 🟡 implementado, sem verificação automática |
| RS-ALM-12 | Calibração vencida (24 h, provisório) levanta alarme técnico | "validade da calibracao" | 🟡 no firmware não dispara (`lastEpoch` sempre 0) |
| RS-ARM-01 | Formato binário versionado, com número mágico e travas de layout em compilação | "exame gravado no formato ANTIGO continua legivel" | ✅ |
| RS-ARM-02 | Formato antigo continua legível | idem | ✅ |
| RS-ARM-03 | CSV em pt-BR (`;`, vírgula decimal, CRLF), com dados do paciente, intervalo de média… | "marcador de evento" (CSV), "periodos invalidos" (coluna Motivo) | ✅ |
| RS-ARM-04 | Lista de exames com paginação e exclusão; a confirmação nomeia o exame; exame em… | "apagar exame", "paginacao" | ✅ |
| RS-ARM-05 | Ajustes, calibração e limites persistem entre reinícios, cada um com CRC; registro… | "REV-30: o caminho de LEITURA do calStore" (só a calibração). Ajustes e limites **sem caso na bateria** | 🟡 no firmware de demonstração os backends são em RAM |
| RS-ARM-06 | Lista de pacientes derivada dos exames, por nome e data de nascimento; peso e altura… | "arquivo de pacientes", runPatientPersistTests | ✅ |
| RS-ARM-07 | Armazenamento de exames em memória não volátil no produto | — | ⛔ não há backend no firmware com `DEMO=0` |
| RS-ARM-08 | Exportar os exames em CSV **via USB** | — | ⛔ a CN2 do kit só é dispositivo e não hospeda pendrive. Pede USB host na placa do produto, ou a placa aparecer como disco no PC |
| RS-IHM-01 | Cadastro por sessão com teclado virtual; data `dd/mm/aaaa` com máscara; antropometria… | "validacao do cadastro", "barra automatica na data", "a tela sobe para o teclado nao cobrir o campo" | ✅ |
| RS-IHM-02 | Calibração com estado por sensor (OK, em andamento, falha) e veredito geral | "voltar da calibracao para o cadastro" | 🟡 cenográfica |
| RS-IHM-03 | Monitoração com o REE em destaque, tendências, arcos de variabilidade e composição de… | "painel de informacoes", "a vista larga (desenho 01)" | ✅ |
| RS-IHM-04 | Tendências com cinco níveis de janela (10 min a exame inteiro) e arrasto no tempo,… | "janela de dias: afastar a lente", "arrastar o grafico para ver o passado" | ✅ |
| RS-IHM-05 | Navegação central com pilha de retorno | "voltar do cadastro para a inicial" | ✅ |
| RS-IHM-06 | Todo elemento tocável tem pelo menos 44 px e recebe o próprio toque | "todo clicavel de todas as telas recebe o proprio toque" | ✅ |
| RS-IHM-07 | Textos em português, inglês e espanhol; a troca alcança todas as telas | "idiomas", "a troca de idioma alcanca TODAS as telas" | ✅ |
| RS-IHM-08 | Três temas de cor com contraste mínimo medido como o painel mostra | runThemeTests | ✅ |
| RS-IHM-09 | Ajuste de data, hora, fuso e formato de hora, gravado no relógio | "ajustar o relogio muda o relogio", runCivilTimeTests | ✅ |
| RS-IHM-10 | Avisos de licença do software de terceiros | "avisos de licenca" | ✅ |
| RS-IHM-11 | Tela de serviço: diagnóstico do enlace, identificação, teste do alto-falante,… | "tela de servico (SW06)" | ✅ |
| RS-IHM-12 | Fatores de calibração dos analisadores, com faixas e referências do cilindro | "fatores de calibracao dos analisadores" | ✅ |
| RS-MAG-01 | UART4 a 115200 8N1 em PC10/PC11 | — (só no alvo) | 🟡 compila; nunca ligada a um analisador |
| RS-MAG-02 | Comandos `0xC1` (autocalibração), `0xCB` (inicia exame), `0xCF` (encerra), terminados… | runMagTests | ✅ no simulador |
| RS-MAG-03 | Iniciar exame é recusado antes de 40 s de autocalibração | runMagTests ("a espera de 40 s e uma REGRA") | ✅ |
| RS-MAG-04 | Transporte que falha não congela a máquina de estados | runMagTests ("TRANSPORTE QUE FALHA NAO PODE CONGELAR A MAQUINA") | ✅ |
| RS-MAG-05 | Interpretar os quadros de dados do analisador | — | ⛔ formato não informado; R-7, Fase 3 |
| RS-MAG-06 | Tratar a recusa do analisador a um comando | — | ⛔ as recusas são descartadas hoje |
| RS-PLT-01 | Execução sem RTOS, em laço único cooperativo | — | ✅ |
| RS-PLT-02 | Marcadores de arranque legíveis por SWD (`g_bootStep`) | — (alvo) | ✅ provado em 01/09 |
| RS-PLT-03 | Detectar travamento e reagir (watchdog) | — | ⛔ R-1, Fase 3 |
| RS-PLT-04 | O simulador compila a mesma árvore de aplicação do firmware | a própria bateria | ✅ |
| RS-PLT-05 | Proteções numéricas: VO2 perto de zero não produz RQ infinito; sinal dos valores… | — | ⛔ R-5, Fase 2 |
| RS-PLT-06 | Monitorar e gerenciar a energia do equipamento (carga, bateria, alimentação) | — | 🟡 código herdado, não adaptado; o kit não tem os chips de carga e bateria |

## 6. Requisitos sem verificação automática

13 dos 66 requisitos não têm caso na bateria: os que só se verificam no alvo, os pendentes e os de persistência que a bateria não instala.

| Requisito | Resumo | Situação |
|---|---|---|
| RS-MED-10 | Conferir o VO2 recebido contra FiO2, FeO2, FeCO2 e VE (Haldane) | ⛔ R-6, Fase 3 |
| RS-ALM-05 | Os **valores** dos limites de fábrica | ⛔ planilha nunca chegou; os sugeridos são provisórios |
| RS-ALM-11 | Limites gravados recusados na leitura voltam ao padrão e levantam alarme técnico | 🟡 implementado, sem verificação automática |
| RS-ARM-07 | Armazenamento de exames em memória não volátil no produto | ⛔ não há backend no firmware com `DEMO=0` |
| RS-ARM-08 | Exportar os exames em CSV **via USB** | ⛔ a CN2 do kit só é dispositivo e não hospeda pendrive. Pede USB host na placa do produto, ou a placa aparecer como disco no PC |
| RS-MAG-01 | UART4 a 115200 8N1 em PC10/PC11 | 🟡 compila; nunca ligada a um analisador |
| RS-MAG-05 | Interpretar os quadros de dados do analisador | ⛔ formato não informado; R-7, Fase 3 |
| RS-MAG-06 | Tratar a recusa do analisador a um comando | ⛔ as recusas são descartadas hoje |
| RS-PLT-01 | Execução sem RTOS, em laço único cooperativo | ✅ |
| RS-PLT-02 | Marcadores de arranque legíveis por SWD (`g_bootStep`) | ✅ provado em 01/09 |
| RS-PLT-03 | Detectar travamento e reagir (watchdog) | ⛔ R-1, Fase 3 |
| RS-PLT-05 | Proteções numéricas: VO2 perto de zero não produz RQ infinito; sinal dos valores… | ⛔ R-5, Fase 2 |
| RS-PLT-06 | Monitorar e gerenciar a energia do equipamento (carga, bateria, alimentação) | 🟡 código herdado, não adaptado; o kit não tem os chips de carga e bateria |
