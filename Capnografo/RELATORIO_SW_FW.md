# Relatório de Software e Firmware
## Calorímetro Hospitalar — IHM (Metabolix M1)

| | |
|---|---|
| **Documento** | Relatório de SW e FW |
| **Projeto** | Calorímetro Hospitalar — IHM |
| **Referência** | Proposta *Orçamento Calorímetro Hospitalar (IHM)* |
| **Versão do firmware** | 1.0.0 |
| **Data** | 25/11/2026 (1ª emissão 09/08/2026; anteriores em 26/08, 27/08, 31/08, 22/09, 25/09, 06/10, 07/10, 08/10, 12/10, 13/10 e 14/10) |
| **Repositório** | `Capnografo`, branch `main` — `HM_BL/` (firmware, com `Application/` dentro — lógica e telas), `Simulador/` (verificação) |
| **Nesta emissão** | **(25/11/2026)** o firmware **medido no kit**, que desde 10/11 está ligado ao PC de desenvolvimento com depurador: nove sessões de bancada com o responsável técnico no painel, de desempenho (o quadro cheio da tela inicial foi de 200 ms a ~25 ms, e o rasgo nas trocas de tela foi corrigido), de falhas (as paradas do núcleo provocadas por SWD acendem a tela vermelha, menos a IRQ sem tratador) e de comportamento (teto de 24 h, sinalização de alarme, exame ilegível, relógio, que reprovou); três rodadas de revisão independente por agentes (16-17/11, 18/11 e 24/11); as decisões 1 a 7 do DOC-SW-15; os pacotes 1.0.14 e 1.0.15 do simulador, para médicos; o manual do usuário; e a bateria em 1542 verificações (§3.6, §6.1, §6.6-bis e §7.5). **Na emissão de 14/10:** o pacote **1.0.13** do simulador, aprovado e congelado para a apresentação no painel Advantech (tag `v1.0.13`), com a **auditoria externa** que lhe deu GO com condições; **duas revisões independentes do firmware** (23 e 24/09), feitas por agentes sem o contexto do projeto, que o classificam como **demonstrador de interface, e não instrumento de medida**, e viraram o backlog R-1 a R-9 (§7.4); e as **cinco correções da Fase 1 que não dependiam de decisão**, com a bateria em 932 verificações (966 em 25/09). Na emissão de 22/09: as telas aprovadas do designer, o Resumo diário, peso e altura, exame real e pendrive no simulador, modo quiosque e tinta branca. Em 25/09: a **documentação do ciclo de vida** (IEC 62304) em `Documentacao-SW-FW/`, a **auditoria independente** dela e as correções que a auditoria pediu neste relatório. Em 25/09 e 06/10: o **R-2, o R-3 e o R-4** da Fase 1 (contexto único de exame, histórico zerado ao gravar, relógio do exame em tempo real), e a correção do roteiro de captura. Em 07/10: o **R-8** (abortar pede confirmação), que fecha a Fase 1 no simulador. Em 08/10: os modos `--nota` e `--arrasto` do toque real, que tinham deixado de chegar ao que testam, consertados e refeitos (§4.2); e a **Fase 2** no simulador, com as proteções numéricas e o "sem dado" do CV (R-5) e os limites dos vetores do rasterizador de fontes (R-9). Em 12/10: o P-25, as curvas do exame anterior fora da tela de "Pronto". Em 13/10: o aviso do encerramento pelo teto de 24 h, e a verificação automática da persistência e da faixa de alarme em todas as telas |

---

## 1. Objeto

Este documento relata o estado dos itens de **software (SW01–SW06)** e
**firmware (FW01–FW07)** da proposta, o método de verificação empregado, os
defeitos encontrados e corrigidos, e as pendências com suas causas.

### 1.1 O que este documento NÃO cobre

Isto precisa ficar dito antes de tudo o mais, porque o cronograma nomeia o
entregável como "Relatório de testes de HW e FW":

> **A placa do calorímetro não foi fabricada**, e nenhum ensaio de hardware
> foi realizado. Quase tudo o que este relatório afirma sobre comportamento foi
> verificado em **simulador executando em PC**.
>
> **A exceção, desde 28/08/2026:** o firmware roda num **kit de
> desenvolvimento** — a tela acende, responde ao toque, a GPU desenha e a porta
> serial transporta. Isso encerrou a dúvida sobre a cadeia de vídeo. Não
> encerra nenhuma outra: **ligar não é medir**, os números exibidos são
> sintéticos, e o kit não é o produto. A fronteira exata está em §6.1.

> **Desde 10/11/2026 o kit está ligado ao PC de desenvolvimento**, com o
> depurador (ST-LINK), e o trabalho no alvo deixou de ser gravação remota: até
> 25/11 foram **nove sessões de bancada**, com o responsável técnico no painel e
> as medidas lidas por SWD sem parar o processador (§3.6 e §6.1). Isso dá
> evidência de **desempenho, de comportamento em falha e de parte da lógica no
> alvo**. Continua não dando evidência de medida: os números da tela seguem
> sintéticos (`DEMO=1`), o MAG4 não está ligado e a placa do produto não existe.

**A distinção importa, e começou em 27/08/2026.** Um kit de
desenvolvimento STM32U5G9J-DK2 passou a existir — não aqui, mas nas mãos de um
terceiro que grava e reporta. O firmware **grava até o fim**, e um defeito real
foi encontrado e corrigido por esse caminho (§3.4). Mas:

> **Até 10/11/2026 não havia teste de comportamento em hardware.** O que existia
> era um canal de gravação e observação remota, com atraso e sem instrumentação.
> Desde então há bancada com depurador; o que ela verificou está em §3.6, e cada
> afirmação diz ali se foi vista no kit ou só no simulador.

O que mudou na emissão de 31/08, e é preciso não exagerar: desde 21/08/2026 existe um
projeto de firmware para o **STM32U5G9J-DK2** — 477 KB de flash e 2.415 KB de
RAM —, e em **28/08/2026, 22h40, ele foi gravado e a placa ligou**: a tela
acendeu com a interface do aparelho, respondendo ao toque.

> **Ligar não é medir.** O que a tela mostra são dados sintéticos — não há
> sensor, não há gás, e nenhum número exibido veio de uma medição. O que a
> gravação verificou foi a **cadeia de vídeo e de toque**; o resto do
> comportamento sobre hardware continua sem verificação.

As consequências disso estão detalhadas na seção 6. Em resumo: a lógica da
aplicação está verificada por teste, a cadeia gráfica está verificada na placa,
e a cadeia de medição não está — e não pode estar até existir sensor.

---

## 2. Arquitetura

### 2.1 Organização

```
HM_BL/Application/App/         lógica da aplicação — 6.733 linhas fora de gui/ (25/11)
    alarms.c     audio.c      sensors.c     calibration.c
    examFlow.c   examStore.c  examResults.c appDefaults.c
    settingsStore.c  calStore.c  alarmStore.c  patientArchive.c
    gui/         22 arquivos .c, 14.508 linhas: as 43 telas do tour,
                 navegação, tema, ícones e energia
Simulador/                     simulador e instrumentos — 18.529 linhas (25/11)
tools/                         ferramentas de verificação
HM_BL/Application/Library/lvgl/ SOUP

HM_BL/                         projeto de firmware do STM32U5G9J-DK2
    .cproject                  build gerenciada do CubeIDE, 1 configuração
    Core/Src/board_shim.c      as dívidas anotadas do que o kit não tem
    Drivers/                   HAL do CubeU5 1.9.0 + BSP oficial do DK2
    Makefile                   conferência independente, não é mais o build
```

> ℹ️ **`Application/` vive DENTRO de `HM_BL/` desde 04/09/2026.** Antes era pasta irmã, e o projeto não abria sozinho no CubeIDE. O projeto do U5
> nasceu *dentro* do projeto do H743 e teve de sair: o Eclipse mostra projeto
> aninhado em projeto como subpasta e **não oferece importá-lo**. Quem
> "organizar" isso movendo de volta reintroduz o problema.

O crescimento de `Simulador/` é quase todo **instrumento**: o teste de navegação e
lógica passou de 286 para 966 verificações, e o roteiro de captura de 23 para 38
telas. Não é código de produto.

**Build oficial (decisão do responsável técnico, 25/09/2026).** O binário de
produção é o do **build gerenciado do STM32CubeIDE** (`HM_BL/.cproject`) para o
STM32U5G9, e a versão clínica final será compilada com `DEMO=0`. O simulador Qt
é ferramenta de verificação, e não produto. Hoje o `.cproject` tem **uma
configuração só, "Debug", com `HM_BL_DEMO=1`**: a configuração de produção ainda
não existe. O `Makefile` fica como conferência independente, e os tamanhos
citados neste relatório (500.172 B de código) saíram dele. **Que os dois builds
geram o mesmo binário não foi provado.** Em 25/11 continua assim: o `.cproject`
tem só a "Debug", e o que vai ao kit é o `.hex` do Makefile.

### 2.2 Execução: sem sistema operacional

O firmware é **bare-metal**. Não há FreeRTOS nem ThreadX; o `.ioc` não declara
middleware, o `lv_conf.h` está em `LV_OS_NONE` e o `main.c` é um laço único que
chama `lv_timer_handler()` e dorme o tempo que ele devolver.

A concorrência é **cooperativa por temporizadores do LVGL**: alarmes a 100 ms,
monitoração e espelho de gráficos, relógio e bateria a 1 s. Cada callback roda
até o fim e devolve o controle.

**Justificativa.** O equipamento tem uma tarefa dominante — desenhar a 60 fps —
e um punhado de atividades periódicas curtas. Um RTOS resolve preempção entre
tarefas que competem de fato; a única candidata é a serial do MAG4, que se
resolve com interrupção e buffer circular, com o consumo no laço principal. A
camada de sensores foi desenhada para esse formato. Sob IEC 62304 há um
argumento adicional: um RTOS entraria como SOUP a qualificar e documentar, e
esse custo não se justifica sem necessidade demonstrada.

**Risco associado, e a resposta.** Com laço único, o alarme sonoro depende de o
laço não travar. **Medido no alvo em 01/09/2026**, por SWD: o quadro em regime
custa **247 µs** e o laço gira a **163 voltas por segundo** — folga de 68× sobre
o teto de 60 quadros por segundo. ⚠️ A medida foi feita **com a tela parada**,
sem ninguém tocar, no firmware de 01/09, antes das telas de setembro; o pior
quadro visto foi de 155 ms, no arranque (§6.6-bis). **Não vale como evidência
de desempenho da versão atual.** Esta foi medida no kit a partir de 10/11
(§6.6-bis): com movimento, o pior quadro fica entre ~16 e ~65 ms, e a pior volta
do laço chega a ~126 ms ao abrir um exame. O laço não trava, mas não é leve: é
esse o atraso que um alarme pode sofrer. A mitigação correta no U5 continua sendo
**watchdog**. Se a serial do MAG4 vier a apertar o laço,
`LV_USE_OS = LV_OS_FREERTOS` é opção de primeira classe no LVGL 9 — não seria
reescrita.

### 2.3 Isolamento do hardware

Quatro pontos de contato com hardware estão atrás de interfaces trocáveis, no
mesmo padrão de tabela de funções:

| Interface | Implementação de teste | Falta para o equipamento |
|---|---|---|
| `examBackend_t` (armazenamento) | arquivo em disco | backend FatFS |
| `audioBackend_t` (som do alarme) | contadores | backend DAC + DMA |
| `sensorBackend_t` (leitura de gases) | gerador | parser do quadro do MAG4 (pela UART4; não é RS-232) |
| `alarmsSetCondition()` (falha técnica) | chamada direta | chamada pelo driver |

**Medição de acoplamento.** Dos arquivos de `HM_BL/Application/App`, apenas três
referenciam a HAL: `app.cpp` (TIM3 e RTC), `gui/power.c` (GPIO) e
`powerManager.cpp` (I²C). As telas e os módulos `alarms`, `audio`,
`sensors`, `examStore`, `examFlow` e `appDefaults` **não chamam HAL alguma** e
recompilam para Cortex-M33 sem edição.

---

## 3. Itens entregues

### 3.1 Software

"Na aplicação" é o que a bateria verifica no simulador, que compila a mesma
árvore do firmware. "No alvo" é o que existe no firmware do kit: **nenhum item
foi verificado medindo**, porque não há analisador ligado.

| Item | Na aplicação | No alvo (kit) | Arquivos |
|---|---|---|---|
| SW01 Simulador LVGL + Qt | ✅ | não se aplica | `Simulador/` |
| SW02 Cadastro de paciente | ✅ |✅ roda no kit na versão de 24/11 (`e9434ae`), usado nas bancadas de 10 a 25/11; o que veio em 25/11 não foi gravado | `gui/testFlow.c`, `gui/calPatients.c`, `patientArchive.c` |
| SW03 Calibração de sensores | ✅ tela | 🟡 a aprovação é encenada: sem resposta do analisador, a tela sempre aprova | `gui/testFlow.c` |
| SW04 Monitoramento | ✅ |✅ roda no kit na versão de 24/11 (`e9434ae`), usado nas bancadas de 10 a 25/11; o que veio em 25/11 não foi gravado | `gui/calorimeter.c`, `gui/calCharts.c`, `gui/calResults.c`, `examResults.c` |
| SW05 Configurações | ✅ |✅ roda no kit na versão de 24/11 (`e9434ae`), usado nas bancadas de 10 a 25/11; o que veio em 25/11 não foi gravado | `gui/calSettings.c`, `gui/general.c`, `gui/calCalib.c`, `predicted.c` |
| SW06 Telas de serviço | ✅ |✅ roda no kit na versão de 24/11 (`e9434ae`), usado nas bancadas de 10 a 25/11; o que veio em 25/11 não foi gravado | `gui/examList.c`, `gui/calService.c`, `gui/calLicenses.c` |

As telas atuais rodam no kit desde 10/11, regravadas a cada bancada; a última
gravação foi a do `e9434ae` (24/11). "No alvo" quer dizer **no kit de
desenvolvimento**: a placa do produto não existe.

**SW01.** O simulador passou de ferramenta de desenho a banco de ensaio.
Executa as telas em PC a 60 fps e hospeda dois dos três instrumentos de
verificação descritos na seção 4.

**SW02.** Cadastro com teclado virtual e validação: data fora do formato
`dd/mm/aaaa` não entra no modelo, e antropometria ausente é apontada com o que
se perde — predito de gasto energético e dose por quilo. **Avisa sem
bloquear**, porque peso desconhecido é comum à beira do leito e a medida de VO2
e VCO2 não depende dele.

A data tem **máscara**: a barra entra junto com o dígito que a sucede, e apagar
atravessa o separador num toque só. O teclado **desliza** de baixo e a tela
**sobe** o quanto falta para o campo em foco não ficar sob ele — o teclado ocupa
os 800 px de largura, então nenhum campo escapa dele mudando de coluna, só
mudando de altura.

Duas escolhas por exame ficam aqui, lado a lado e **ortogonais**: o **modo**
(ventilador ou espontâneo com máscara — não há canopy) e o **tipo** (pontual ou
contínuo). Uma diz por onde o paciente respira, a outra por quanto tempo se mede.
O tipo vai gravado no cabeçalho do exame e muda como o resultado abre.

**Arquivo de pacientes.** O cadastro tem "Buscar paciente": a lista é derivada
dos cabeçalhos dos exames gravados, agrupando por nome **e** data de nascimento
— só o nome juntaria duas pacientes homônimas no mesmo prontuário. Escolher
preenche identificação, nascimento e sexo. **Peso e altura vêm do exame mais
recente, com aviso de conferência e a data dele** (desde 21/09/2026, §3.5): até
ali não eram trazidos, porque mudam entre internações, e a busca os zerava.

A opção deliberada foi derivar em vez de armazenar: um cadastro de pacientes em
arquivo próprio exigiria migrar o formato do exame e manter dois arquivos em
sincronia. **A consequência é que paciente sem exame não existe** — não há
pré-cadastro.

**SW03.** A tela e a máquina de estados estão completas; a progressão dos
sensores é cenografia temporizada enquanto não há MAG4. Quando houver, quem
chama `calibrationSetStatus()` é o driver e o temporizador sai.

> **Atualização de 29/08/2026 — a primeira camada do protocolo existe.** O
> documento do MAG I chegou e virou `App/mag.c`: máquina de estado
> `OCIOSO → CALIBRANDO → PRONTO → EM_EXAME`, com os comandos `0xE2` (autocal),
> `0xEA` (inicia) e `0xED` (encerra), cada um terminado em CR. A espera de 40 s
> da autocalibração é **regra**, não recomendação: iniciar exame é recusado
> antes disso, porque começar com o analisador aquecendo produz número que
> parece medida. Testado byte a byte no simulador.
>
> A tela de calibração já manda o AUTOCAL, e o "Calibrar de novo" (novo em
> 29/08, pedido no primeiro teste de uso) o remanda.
>
> 🔴 **Pendência que precisa de resposta:** o documento diz `0xE2`/`0xEA`/`0xED`,
> mas por mensagem veio `0xC1`/`0xCB`/`0xCF` — que caem na faixa de *estado*, não
> na de comando. **Resolvido em 31/08/2026:** valem `0xC1`/`0xCB`/`0xCF`, os
> que estão no código (`mag.h:57-59`; §3.2, FW08). Ver `ESPEC_INTERFACE_MAG4.md`.
>
> O que o protocolo **não** resolve é o assunto original daquele documento: se
> os dados vêm calculados ou crus.

**A calibração vence.** Desde 19/08 a condição é derivada — o aparelho compara o
relógio com a data da última calibração e levanta o alarme técnico sozinho. Não
dispara para "nunca calibrado", que é outra frase, nem sem relógio válido.

> A **validade** está em 24 h e é **número provisório**: não saiu de
> especificação de sensor nenhuma. O definitivo é a deriva declarada dos
> analisadores do MAG4, e a pergunta está na `ESPEC_INTERFACE_MAG4.md`, com o
> fornecedor.

**SW04.** Dois modos (ventilador e espontâneo), duas tendências com eixos
independentes, oito células de valor, arcos de variabilidade com critério de
estado estacionário (coeficiente de variação < 10 % em 5 min) e barra de
composição de substratos por RQ não-proteico.

**Quatro telas de gráfico ampliado**, empilhadas em coluna — troca-se de
grandeza arrastando **na vertical**, porque a horizontal passou a andar no tempo
(ver abaixo). Marcador por ponto:

| Gráfico | Observação |
|---|---|
| VO2 / VCO2 | eixo comum, mL/min |
| RQ / EE | dois eixos, RQ à esquerda e kcal/dia à direita |
| FiO2 com a linha dos 60 % | a linha é uma segunda série presa em 60, escalada e recortada pelo próprio gráfico |
| Energia acumulada (kcal do exame) | eixo cresce em degraus e nunca desce |

A linha dos 60 % **não é limite de alarme**: é a fronteira acima da qual a
calorimetria indireta perde confiabilidade, porque a transformação de Haldane
amplifica o erro quando a fração de O2 é alta. Aparece no gráfico porque é uma
decisão sobre a validade da medida, não sobre o paciente.

A energia acumulada só corre com exame em gravação e zera a cada exame novo. A
série **decima** em vez de rolar: acumulado só faz sentido cobrindo o exame
inteiro, e uma janela deslizante deixaria o começo fora da tela. Enchendo os 60
pontos, mantém um ponto sim outro não e dobra o passo — o que a faz cobrir quatro
dias sozinha, com ~2,8 h por ponto.

**Marcador de evento e trechos inválidos aparecem na curva.** O marcador vira uma
barra **verde** — e não amarela, que a IEC 60601-1-8 reserva para alarme de
prioridade média; ele pode levar uma **nota de texto**, que sai no CSV. Trechos
que não entram na média ganham uma **faixa cinza neutra** atrás da curva: é a
única coisa na tela que distingue "o metabolismo caiu" de "o ar parou de passar",
já que as duas desenham o mesmo vale.

**Janela das tendências: cinco níveis** — 10 min, 1 h, 6 h, 24 h e o exame
inteiro, num botão que cicla e diz onde está. O nível de 10 min são 60 pontos no
passo do intervalo de amostra do exame (10, 30 ou 60 s, o mesmo com que o exame
é gravado), de modo que a curva na tela e as linhas do CSV se referem ao mesmo
instante — e nesse nível
cada ponto é o **instante**, não uma média.

Afastando, cada ponto passa a ser a **média de um grupo**, e média e não
amostragem: pegar uma amostra a cada N esconderia justamente o que se quer ver ao
afastar a lente — numa janela de quatro dias cada ponto vale ~576 amostras, e uma
desconexão de vinte minutos caberia inteira entre duas amostras escolhidas.
Amostras inválidas não entram na média do grupo, mas o grupo continua marcado.

**Arrastar na horizontal anda no tempo**, lendo o histórico do arquivo do exame —
o buffer da tela guarda 60 pontos e não volta. Vale durante a gravação e também
para exame já encerrado, pelo botão "Tendências" da tela de resultado. Os
marcadores de evento aparecem no passado sem custo adicional: o sinalizador está
gravado em cada amostra.

**SW05.** Intervalo de amostragem, intervalo de média, brilho e volume, e três
destinos: data/hora/idioma, fatores de calibração e serviço. **O volume de
alarme não desce a zero**, por decisão de projeto: a IEC 60601-1-8 regula os
estados de áudio desligado, e o projeto optou por não oferecê-los na
configuração. Silenciar temporariamente é função do botão de alarme, com
retorno automático.

**Equação de predito selecionável.** Seis equações — Harris-Benedict (revisão
de Roza & Shizgal), ESPEN, Mifflin-St Jeor, Owen, Schofield e FAO/WHO/UNU —
seguindo a lista do equipamento de referência. Até 10/08/2026 Harris-Benedict
estava fixa no código, o que é uma decisão clínica embutida no firmware: a
equação apropriada muda com a população, e em terapia intensiva a regra ESPEN
de 25 kcal/kg/dia é de uso corrente.

Cada equação exige um conjunto diferente de dados do paciente, e o equipamento
informa quais faltam em vez de apenas omitir o valor.

**Os coeficientes carecem de conferência clínica.** O manual do equipamento de
referência cita as publicações mas não reproduz os coeficientes; os adotados
vieram das equações publicadas de cada autor e **não foram conferidos contra os
artigos originais por profissional da área**. São da mesma natureza dos
limiares de alarme: o mecanismo está pronto, os números aguardam confirmação.
Um coeficiente incorreto aqui não produz falha visível — produz um alvo
nutricional errado.

**Avisos de licença.** O equipamento apresenta, na tela de serviço, os avisos de
copyright e o texto integral das permissões do software de terceiros embarcado:
LVGL (MIT), stb_truetype (domínio público ou MIT) e STM32Cube HAL/CMSIS
(BSD-3-Clause). **As licenças MIT e BSD-3-Clause exigem que esses avisos
acompanhem o software distribuído**, e firmware gravado num equipamento
constitui distribuição. O texto não é traduzido: o aviso vale na forma em que
foi concedido.

**Fatores de calibração dos analisadores.** Doze fatores com valor, faixa
aceitável e situação, mais os valores de referência do cilindro de gás,
ajustáveis na própria tela. **A tabela de fatores, as faixas e as referências
seguem o manual do COSMED Q-NRG (edição 4.2, "Calibration Results and
References values")** — é o equipamento de referência do projeto, e faixa
arbitrada não teria com que ser comparada em campo.

Três decisões dessa tela:

- **Não há botão "Calibrar".** Calibrar exige gás de referência e circuito
  pneumático; o procedimento entra com o driver do MAG4.
- **O padrão de fábrica nasce dentro da faixa**, e quem distingue "nunca
  calibrado" de "calibrado e reprovado" é a data, não os valores. Restaurar
  padrões apaga a data junto, porque restaurar não calibra.
- **Pneumotacógrafo, soprador e turbina ficaram de fora**: são calibrações de
  fluxo, e o hardware de fluxo do equipamento ainda não está definido.

**Data, hora e idioma.** A gravação do relógio passou a existir — até
10/08/2026 a rotina era um corpo vazio e o ajuste não tinha efeito algum (ver
defeitos 25 a 28). Como o exame é datado pelo relógio, um equipamento cujo
relógio não se ajusta grava exames com data errada, que depois seguem para o
prontuário.

**Resultado do exame.** Ao finalizar, o equipamento apresenta o resultado antes
da listagem. Até 10/08/2026 ia direto para a lista, e o gasto energético
apresentado era o valor instantâneo do último segundo de medida — um episódio de
tosse no fim do exame entrava no número que orienta a prescrição.

A tela mostra a curva do exame inteiro com o intervalo de média destacado, e
abre já no trecho mais estável de cinco minutos. O operador pode mover início e
fim. O critério de estabilidade é o mesmo aplicado na monitoração — menor soma
dos coeficientes de variação de VO2 e VCO2 — e amostras marcadas como suspeitas
pesam contra a escolha automática. **Exame mais curto que a janela pedida não
recebe um trecho menor sob o nome de "cinco minutos"**: a tela informa que o
exame é curto.

São exibidos, para o intervalo escolhido: gasto energético, RQ, VO2, VCO2, os
dois coeficientes de variação, a contagem de amostras suspeitas e o percentual
do predito.

**SW06.** Lista de exames com exportação, **exclusão e paginação**, e tela de
serviço com diagnóstico do enlace em tempo real, identificação, teste do
alto-falante e restauração de fábrica com confirmação.

**A lista distingue exame contínuo de pontual desde 26/08/2026.** O tipo era
gravado no cabeçalho desde 19/08 e simplesmente não chegava à tela: um exame de
quatro dias e um de quarenta minutos apareciam com a mesma cara, e a única pista
era a duração — que saía sempre em minutos, então o de quatro dias dizia
`5760 min`. Certo, ilegível, e o operador tinha de dividir de cabeça.

A linha passou a ter **duas etiquetas**, e a razão é o nome do paciente: ele vai
a 49 caracteres e antes empurrava para fora dos 740 px tudo que vinha depois
dele, **inclusive a duração, sem reticência nenhuma**, porque o botão corta o que
passa da borda. Quem tinha nome curto via a linha inteira; quem tinha nome longo
via uma linha que parecia terminar ali. Agora o que varia (data, hora, nome) fica
à esquerda e ganha reticência, e o que é sempre curto e sempre importante (tipo,
modo, duração) fica à direita, ancorado na borda.

A duração troca de unidade conforme a escala — `45 s`, `40 min`, `3 h 20 min`,
`4 d 2 h` —, e hora ou dia exatos não imprimem o resto (`1 h`, não `1 h 0 min`).

A exclusão pede confirmação num painel que **nomeia o exame** — a lista rola, e
quem confirma pode já não estar vendo a linha que escolheu. O painel escurece a
página inteira e absorve o toque; sem isso as linhas continuavam alcançáveis nas
faixas ao lado dele, e era possível abrir a confirmação num exame, tocar noutro
por trás e apagar o errado. O identificador do exame é fixado no momento de
perguntar, e é esse que se apaga. **Exame em gravação não pode ser apagado**:
arrancaria o arquivo por baixo das escritas seguintes.

A paginação existe por consequência da exclusão. A listagem mostrava no máximo
32 exames e o armazenamento devolvia no máximo 64 a partir do mais recente: com
mais que isso guardado, os mais antigos eram invisíveis — e, havendo botão de
apagar, **memória que não havia como liberar**. O armazenamento passou a aceitar
deslocamento (`list(ids, max, skip)`) e a informar o total, e a tela mostra a
faixa corrente, `1-32 de 64`, em vez do número da página. **Só aparecem campos com valor real**: número de série
e versão de hardware entram quando a placa existir, porque campo de
identificação errado numa tela de serviço é pior que campo ausente — alguém o
transcreve para um laudo.

**Abertura.** `gui/splash.c` mostra a marca com um reflexo que a atravessa em
1,4 s, e ao mesmo tempo constrói as telas — uma por ciclo, com barra de
progresso que serve de diagnóstico: parando antes do fim, ela diz qual
inicialização travou.

O efeito **não** usa `transform_rotation` nem mistura aditiva. Rotação obriga a
renderizar numa camada intermediária, um retângulo de brilho não se limita aos
glifos, e mistura aditiva sobre fundo escuro acende o próprio fundo. O brilho é
a marca redesenhada em branco, recortada em faixas verticais cuja opacidade
segue uma envoltória móvel — onde não há glifo, não há o que acender.

### 3.2 Firmware

| Item | Na aplicação | No alvo (kit) | Arquivos |
|---|---|---|---|
| FW01 Integração das telas | ✅ | ✅ roda no kit (tela, toque, GPU), medido por SWD nas bancadas de 10 a 25/11; gravado por último o `e9434ae` (24/11) | `gui/guiNav.c` |
| FW02 Energia | 🟡 herdado | 🟡 herdado; o kit não tem os chips de carga e bateria | `powerManager.cpp` |
| FW03 Alarmes normatizados | ✅ mecanismo | 🟡 a sinalização visual por prioridade e a perda dos sensores foram conferidas no kit (bancada 9); **sem som**: não há backend de áudio no firmware, e o kit não tem buzzer. Limiares clínicos pendentes | `alarms.c`, `audio.c`, `gui/calAlarms.c` |
| FW04 Armazenamento | ✅ | 🟡 exames só em RAM (somem ao reiniciar); com `DEMO=0` nada é gravado. A memória do produto não está definida | `examStore.c` |
| FW05 Exportação CSV | ✅ | 🟡 o **"via USB"** da proposta não existe no kit: a CN2 só é dispositivo e não hospeda pendrive (§7.2) | `examStore.c` |
| FW06 Comunicação com sensores | 🟡 camada | 🟡 os comandos saem pela UART4; **nenhum dado real chega à tela**: o formato das respostas não foi informado | `sensors.c`, `mag.c`, `Core/Src/mag_uart.c` |
| FW07 Aplicação principal | ✅ | 🟡 roda no kit; o teto de 24 h foi conferido nele (K6), e o relógio do exame reprovou: adianta 0,95 % (K5, §6.1) | `examFlow.c` |

**FW01.** Troca central de página com transição de 180 ms e pilha de retorno de
seis níveis. A pilha guarda a *função de carga* e não o objeto da página, para
que reabrir a lista de exames releia o disco e reabrir a tela inicial reavalie
o estado do exame.

**FW03.** Três prioridades, com intermitência visual e padrão sonoro distintos
por nível. Alarme técnico separado do fisiológico, porque técnico invalida a
leitura. Pausa de áudio de 120 s com retorno automático, e **elevação de
prioridade rearma o áudio** — sem isso, silenciar um alarme médio calaria
também o alto que surgisse nos dois minutos seguintes. Sinalizador na barra de
status, único elemento que a navegação nunca esconde. Limites configuráveis por
variável em tela própria.

**Falha de gravação é condição técnica de alarme.** Escrita recusada durante um
exame levanta `ALARM_TECH_STORAGE_FAIL`, que a barra de status mostra em
qualquer tela, e a condição permanece até a gravação seguinte começar — limpá-la
na primeira escrita bem-sucedida apagaria o aviso de um buraco que continua no
arquivo. Prioridade **média**: a norma gradua pela consequência do atraso em
responder, e o risco aqui é sobre o dado, não sobre o paciente. **A atribuição
definitiva pertence à análise de risco.**

**FW04.** Formato binário versionado, com número mágico, versão de formato e
travas de layout em tempo de compilação (cabeçalho 104 B, amostra 44 B). A trava
existe porque alterar um campo sem alterar a versão tornaria ilegíveis os exames
já gravados, sem erro visível.

Toda falha de escrita é reportada. Encerrar um exame reescreve o cabeçalho com a
contagem de amostras; falhando essa escrita, o arquivo ficaria com contagem zero
e ilegível, então o encerramento **não** é dado por concluído e a tela permite
repetir quando a causa passar.

**FW05.** CSV em pt-BR: separador `;`, vírgula decimal, CRLF e metadados antes
da tabela. Verificado ponta a ponta e conferido em editor.

Além dos dados do paciente, o arquivo traz o **intervalo de média escolhido** e
o resultado dele: REE, RQ, VO2 e VCO2 médios, os dois coeficientes de variação e
a contagem de amostras suspeitas no intervalo. Sem esse bloco, o valor que
orienta a prescrição ficaria apenas na tela — quem recebesse o arquivo teria de
recalcular a média sem saber qual trecho foi selecionado.

Exportar um exame que não está aberto na tela de resultado usa o intervalo
**daquele** exame, e não o que estiver selecionado na tela.

**FW06.** A camada de entrada está fechada por trás de um backend com três
funções (`init`, `poll`, `deinit`); o driver do MAG4 implementa essas três e
nada acima disso muda. A camada é dona única de `hmbl.sensorData`, deriva RQ e
REE num lugar só, vigia o enlace por tempo de silêncio e conta quadro perdido
por descontinuidade de sequencial. Falta o parser do quadro, que depende do
protocolo do fabricante (o enlace é a UART4, e não RS-232). **Duas decisões precisam ser tomadas antes do primeiro
ensaio com hardware** — estão em 7.3.

**FW07.** Máquina de seis estados (`IDLE`, `SETUP`, `CALIBRATING`, `READY`,
`RECORDING`, `FINISHED`), uma amostra a cada intervalo escolhido (10, 30 ou
60 s), marcador de evento, e as
marcas de estado estacionário e de amostra suspeita gravadas junto de cada
amostra.

**FW08 — a interface serial com o analisador de gases (29 a 31/08/2026).**
Item novo nesta emissão, e o primeiro que atravessa a fronteira do aparelho.

| camada | onde | o que faz |
|---|---|---|
| protocolo | `App/mag.c`, `mag.h` | máquina de quatro estados, os três comandos, a regra dos 40 s. Independente de placa: compila no firmware **e** no simulador, e é por isso que tem teste |
| transporte | `HM_BL/Core/Src/mag_uart.c` | UART4 em `PC10`/`PC11` (CN1, pinos 16 e 18), 115200 8N1 |
| observação | `usbd_cdc_if.c` + a CN2 | porta serial virtual que **espelha** o tráfego, para o fio não ficar invisível na bancada |

O transporte é registrado por ponteiro de função (`magSetTransport`), e foi essa
costura que permitiu trocar USB por serial em 31/08 sem tocar no protocolo.

Três comandos, dois bytes cada, terminados em CR: **`0xC1`** inicia calibração,
**`0xCB`** inicia exame, **`0xCF`** encerra. Emitidos, respectivamente, ao abrir
a tela de calibração (e no botão *Calibrar de novo*), ao iniciar o exame, e ao
finalizar **ou abortar** — abortar sem avisar deixaria o analisador em exame
indefinidamente.

**A recepção captura sem interpretar, de propósito.** O analisador manda dados,
mas o formato ainda não foi informado, e o documento do protocolo já se mostrou
errado nos comandos. Escrever interpretador sobre ele seria construir sobre
areia. Então uma interrupção recolhe cada byte num anel de 1024 — por
interrupção e não por sondagem, porque a 115200 chega um byte a cada 87 µs
enquanto o laço gráfico passa dezenas de milissegundos entre voltas — e três
contadores (`recebidos`, `perdidos`, `erros`) ficam legíveis por SWD. Quando o
formato chegar, ele vira **medida** e não leitura de documento.

> **Não foi ligado a um analisador.** Compila, o byte correto sai (conferido no
> código gerado) e a interrupção está na tabela de vetores (entrada 80). A porta
> virtual da CN2 **foi** provada em silício; a UART do CN1 não.

---

### 3.3 Trabalho executado após a 1ª emissão (10/08 a 18/08/2026)

Esta seção existe para que **nenhum serviço prestado se perca entre emissões**.
Cada linha diz o que foi feito, contra que item da proposta, e onde conferir.

Nada aqui **acrescenta escopo**: são os mesmos SW01–SW06 e FW01–FW07, levados de
"a tela existe e o caso passa" a "o operador usa e o dado sobrevive".

| Data | O que foi feito | Item | Como se confere |
|---|---|---|---|
| 10-11/08 | Migração LVGL 9.2.2 → **9.5.0**, com o *backend* NemaGFX/NeoChrom | SW01 | captura comparada pixel a pixel |
| 11/08 | **`time(NULL)` devolve −1 no firmware** — diagnosticado e confirmado | FW04 | seção 6-quater do ESTADO |
| 11/08 | `civilTime.c`: aritmética de calendário pura, sem `mktime`/`TZ` | FW04 | 47.482 dias contra oráculo do host |
| 14/08 | **Cobertura de idioma fechada** — ~30 textos fora da tabela | SW02-SW06 | `HM_BL_LANG` × captura, 3 idiomas |
| 14/08 | `HM_BL_LANG`: escolher o idioma pela linha de comando | — | ferramenta de verificação |
| 14/08 | Percurso completo **por toque real**, CSV conferido campo a campo | FW07 | registro de 14/08 no ESTADO |
| 14/08 | Intervalo de amostra passa a valer de ponta a ponta (10/30/60 s) | FW04 | congelado no início da gravação |
| 14/08 | **Persistência dos ajustes de conforto** (`settingsStore.c`) | SW05 | fechar e reabrir; bloco corrompido recusado |
| 14/08 | **Persistência da calibração** (`calStore.c`) | SW03 | idem, e aviso na tela de Serviço |
| 14/08 | **Persistência dos limites de alarme** (`alarmStore.c`) | FW03 | idem, e alarme técnico na recusa |
| 14/08 | Alarme fisiológico só é avaliado **com paciente** | FW03 | evita alarme permanente em repouso |
| 14/08 | `time(NULL)` **removido do projeto**; epoch passa pelo RTC | FW04 | 5 escritas e 5 leituras convertidas |
| 14/08 | Cartão da tela inicial deixa de afirmar aptidão não conferida | SW06 | graduado por prioridade de alarme |
| 14/08 | Dois bytes NUL crus no simulador (busca falhava calada) | — | ferramenta |
| **15/08** | **"Intervalo de média" (1/5/10 min) passa a valer** — era ignorado e a média é o número que vira prescrição | FW07 | rótulo e janela seguem o ajuste |
| **15/08** | **"Formato de hora" (12/24 h) passa a valer** nos quatro relógios; a tela de ajustes deixa de abrir discordando do modelo | SW05 | barra, lista, serviço e calibração |
| **16/08** | **Alvo mínimo de toque cobrado nas 25 telas**, e não mais convencionado | SW06 | varredura geométrica de área de toque |
| **16/08** | Especificação de interface do MAG4, para voltar preenchida | FW06 | `ESPEC_INTERFACE_MAG4.md` |
| **17/08** | Paciente escolhido no arquivo passa a chegar ao cadastro | SW02 | caso que confere o **widget**, não o modelo |
| **17/08** | Nome da aplicação fixado: exames e CSV numa pasta só | SW04 | exe renomeado continua gravando no mesmo lugar |
| **17/08** | **Acentuação dos três idiomas** — 180 frases, coluna a coluna | SW02-SW06 | inglês idêntico ao HEAD, literal a literal |
| **18/08** | **Marcador de evento vira barra no gráfico** (verde, IEC 60601-1-8) | SW06 | 2 capturas novas, 6 gráficos |
| **18/08** | **Nota de texto por marcador**, e lista de eventos no CSV | FW05 | bloco `EVENTOS MARCADOS` + coluna `Nota` |
| **18/08** | **Barra automática na data de nascimento** (dd/mm/aaaa) | SW02 | dígito a dígito, e apagar anda para trás |
| **18/08** | **A tela sobe para o teclado não cobrir o campo** focado | SW02 | geometria conferida após o foco |
| **18/08** | Barra do marcador passa a respeitar o eixo de **cada** gráfico | SW04 | captura `29-marcador-na-energia` |
| **18/08** | Bordas da janela escolhida no resultado viram **linha visível** | SW04 | saltam um passo do gráfico por toque |
| **18/08** | **Teclado passa a deslizar** de baixo, com a rolagem no mesmo tempo | SW02 | 6 casos medem o estado intermediário |
| **18/08** | **Formato de exame versão 2**: sobrevive a dias e à queda de energia | FW05 | contagem deduzida do tamanho; v1 ainda lê |
| **18/08** | **Arrastar o gráfico para ver o passado**, lendo do arquivo | SW04 | casos comparam o desenho com o arquivo |
| **18/08** | Tendências acessíveis também para exame **já encerrado** | SW04 | botão "Tendências" no resultado |
| **18/08** | **Calibração passa a vencer**: condição derivada do relógio | FW03 | 6 casos, incluindo os dois estados que não podem disparar |
| **18/08** | Relógio do exame conta **horas e dias** | SW04 | casos nas fronteiras de faixa |
| **19/08** | **Períodos inválidos saem da média**, com motivo declarado | FW04 | caso compara a média com e sem o trecho |
| **19/08** | **Janela de dias**: cinco níveis até o exame inteiro, por agregação | SW04 | captura `32-exame-inteiro` |
| **19/08** | **Tipo de exame selecionável** (pontual/contínuo), gravado no exame | SW02 | muda a abertura do resultado e sai no CSV |
| **19/08** | Texto do modo espontâneo deixa de citar **canopy** | SW02 | três idiomas |
| **19/08** | **Passo do `+`/`-` escalado pelo exame**, e mostrado no rótulo | SW04 | caso mede o passo longe do encosto |
| **19/08** | **Simulador em 1080p** para tela grande, sem tocar no desenho | SW01 | capturas seguem em 800×480 |

#### As três frentes de persistência, em uma frase cada

Antes de 14/08 **nada sobrevivia ao reinício**. Hoje três blocos versionados com
CRC sobrevivem, cada um com recusa própria — e a diferença entre eles não é
estética:

| | Conforto | Calibração | Limites de alarme |
|---|---|---|---|
| Bloco recusado | fábrica, em silêncio | fábrica + aviso na tela de Serviço | fábrica + **alarme técnico** |
| Quem precisa saber | ninguém | o técnico | quem está no leito |

### 3.4 Trabalho executado entre a 2ª e esta emissão (19 a 26/08/2026)

| Data | O que foi feito | Item | Como se confere |
|---|---|---|---|
| 21/08 | **Pico de 138 ms no desenho: diagnosticado e descartado** — 94% era o caminho de vídeo do próprio simulador, que não existe no alvo | SW01 | `HM_BL_PERF`, medição antes e depois |
| 21/08 | **Licença da fonte Ubuntu (UFL 1.0) na tela de Licenças**, texto oficial verbatim | SW06 | `tools/ufl-verbatim.py` compara com o arquivo da Canonical |
| 21/08 | Alarme deixa de escrever por cima do nome do paciente na barra de status | FW03 | reportado por foto; caso geométrico em pixels |
| 21/08 | **Gráfico de tendência vazio** em 1 h/6 h/24 h/tudo — **duas causas independentes** | SW04 | caso que reproduz cada uma separadamente |
| 21/08 | **Projeto de firmware do STM32U5G9J-DK2**: compila e linka | — (viabiliza HW06) | hoje: importar `HM_BL` no CubeIDE e *Build*; ver 6.4 |
| 21/08 | **Chrom-ART (DMA2D) ligado** para o U5 | — | 1.862 bytes de código presentes no binário |
| 26/08 | Botão *Build* do STM32CubeIDE compila o projeto do U5 | — | 0 erros, 0 avisos, 9,4 s |
| 26/08 | **Lista de exames distingue contínuo de pontual**, e a duração troca de unidade | SW06 | 7 casos novos, os 7 vistos falhando sob mutação |
| 26/08 | **NeoChrom VG (GPU2D) ligado** no firmware do U5 | — (viabiliza HW06) | binário: 96 símbolos `nema_`, `GPU2D_IRQHandler` real |
| 26/08 | Aviso de licença da **NemaGFX / Think Silicon** na tela de Licenças | SW06 | 2 casos novos |
| 26/08 | **Firmware de demonstração** para o U5: sensores sintéticos e persistência em RAM | — | sem ele a primeira gravação mostraria interface vazia |
| 26/08 | Erratas de silício (**ES0595 rev 4**) conferidas item a item; **duas contornadas** | FW04 | contorno do RTC exigido pela própria errata |
| 26/08 | **Revisão independente** por outro modelo: 6 achados, o primeiro **fatal** | — | ver abaixo |
| 27/08 | **Primeira gravação num kit real.** Grava até o fim; a tela ficava apagada | — | reportado por terceiro com o hardware |
| 27/08 | **Defeito encontrado: o `beep()` desligava o retroiluminador** — TIM3 é o buzzer no produto e o PWM da luz no kit | FW03 | corrigido; guarda por placa, não por MCU |
| 27/08 | Manual da placa (**UM3223**) lido: `PD0`/`PD1` eram pinos do LCD tratados como livres | — | corrigido |

> A linha do gráfico vazio merece nota: **eu corrigi uma causa e declarei
> encerrado**. Foi o operador, com uma segunda leva de fotos, quem mostrou que
> havia outra. Está registrado no ESTADO como armadilha — *concluir do sintoma
> para a causa e parar no primeiro achado*.

#### O que continua **não** verificado

Nada nesta seção foi executado em hardware. Vale o que a seção 1.1 já diz. O
projeto do U5 **já roda na placa desde 28/08**, mas isso não alcança esta seção:
o que a gravação verificou foi vídeo e toque, não a lógica discutida aqui.

### 3.5 Trabalho executado entre a 4ª e esta emissão (01 a 24/09/2026)

O período teve dois eixos: o **simulador virou instrumento de apresentação**
(pacotes 1.0.3 a 1.0.11, para um painel de toque Advantech) e a **interface foi
alinhada aos desenhos aprovados** do designer. Datas e números de cada linha
estão no `ESTADO_DO_PROJETO.md`.

| Data | O que foi feito | Item | Como se confere |
|---|---|---|---|
| 09-10/09 | **Três temas de cor** (Ardósia, Claro, Alto contraste), com a paleta numa tabela única e cor fora da grade do RGB565 barrada | SW05 | bateria varre todo tema e toda cor |
| 10/09 | **Um toque basta** na tela de toque do Windows: o primeiro toque se perdia | SW01 | toque real do Windows (`InjectTouchInput`): 0 de 6 → 6 de 6 |
| 12/09 | **Saída da tela cheia sem teclado**: segurar 3 s sobre a bateria e soltar | SW01 | modo `--saida`, 12 checagens |
| 14/09 | Clique de mouse que o Windows fabrica a cada toque, **descartado** | SW01 | contagem no log: 7 cliques aceitos, 30 descartados |
| 15-16/09 | **Contraste de texto sobre cor sólida** nos três temas: papéis de "tinta sobre preenchimento"; os sítios apontados pela auditoria (A-03, A-04) corrigidos, o pior a 3,72:1 | SW05 | contraste medido com a cor **como o painel RGB565 mostra**; `tinta-sobre-preenchimento.py` |
| 15/09 | **Tela inicial nova** (desenho 1b): destinos à esquerda, estado do aparelho à direita | FW01 | captura |
| 16/09 | O simulador reproduz **um exame real gravado** (106 amostras), em loop, no lugar do gerador sintético | SW01 | três achados registrados sobre regras clínicas (estado estacionário, substratos, eixos) |
| 16-17/09 | **Exames do pendrive** no simulador: qualquer armazenamento USB, escolha pelo toque | SW01 | modo `--usb`, 6 checagens |
| 17/09 | Arrastar o gráfico no tempo vale na **área inteira** do gráfico, e não só no retângulo da curva | SW04 | modo `--arrasto`: dedo 74,6%, mouse 74,5% |
| 17/09 | **Monitoração no desenho do designer**: gráficos à esquerda, números à direita; o rodapé saiu e os botões de sair e de informações foram para a barra de status, **com registro de dono por página** | SW04, FW01 | coluna da direita a **4 px** do desenho (`fidelidade-desenho.py`); `--barra` |
| 21/09 | **Vista larga, diálogo de apagar, Resumo diário e nota do evento** no desenho do designer | SW04, SW06 | caixas e botões entre **0 e 3 px** do desenho |
| 21/09 | **Resumo diário**: o exame em curso acumulado **por dia de calendário** — média do REE das amostras válidas, marcadores, fração estável (`examDaily.c`) | SW04 | 18 casos, com data e fuso forçados |
| 21/09 | **Curva de RQ em cor própria** (violeta): usava a mesma cor do VO2 e ficava a ΔE 2,6 do verde de normalidade | SW04 | contraste WCAG e separação simulada em protanopia, deuteranopia e tritanopia (`cor-de-curva.py`); 9 casos |
| 21/09 | **Peso e altura persistem**: a busca de paciente os zerava de propósito; agora vêm do exame mais recente, com aviso de conferência e data | SW02 | reproduzido antes da correção; 11 casos; 3 controles negativos |
| 21/09 | **Pacote 1.0.11 com modo quiosque**: três `.bat` que fazem o painel abrir o simulador a cada boot | SW01 | cópia extraída pelo Explorer: bateria 877/0 e `auditoria-quiosque.ps1` 24/24 |
| 22/09 | **Tinta branca no cartão de REE e na faixa âmbar**, pedido do designer: preenchimentos mais escuros (papéis `ACCENT_DEEP`, `WARN_DEEP`, `ON_DEEP`), porque branco sobre as cores anteriores dava 2,89 e 2,47:1. Entrou no pacote **1.0.12** | SW05 | 4,71:1 medido na paleta e **nos objetos da tela**; 3 controles negativos. Preço registrado: em deuteranopia a faixa fica a ΔE 2,3 do vermelho de alarme |
| 22/09 | **Pacote 1.0.12**: a tinta branca, e o passo a passo de instalação no painel dentro do ZIP | SW01 | cópia extraída pelo Explorer: bateria 888/0, toque real em todos os modos, `auditoria-quiosque.ps1` 24/24 |
| 22/09 | **Revisão clínica da interface**: tela inicial com a leitura do ar quando não há exame (CO2 0,03, fluxo 0,5); calibração de 1 s por sensor **só no simulador**; escala em 12 px e linha do paciente menor; RQ/EE acima de VO2/VCO2; EE em cor própria (vermelho, como no desenho); exame de 19–20/09 como dado. Duas regras do aparelho corrigidas no caminho: "sinal implausível" e o histórico da monitoração passaram a valer só com exame | SW04, SW05 | 22 casos novos; 5 controles negativos, um por build; toque real padrão, `--barra`, `--arrasto`. Aprovada pelo Thiago; entrou no pacote **1.0.13** |
| 22/09 | **Pacote 1.0.13**: a revisão aprovada, o simulador em modo Espontâneo e o paciente de demonstração com predito válido (masculino, 42 anos, 170 cm, 80 kg) | SW01 | cópia extraída pelo Explorer, sem Qt no PATH: bateria 913/0; toque real em todos os modos (1 checagem intermitente no `--saida`, 12/12 em duas repetições); `auditoria-quiosque.ps1` 24/24. **Aprovado e congelado** para a apresentação na Advantech; tag git `v1.0.13` |
| 22/09 | **Auditoria externa independente da 1.0.13** (agente sem o contexto da sessão, revisão adversária `fbed90d..1807cff`): **GO com condições**, nenhum bloqueador. Alto risco: alarme de FR baixa se os limites sugeridos forem carregados (o exame de demonstração não tem FR). Oito achados médios foram para o backlog | SW01, SW05 | ele refez, por conta própria, a bateria (913/0 sem Qt no PATH), o build do firmware (0 erros, nenhum warning novo, calibração de 40.002 ms no ELF) e o cálculo de cores |
| 23/09 | **Revisão independente do firmware** (agente sem contexto, commit `3a36955`): serve na bancada **só como demonstrador de interface**. Cinco achados críticos: nenhum dado real do analisador chega à tela; sem watchdog; "exame ativo" decidido em 12 lugares; histórico que não zera entre exames; relógio do exame preso ao timer da tela. Viraram o backlog R-1 a R-9, em três fases (§7.4) | FW | ele compilou uma cópia e conferiu o ELF com `nm` e `objdump`; os pontos principais foram conferidos à parte no código |
| 24/09 | **Segunda revisão independente, só da Fase 1** (R-2, R-3, R-4, R-8), medida no simulador com uma sonda que percorre o fluxo real: confirma a primeira nos pontos centrais, refuta um achado (a falta de alarme fisiológico na preparação e na calibração é decisão escrita no código) e acha três defeitos novos, um de gravidade alta | FW | a sonda e os registros das rodadas estão guardados; cinco decisões ficaram com o responsável técnico |
| 24/09 | **Fase 1 do firmware, os cinco itens sem decisão** (segunda revisão independente): o painel Info deixa de mostrar o resumo de outro exame; o cronômetro passa a ser o tempo do exame; entrar na tela deixa de andar o exame; energia acumulada em double; no simulador, as teclas do tour não mexem em exame gravando | SW01, FW | bateria 932/0, com os 913 anteriores conferidos pelo nome; uma sabotagem por build derruba só os casos do próprio item; firmware compila com 500.172 B e nenhum warning novo |
| 25/09 | **Documentação do ciclo de vida (IEC 62304) e a auditoria dela.** A auditoria independente achou requisitos dados como verificados sem caso que os verificasse, bibliotecas LGPL fora da lista de SOUP e afirmações velhas neste relatório; tudo corrigido no mesmo dia, e 34 casos novos cobrem o estado estacionário, os melhores 5 min, as prioridades de alarme, a trava dos limites, os campos por modo e as transições do exame | SW04, FW03, FW07 | bateria 966/0 com os 932 anteriores conferidos pelo nome; oito sabotagens, uma por build, cada uma derrubando só os casos do próprio requisito |
| 25/09 | **Fase 1: R-2 e R-3**, com as decisões D-1 a D-3 do responsável técnico. Um contexto único de exame; sem alarme fisiológico depois de finalizar; FR não julgada no modo Espontâneo; a história da monitoração (janela de 5 min, curvas, marcas) zera ao começar a gravar. Dois casos antigos dependiam da história que vazava e tiveram a preparação corrigida | FW03, FW07 | bateria 988/0 com os anteriores conferidos pelo nome; cinco sabotagens, uma por build; firmware 500.356 B de código |
| 06/10 | **Fase 1: R-4**, com a decisão D-4. O relógio do exame saiu do timer da tela e passou ao laço principal (`examTimerTick`), com o tempo real; depois de um atraso grava-se uma amostra só; teto de 24 h por sessão, com o exame finalizado e salvo ao chegar nele | FW07 | bateria 1014/0 com os anteriores conferidos pelo nome; cinco sabotagens, uma por build; firmware 500.540 B de código. **No alvo falta medir** |
| 06/10 | **Roteiro de captura corrigido.** Desde o R-2 as telas com exame eram fotografadas com o ar no lugar do paciente (curvas em zero); desde o R-3, três saíam com o gráfico vazio; e duas traziam "Falha ao gravar" na faixa pelo menos desde 22/09. A captura seguia dando 38/38. A bateria passou a percorrer o roteiro e recusar essas telas, e a captura grava o estado de cada foto (`estado.csv`) | SW (verificação) | 5 casos novos, cinco sabotagens; as 38 capturas refeitas e olhadas |
| 07/10 | **Fase 1: R-8**, com a decisão D-5, e a guarda do P-24. Abortar pede confirmação: o primeiro toque abre a pergunta "Deseja realmente cancelar este exame?", com "Manter Exame" e "Descartar Exame", e o exame segue gravando enquanto ela está aberta. Cadastro e calibração deixam de ser alcançáveis gravando. **Com isto a Fase 1 está fechada no simulador** | FW07, SW01 | bateria 1034/0 com os anteriores conferidos pelo nome; dez sabotagens, uma por build; captura 39/39; firmware 502.532 B de código. Com toque real do Windows a pergunta foi exercitada na noite de 07/10 (`toque-real-windows.py --abortar`: código 0, 12 checagens com o mouse e 12 com o dedo; sete sabotagens, uma por build). **No alvo falta exercitar** |
| 08/10 | **Toque real: `--nota` e `--arrasto` voltam a chegar ao que testam.** Os dois andavam pelo roteiro de captura com PageDown; a tela 14 do roteiro deixa um exame gravando, e desde 24/09 as teclas do roteiro são recusadas gravando (R8-02). Em 07/10 o `--nota` saiu inválido, e o `--arrasto` tinha um segundo defeito atrás desse. O `--nota` passou a chegar pelo fluxo real (F2 e dois cliques de mouse); o `--arrasto`, por um gancho de teste do simulador (`HM_BL_TOUR=30`), que passa pela mesma guarda das teclas e só vale no arranque. Os dois rodam com o mouse e com o dedo, cada um num simulador novo. O firmware não mudou | SW (verificação) | `--nota` e `--arrasto` com código 0 (4 e 3 checagens, iguais com o mouse e com o dedo), cinco rodadas de cada; nove sabotagens, uma por build, todas pegas; bateria 1034/0 com os nomes de 07/10 conferidos, e a guarda do R8-02 vista falhar em dois casos com ela desfeita no lugar novo |
| 08/10 | **Fase 2: R-5 e R-9.** Proteções numéricas: sem consumo medido (VO2 abaixo de 1 mL/min), RQ e REE valem zero, em vez de RQ infinito e de gasto energético sem oxigênio; o CV sem dado passa a ser "sem dado" (`--`) na monitoração, no painel de Info, no resultado e no CSV, onde saía "0 %" em verde e "estável". No rasterizador de fontes, todos os vetores estáticos ganharam limite: o que não cabe não é desenhado, em vez de escrever fora | FW07, FW (SOUP) | bateria 1065/0 com os anteriores conferidos pelo nome; vinte sabotagens, uma por build; captura 39/39; firmware 503.092 B de código. **No alvo falta ler** |
| 12/10 | **P-25: as curvas do exame anterior não aparecem em "Pronto".** A história da monitoração (os dois gráficos e a janela de 5 min) só zerava ao começar a gravar: antes disso, a tela do exame novo mostrava as curvas do paciente anterior e um trecho no piso, do ar lido no cadastro e na calibração. Passa a zerar ao começar um exame novo e ao abortar a gravação, e a preparação não a alimenta; quem volta para olhar um exame finalizado continua vendo as curvas dele | FW07, SW01 | bateria 1074/0 com os anteriores conferidos pelo nome; oito sabotagens, uma por build; captura 39/39; firmware 503.092 B de código |
| 13/10 | **Grupo 5, primeira leva.** O exame encerrado pelo teto de 24 h passa a dizer por quê, em texto e cor de aviso, na monitoração e na tela inicial (P-23); a persistência de ajustes e de limites de alarme ganhou verificação automática, que não tinha; e a faixa de alarme foi conferida nas 41 telas do roteiro | FW03, FW07, SW01 | bateria 1099/0 com os anteriores conferidos pelo nome; quinze sabotagens, uma por build; captura 41/41; firmware 503.548 B de código |
| 14/10 | **Grupo 5, segunda leva.** Os drivers antigos de SpO2 e EtCO2, inertes mas presos à UART4 do MAG, saíram do build e do repositório (P-21); e a tela de Licenças passou a citar as três bibliotecas que faltavam, duas delas LGPL | SW06 | bateria 1103/0 com os anteriores conferidos pelo nome; cinco sabotagens; nenhum símbolo dos drivers no ELF; firmware 505.428 B de código |
| 14/10 | **Grupo 5, terceira leva.** Sem RQ medido, os arcos de substrato e o RQ da monitoração mostram `--` em cor neutra, e não "GORD 100 %" nem "0,00" em âmbar (P-12); a guarda de `MemVertex` do rasterizador ganhou caso (R-9); a especificação do MAG4 foi atualizada, com quatro perguntas novas | FW03, SW01 | bateria 1111/0 com os anteriores conferidos pelo nome; sabotagens; firmware 505.668 B de código |
| 14/10 | **Grupo 5, quinta leva.** Alvo de toque nas telas modais: cada tecla dos dois teclados, em todos os modos, e os controles do painel da nota (RS-IHM-06); auditoria de temas A-07, A-09, A-10, A-11 e A-13 | SW01 | bateria 1118/0 com os anteriores conferidos pelo nome; nove sabotagens; firmware 505.684 B de código |
| 14/10 | **Verificação refeita.** Capturas em inglês, espanhol e nos temas claro e contraste, e o toque real do Windows, que não eram refeitos desde 22/09; achado e corrigido "1 exames" no singular | SW01, SW05 | bateria 1121/0; quatro sabotagens; 164 capturas olhadas; firmware 505.708 B de código |
| 14/10 | **Captura reproduzível.** Na captura do roteiro o relógio do LVGL anda em tiques fixos, e a mesma árvore dá as mesmas 41 fotos; `tools/compara-capturas.py` acusa a tela que mudou desde a rodada de referência | SW01 | três rodadas iguais; controle com o relógio virtual desligado; bateria 1121/0 |
| 16/10 | **R16-01 e R16-02.** Sem medida de agora (enlace caído ou quadro recusado do sensor), o último valor aceito deixa de passar por leitura: a monitoração mostra `--` e "Sem comunicação", a janela de 5 min recomeça, a energia não soma, as curvas ficam com buraco, e a amostra sai suspeita, fora dos melhores 5 min | FW06, SW04 | bateria 1141/0 com os anteriores conferidos pelo nome; 14 sabotagens; firmware 506.196 B de código |
| 16/10 | **R16-04, R16-06, R16-08, R16-10 e R16-12.** O CSV do exame contínuo sai igual exportado da lista ou aberto; o "% do predito" do resultado é o do paciente do exame; a exportação que falha no meio diz que falhou; o CSV traz o início e a versão; sem amostra válida, `--` e campo vazio | SW04, FW05 | bateria 1155/0 com os anteriores conferidos pelo nome; 14 sabotagens; firmware 507.052 B de código |
| 16/10 | **R16-03, com a decisão D-10.** Depois do teto de 24 h o paciente segue ligado: os alarmes fisiológicos, a plausibilidade e o "Sem comunicação" do cabeçalho continuam até começar outro exame; o encerramento pelo operador continua inibindo (D-1) | FW03, FW07 | bateria 1165/0 com os anteriores conferidos pelo nome; 6 sabotagens; firmware 507.076 B de código |
| 16/10 | **R16-13 (D-13), R16-15 e R16-07 (D-14).** A gravação de ajustes que falha vira alarme técnico baixo; o espelho dos gráficos para fora da tela; o exame que um reinício interrompeu fica marcado, avisado na tela inicial e dito "interrompido" na lista e no CSV, sem recomeçar sozinho | FW03, FW04, FW05 | bateria 1189/0 com os anteriores conferidos pelo nome; 22 sabotagens; firmware 508.396 B de código |
| 16/10 | **R16-11 (D-15), R16-09 (D-11) e R16-18 (D-12).** O relógio antes de 2026 é relógio sem hora, com alarme técnico baixo e o exame sem data; o "estável" do resultado segue a regra da monitoração (5 min e CV ≤ 10 %); "Retomar" não tira mais o exame do encerrado | FW03, FW05, FW07 | bateria 1219/0 com os anteriores conferidos pelo nome; 20 sabotagens; firmware 508.756 B de código |
| 17/10 | **R16-19 (D-16), R16-22 (D-17), R16-26 (D-18) e R16-27 (D-19).** "+N" na faixa de alarme com mais de uma condição ativa; trava de 1 s no botão de gravar contra o toque duplo; predito só de adulto e percentual absurdo como "--"; arcos de substrato na fração da energia | FW03, FW04, FW07 | bateria 1242/0 com os anteriores conferidos pelo nome; 17 sabotagens; firmware 509.460 B de código |
| 17/10 | **R16-20, R16-21, R16-23, R16-24 e R16-25.** Teto de 24 h com o armazenamento falhando tentado uma vez por segundo; cor do RQ pelo número mostrado e tempos pelo instante gravado; notas da mesma amostra juntas; gráficos com o intervalo do exame; CSV sem fórmula nem coluna partida | FW05, FW07 | bateria 1253/0 com os anteriores conferidos pelo nome; 13 sabotagens; firmware 509.916 B de código |
| 17/10 | **R16-28, R16-29, R16-30 e R16-36.** O que vem do disco conferido; arquivo vazio removido; teto de 255 no rasterizador; 31/02 recusado no cadastro; a exportação que falha devolve o exame da tela. Com isto a R16 fica com 27 dos 36 achados corrigidos, e os nove que faltam pedem a bancada ou mexem no `mag_uart.c` | FW01, FW04, FW05, SW02 | bateria 1262/0 com os anteriores conferidos pelo nome; 8 sabotagens; firmware 510.092 B de código |
| 23/10 | **Anomalias conhecidas da NemaGFX e das três bibliotecas Arduino** (DOC-SW-06 §1.3), o que faltava do DT-2 nos SOUP do binário. Três possíveis na tela da placa, para olhar na bancada; um defeito latente no driver do carregador; nenhum CVE. Nenhum código mudou | FW01, FW02 | issues e PRs lidos no GitHub; o binário da NemaGFX comparado por hash com o do LVGL; símbolos e alinhamento conferidos no ELF de 17/10; registradores e tempos nas folhas de dados da TI |
| 28/10 | **D-20: o PROT pelo nitrogênio urinário digitado.** Tocar no arco PROT abre um teclado de números; com o nitrogênio de 24 h, a proteína sai do VO2 e do VCO2 antes, e GORD, CARB e PROT somam 100 % da energia; sem ele, o PROT fica "--" e o resto não muda. O valor vai no cabeçalho do exame, que passa ao formato v3 (os exames v1 e v2 continuam abrindo), no resultado, com um quarto botão no rodapé, e no CSV. Constantes a conferir pela equipe clínica | FW04, FW05, SW04 | bateria 1310/0 com os anteriores conferidos pelo nome; 31 sabotagens; o painel pelo toque do Windows; firmware 515.708 B de código |
| 30/10 | **Auditoria de `Core` e `Application/App`**, arquivo por arquivo, sem mudança de código: 58 achados, quatro altos. O aviso de exame interrompido (D-14) não atua no arranque real, e a bateria dava por verificado; gráficos ampliados podem mostrar outro exame; não há configuração de produção. Conferência contra DS14102, UM3223, ES0595 e RM0456 (DOC-SW-14) | SW04, FW04, FW07 | leitura dos 105 arquivos; sete achados reproduzidos em cópia do simulador; bateria 1310/0 com verificação de comportamento indefinido e controle positivo |
| 10/11 | **Primeira sessão no kit: cache de glifo e símbolos do teclado.** A fonte TrueType sem cache tomava 77 % do quadro; com cache de bitmap e de métrica, o quadro cheio da tela inicial foi de 200 ms a 24,9 ms, e a troca de página de até 350 ms a 63 a 92 ms. GPU, `-O2` e esmaecimento descartados por medida. Símbolos do teclado, que saíam como retângulos pretos com a GPU, corrigidos no adaptador NemaGFX do LVGL. Ainda fora do critério de 55 quadros/s. Bateria oficial 1409 ok / 0 falhas, e 1410 sem janela depois do sétimo caso; Seis controles negativos do cache (`tools/controles/cache-glifo.py`, G1 a G6), sem janela, todos pegos pelo caso esperado; no primeiro ensaio G1 e G3 derrubavam o simulador em vez de falhar num caso, e por isso a função passou a recusar caixa diferente da pedida. Os controles antigos não foram repetidos; as âncoras de todos conferem. |
| 31/10, noite | **Auditoria: achados baixos sem decisão.** Marca e nota sobrevivem à amostra recusada; nota sem amostra não cala as seguintes; setor ruim nas notas não sai como "Exportado"; exame salvo não vira "falha ao salvar"; exame apagado sai do estado; o Info acompanha a medida; a tela inicial não mostra quadro recusado; menor de um ano sem predito; restaurar padrões pede confirmação; o enlace nasce caído no alvo. Campos mortos fora do modelo, comentários e DOC-SW-05 em dia, gerador dos ícones no repositório. 1403 ok / 0 falhas na rodada oficial; 30 controles negativos, sem janela, todos pegos pelo caso esperado: os 19 novos (B1 a B19), L4 e C5, com âncora nova, e os antigos dos caminhos alterados (P10, P11, P12, P19, P20, L3, L6, L7, L8); os demais controles antigos não foram repetidos, e as âncoras de todos conferem. |
| 31/10 | **Auditoria: prioridade 1 e achados médios sem decisão.** O aviso de exame interrompido no arranque real; gráficos sempre do exame certo, com paciente no rodapé; o painel do nitrogênio não atravessa paciente; marca e nota gravadas ao finalizar e no teto; exame sem amostras não mostra o anterior; amostra corrompida fora do gráfico e do CSV; exame que começa inteiro ou não muda nada; volta da busca com o digitado; equação do predito persistida | SW04, SW05, FW03, FW04, FW07, FW08 | casos vistos falhar antes da correção; 1371 ok / 0 falhas na plataforma normal, 0 sumiram e 61 novos (`navtest-1371-aud-medios-oficial.log`); 37 sabotagens novas pegas (23 em `auditoria-p1.py`, 14 em `auditoria-medios.py`), mais 13 antigas refeitas; firmware 516.604 B de código |

> **Nota sobre a medida de fidelidade.** "Ficou parecido com o desenho" era
> opinião. A ferramenta compara a GEOMETRIA dos blocos (onde começa a coluna,
> onde fica o botão vermelho, a faixa âmbar, a caixa do diálogo) e não pixel a
> pixel — as duas imagens mostram pacientes e curvas diferentes. Cada detector
> tem controle negativo próprio: o desenho deslocado 12 ou 20 px tem de acusar
> exatamente o deslocamento.

### 3.6 Trabalho executado entre a 11ª e esta emissão (15/10 a 25/11/2026)

As linhas de 16/10 a 10/11 já estão na tabela de §3.5, que continua aqui. O
fato que muda a leitura do período é a bancada: **desde 10/11 o kit está ligado
ao PC de desenvolvimento**, e cada linha diz se o resultado foi visto no kit ou
só no simulador. Medidas, binários e roteiros de cada sessão ficam em
`D:\arquivo-capnografo\bancada-1` a `bancada-9`.

| Data | O que foi feito | Item | Como se confere |
|---|---|---|---|
| 11/11 | **Bancada 2: medida por função no kit.** Contadores novos no firmware e três correções com a tela idêntica (`e9c1a38`): a tela parada deixou de se redesenhar (inicial parada de 12,8 para 2,0 quadros/s, pior quadro de 28,9 para 8,0 ms), e a busca dos melhores minutos caiu à metade. O perfil por função mostrou que não há defeito escondido: a troca de página é leiaute e desenho do LVGL. O responsável técnico decidiu manter o LVGL | FW01 | `tools/bancada-desempenho.py` por SWD, sem parar o processador; telas comparadas pixel a pixel; bateria 1448/0 com janela |
| 12/11 | **A invalidação percorria as páginas escondidas** (uma linha no LVGL, `blur_walk_cb`): pior volta do laço ao trocar de vista de 125,8 para 77,5 ms. **O rasgo nas trocas de tela** era o LVGL desenhando no buffer que o LTDC ainda varria: o desenho passou a esperar a troca do LTDC e o fim da GPU (`2a3e333`, `9686731`) | FW01 (SOUP) | medido no kit antes e depois; rasgo visto e depois ausente no painel pelo responsável técnico; registradores do LTDC sem FIFO underrun |
| 13/11 | **Gráficos ampliados e Licenças.** Marcadores desenhados como círculo na GPU e escondidos durante o arraste; as quatro escalas fixas desenhadas uma vez, como imagem (troca de gráficos de 31 para ~62 quadros/s na maior parte do deslize); a tela de Licenças em 9 blocos (de 6 para 19 quadros/s arrastando). Por decisão do responsável técnico, não há mais arquivos protegidos | SW04, SW06 | medido no kit; texto das Licenças comparado caractere a caractere com a constante legal; controles negativos |
| 14/11 | **O slider de brilho passou a mudar o painel** (antes só gravava o número); o caso de heap intermitente era corrida com animação, e não vazamento; marcadores na abertura dos gráficos; caso que olha a tela das Licenças | SW06 | brilho visto no kit; bateria 1462/0 |
| 16-17/11 | **Cinco auditorias por agentes.** Contas (melhor minuto com duas amostras a 60 s, amostra ilegível como descartada, RQ do gráfico pela razão das somas) e alarmes e armazenamento (falha de gravação apagada com o exame descartado, id de exame que não se repete). As fórmulas de Weir, RQ, predito e substratos foram conferidas e estão certas | FW03, FW04, FW07 | casos vistos falhar; controles J1, J2 e K1 a K3 |
| 17/11 | **Trava de direção do gesto** (o deslize vertical não tira mais o gráfico do ao vivo) e **paradas visíveis**: falta do núcleo, `Error_Handler` e assert do LVGL acendem a tela vermelha e piscam o LED, em vez de congelar com aparência normal; espera da GPU com teto de 2 s | SW04, FW01 | trava testada com o dedo no painel pelo responsável técnico; as três falhas provocadas por SWD no kit, vistas no painel e lidas nos registradores |
| 18/11 | **Bancada 5:** envio à GPU por lista e volta do contador de 24 bits (R16-05), com tela idêntica pixel a pixel. **Abertura fluida** (`0696043`). **Decisões 1 a 7 do DOC-SW-15** (`87bc6e0`): cadastro novo vazio, limites de fábrica a cada paciente, "Repetir exame" com pergunta, botão "Limites" gravando, sigla da equação no predito, quadro com `fault` não é medida, causa técnica na faixa sem medida. **Revisão por cinco agentes** (`edc4f07`), sem achado alto; ao capturar, achado que a pergunta do "Repetir" fechava sozinha no tique seguinte | FW01, FW03, FW07, SW04 | bancada 5 no kit; bateria 1498/0; controles `decisoes-rt`, `sem-medida`, `resultado-janela` e `alarmes-armazenamento` pegos. As decisões 1 a 7 não foram vistas no kit |
| 24/11 | **Pacote 1.0.15 do simulador**, para um médico (sem tag). **Quatro revisões sem bancada** (protocolo do MAG, persistência, alarmes contra a IEC 60601-1-8, rastreabilidade IEC 62304): exame de cabeçalho ilegível aparece como danificado e só se apaga; blocos de configuração gravados de forma atômica no simulador; caso de cada lado de cada limite de plausibilidade; cor da faixa e do sino por prioridade | FW03, FW04, SW04 | bateria 1531/0; controles I1 a I6, A1, P1 a P10, S1 a S6 e L7 pegos; relatórios em `D:\arquivo-capnografo\revisoes-2026-11-24` |
| 24-25/11 | **Bancada 9: as correções de 24/11 no kit.** Passaram exame ilegível, restaurar padrões, sinalização por prioridade, teto de 24 h (K6), pool do LVGL no pico (K7, ~264 de 512 KB), pisca da média (K9), perda dos sensores (K10: "Sem comunicação" em ~3 s) e enlace caído desde o arranque com `DEMO=0` (K12). **Reprovaram:** o relógio do kit adianta **0,95 %** (K5, critério 0,5 %; ~13,7 min em 24 h), e a IRQ sem tratador congela a tela com aparência normal (K8, o resíduo do P-02 que só o watchdog pega). Corrigidos em seguida: botões do Serviço fora do painel e texto do Restaurar (`e9434ae`) | FW01, FW03, FW04, FW07 | telas baixadas por SWD; `uwTick` contra o relógio do PC em 15 min; falhas provocadas por SWD; roteiro e resultados em `D:\arquivo-capnografo\bancada-9\ROTEIRO.md` |
| 25/11 | **Revisões, a parte sem decisão:** recuperação pelo tamanho só para o exame aberto (B-3), bloco de limites com variável repetida recusado (B-7), casos do disparo fisiológico no limite exato (C-B3), textos do caminho do MAG (A9) e documentos D-11 a D-17. **Manual do usuário**, do produto e do simulador; o seletor de exames do simulador diz a duração real do exame embutido | FW03, FW04, SW01 | bateria **1542/0** sem janela; controles X1 a X4, T1, T2, W1 e S1 pegos; firmware 531.716 B de código, 7 avisos, nenhum novo. O kit está com o `e9434ae`: o que veio depois não foi gravado |

#### O que continua **não** verificado nesta emissão

- **O painel Advantech real**: o modo quiosque foi testado inteiro neste PC —
  atalho da Inicializar, pasta com acento, sem Qt no PATH —, mas não no painel,
  nem com o login automático do Windows dele. A instalação da 1.0.13 foi
  entregue a terceiros com um passo a passo; o resultado não voltou a tempo
  desta emissão.
- **O `main` atual no kit:** o kit está com o `e9434ae` (24/11). Os commits
  de 25/11 compilam, mas não foram gravados.
- **O relógio do exame no alvo foi medido e reprovou** (K5, 25/11): adianta
  0,95 % em 15 min, ~13,7 min em 24 h. A correção prevista (PLL1 a partir do
  HSE) não foi feita e espera decisão (§7.5).
- **Toque real do Windows e capturas em inglês, espanhol e nos três temas:**
  não refeitos desde 14/10.
- **Bateria com janela:** a última rodada oficial com janela é a de 11/11
  (1448/0); as de 13/11 a 25/11 rodaram sem janela (offscreen).

---

## 4. Verificação

### 4.1 Instrumentos

Três, todos executáveis por linha de comando e com código de saída.

**Captura de telas** — `HM_BL_SHOTS=<dir> ./QtLvgl.exe`
Percorre as 43 telas (25/11), grava o *framebuffer* de cada uma em PNG 800×480 e
encerra. Continua em 800×480 mesmo com o simulador ampliado para 1080p: a
ampliação é de exibição, e a captura é anterior a ela — são os pixels exatos que
o LVGL desenhou. Travamento faz o processo parar antes do fim. Foi o instrumento que
validou a migração do LVGL 9.2.2 para 9.5.0 por comparação de pixels.

Grava também `heap.csv` com o uso de memória do LVGL tela a tela. Foi esse
arquivo que mostrou que o *pool* configurado estava a 88 % de ocupação com 83 %
de fragmentação, causa de um travamento intermitente que a suíte, executada uma
única vez, não distinguia de ausência de falha.

**Teste de navegação e lógica** — `HM_BL_NAVTEST=<arquivo> ./QtLvgl.exe`
**1542 verificações** em 25/11 (1531 com as revisões de 24/11, 1498 com a de 18/11, 1473 em 17/11, 1448 em 11/11, 1409 em 10/11 com o cache de glifo, 1403 em 31/10, 1310 em 28/10 com a D-20; 1262 com R16-28, R16-29, R16-30 e R16-36, 1253 com R16-20, R16-21, R16-23, R16-24 e R16-25, 1242 com R16-19, R16-22, R16-26 e R16-27, 1219 com R16-11, R16-09 e R16-18, 1189 com R16-13, R16-15 e R16-07, 1165 com R16-03, 1155 com R16-04, 06, 08, 10 e 12, 1141 com R16-01 e R16-02, 1121 com a verificação refeita de 14/10, 1118 com a quinta leva do grupo 5, 1111 com a terceira, 1103 com a segunda, 1099 com a primeira, 1074 com o P-25, 1065 com a Fase 2, 1034 com o R-8, 1014 com o R-4, 988 com o R-2 e o R-3, 966 depois da auditoria de 25/09, 932 em 24/09, 913 no pacote 1.0.13, 910 antes das decisões de 22/09, 888 no pacote 1.0.12, 877 em 21/09; eram 286 em 10/08, 362 em 17/08, 534 em 19/08, 547 em 27/08, 603 em 02/09, 619 em 04/09, 643 em 05/09 e 654 em 06/09): destinos de navegação,
pilha de retorno, máquina de estados do exame, motor de alarmes, sequência
sonora, supervisão do enlace de sensores, caminhos de falha do armazenamento,
cadência das séries de tendência, ajuste do relógio, cobertura de idioma, valores
de fábrica, aritmética de calendário, persistência da calibração, e o estado do
cartão da tela inicial. A persistência de ajustes e de limites de alarme tem
caso desde 13/10 (§3.5).

Do modo contínuo entraram: exame interrompido que continua legível, formato antigo
que continua abrindo, validade da calibração, períodos inválidos fora da média,
arrasto no tempo, níveis de afastamento e o passo do ajuste de janela. Sai com 0
se todas passarem.

Inclui **verificação geométrica de toque** em **todas as telas**, em dois eixos:
para cada elemento clicável, calcula quem receberia um toque no centro dele e
exige que seja ele próprio; e cobra o **alvo mínimo de 44 px**, que são os 8,4 mm
de dedo com luva que o projeto adotou. Existe porque disparar o evento no widget
não prova que ele é alcançável — um botão coberto por outro continua respondendo
ao evento enquanto o dedo nunca o atinge, e isso ocorreu.

**Compilação para o alvo** — `make -j8` em `HM_BL/`
Compila e liga o firmware inteiro com o `arm-none-eabi` do STM32CubeIDE, com
`-Wall -Wextra -Wno-unused-parameter` desde 14/10/2026, e o `arm-none-eabi-size`
dá código, dados e `.bss`. Existe porque o simulador usa MinGW, não vê os
cabeçalhos da HAL e já aceitou como aviso o que o compilador ARM trata como erro.
O Makefile põe cada objeto no caminho do seu fonte, então nomes de arquivo
repetidos não colidem.

> Até 01/09/2026 este papel era dos `check-arm*.sh`, que eram `-fsyntax-only`
> por arquivo e não ligavam. Saíram do repositório com o `MDCAP_FW`; a guarda de
> byte NUL deles virou o `tools/verifica-nul.sh`. A linha "Checagem ARM" da tabela
> de resultados é histórica.

**Toque real do Windows** — `tools/toque-real-windows.py <exe> [modo]`
Injeta toque pela pilha do Windows (`InjectTouchInput`), com o mouse como
controle, e confere pela tela e pelo log do próprio simulador. Modos: padrão
(ordem do toque e cliques duplicados), `--widgets`, `--saida`, `--barra`,
`--nota`, `--usb`, `--arrasto` e, desde 07/10, `--abortar` (a pergunta de
abortar do R-8). Existe porque evento montado dentro do Qt pula a
camada onde o toque real se comporta diferente — foi assim que "um toque basta"
passou em teste e falhou no painel. Desde 08/10 o `--nota`, o `--arrasto` e o
`--abortar` rodam o mesmo percurso duas vezes, com o mouse e com o dedo, cada
uma num simulador novo; o `--arrasto` parte de uma tela do roteiro de captura
que o simulador abre no arranque (`HM_BL_TOUR=30`, gancho de teste).

**Fidelidade ao desenho** — `tools/fidelidade-desenho.py`; **cor de curva** —
`tools/cor-de-curva.py`; **modo quiosque** — `tools/auditoria-quiosque.ps1`.
Cada um com controle negativo próprio, descrito no cabeçalho.

### 4.2 Resultados

Os resultados de cada emissão ficam registrados, e não sobrescritos: um número
que só existe na versão corrente não permite ver o que cresceu nem quando.

| Instrumento | 10/08/2026 | 14-17/08/2026 | 18-19/08/2026 | 21-26/08/2026 | 01-22/09/2026 | **24/09/2026** | **06/10/2026** | **07/10/2026** | **08/10/2026** | **08/10/2026, Fase 2** | **12/10/2026** | **13/10/2026** | **14/10/2026** | **16/10/2026** |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---| --- |
| Captura de telas | 23/23, código 0 | 25/25, código 0 | 35/35, código 0 | 35/35, código 0 | 38/38, código 0, do pacote 1.0.11 extraído | **38/38, código 0**, no build com as correções da Fase 1 | **38/38, código 0**, com o roteiro corrigido e as fotos olhadas (§4.3) | **39/39, código 0**, olhadas; a tela 39 é a pergunta de abortar | não refeita (o roteiro não mudou; o gancho de 08/10 fica fora da captura) | **39/39, código 0**, olhadas | **39/39, código 0**, olhadas; a tela 35 do roteiro foi corrigida (contava com as curvas da 34) | **41/41, código 0**, olhadas; duas telas novas, do aviso de 24 h | **41/41, código 0**, comparadas pixel a pixel com a rodada anterior | **41/41, código 0**, comparadas com as de 14/10: a 11, a 22, a 40 e a 41 mudaram de propósito, e seis só na data; olhadas |
| Captura em pt, en e es | — | 25/25 em cada | 35/35 em cada | 35/35 em cada, código 0 | não refeita | não refeita | não refeita | não refeita | não refeita | não refeita | não refeita | não refeita | **41/41 em cada**, olhadas; achado o "1 exames" | não refeita |
| Captura nos três temas | — | — | — | — | 37/37 em cada (21/09) | não refeita | não refeita | não refeita | não refeita | não refeita | não refeita | não refeita | **41/41 em cada**, olhadas | não refeita |
| Teste de navegação e lógica | 286/286, código 0 | 362/362, código 0 | 534/534, código 0 | 603/603, código 0 | 913/913, código 0, também da cópia extraída do pacote 1.0.13, sem Qt no PATH | **932/932, código 0**; os 913 anteriores conferidos pelo nome, e cada caso novo visto falhar com a correção desfeita. **966/966 em 25/09** | **1014/1014, código 0**; os 988 de 25/09 conferidos pelo nome, e os 26 novos vistos falhar com a regra desfeita | **1034/1034, código 0**; os 1014 de 06/10 conferidos pelo nome, e os 20 novos vistos falhar com a regra desfeita | **1034/1034, código 0**, com o gancho de teste no simulador; os 1034 nomes de 07/10 conferidos. A guarda das teclas do roteiro (R8-02) mudou de função: com ela desfeita no lugar novo, caem dois casos | **1065/1065, código 0**; os 1034 anteriores conferidos pelo nome, e os 31 novos vistos falhar com a regra desfeita | **1074/1074, código 0**; os 1065 anteriores conferidos pelo nome, e os 9 novos vistos falhar com a regra desfeita | **1099/1099, código 0**; os 1074 anteriores conferidos pelo nome; os 25 novos com quinze sabotagens, todas pegas | **1121/1121, código 0**; os anteriores conferidos pelo nome | **1262/1262, código 0**, duas vezes; os anteriores conferidos pelo nome |
| Toque alcançável | 3 botões | 25 telas | 35 telas | 35 telas, 0 inalcançável | 34 telas varridas, 0 inalcançável | **34 telas varridas, 0 inalcançável**; as telas modais ficam fora da varredura | idem, na bateria de 06/10 | 39 telas no roteiro, **35 varridas, 0 inalcançável** | idem, na bateria de 08/10 | idem, na bateria da Fase 2 | idem, na bateria de 12/10 | 41 telas no roteiro, **37 varridas, 0 inalcançável** | telas não modais varridas; nas três modais, cada tecla e o painel da nota | telas não modais varridas, como em 14/10 |
| Toque real do Windows | — | — | — | — | 7 modos, todos aprovados, na cópia extraída da 1.0.13 | não refeito | não refeito | modo novo `--abortar`, para a pergunta de abortar: **código 0**, 12 checagens com o mouse e 12 com o dedo, o mesmo resultado; sete sabotagens, uma por build, todas pegas. Dos 7 modos anteriores só o `--nota` foi rodado, e saiu **inválido** (as teclas do tour são recusadas gravando desde 24/09; o `--arrasto` usa o mesmo caminho) | `--nota` e `--arrasto` **consertados e refeitos: código 0 nos dois**, 4 checagens com o mouse e 4 com o dedo no primeiro, 3 e 3 no segundo, o mesmo resultado; cinco rodadas de cada, uma com `--escala 0.8`; nove sabotagens, uma por build, todas pegas. O `--nota` chega pelo fluxo real, e o `--arrasto` por um gancho de teste do simulador (§4.1). `--abortar` refeito: código 0, e duas das sete sabotagens repetidas e pegas. Os outros modos não foram refeitos | não refeito depois da Fase 2 | não refeito | não refeito | sete dos oito modos passaram: o padrão (mouse e toques de 10, 80 e 150 ms e duplo, 6 de 6 cada, nenhum clique de mouse duplicando toque), --widgets, --usb e --barra; --nota, --abortar e --arrasto com mouse e dedo iguais em todas as checagens. No --saida as sete checagens do gesto passaram, e as cinco da seta do mouse ficaram inconclusivas: o Windows não via mouse ligado (SM_MOUSEPRESENT = 0) e assim esconde a seta no sistema inteiro; refazer com o mouse ligado | não refeito |
| Checagem ARM | sem erros; 2 avisos | sem erros; os mesmos 2 | sem erros; os mesmos 2 | sem erros, **e também para cortex-m33** | scripts desatualizados desde 01/09 (ver 4.1) | idem | idem | idem | idem | idem | idem | idem | os scripts não existem mais (ver acima) | os scripts não existem mais |
| Compilação para o alvo | — | — | **não havia projeto** | **`HM_BL` linka**; *Build* do CubeIDE 0 erros | Makefile do U5 compila e liga: 499.988 B de código | **500.172 B de código**, `.bss` igual, nenhum warning novo | **500.540 B de código**, `.bss` 2.475.032 B, nenhum warning novo (Makefile; o build do CubeIDE não foi refeito) | **502.532 B de código**, `.bss` 2.475.072 B, nenhum warning novo (Makefile) | não refeita: `HM_BL/` não mudou | **503.092 B de código**, `.bss` 2.475.064 B, nenhum warning novo (Makefile) | **503.092 B de código**, `.bss` 2.475.064 B, nenhum warning novo (Makefile) | **503.548 B de código**, `.bss` 2.475.064 B, nenhum warning novo (Makefile) | **505.708 B de código**, `.bss` 2.474.640 B, `-Wall -Wextra`, nenhum warning novo (Makefile) | **510.092 B de código**, `.bss` 2.474.688 B, `-Wall -Wextra`, nenhum warning novo (Makefile) |

**25/11/2026**, nesta emissão:

| Instrumento | 25/11/2026 |
|---|---|
| Captura de telas | 43 telas no roteiro (a 43, o teclado do nitrogênio, entrou em 25/11); capturadas e olhadas para o manual do usuário |
| Teste de navegação e lógica | **1542/1542, código 0**, sem janela (offscreen). Cada caso novo do período visto falhar com a correção desfeita (controles negativos em `tools/controles/`) |
| Captura em pt, en e es; três temas | não refeitas desde 14/10 |
| Toque real do Windows | não refeito desde 14/10 |
| Compilação para o alvo | **531.716 B de código**, 700 B de dados, `.bss` 2.916.552 B; `DEMO=1`, `-Wall -Wextra`, build completo (`make -B`) sobre o `7c63f77`: 7 avisos, os de sempre, nenhum novo |
| Bancada no kit | nove sessões, de 10/11 a 25/11 (§3.6, §6.1, §6.6-bis) |

> A linha da compilação para o alvo é a única que muda de natureza entre
> emissões: as outras medem o simulador, e esta mede se existe binário para o
> microcontrolador. **Ela diz que compila, não que mede.** O firmware foi gravado e a tela acendeu em 28/08 (§6.4); o que nenhum ensaio mostrou é o aparelho *medindo*. O binário da build gerenciada, de 02/09, ainda não foi gravado.

O percurso completo do equipamento — cadastro → calibração → monitoração →
gravação → finalização → listagem → exportação — foi executado manualmente por
operador, com o CSV conferido em editor. Em **14/08** foi repercorrido com
**toque e teclado virtual reais**, e o CSV conferido campo a campo contra o que
foi digitado.

> **O que mudou entre as colunas** está nas seções 3.3 e 3.4, item a item.

### 4.3 Método adotado para casos de teste

**Todo caso novo é verificado desfazendo a correção que ele cobre**, e só é
aceito se falhar com código 1. O critério não é formalidade — durante esta fase,
**oito casos passaram sem exercitar o que pretendiam** e foram refeitos. As
formas em que isso ocorreu, todas reais:

| Como o caso passava sem testar | Correção |
|---|---|
| Acionava o temporizador sem deixar o tempo correr | Avançar o tempo de fato |
| Comparava valores num sinal constante | Marcar o dado com valores distinguíveis |
| Media a partir de uma fase arbitrária de um acumulador | Alinhar a fase e verificar que alinhou |
| A premissa (índice de anel em zero) valia por acaso | Forçar a premissa e verificar que forçou |
| Disparava o evento direto no widget | Verificar geometricamente quem receberia o toque |
| Dependia de exames que não criava | Criar o estado de que precisa |
| O binário era antigo porque a compilação falhara | Conferir o código de saída antes de ler o resultado |
| Lia o modelo onde o defeito estava na tela | Ler o widget: `lv_textarea_get_text()`, não a variável |
| Fabricava uma condição que um driver reescreve a cada tick | Produzir a **causa** — silenciar o sensor, carimbar calibração velha |
| Media o passo onde um limite o truncava | Medir longe do encosto, e cobrar o encosto em caso próprio |
| **Afirmava só o que já era verdade com o defeito presente** | **Afirmar a propriedade que o defeito viola — a fração da janela, não "a curva aparece"** |
| Um caso **deixou de rodar**, sem falhar, porque um caso novo mudou o estado compartilhado antes dele (24/09: a janela de 5 min chegou cheia a um caso condicional) | Comparar a **lista de nomes** com a da rodada anterior, e não só o total; casos que mexem em muito estado vão para o fim da bateria |
| A captura dava **38/38 e código 0** com curvas em zero, gráficos vazios e "Falha ao gravar" na faixa: cada tela do roteiro herdava o estado da anterior, e ninguém olhou as fotos (a mais antiga, pelo menos desde 22/09) | Cada tela monta o estado que quer mostrar; a bateria percorre o roteiro e recusa tela com o ar, com falha de gravação ou sem curva; a captura grava o estado de cada foto. **Total e código de saída dizem que o arquivo saiu, e não o que ele mostra** |

"Dependia de exames que não criava" tem uma consequência que vale registrar:
enquanto o caso dependia do ambiente, **o número total de verificações mudava
conforme a máquina** — 191 numa, 206 noutra. Um total que varia com o ambiente
não é uma medida de cobertura.

**Caso instável conta como caso reprovado.** Em 19/08 um deles falhava uma vez a
cada duas, porque fabricava uma condição que o driver dos sensores reescreve; a
correção foi conferida com **quatro rodadas seguidas**, porque uma rodada não
distingue "consertado" de "deu sorte".

**E medir vem antes de otimizar.** A leitura de exame longo foi medida antes de
qualquer mudança — 3228 ms para 3000 amostras — e de novo depois: 56 ms. Sem o
primeiro número não havia como saber se o problema valia o trabalho, nem provar
depois que ele saiu.

---

## 5. Defeitos encontrados e corrigidos

Registrados porque a distribuição deles informa mais que a contagem.

| # | Defeito | Consequência |
|---|---|---|
| 1 | Retorno de tela fixo em um único destino | "Voltar" levava à monitoração mesmo vindo da tela inicial |
| 2 | Monitoração sem saída | Entrando por "Teste finalizado", o operador ficava preso |
| 3 | Contador de calibração não reiniciava | **O segundo exame não calibrava**; "Iniciar teste" nunca liberava |
| 4 | Lista de exames sem rolagem | Exame além do sexto desaparecia sem aviso |
| 5 | Eixo do gráfico com rótulos incoerentes | Curva aparecia acima do topo rotulado |
| 6 | Grade e escala com divisores diferentes | Valor intermediário não coincidia com linha alguma |
| 7 | Limiares do capnógrafo em variáveis de calorimetria | Máximo de 120 mL/min para VO2 dispararia alarme com qualquer paciente |
| 8 | Mínimo e máximo podiam se cruzar | Alarme permanente, induzindo o operador a desligá-lo |
| 9 | Zerar contadores apagava o sequencial | Primeiro quadro após zerar nunca contava perda |
| 10 | Três eventos de rodapé sem registro | Botões sem efeito algum |
| 11 | Confirmação do marcador sobrescrita em 500 ms | Botão indistinguível de quebrado |
| 12 | Estado estacionário aceito com 2 amostras | **CSV declarava exame estável no segundo zero** |
| 13 | Cadastro aceitava data inválida e antropometria zerada | CSV gravava `11111` como nascimento e `0` como peso |
| 14 | Retorno de tela sem devolver o estado | "Continuar" caía numa guarda e desistia calado; **operador preso apertando botão morto** |
| 15 | Pool gráfico dimensionado sem medida | Travamento intermitente, um núcleo a 100 %, tela diferente a cada vez |
| 16 | Amostra recusada pela memória era descartada em silêncio | **Exame de quarenta minutos podia exportar três amostras**, descoberto só na planilha |
| 17 | Falha ao encerrar exame navegava como se tivesse salvo | Operador procurava na lista o exame que acabara de fazer |
| 18 | Falha ao iniciar gravação não avisava | Botão indistinguível de quebrado |
| 19 | Encerramento falho marcava o exame como fechado | Repetir era impossível; arquivo ficava ilegível |
| 20 | Painel de confirmação não bloqueava o que estava atrás | Era possível confirmar a exclusão de um exame e **apagar outro** |
| 21 | Série copiada sem o índice de início do anel | Gráficos ampliados desenhavam a curva **rotacionada** desde que foram criados |
| 22 | Faixa de alarme fora da tabela de tradução | Mensagem em português com a interface em inglês ou espanhol |
| 23 | Legenda de tempo divergente da cadência real | Eixo do tempo indicava 10 min sobre 30 s de dados |
| 24 | Botão novo posto sobre outro | Tela de data, hora e idioma **inalcançável** pela interface |
| 25 | Rotina de gravação do relógio vazia | **Ajustar data e hora não tinha efeito**; exames seriam datados pelo relógio não ajustado |
| 26 | Seletores de data/hora nunca posicionados no relógio | Abriam em 01/01/2024; corrigir o minuto arrastava o ano |
| 27 | Conversões de mês e ano duplicadas com as do driver | Janeiro viraria fevereiro; 2024 viraria o ano 3924 |
| 28 | `struct tm` sem inicializar antes de `mktime` | `tm_isdst` com lixo de pilha desloca a hora em uma hora, de forma intermitente |
| 29 | Reescrever opções de `roller`/`dropdown` zera a seleção | Trocar de idioma devolvia o mês para Janeiro e os dropdowns para a primeira opção |
| 30 | Resultado do exame era o valor instantâneo do fim | Episódio de tosse no último minuto entrava no número que orienta a prescrição |
| 31 | Equação de predito fixa no código | Decisão clínica embutida no firmware, sem meio de alterá-la |
| 32 | Avisos de licença ausentes | Distribuição do equipamento em desacordo com MIT e BSD-3-Clause |
| 33 | Botão sobreposto a texto explicativo | Instrução de uso ilegível, com o toque funcionando normalmente |
| 34 | Resultado do intervalo escolhido não era exportado | O valor que orienta a prescrição não saía do equipamento |

**Acrescentados após a 1ª emissão (10/08 a 18/08/2026):**

| # | Defeito | Consequência |
|---|---|---|
| 35 | `time(NULL)` devolve **−1** no firmware (sem `_gettimeofday`, link com `nosys`) | **Todo exame gravado no equipamento nasceria datado de 07/02/2106** |
| 36 | Intervalo de amostra ajustável não chegava ao gravador | 10, 30 ou 60 s eram escolhidos e o exame gravava a 10 s |
| 37 | Janela do gráfico escrita à mão como "10 min" | A 30 s a janela vira 30 min e a legenda erra por 3× |
| 38 | Nenhuma configuração sobrevivia ao reinício | Idioma, brilho, volume e intervalo voltavam ao padrão a cada boot |
| 39 | Calibração não sobrevivia ao reinício | 12 fatores, data e referências do cilindro voltavam de fábrica; a tela dizia "nunca calibrado" |
| 40 | Limites de alarme não sobreviviam ao reinício | Limiar ajustado pelo serviço clínico se perdia, **sem aviso** |
| 41 | Alarme fisiológico avaliado **sem paciente** | Limite habilitado disparava em repouso e durante a calibração, que lê ar ambiente |
| 42 | Data do desfecho da calibração recarimbada a cada redesenho | O registro dizia "calibrado agora" sobre resultado de meia hora antes |
| 43 | Cartão da tela inicial afirmava aptidão nunca conferida | "Equipamento pronto", com visto verde, logo abaixo de um alarme técnico ativo |
| 44 | "Intervalo de média" (1/5/10 min) não chegava ao resultado | Operador escolhia 10 e o aparelho calculava 5 — **na média que vira prescrição** |
| 45 | "Formato de hora" (12/24 h) não chegava a relógio nenhum | Quatro telas escreviam 24 h fixo, e a de ajustes abria discordando do modelo |
| 46 | Rótulos com o número embutido no texto traduzido | "Melhores 5 minutos" e "10 min" mentiam quando o ajuste mudava |
| 47 | ~30 textos fora da tabela de tradução | Painel de informações e avisos de cadastro em português com o aparelho em inglês |
| 48 | Rótulos cortados em espanhol | Botão da tela de serviço ilegível no idioma que ninguém revisa |
| 49 | Dois bytes **NUL crus** em literal de caractere no simulador | Compilava e passava; `grep` e `ripgrep` pulavam o arquivo **em silêncio** |
| 50 | Captura "alarme ativo" não mostrava alarme algum | A foto existia, tinha o nome certo e mostrava tela tranquila — **parece cobertura** |
| 51 | Byte NUL em `.md`, e nada verificava documentação | O documento de estado, que toda sessão lê primeiro, ficou invisível para busca |
| 52 | Sliders de brilho e volume com faixa de toque de 26 px | 5 mm contra os 8,4 mm que o próprio projeto define como mínimo — com luva, metade dos toques cai fora |
| 53 | Paciente escolhido no arquivo não chegava ao cadastro | A tela abria em branco e o "Continuar" apagava do modelo o paciente recém-selecionado |
| 54 | Pasta de dados derivada do **nome do arquivo `.exe`** | Exames, CSV e configuração iam para lugares diferentes conforme o binário; o manual entregue apontava uma pasta que **nunca existiu** na máquina de quem recebeu |
| 55 | Nota de cada evento saía no CSV com o texto do evento **seguinte** | O cursor de leitura avançava antes da impressão e sobrescrevia o texto apontado; o arquivo saía com a mesma nota repetida em dois eventos |
| 56 | Contador de marcadores **nunca era zerado** | O painel de Info soma os marcadores dos exames anteriores da sessão a partir do segundo exame |
| 57 | Painel da nota ficava aberto ao reentrar na monitoração | Metade da tela coberta por um pedido de texto e um teclado de 232 px que ninguém lembrava ter aberto |
| 58 | Peso, Altura e a data ficavam **atrás do teclado** ao serem digitados | O operador não via o que digitava nos três campos numéricos do cadastro — reportado por uso, com foto |
| 59 | Teclado do cadastro ficava aberto ao sair da tela e voltar | "Continuar", "Buscar paciente" e o seletor de sexo ficavam sob ele e **não recebiam toque**; a tela parecia travada |
| 60 | Barra do marcador no gráfico de energia usava o eixo **da tendência** | A energia acumula e decima, então a barra apontava um instante que a curva ao lado não viveu — aparecia, e por isso parecia funcionar |
| 61 | Rótulo da janela do FiO2 sobrepunha a nota dos 60 % | Duas frases cruzadas no topo do gráfico, ilegíveis nos três idiomas |
| 62 | Rótulo da janela do FiO2 era **"10 min" fixo** | Com intervalo de 30 s a janela é de 30 min e o gráfico continuaria dizendo 10 — terceira ocorrência da família "número embutido em texto" |
| 63 | Mover a janela no resultado não produzia mudança perceptível | Um toque altera ~1/30 do traço; o operador conclui que o botão está morto |
| 64 | Exame interrompido ficava **ilegível** | A contagem de amostras só ia ao disco no fechamento; faltando energia, o arquivo abria com zero amostras e todas elas dentro |
| 65 | Notas de evento ficavam em **RAM** até o fechamento | Numa internação de dias, uma queda levava junto anotações escritas 90 horas antes |
| 66 | Alarme de **calibração vencida nunca era levantado** | Existia na tabela e nos três idiomas, mas só o simulador o acionava; em uso, a deriva ao longo de dias não avisaria ninguém |
| 67 | Relógio do exame só contava minutos | Em quatro dias o cabeçalho mostraria "5760:00", sem noção de hora nem de dia |
| 68 | Amostras com sinal comprometido **entravam na média** | Eram contadas e somadas assim mesmo; uma aspiração de 20 min puxa o total de 24 h, e esse total vira prescrição |
| 69 | Com a janela afastada, as marcas vinham do **buffer ao vivo** e a curva do arquivo | Barras de evento e faixas de trecho inválido caíam sobre dado que não era aquele |
| 70 | Texto do cadastro prometia **canopy**, acessório que o produto não terá | O operador procuraria um acessório inexistente para medir respiração espontânea |
| 71 | `+`/`-` do resultado andava **uma amostra** em qualquer exame | Num exame de quatro dias, atravessá-lo pediria 34 mil toques — botão que existe e não leva a lugar nenhum |
| 72 | Exame mais curto que a janela era **esticado** para ocupar a tela | O eixo do tempo mentia: 20 min de exame ocupavam a largura toda com o rótulo dizendo "1 h" |
| 73 | Leitura do exame abria o arquivo **uma vez por amostra** | Abrir o resultado de um exame de quatro dias levaria ~37 s, e a busca da melhor janela ~18 min |
| 74 | Caso do cartão de estado era **instável** (falhava 1 em 2) | Fabricava uma condição que o driver dos sensores reescreve a cada quadro; caso instável ensina a repetir a rodada em vez de olhar |
| 75 | Tabela de formatos de data e o enum podiam **divergir** | Um quarto formato no enum seria aceito pela validação e lido fora do vetor — ponteiro de lixo entregue ao `strftime` |
| 76 | Vetores da tela de gráficos dimensionados por `64` escrito à mão | Aumentar `TREND_POINTS`, que a documentação convida a fazer, faria a tela ler além do fim do vetor |
| 77 | Deslocamento do ícone do relógio era o comprimento dele **em bytes, à mão** | Trocar o ícone por um de outra faixa Unicode escreveria por cima da sequência: glifo quebrado, sem erro de compilação |
| 78 | Buffer da linha do CSV menor que o pior caso, após duas colunas novas | Linha truncada sem o CRLF do fim desloca tudo o que vier depois na planilha, e some calada |
| 79 | Faixa de alarme **escrevia por cima** do nome do paciente na barra de status | Alarme e identificação sobrepostos: nenhum dos dois legível, justamente quando o alarme precisa ser lido |
| 80 | Rótulo do paciente sem largura fixa atravessava o relógio | Latente e independente de alarme: bastava um nome de paciente longo |
| 81 | Gráficos afastados **sem curva** quando o exame inteiro era inválido | Calibração vencida marca todas as amostras; os 10 min mostravam a curva e 1 h, 6 h, 24 h e "tudo" ficavam em branco |
| 82 | Gráficos afastados **sem curva** quando não há exame em disco | Monitorando sem gravar, o afastamento lia de um arquivo que não existe — mesmo sintoma do 81, causa independente, e a correção do 81 não o alcançava |

**A família que domina os acrescentados: ajuste que a interface oferece e o
sistema ignora.** São os defeitos 36, 44 e 45 — três dos sete ajustes de
`settings.general`. Nenhum aparece em compilação, captura ou teste de
navegação, porque a tela grava o valor corretamente; o que falta é alguém lê-lo.

Foram encontrados por **varredura deliberada** depois que o 36 mostrou o padrão,
como já tinha acontecido com a família 16-19. A varredura foi então concluída
sobre os sete ajustes: os quatro restantes têm leitores reais, e **não há um
quarto ajuste morto**.

Os defeitos 38, 39 e 40 são uma segunda família — **estado que não sobrevive ao
reinício** — e a ordem de gravidade entre eles não é óbvia: perder brilho custa
um ajuste; perder calibração o técnico só descobre na tela de serviço; perder
limite de alarme só aparece **no dia em que o alarme deixa de tocar**. Por isso
cada um recusa bloco corrompido de um jeito diferente, e só o terceiro levanta
alarme técnico.

O **49 e o 50 não são de produto, são de instrumentação** — e entram por isso:
um cegava a busca no maior fonte do simulador, o outro fazia uma captura passar
por cobertura sem cobrir nada. Ferramenta de verificação que falha calada é o
pior defeito da lista, porque some junto com a evidência de que existe.

**Distribuição.** Os defeitos 1, 2, 3, 4, 10 e 14 são de **integração** — o
componente funcionava isolado e falhava ligado ao resto. Nenhum é detectável por
compilação. Foi essa constatação que motivou construir o teste de navegação, que
hoje cobre todos.

Os defeitos 5, 6, 7, 8, 21 e 23 são de **coerência entre o que a tela mostra e o
que o sistema faz**. São os mais perigosos num equipamento médico, porque a tela
continua bonita e plausível enquanto informa errado. O 21 é o exemplo extremo: a
curva rotacionada de um sinal suave ainda parece uma curva plausível, e passou
por várias revisões visuais sem ser notada — apareceu quando um teste foi ler o
último ponto da série e não o encontrou no fim do vetor.

Os defeitos 16 a 19 formam uma família: **retorno de falha descartado**. Todos
no caminho de gravar e salvar exame, todos silenciosos, e todos com a mesma
consequência de fundo — o equipamento perdia dado de exame sem dizer nada. Foram
encontrados por varredura deliberada depois que o 14 mostrou o padrão, e não por
sintoma relatado.

**Sobre o 15**, que é de método e não de código: o pool havia sido reduzido com
base numa única execução bem-sucedida da suíte de captura. A falha era
intermitente, e uma amostra não a distingue de ausência de falha. O tamanho
atual vem de medição — a captura passou a gravar o uso de memória tela a tela — e
foi confirmado por oito execuções consecutivas.

---

**5.9 Dois defeitos de integração achados em 31/08, e nenhum apareceria em
compilação.**

*A tela dizia "calibração aprovada" antes do analisador estar pronto.* O
temporizador da tela era de 900 ms fixos — seis passos, 5,4 s — contra os 40 s
que o analisador leva. Quem apertasse *Iniciar teste* naquela janela começava
um exame **do lado do aparelho** enquanto o comando `0xCB` nunca saía, porque a
recusa da camada do MAG é descartada. Tela e analisador divergindo em silêncio,
que num aparelho de medida é o pior desfecho. A tela passou a derivar a duração
de `MAG_AUTOCAL_MS`, com arredondamento para cima, de modo que ela **termina
depois** do analisador — nunca antes.

*A data pulava de mês.* Achado pela própria suíte, e só visível nos dias 29 a
31: o ajuste lia dia, mês e ano de três seletores independentes e entregava a
`mktime()`, que **normaliza** data impossível em vez de recusar. 31 de setembro
virava 1º de outubro, e o seletor continuava mostrando 31. Como o exame é
carimbado com essa data, o efeito seria exame datado errado no arquivo do
paciente. Corrigido impedindo em vez de corrigindo depois: o seletor de dia
encolhe conforme o mês.

---

---

## 6. Limitações conhecidas

Cada limitação é seguida da razão, para que a decisão possa ser revista com
conhecimento de causa.

**6.0 A verificação automática não alcança a camada de firmware.** As 1542
verificações e as 43 capturas são executadas no simulador, que não possui
controlador de display, acelerador gráfico, memória externa, cache, unidade de
proteção de memória nem interrupções. A compilação para o U5 liga o binário,
mas não o executa. A diferença é concreta: o `assert` aborta no simulador e
trava no aparelho, a calibração dura 500 ms por passo num e 6.667 ms no outro,
e o modo inicial é Espontâneo num e Ventilador no outro. A revisão de 23/09
lista essas diferenças (§7.4).

Uma revisão de código do caminho `main → HAL → LVGL → display`, realizada em
11/08/2026, identificou defeitos **que nenhum desses instrumentos é capaz de
observar** — entre eles chamadas à biblioteca gráfica a partir de contexto de
interrupção, que podem corromper memória. Estão registrados com arquivo e linha
no documento de estado do projeto, com ordem de correção sugerida. A revisão
independente de 23/09 conferiu que hoje **não há** chamada ao LVGL a partir de
interrupção, nem `printf` em ISR.

**6.1 O alvo passou a existir, mas ensaio continua não havendo.** Não há placa
do **produto**. Desde 27/08/2026 há um kit de desenvolvimento acessível por
terceiro, e em **28/08 o firmware rodou nele**: a tela acendeu e respondeu ao
toque; em 29/08 a GPU e a porta serial virtual também.

Isso mudou a fronteira do que se sabe, e é preciso ser exato sobre quanto:

| verificado no alvo | continua sem verificação |
|---|---|
| relógio, LTDC, GPU2D, **cache de instrução**, toque | consumo, integridade da memória externa |
| que o **cache de dados e a MPU estão desligados** — lido do registrador, e coerente com o código | o ganho que ligá-los traria |
| **a base de tempo, medida**: `HAL_GetTick` a 1 kHz, erro de 0,34 % em 60 s cronometrados (01/09) | a cadeia de medição — não há sensor nem gás |
| `SystemCoreClock` = 160 MHz exatos, lido do alvo | |
| a porta serial virtual da CN2, com tráfego | a UART do CN1 — sem fio ligado até 25/11 |
| que o binário arranca e sustenta a interface | **qualquer medição**: não há sensor nem gás |

**Ligar não é medir, e o kit não é o produto.** Não há instrumentação nem
repetibilidade, os números na tela são sintéticos, e o alarme audível continua
sem alto-falante no kit. O que a gravação encerrou foi a dúvida sobre a cadeia
de vídeo; o resto da lista permanece.

**Atualização de 25/11/2026: bancada com depurador.** Desde 10/11 o kit está
ligado ao PC de desenvolvimento, e a lista acima andou:

| verificado no kit desde 10/11 | continua sem verificação |
|---|---|
| desempenho por cenário e por função, lido por SWD (§6.6-bis) | consumo |
| o rasgo de imagem: causa achada, corrigida e conferida no painel | a placa do produto: energia, som, armazenamento, USB |
| as paradas do núcleo acendem a tela vermelha (três falhas provocadas) | a IRQ sem tratador, que congela a tela com aparência normal (K8) |
| a base de tempo, em 15 min: **adianta 0,95 %** (K5), fora do critério de 0,5 % | a correção do relógio (PLL1 a partir do HSE), não feita |
| teto de 24 h, sinalização de alarme, exame ilegível, restaurar padrões, perda dos sensores | o fio do MAG4 no CN1 (bloco 3 da bancada 9) |
| o pool do LVGL no pico (~264 de 512 KB) | o pior caso da pilha |

A medida de 01/09 (0,34 % em 60 s, cronometrados à mão) era curta demais para
ver o erro do relógio. **Ligar não é medir continua valendo:** nada do que a
bancada mediu passa por sensor ou gás.

**6.2 A coordenada de toque é exercitada apenas em parte.** O teste de
navegação dispara eventos nos botões reais (`lv_obj_send_event`) em boa parte
dos casos, o que cobre o registro do callback e a decisão de para onde ir — foi
assim que os defeitos do caminho de gravar e apagar exame foram encontrados.
Desde 10/08/2026 há também verificação **geométrica**: o teste calcula quem
receberia um toque no centro de cada botão e exige que seja o próprio botão.
Isso pega botão coberto por outro — um defeito que ocorreu, deixou uma tela
inalcançável, e passou por compilação e por captura sem sinal.

**Desde 15/08/2026 ela cobre as telas** — 34 varridas em 25/09, com as modais de fora —, e não mais três botões de uma. Todo
clicável visível é cobrado. Não conta como falha perder o toque para um
descendente (container com botão dentro), estar recortado por um ancestral
(item de lista rolado para fora) nem estar sob um painel que cobre de propósito
— nesse caso varre-se a camada de cima.

**E desde 17/08/2026 o alvo mínimo é cobrado**, e não mais só convencionado: os
44 px do `TOUCH_MIN` valem para todo comando das 35 telas. Mede-se a área de
clique, que inclui a extensão declarada por `ext_click_area`, e cobra-se apenas
quem tem callback — no LVGL 9 todo objeto nasce clicável, e escala de eixo ou
linha de lista não são comandos.

Continua **fora** da automação: ordem de foco e teclado sobrepondo botão.

**6.3 Persistência: o formato existe, o meio físico não.** Desde 14/08/2026 há
três blocos versionados com CRC — ajustes de conforto (24 B), calibração (80 B)
e limites de alarme (64 B) —, cada um atrás de um `backend` de duas funções, na
mesma forma que o armazenamento de exames já usava.

**Só o simulador instala backend.** No equipamento não há nenhum, e sem ele os
três `Load()` devolvem "vazio" e o firmware fica exatamente como estava: tudo de
fábrica a cada arranque. O que a definição de hardware ainda decide é **o meio**
— e para a calibração ele tem requisito próprio: sobreviver à troca da bateria
de célula.

Os contadores de uso continuam sem persistir; não têm formato definido.

> Ao contrário de 09/08, o que falta aqui **não é software**. Trocar o backend
> é o único ponto de contato, e ele está isolado por construção.

**6.4 O projeto do alvo passou a existir, foi gravado, e a placa ligou.**
Na emissão anterior este item dizia que não havia projeto de compilação para o
STM32U5G9: faltavam a HAL, o linker, o startup e a inicialização do display.
**Isso deixou de valer em 21/08/2026.**

| | |
|---|---|
| Projeto | `HM_BL/`, autocontido (a aplicação em `Application/`) — HAL do CubeU5 1.9.0, BSP oficial do DK2 |
| Compila | **build gerenciada do STM32CubeIDE 2.2.0**, botão *Build*, 0 erros. Desde 02/09/2026 não há `make` no caminho |
| Ocupação | **477 KB** de flash (11,7% de 4 MB) e **2.415 KB** de RAM (80,3% de 3.008 KB) — medido em 02/09/2026 na configuração `Debug` |
| Aceleração | **NeoChrom VG (GPU2D) ligado** desde 26/08; ele substitui o Chrom-ART, que sai para não haver dois donos do mesmo pixel |
| Aplicação | vive em `HM_BL/Application/` — a mesma árvore que o simulador compila, sem cópia |

**Em 28/08/2026, 22h40, a placa ligou.** O binário 1 — aplicação completa, sem
GPU — foi gravado no DK2 e a tela acendeu com a interface do aparelho, tocável.
Em 29/08 o binário 3, com o NeoChrom ligado, também rodou. Esta é a primeira vez
que uma afirmação de comportamento deste relatório vem do **alvo**, e não do
simulador.

**O que isso ainda NÃO significa.** *Ligar* não é *medir*. O que a placa mostra
são dados sintéticos: não há sensor, não há gás, e nenhum número na tela veio de
uma medição. O que passou a estar verificado é a cadeia de vídeo — relógio,
LTDC, GPU2D, cache de instrução e toque —, que antes era só argumento.
Continua
sem verificação tudo o que depende de hardware que o kit não tem.

E o projeto já carrega **dívidas anotadas**, não implementações: onze símbolos de
placa vivem em `HM_BL/Core/Src/board_shim.c` porque o kit não tem o hardware
do produto. O mais importante para quem for ensaiar: **o alarme sonoro não soa no
kit** (não há *buzzer*), e num teste de alarme isso parece defeito e não é.

O `LV_MEM_SIZE` está dimensionado para o U5. Enquanto era 1 MB, o build
completo do H7 comprovadamente não ligava: com `LV_MEM_ADR = 0` o pool é um
array estático em `.bss`, e no H743 o `.bss` cai numa região de 512 KB. Em
09/08/2026 o pool caiu para 384 KB e em 10/08 subiu para 512 KB, sempre por
medida do pico real de uso; **se o
H7 volta a ligar com esse tamanho não foi verificado**, e não será, porque o H7
deixou de ser alvo de gravação. A verificação de compilação para ARM
da época (`check-arm.sh`, que não existe mais) era por arquivo e não passava
pela ligação.

**6.5 Orçamento de memória do U5G9.** Com 3.008 KB de SRAM contígua, 512 KB de
*heap* do LVGL e 1.500 KB de dois *framebuffers* RGB565 deixam cerca de 996 KB
para pilha, estáticos e internos da biblioteca.

O *heap* é dimensionado por medida, não por estimativa: a captura grava
`lv_mem_monitor()` tela a tela, e o pico atual é de 265 KB nas vinte telas. Já
foi ajustado duas vezes por esse critério. Em 256 KB a ocupação chegava a 88 %
com 83 % de fragmentação e a interface travava de forma intermitente; em 384 KB,
as quatro telas acrescentadas em 10/08 levaram a ocupação a 76 %, ainda próxima
demais daquela faixa.

**Cada tela nova consome orçamento de *heap*.** A conferência do `heap.csv`
passou a fazer parte do procedimento de acrescentar tela.

**E em 01/09/2026 o dimensionamento deixou de depender só do simulador.** O
pool vive em `.bss`, ou seja **nasce zerado**; o que não for zero foi tocado
pelo alocador. Baixando os 512 KB do alvo por SWD e medindo a densidade de
bytes não-nulos:

| região do pool | ocupação |
|---|---|
| 0 a 232 KB | **41 % a 52 % de bytes não-nulos** — uso denso e contínuo |
| 232 a 240 KB | 15,8 % — a borda |
| 240 a 504 KB | **0,0 %** — nunca tocado |
| 504 KB | 0,1 % — o bloco sentinela do TLSF |

**Marca d'água: ~240 KB de 512 KB. Sobram 272 KB, 53 % do pool.** E o número
confirma a medida de simulador: 240 KB no alvo contra os 265 KB que o
`lv_mem_monitor()` acusa nas vinte telas — coerente, porque o arranque constrói
todas elas.

> ⚠️ **A leitura ingênua daria o oposto.** "Último byte não-nulo" apontaria
> 511 KB e diria que o pool está quase cheio — porque o TLSF mantém um bloco
> sentinela no fim. É por isso que a medida é por **densidade em blocos**, e
> não pelo último byte. Quem repetir a medição precisa saber disso.

> **O que a marca d'água é, exatamente:** memória liberada continua suja, então
> o que se mede é *até onde o alocador já foi*, não o uso corrente. Para
> dimensionar pool, é justamente esse o número que interessa.

Quanto ao código, a medição por arquivo (`size-arm.sh`, cortex-m7, `-Os`) dá
123 KB de *flash* para a aplicação, 68 KB para as fontes e cerca de 322 KB para
a biblioteca gráfica — **cerca de 513 KB dos 4 MB disponíveis, 12,5 %**. Cada
tela custa de 2 a 5 KB. Não há pressão de *flash*, e três recursos declarados e
não utilizados (63 KB) permanecem no código-fonte por decisão deliberada de não
alterar o que funciona sem necessidade; estão registrados para otimização
futura.
Cabe, sem folga confortável. Se apertar na integração, a saída indicada é mover
os *framebuffers* para a memória externa da placa, não reduzir o *heap*.

**6.5-bis O modo contínuo tem três definições de produto em aberto, e elas
dimensionam a memória.** Um exame de quatro dias a 10 s ocupa **1,47 MB**; a 60 s,
0,26 MB. A flash interna do U5G9 também precisa caber firmware, LVGL, fontes e
aplicação, então **memória externa deixou de ser otimização e virou requisito**.

O que falta decidir, e é de produto e não de firmware: **retenção** (quantos
exames ficam no aparelho), **intervalo de amostragem do contínuo** — que muda a
conta por seis — e **por onde o dado sai** (pendrive, cartão, rede). A arquitetura
já absorve a escolha: `examBackend_t` é tabela de funções e a porta é um arquivo
só. Os números estão na seção 5-bis do documento de estado.

**6.5-ter Alarme fisiológico ao longo de dias não foi tratado.** Os limites são
avaliados continuamente enquanto há paciente; numa internação de 96 h isso
levanta a questão de **fadiga de alarme**, que a IEC 60601-1-8 trata
explicitamente e que depende de decisão clínica sobre escalonamento — não de
código. Fica declarado como não resolvido.

**6.6 O arranque leva cerca de 1,7 s.** A construção das telas termina em
~220 ms; o restante é a animação de abertura. É escolha deliberada e reversível
numa constante (`SHINE_MS`). **Não** adia a capacidade de alarmar: `alarmsInit()`
e o temporizador de alarme são criados antes da tela de abertura.

**6.4-bis A camada do MAG foi exercitada no alvo (01/09/2026).** Era o último
item de lógica coberto apenas por simulador.

Escrevendo por SWD o tempo restante e o estado do módulo, e observando sem mais
interferir: o contador desceu **29.682 ms em 30 s** cronometrados, e o estado
passou sozinho a `MAG_PRONTO`. Ninguém escreveu esse valor final.

Isso fecha o defeito corrigido em 31/08: o relógio do módulo estava pendurado
numa função chamada só na compilação de demonstração, de modo que **no
firmware do produto a calibração nunca terminaria**. A correção passou a
chamada para o laço principal, e agora a correção está medida no alvo, não
apenas testada no simulador.

> ⚠️ **Precisão:** ~1 %. Duas medidas de tempo pelo mesmo relógio de base
> divergiram em sinais opostos (+0,35 % e −1,1 %), o que é compatível com o
> ruído do método — cada leitura remota leva um a dois segundos para
> estabelecer conexão. O resultado sustenta o comportamento, não a exatidão.

> **Foi a única operação invasiva de toda a campanha de medição.** Todo o resto
> — desempenho, memória, relógio, configuração e a própria imagem da tela — foi
> obtido por leitura, com o firmware rodando e sem interrupção.

**6.5-bis Cache de dados e MPU estão desligados, e isso é coerente.** Lido dos
registradores em 01/09/2026:

| registrador | lido | |
|---|---|---|
| `ICACHE_CR` | `0x5` | cache de **instrução** ligado |
| `DCACHE1_CR` | `0x0` | cache de **dados** desligado |
| `MPU_CTRL` | `0x0` | MPU desligada |

Bate com o código, que chama apenas `HAL_ICACHE_Enable()` e não toca nos outros
dois. **Não é defeito** — e as duas decisões se sustentam uma na outra: a MPU
serviria principalmente para marcar a região dos *framebuffers* como não
cacheável, e sem cache de dados não há o que marcar. Com o GPU2D e o DMA2D
escrevendo direto na RAM, cache de dados ligado sem MPU seria justamente a
receita de corrupção que o histórico deste projeto já registra.

O custo é desempenho, e ele foi medido: **247 µs por quadro** (§6.6-bis), com
folga de 68× sobre o teto de 60 fps. Não há pressão que justifique o risco.

> ⚠️ **Emissões anteriores deste relatório listavam "cache, MPU" entre o
> verificado no alvo.** Era impreciso, e impreciso para mais: o que estava
> verificado era o cache de instrução. Corrigido depois da leitura dos
> registradores.

**6.6-bis Desempenho gráfico: medido no alvo em 01/09/2026.** Este item estava
listado como *não medido no alvo* desde agosto. Deixou de estar.

Lido por SWD com `mode=hotplug` — que lê **sem parar o processador** —, com a
placa em uso havia ~40 minutos e a interface parada numa tela:

| contador | medido | leitura |
|---|---|---|
| `render_us` | **247 µs** | o quadro corrente. 68× abaixo do teto de 16,7 ms para 60 fps |
| `font_us` | 878 µs | rasterizador TrueType |
| `flush_us`, `charts_us` | 0 | nada a transferir nem gráfico a atualizar com a tela parada |
| `max_render_us` | **155,2 ms** | o **pior** quadro desde o arranque |
| `frame_count` | 482.102 | voltas do laço; ÷ 163 por s ≈ 49 min, coerente com o tempo ligado |

**O pior quadro merece ser lido com cuidado, e a honestidade aqui é sobre o que
o dado NÃO diz.** Os 155,2 ms são **9× o teto de 60 fps**, e seriam alarmantes
se fossem o regime. Quase certamente não são: é o máximo **desde que ligou**, e
o arranque monta vinte telas e rasteriza fonte TrueType (§6.6). Mas o contador
guarda o **máximo, não o instante** — então não se sabe *quando* aconteceu. Se
tivesse ocorrido em uso, seria um engasgo visível.

> **Como separar as duas hipóteses**, e é barato: ler `max_render_us` de novo
> depois de alguns minutos de uso. Se não subir, o pico ficou no arranque e o
> regime são os 247 µs. Se subir, há algo pesado acontecendo durante a
> operação, e aí o número aponta para onde olhar.

O que **continua** sem medida: consumo, e o comportamento sob carga real de
dados — porque não há sensor nem gás.

**Atualização de novembro de 2026: a versão atual medida no kit.** Critério do
roteiro: 55 quadros/s com movimento e nenhum quadro acima de 33 ms. O que as
nove sessões mostraram:
- **O peso era a fonte TrueType sem cache**, 77 % do quadro: com cache de
  bitmap e de métrica, o quadro cheio da tela inicial foi de 200 ms a ~25 ms
  (10/11). GPU, `-O2` e esmaecimento foram descartados por medida.
- **A tela parada não se redesenha mais**: 2 quadros/s, os números do demo.
- **O painel varre a 62,6 Hz**, e com a espera da troca do LTDC, que tirou o
  rasgo, os ritmos possíveis são 62,6, 31,3 e 20,9 quadros/s.
- **Troca dos gráficos ampliados:** ~62 quadros/s na maior parte do deslize,
  desde as escalas como imagem (13/11).
- **Troca de página inteira:** pior quadro de ~33 a ~65 ms. **O critério não é
  atingido aí**, e o perfil por função (11/11) mostra que não há defeito
  escondido: é o custo do LVGL por objeto e por letra neste hardware. O
  responsável técnico decidiu manter o LVGL.

A série de números está em `D:\arquivo-capnografo\bancada-1\medidas.csv`,
`bancada-2\medidas.csv` e nos roteiros de cada sessão.

**6.7 Inglês e espanhol não foram revisados por falante nativo.** A cobertura
técnica está completa desde 10/08/2026: uma única tabela (`App/i18n.c`), todas
as telas em `i18nRetranslateAll()`, e verificação automática que troca o idioma
e confere o resultado em telas de fluxo e de configuração.

O que permanece é de conteúdo, não de mecanismo: **as traduções foram feitas por
quem escreveu o código**, não por falante nativo nem por profissional da área.
Frases como "RQ alto - avalie hiperalimentação" carregam sentido clínico que
tradução literal perde. O português é o idioma de referência; antes de uso fora
de bancada, inglês e espanhol precisam de revisão por alguém que domine o idioma
**e** o domínio.

**A ortografia deixou de ser parte do problema em 17/08/2026.** Até então a
tabela inteira estava sem acento, o que confundia duas coisas diferentes:
tradução por revisar e texto malescrito. Hoje as 180 frases de português e
espanhol estão acentuadas, com `ñ` e interrogação invertida onde o espanhol
pede. **Isso não substitui a revisão**: acento certo em frase clinicamente
imprecisa continua sendo frase clinicamente imprecisa. O que muda é que o
revisor recebe texto legível e pode gastar a atenção no conteúdo.

---

## 7. Pendências e dependências

### 7.1 Depende de definição de terceiros

| Item | Depende de | Impacto |
|---|---|---|
| FW02 energia | CIs de carga e chaveamento da placa nova | Módulo herdado, não adaptado |
| FW06 parser da serial | **Formato dos dados do MAG** — prometido para 01/09/2026, cobrado em 14/10; em 25/11 o responsável técnico ainda espera os protocolos revisados, sem data | Transporte pronto e recepção capturando; falta o tradutor de quadro |
| Limiares de alarme | Planilha de ERU / equipe clínica | Mecanismo pronto **e agora persistente**; os valores é que são sugestão |
| Quem pode calibrar | Definição de produto | Operador ou só serviço autorizado. Muda a tela, não o formato gravado |
| Backend FatFS | Definição do meio de armazenamento | Exportação testada só em disco de PC |
| Backend DAC | Circuito de áudio da placa | Sequência sonora testada por contadores |
| Desligar o aparelho | Definição de produto: a tecla liga/desliga e se haverá "Desligar" na tela | Não há comando de desligar; `powerOff()` existe sem chamador. O manual do usuário diz "ainda não definido" |

### 7.2 Risco de escopo a resolver antes da integração

**Se o MAG4 entregar dados brutos em vez de valores calculados**, será
necessário implementar detecção de ciclo respiratório, integração de fluxo,
correção de Haldane e equação de Weir sobre sinal cru. Isso não existe no
código e não está dimensionado nas horas de "Desenvolvimento da aplicação". A
recomendação técnica é que esse processamento fique no microcontrolador que
está junto dos sensores.

**Esta é a pendência de maior impacto do projeto** e convém resolvê-la por
definição escrita antes do início da integração.

> 🔄 **Atualização de 31/08/2026.** O *transporte* dessa integração deixou de
> ser pendência: pinos, velocidade e comandos estão definidos e implementados
> (FW08). O que continua aberto é exatamente a pergunta acima — **quais dados
> descem pelo fio**, calculados ou crus. O formato foi prometido para 01/09.
>
> Enquanto ele não chega, o firmware **captura sem interpretar**: quando a
> descrição chegar, ela poderá ser conferida contra o que o analisador
> realmente manda, em vez de aceita como está. Essa precaução não é gratuita —
> o mesmo documento de protocolo trazia os comandos `0xE2`/`0xEA`/`0xED`, e os
> corretos são `0xC1`/`0xCB`/`0xCF`.

**Alimentação USB do kit — decidido por hardware, e vale para o produto.** A
CN2 do DK2 é *Sink only* (UM3223, p.19): ela nunca hospedará um pendrive, e
adaptador não resolve. A exportação de exames em pendrive, como está escrita
na proposta, **exige host USB** — e host precisa fornecer `VBUS`. Se o
requisito permanecer, a eletrônica do produto precisa prever **chave de carga
de `VBUS`**; não é ajuste de firmware. A alternativa que dispensa isso é a
placa se apresentar como disco (MSC) e o computador copiar dela: mesmo
resultado, sem host.

**Licença da fonte Ubuntu — texto resolvido em 21/08/2026** (ver 8.2). O texto
oficial da UFL 1.0 está na tela de Licenças, íntegro e verificado.

**Nome da fonte modificada — em aberto.** Conferindo contra a
`ubuntu-font-family-0.83` oficial, a fonte embutida mostrou-se uma *Modified
Version*: subconjunto de 240 codepoints (contra 1.194) e **50 dos 51 glifos do
Latin Extended-A trocados por ícones da interface**, embora o texto corrido
saia idêntico ao original. Ela ainda se identifica como `Ubuntu Regular`, e a
cláusula 2 da UFL exige renomear versões modificadas — inteiramente (2b) ou
por acréscimo na forma `Ubuntu derivative X` (2c). É decisão de produto mais
leitura jurídica; a execução é regravar a tabela `name` do TTF e o vetor
`gl_system_font.c`.

### 7.3 Decisões de integração a tomar antes do primeiro ensaio

São duas, ambas na fronteira entre a camada de sensores e o futuro driver, e
ambas produzem sintoma enganoso se ficarem como estão.

**A contagem de quadros perdidos vai acusar perda onde não houve.** A camada
consulta o backend uma vez por ciclo. Se o MAG4 publicar mais rápido que isso, o
backend entrega o quadro mais recente, o sequencial salta, e o salto é
contabilizado como perda. **Nada se perdeu no enlace — o descarte é nosso.** A
tela de serviço existe para que o técnico decida sobre o cabo a partir desse
número, então ele não pode confundir descarte deliberado com falha física. As
saídas são enfileirar no backend e entregar quadro a quadro, ou distinguir os
dois casos na contagem. **A escolha depende da taxa de publicação do MAG4**, que
ainda não é conhecida.

**Nenhuma camada valida integridade de quadro.** A estrutura de leitura carrega
sequencial e sinalizador de falha do próprio sensor, mas quadro corrompido em
trânsito é aceito se o backend o devolver como válido. A verificação de CRC ou
soma tem de ficar no backend, **antes** de devolver o quadro — a aplicação não
tem como distinguir um valor corrompido de um valor real implausível, e trataria
o primeiro como condição clínica.

Some-se a estas a definição de **unidades e condições de referência**: VO2 e
VCO2 em STPD e ventilação em BTPS é a convenção da calorimetria indireta. Se o
MAG4 entregar em outra condição, a conversão é do backend, e precisa estar
escrita antes de alguém comparar medidas com equipamento de referência.

### 7.4 Revisão independente do firmware (23/09/2026)

Uma revisão feita por um agente sem o contexto do projeto leu, compilou e mediu
o firmware no commit `3a36955`. **Veredito: serve na bancada como demonstrador
de interface; não serve para medir ninguém.** Isso confirma a fronteira de
§6.1 e acrescenta cinco achados críticos:

1. **Nenhum dado real do analisador chega à tela.** O build padrão é o de
   demonstração; a UART4 só transmite; a calibração sempre aprova; "MAG pronto"
   é um relógio de 40 s; as recusas do MAG são descartadas.
2. **Não há watchdog**, e toda falha termina em laço infinito com a tela
   congelada, a GPU incluída.
3. **"Exame ativo" é decidido em 12 lugares, com critérios diferentes.** Na
   preparação e na calibração nenhum alarme fisiológico é avaliado; depois de
   finalizar, os fisiológicos valem sem o alarme técnico de contexto; a FR é
   julgada em qualquer modo. A segunda revisão (24/09, abaixo) mostrou que a
   parte da preparação e da calibração é decisão escrita no código, e não
   defeito.
4. **O histórico da monitoração não zera entre exames no aparelho**, e contamina
   a flag de estado estacionário gravada no CSV.
5. **O relógio do exame é o timer da interface**, e a energia acumula em
   float32.

A revisão também mostrou que **DMA não é necessário na UART4**: a interrupção
por byte tem margem acima de 100×.

**Segunda revisão, só do ciclo de vida do exame (24/09/2026).** Outro agente
sem contexto confrontou os itens da Fase 1 com o código e **mediu** no
simulador, com uma sonda que percorre o fluxo real:
- **Confirmou** que o histórico atravessa exames (a flag de estado estacionário
  gravada no CSV vem do exame anterior), que o relógio do exame conta voltas e
  não tempo (de 81 % a 100 % do tempo real, conforme a velocidade do laço) e
  que um toque apaga a gravação.
- **Refutou** como defeito a falta de alarme fisiológico na preparação e na
  calibração: é decisão escrita em `alarms.c`, porque nessas fases o
  analisador lê ar ou gás de referência. A premissa sobre o analisador fica
  para a análise de risco.
- **Encontrou** um defeito novo de gravidade alta: o painel Info mostra o
  resumo de outro exame, inclusive de um já apagado, com o nome do paciente
  atual.

A bateria de 913 verificações passava com todos esses defeitos presentes. O
relatório está em `HM_BL/Docs/REVISAO-FASE1-2026-09-24.md`, e as decisões que
ele deixou estão no `ESTADO_DO_PROJETO.md`. Os cinco itens que não dependiam de
decisão foram corrigidos no mesmo dia, com 19 casos novos na bateria.

O código do firmware ficou **congelado** por decisão do responsável técnico até
24/09, quando entraram os cinco itens da Fase 1 que não dependiam de decisão
(commit `c556901`). Com as decisões D-1 a D-5 do responsável técnico, entraram
o R-2 e o R-3 em 25/09 (commit `c97d105`) e o R-4 em 06/10: o relógio do exame
passou ao laço principal, com o tempo real. O R-8 entrou em 07/10: abortar pede
confirmação de dois toques (D-5). **A Fase 1 está fechada no simulador.** A Fase
2 (R-5 e R-9) entrou em 08/10, pelo mesmo método.
As correções propostas (R-1 a R-9) e a ordem de ataque estão no
`ESTADO_DO_PROJETO.md`: primeiro as de lógica pura, testáveis em simulador;
watchdog e recepção da UART só com a placa e o analisador na bancada. O
relatório completo, com o código proposto, está em
`HM_BL/Docs/REVISAO-FIRMWARE-2026-09-23.md`.

### 7.5 O que falta em 25/11/2026, por quem destrava

**A placa do produto** (não fabricada): energia (FW02, com o `getRegister()`
do BQ24295 a corrigir antes de ligar o carregador), som de alarme (backend DAC),
armazenamento não volátil (backend FatFS), exportação por USB, e os ensaios e
ajustes de hardware do cronograma.

**O fornecedor do MAG4:** o formato dos quadros de dados, a cadência, se o MAG
manda quadros também fora do exame (dela depende revogar o "pronto" quando o
enlace cai), o significado do `fault` e a condição do gás (STPD ou ATPS).

**O responsável técnico e a equipe clínica** (lista viva no cofre do projeto,
`Decisões pendentes`): se os alarmes de calorimetria nascem ligados e com que
limites; histerese e atraso dos alarmes; cor da baixa prioridade; relógio do
kit (PLL1 a partir do HSE); tratador de IRQ órfã e/ou watchdog (R-1); versão
na tela de Serviço (fixa em 1.0.0); "Tempo ligado" sem relógio; tecla de
desligar; aceitar o bloco de limites de um firmware com menos variáveis; tags
`v1.0.14` e `v1.0.15`.

**A bancada com o kit:** K11, K14, B1 e B3; o bloco 3 da bancada 9 (fio no
CN1). Em 26/11/2026 (bancada 10) passaram a pilha do K7 (5.480 B) e o K15
(pelo olho), com o `main` `a5e5b80` pintado no kit.

**Software, sem bancada nem terceiros:** o que a IEC 62304 pede e o projeto
ainda não declarou nem fez: padrão de codificação, análise estática, teste de
unidade com cobertura nos arquivos que controlam perigo e análise do pior caso
da pilha (DOC-SW-01 §11.1).

---

## 8. Conformidade normativa

> **Documentação do ciclo de vida (25/09/2026).** O conjunto de documentos no
> formato da IEC 62304 está em `Documentacao-SW-FW/`: plano, classificação de
> segurança (proposta, não atribuída), requisitos, arquitetura com os esquemas,
> projeto detalhado, SOUP, risco de software, verificação e rastreabilidade,
> configuração, problemas, liberação, manutenção e interface com o hardware. O
> índice (`00-INDICE.md`) lista as decisões que são do fabricante.

### 8.1 IEC 60601-1-8 (alarmes)

O que já está implementado e verificável:

- **Três prioridades**, com intermitência visual e padrão sonoro distintos, de
  modo que o nível seja reconhecível sem leitura de texto. Implementado
  (`alarms.c:141-169`). A diferença entre as prioridades (meio período do
  pisca e pulsos por rajada) é verificada no simulador desde 25/09; o som não
  existe no firmware.
- **Pausa de áudio limitada a 120 s com retorno automático**, para que
  silenciar não se converta em desligar.
- **Elevação de prioridade rearma o áudio**, impedindo que uma pausa aceita
  para um alarme menor cale um alarme maior subsequente.
- **O alarme não pode ser desligado por configuração**: o ajuste de volume tem
  mínimo de 10 %.
- **O sinalizador é visível em qualquer tela**, por residir na barra de status.
- **Teste do transdutor sonoro** disponível na tela de serviço, porque alarme
  inaudível é falha silenciosa que nenhuma verificação automática detecta.

- **Limites configuráveis por variável**, com mínimo e máximo independentes e
  travados para não se cruzarem. Cruzados, toda leitura ficaria fora de faixa e
  o alarme não pararia — levando o operador a desligá-lo, que é o desfecho que
  a norma existe para evitar.

Pendente de validação em hardware: nível de pressão sonora, frequências
efetivamente reproduzidas e tempos medidos no alvo.

Pendente de definição clínica: **os limiares**. Os valores oferecidos hoje são
ponto de partida derivado de faixas de plausibilidade fisiológica, e a tela
declara isso ao operador em vez de deixá-lo supor.

> ⚠️ **Ressalvas da revisão de 23/09/2026 (§7.4).** O que está listado acima
> foi verificado na aplicação, em simulador. No firmware do kit:
> - **não há backend de áudio**, e o alarme é só visual;
> - a pausa de 120 s avança com passo fixo, e não com o tempo real;
> - não há histerese nem retenção;
> - na preparação e na calibração **nenhum** alarme fisiológico é avaliado,
>   nem o de FiO2. É decisão escrita em `alarms.c`, porque o analisador lê ar
>   ou gás de referência nessas fases; a premissa ainda precisa ser confirmada
>   com o MAG e registrada na análise de risco;
> - o **máximo de FR nasce ligado**, em 35 irpm, porque o padrão de fábrica
>   depende da ordem do enum. Das variáveis que o motor vigia, é o único limite
>   que nasce ligado.
>
> Cada ponto está no backlog de firmware do `ESTADO_DO_PROJETO.md` (N-1 a N-7).

### 8.2 IEC 62304 — SOUP

| Componente | Versão | Uso |
|---|---|---|
| LVGL | 9.5.0 | Biblioteca gráfica |
| stb_truetype | — (**modificado**, em `HM_BL/Application/Fonts/gl_true_type.c`) | Motor de fontes TrueType. A cópia modificada tem um defeito latente no alocador, achado na revisão de 23/09/2026 (§7.4, R-9) |
| newlib-nano | a da GNU Arm 14.3 do STM32CubeIDE 2.2.0 | Biblioteca C do firmware (`-specs=nano.specs`, `nosys`). Entra no binário: `assert` do rasterizador de fontes, `printf`/`snprintf`, e o `malloc`, referenciado pelo `snprintf` e pelo `mktime` (a `String` do carregador saiu em 25/11/2026; o `malloc` não foi chamado no percurso medido no kit em 26/11/2026). O `_sbrk` do `nosys` não tem limite |
| STM32U5 HAL + CMSIS | HAL 1.6.3 e CMSIS-Core 6.1, do pacote CubeU5 1.9.0 | Camada do fabricante para o U5, no projeto `HM_BL` |
| STM32 USB Device Library | a do pacote CubeU5 | Porta serial virtual (CDC) da bancada |
| BSP STM32U5G9J-DK2 | ST | Painel `RK050HR18`, toque `GT911` e LEDs. O driver da Octo-SPI existe no BSP e não entra no binário |
| **NemaGFX** | a do LVGL 9.5.0: API 1.4.11, implementação de 2024-06 (`nema_version.h`), Think Silicon | **Binário fechado** (`libnemagfx-float-abi-hard.a`, 299 KB) que dirige a GPU NeoChrom do U5G9. Linkado no firmware desde 26/08/2026; aviso na tela de Licenças |
| Fonte Ubuntu | Regular 0.83 (Canonical), **modificada** | Fonte da interface, embutida no firmware como TTF. É subconjunto com 50 glifos do Latin Extended-A trocados por ícones. UFL 1.0 exibida na tela de Licenças desde 21/08/2026 |
| **String** (Wiring/Arduino, Paul Stoffregen) | sem versão declarada | Classe `String` usada pelo driver do carregador. **LGPL 2.1** (`String.hpp:1-20`) |
| **BQ24295** (daumemo.com, VIDI-X) | sem versão declarada | Driver do carregador de bateria. **LGPL**, com a v3 recomendada (`BQ24295.cpp:34-40`) |
| **BQ27441** (SparkFun) | sem versão declarada | Driver do medidor de bateria. Licença não declarada no arquivo; **MIT** pelo repositório de origem, lido em 14/10/2026 |
| Ícones Lucide | rasterizados em A8 | Ícones das telas. ISC |

O ThorVG (0.15.3) vem com o LVGL mas está **desligado** (`LV_USE_THORVG_INTERNAL 0`,
`LV_USE_SVG 0`) e não entra no binário.

> ⚠️ **Risco de conformidade legal de SOUP: LGPL ligada estaticamente
> (registrado em 25/09/2026).** `String` (LGPL 2.1) e `BQ24295` (LGPL) estão
> ligadas estaticamente no firmware. Até 14/10/2026 nenhuma aparecia na tela de
> Licenças; desde então as três aparecem, com o aviso de cada uma, mas não o
> texto completo da LGPL.
> Nenhuma das três bibliotecas acima compila no simulador, então a bateria não
> as exercita. **Plano de ação, decidido pelo responsável técnico:** analisar
> o isolamento, ou trocar por alternativas de licença permissiva, em ciclos
> futuros. Nota técnica: num microcontrolador sem sistema operacional não há
> ligação dinâmica. O caminho que a LGPL 2.1 prevê para ligação estática (§6)
> é entregar os objetos para quem quiser religar o binário. Os três drivers
> servem ao carregador e ao medidor de bateria da placa do produto, que o kit
> não tem. Detalhe no `Documentacao-SW-FW/06-SOUP.md`.

Qt e MinGW são ferramentas de simulação e **não integram o produto**.

> ✅ **Lacuna de conformidade encontrada e fechada em 21/08/2026.** A tela de
> Licenças declarava LVGL, stb_truetype e STM32Cube/CMSIS, mas **não a fonte
> Ubuntu** — que é redistribuída inteira dentro do binário
> (`gl_system_font.c`) e desenha praticamente todo o texto da interface.
> Conferido pela tabela `name` do próprio TTF. O texto oficial da UFL 1.0 passou a ser
> exibido, **íntegro e verbatim**, com verificador que compara o que está na
> tela com o arquivo da Canonical, e com uma captura da tela rolada até o fim
> (`33-licencas-fim.png`), porque a cláusula exige que o usuário consiga ler.

A escolha de manter o sistema sem RTOS reduz deliberadamente a superfície de
SOUP (ver 2.2).

---

## 9. Reprodução da verificação

```bash
# Simulador (Qt Creator: abrir Simulador/QtLvgl.pro)
HM_BL_SHOTS=C:/dev/shots     ./QtLvgl.exe    # 38 PNGs + heap.csv, código 0
HM_BL_NAVTEST=C:/dev/nav.txt ./QtLvgl.exe    # 1542 verificações em 25/11, código 0
HM_BL_THEME=claro|contraste                  # as capturas num tema
python tools/toque-real-windows.py MetabolixM1.exe --sem-qt-no-path [--widgets|--saida|--barra|--usb]
python tools/toque-real-windows.py QtLvgl.exe [--nota|--arrasto|--abortar]   # binário de 08/10 em diante; num pacote mais antigo saem inválidos
powershell tools/auditoria-quiosque.ps1 -Pacote <pasta extraída>
```

Para reproduzir a partir de um estado limpo, aponte `HM_BL_EXAMS` para um
diretório vazio — é o modo de verificar que a suíte não depende de histórico
acumulado na máquina.

O estado corrente, as decisões de projeto e as armadilhas conhecidas do
ambiente estão em `ESTADO_DO_PROJETO.md`, mantido no mesmo repositório.

---

## 10. Conclusão

Dos treze itens de SW e FW da proposta, **onze estão prontos na aplicação**,
verificados no simulador, e dois (FW02 e FW06) têm só a camada de aplicação,
esperando hardware e o formato do analisador. O equipamento pode ser percorrido
integralmente em simulador, do cadastro do paciente à exportação do exame em
CSV.

**No alvo, a versão de novembro roda no kit e foi exercitada em bancada**
(§3.6, §6.1). Dos doze itens que se aplicam ao alvo (o SW01 é o próprio
simulador), SW02, SW04, SW05, SW06, FW01 e FW07 rodaram nele, e parte do FW03
(a sinalização visual dos alarmes) e do FW04 (o exame ilegível, em RAM) foi
conferida no painel. **O resto depende de hardware ou do analisador:** SW03 (a
calibração é encenada sem o analisador), FW02 (energia), FW03 na parte sonora
(sem som no firmware e sem buzzer no kit), FW04 no meio físico (exames só em
RAM), FW05 (o kit não hospeda pendrive, e a proposta pede a exportação "via
USB") e FW06 (nenhum dado real do analisador). Nenhum item foi verificado
medindo.

**Sobre o item de hardware HW06** (substituir o STM32H7 pelo STM32U5), que não é
objeto deste relatório mas condiciona todo o firmware: o lado de software da
troca está feito. Existe projeto para o STM32U5G9J-DK2 que compila e linka, e a
camada de aplicação é **a mesma árvore** que o simulador compila — não há cópia
a divergir. **O firmware roda no kit desde 28/08/2026** (§1.1): tela, toque, GPU
e porta serial. O que falta é o produto: placa própria, sensores e o formato
dos dados do analisador. Ver 6.4.

> *Corrigido nesta emissão:* até a de 31/08 este parágrafo ainda dizia "o kit
> não chegou e nada foi gravado", escrito antes de 28/08 e nunca revisto — a
> própria seção 1.1 do mesmo documento já dizia o contrário.

**O que mudou entre a 1ª e esta emissão** não foi escopo: foram os mesmos onze
itens levados de "a tela existe e o caso passa" a "o operador usa e o dado
sobrevive". Dezesseis defeitos a mais (35-50), e a família que domina é uma só —
**ajuste que a interface oferece e o sistema ignora**, três dos sete ajustes de
configuração. Nenhum deles aparece em compilação, captura ou navegação; a tela
grava o valor certo e ninguém o lê. A varredura foi concluída sobre os sete, e
não há um quarto.

**Sobre a aceleração gráfica do U5.** Até 26/08 o firmware usava o **Chrom-ART
(DMA2D)**, que acelera duas coisas: preencher e copiar retângulo. Passou a usar o
**NeoChrom VG (GPU2D)**, que é a GPU do U5G9 — periférico distinto, com
interrupção e clock próprios — e que acelera nove tipos de tarefa, entre elas
**texto, borda e linha**. A escolha se justifica pelo que esta interface desenha:
139 rótulos, 100 bordas e 80 cantos arredondados. Custo medido: +21.440 bytes de
flash e +10.736 de RAM.

> 🟡 **Rodou no alvo, sem medição em número.** A inicialização da GPU foi
> provada na placa em 29/08, e o binário com a GPU "rodou fluido" no relato de
> quem grava (02/09). Não houve medição de tempo de quadro contra o binário sem
> GPU, que continua existindo para essa comparação. *(Até a emissão de 31/08
> esta nota dizia "nada foi gravado" — ver a correção acima.)*

**Sobre a revisão independente de 26/08/2026.** O projeto do U5 foi submetido a
uma revisão feita por **outro modelo, em sessão sem memória do trabalho
revisado**, com instrução explícita de tratar a documentação como afirmação a
conferir. Ela encontrou **seis defeitos**, e o primeiro **impediria a primeira
gravação de funcionar**: o firmware não ligava o oscilador externo (HSE), do qual
o BSP do kit deriva o clock de pixel do LCD — a tela não acenderia em hipótese
alguma. Os outros cinco vão de "toda falha precoce era invisível" (o LED de erro
nunca fora inicializado) a erros de aritmética na documentação.

> Isto é registrado porque é **método, não anedota**: os seis defeitos têm a
> mesma assinatura — *verificar bem uma metade e dar a outra por consequência*.
> Nenhum apareceria em compilação, e todos passaram pelas verificações da época
> automáticas sem serem tocados. **Revisão por quem não escreveu o código é o
> único instrumento que pega esse padrão.** Recomenda-se repeti-la antes de cada
> marco de integração, e não só quando alguém lembrar.

> ⚠️ **A NemaGFX é binário proprietário da Think Silicon.** O aviso entrou na
> tela de Licenças, mas o `.a` não vem acompanhado de arquivo de licença;
> redistribuí-lo dentro de equipamento médico é decisão da qualidade. É do mesmo
> tipo da pendência da fonte Ubuntu.

**Quatro funções foram acrescentadas além do escopo contratado**, a partir da
comparação com o equipamento de referência: escolha do intervalo de média com
busca automática do trecho mais estável, seleção da equação de predito, avisos
de licença do software de terceiros e arquivo de pacientes. A primeira altera o
número que orienta a prescrição; a terceira é obrigação das licenças MIT e
BSD-3-Clause, não melhoria opcional.

A verificação disponível cobre navegação, máquina de estados, motor de alarmes,
supervisão do enlace de sensores, caminhos de falha do armazenamento, aritmética
de calendário, persistência da calibração e desenho das telas — **1542
verificações automáticas e 43 capturas** em 25/11, todas passando. Eram 286 e 23 na 1ª
emissão (09/08); a série por data está em §4.1, e o que foi feito entre as
emissões, nas seções 3.3 a 3.5.

Cada verificação nova foi **vista falhar** com a respectiva correção desfeita.
Sem isso não há como distinguir um teste que protege de um teste que apenas
acompanha: durante esta fase, **oito casos deram resultado favorável sem
exercitar o que pretendiam** e foram refeitos — os modos de falha estão
tabelados em 4.3. Dois deles não eram do caso em si, mas do procedimento: ler o
resultado de um binário que não chegou a ser recompilado, e um teste cuja
premissa dependia do ambiente da máquina.

> O primeiro desses dois **voltou a ocorrer em 26/08**, por outro caminho: o
> PowerShell não espera um programa de interface gráfica terminar, então o
> comando volta na hora e o registro lido é o da execução **anterior**. Custou
> três execuções em que a coordenada medida não mudava por mais que o código
> fosse corrigido. É a mesma família de engano — **acreditar num resultado sem
> confirmar de qual execução ele veio**.

**Nesta emissão (22/09/2026).** A interface foi alinhada aos cinco desenhos
aprovados, e o alinhamento foi **medido**: caixas e botões entre 0 e 4 px do
desenho, com dois desvios maiores (15 e 19 px) escolhidos e justificados — um
deles para manter a faixa de alarme sempre visível, como pede a IEC 60601-1-8.
Três defeitos de dado foram achados e corrigidos pelo caminho, e cada correção
foi vista falhar sem ela: peso e altura que se perdiam ao recarregar o paciente,
a curva de RQ com a mesma cor do VO2 e quase a do estado normal, e a nota do
predito que citava Harris-Benedict qualquer que fosse a equação escolhida. Em
22/09, a pedido do designer, o cartão de REE e a faixa âmbar passaram a levar
tinta branca, sobre preenchimentos escurecidos até 4,71:1. Na mesma noite, uma
revisão clínica da tela levou a duas correções do aparelho que nenhum dado do
simulador tinha exercitado: sem paciente o sensor lê o ar, e isso acendia um
alarme técnico e sujava o gráfico do exame seguinte. A
verificação chegou a **913 casos** no pacote 1.0.13 (1542 casos e 43 telas em 25/11), e o pacote de apresentação é
auditado a partir da cópia extraída, sem o Qt do desenvolvedor no caminho.

**Nesta emissão (24/09/2026).** O pacote 1.0.13 foi aprovado, congelado e
auditado por um agente sem o contexto do projeto antes de ir para o painel da
apresentação. Depois, o firmware passou por **duas revisões independentes**.
A conclusão delas muda a leitura deste relatório e precisa ficar escrita aqui:
**o firmware é hoje um demonstrador de interface, e não um instrumento de
medida.** Nenhum dado real do analisador chega à tela, a calibração da tela
sempre aprova, não há watchdog, e toda falha termina com a tela congelada. Os
achados estão em §7.4, com arquivo e linha, e viraram um backlog em três
fases. Os cinco itens da Fase 1 que não dependiam de decisão foram corrigidos
em 24/09, cada um com caso de teste visto falhar sem a correção. O R-2 e o R-3
entraram em 25/09, o R-4 em 06/10 e o R-8 em 07/10, pelo mesmo método: a Fase 1
está fechada no simulador.

**Nesta emissão (25/11/2026).** O firmware saiu do simulador para a bancada.
Com o kit ligado ao PC e o responsável técnico no painel, nove sessões mediram
desempenho e provocaram falhas, e o que foi medido mudou código: o cache da
fonte, a espera da troca do LTDC, a invalidação que percorria páginas
escondidas, as escalas como imagem e a tela vermelha nas paradas. Duas medidas
reprovaram e estão escritas como tais: o relógio adianta 0,95 % e uma IRQ sem
tratador congela a tela sem sinal. Três rodadas de revisão por agentes sem o
contexto do projeto acharam defeitos que a bateria não pegava, um deles num
caso de teste que comparava um vetor consigo mesmo, e as correções entraram com
caso visto falhar. **O veredito de 24/09 continua de pé: o firmware é
demonstrador de interface, e não instrumento de medida,** até chegarem o
formato dos dados do MAG4 e a placa do produto.

**O que falta para declarar o software verificado é hardware, e também
software.** Desempenho na placa do produto, alarme audível, integridade de armazenamento
em pendrive e integração com o MAG4 só podem ser medidos sobre a placa. Mas o
backlog R-1 a R-9 é trabalho de software. Já entraram, verificados no
simulador, o contexto de exame único, o histórico zerado ao gravar, o relógio
do exame em tempo real, a confirmação ao abortar, as proteções numéricas e os
limites do rasterizador de fontes; faltam a recepção e a interpretação dos
dados do MAG e o watchdog, que são da Fase 3 e pedem a bancada. Até lá,
nenhum número da tela deve ser tratado como medida.

---

*Documento gerado a partir do repositório `MDCAP_FW`; 1ª emissão em 09/08/2026, esta em 25/11/2026, sobre o código do commit `7c63f77`.*

*Pacote do simulador para revisão: `MetabolixM1_simulador_v1.0.13.zip` (SHA-1 `795c239b8b06d060a31c17d78cdf98773d2c27dd`, tag `v1.0.13`), autocontido, verificado a partir de extração limpa com o Qt fora do `PATH`. Ele é anterior às correções de 24/09.*

*Pacotes posteriores, sem tag: `MetabolixM1_simulador_v1.0.14.zip` (27/10) e `MetabolixM1_simulador_v1.0.15.zip` (24/11, SHA-1 `7f75c9ff83a9331956bd81146a7eb540c7b7aa6a`), cada um para um médico; e `MetabolixM1_simulador_v1.0.15-com-manual.zip` (25/11, SHA-1 `041fbe195e26434465a3386dc75247ca55fdc32c`), o mesmo programa com o manual do simulador.*
