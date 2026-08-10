# Relatório de Software e Firmware
## Calorímetro Hospitalar — IHM (Metabolix M1)

| | |
|---|---|
| **Documento** | Relatório de SW e FW |
| **Projeto** | Calorímetro Hospitalar — IHM |
| **Referência** | Proposta *Orçamento Calorímetro Hospitalar (IHM)* |
| **Versão do firmware** | 1.0.0 |
| **Data** | 09/08/2026 |
| **Repositório** | `MDCAP_FW`, branch `main` |

---

## 1. Objeto

Este documento relata o estado dos itens de **software (SW01–SW06)** e
**firmware (FW01–FW07)** da proposta, o método de verificação empregado, os
defeitos encontrados e corrigidos, e as pendências com suas causas.

### 1.1 O que este documento NÃO cobre

Isto precisa ficar dito antes de tudo o mais, porque o cronograma nomeia o
entregável como "Relatório de testes de HW e FW":

> **Nenhum teste em hardware foi realizado.** A placa do calorímetro não foi
> fabricada e o kit de desenvolvimento do STM32U5 ainda não chegou. Tudo o que
> este relatório afirma foi verificado em **simulador executando em PC**.

As consequências disso estão detalhadas na seção 6. Em resumo: a lógica da
aplicação está verificada; o comportamento sobre hardware real não está, e não
pode estar até existir hardware.

---

## 2. Arquitetura

### 2.1 Organização

```
Core/Application/App/          lógica da aplicação — 8.387 linhas
    alarms.c     audio.c      sensors.c
    examFlow.c   examStore.c  appDefaults.c
    gui/         14 arquivos: 11 telas + navegação, ícones,
                 energia e o modelo de tela
QtLvgl/                        simulador e instrumentos — 1.390 linhas
Core/Application/Library/lvgl/ SOUP
```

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
laço não travar. Hoje o quadro custa 2–7 ms com folga larga, mas a mitigação
correta no U5 é **watchdog**. Se a serial do MAG4 vier a apertar o laço,
`LV_USE_OS = LV_OS_FREERTOS` é opção de primeira classe no LVGL 9 — não seria
reescrita.

### 2.3 Isolamento do hardware

Quatro pontos de contato com hardware estão atrás de interfaces trocáveis, no
mesmo padrão de tabela de funções:

| Interface | Implementação de teste | Falta para o equipamento |
|---|---|---|
| `examBackend_t` (armazenamento) | arquivo em disco | backend FatFS |
| `audioBackend_t` (som do alarme) | contadores | backend DAC + DMA |
| `sensorBackend_t` (leitura de gases) | gerador | parser do quadro RS-232 |
| `alarmsSetCondition()` (falha técnica) | chamada direta | chamada pelo driver |

**Medição de acoplamento.** Dos arquivos de `Core/Application/App`, apenas três
referenciam a HAL: `app.cpp` (TIM3 e RTC), `gui/power.c` (GPIO) e
`powerManager.cpp` (I²C). As 11 telas e os módulos `alarms`, `audio`,
`sensors`, `examStore`, `examFlow` e `appDefaults` **não chamam HAL alguma** e
recompilam para Cortex-M33 sem edição.

---

## 3. Itens entregues

### 3.1 Software

| Item | Estado | Arquivos |
|---|---|---|
| SW01 Simulador LVGL + Qt | ✅ | `QtLvgl/` |
| SW02 Cadastro de paciente | ✅ | `gui/testFlow.c` |
| SW03 Calibração de sensores | ✅ tela | `gui/testFlow.c` |
| SW04 Monitoramento | ✅ | `gui/calorimeter.c`, `gui/calCharts.c` |
| SW05 Configurações | ✅ | `gui/calSettings.c`, `gui/general.c` |
| SW06 Telas de serviço | ✅ | `gui/examList.c`, `gui/calService.c` |

**SW01.** O simulador passou de ferramenta de desenho a banco de ensaio.
Executa as telas em PC a 60 fps e hospeda dois dos três instrumentos de
verificação descritos na seção 4.

**SW02.** Cadastro com teclado virtual e validação: data fora do formato
`dd/mm/aaaa` não entra no modelo, e antropometria ausente é apontada com o que
se perde — predito de gasto energético e dose por quilo. **Avisa sem
bloquear**, porque peso desconhecido é comum à beira do leito e a medida de VO2
e VCO2 não depende dele.

**SW03.** A tela e a máquina de estados estão completas; a progressão dos
sensores é cenografia temporizada enquanto não há MAG4. Quando houver, quem
chama `calibrationSetStatus()` é o driver e o temporizador sai.

**SW04.** Dois modos (ventilador e espontâneo), duas tendências com eixos
independentes, oito células de valor, arcos de variabilidade com critério de
estado estacionário (coeficiente de variação < 10 % em 5 min) e barra de composição de
substratos por RQ não-proteico. Mais duas telas de gráfico ampliado, com
arraste lateral e marcador por ponto.

**SW06.** Lista de exames com exportação, e tela de serviço com diagnóstico do
enlace em tempo real, identificação, teste do alto-falante e restauração de
fábrica com confirmação. **Só aparecem campos com valor real**: número de série
e versão de hardware entram quando a placa existir, porque campo de
identificação errado numa tela de serviço é pior que campo ausente — alguém o
transcreve para um laudo.

**Abertura.** `gui/splash.c` mostra a marca com um reflexo que a atravessa em
1,4 s, e ao mesmo tempo constrói as onze telas — uma por ciclo, com barra de
progresso que serve de diagnóstico: parando antes do fim, ela diz qual
inicialização travou.

O efeito **não** usa `transform_rotation` nem mistura aditiva. Rotação obriga a
renderizar numa camada intermediária, um retângulo de brilho não se limita aos
glifos, e mistura aditiva sobre fundo escuro acende o próprio fundo. O brilho é
a marca redesenhada em branco, recortada em faixas verticais cuja opacidade
segue uma envoltória móvel — onde não há glifo, não há o que acender.

### 3.2 Firmware

| Item | Estado | Arquivos |
|---|---|---|
| FW01 Integração das telas | ✅ | `gui/guiNav.c` |
| FW02 Energia | 🟡 herdado | `powerManager.cpp` |
| FW03 Alarmes normatizados | ✅ mecanismo | `alarms.c`, `audio.c`, `gui/calAlarms.c` |
| FW04 Armazenamento | ✅ | `examStore.c` |
| FW05 Exportação CSV | ✅ | `examStore.c` |
| FW06 Comunicação com sensores | 🟡 camada | `sensors.c` |
| FW07 Aplicação principal | ✅ | `examFlow.c` |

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

**FW04.** Formato binário versionado, com número mágico, versão de formato e
travas de layout em tempo de compilação (cabeçalho 104 B, amostra 44 B). A trava
existe porque alterar um campo sem alterar a versão tornaria ilegíveis os exames
já gravados, sem erro visível.

**FW05.** CSV em pt-BR: separador `;`, vírgula decimal, CRLF e oito linhas de
metadados antes da tabela. Verificado ponta a ponta e conferido em editor.

**FW07.** Máquina de seis estados (`IDLE`, `SETUP`, `CALIBRATING`, `READY`,
`RECORDING`, `FINISHED`), amostragem a cada 10 s, marcador de evento, e as
marcas de estado estacionário e de amostra suspeita gravadas junto de cada
amostra.

---

## 4. Verificação

### 4.1 Instrumentos

Três, todos executáveis por linha de comando e com código de saída.

**Captura de telas** — `MDCAP_SHOTS=<dir> ./QtLvgl.exe`
Percorre as 16 telas, grava o *framebuffer* de cada uma em PNG 800×480 e
encerra. Travamento faz o processo parar antes do fim. Foi o instrumento que
validou a migração do LVGL 9.2.2 para 9.5.0 por comparação de pixels.

**Teste de navegação e lógica** — `MDCAP_NAVTEST=<arquivo> ./QtLvgl.exe`
**162 verificações**: destinos de navegação, pilha de retorno, máquina de
estados do exame, motor de alarmes, sequência sonora, supervisão do enlace de
sensores e valores de fábrica. Sai com 0 se todas passarem.

**Checagem de compilação ARM** — `./check-arm.sh`
Compila `Core/Application` e `Core/Src` com o `arm-none-eabi` do STM32CubeIDE.
Existe porque o simulador usa MinGW, não vê os cabeçalhos da HAL e já aceitou
como aviso o que o compilador ARM trata como erro. Também barra nomes de
arquivo duplicados, que colidiriam num mesmo objeto e removeriam um fonte do
binário em silêncio.

### 4.2 Resultado em 09/08/2026

| Instrumento | Resultado |
|---|---|
| Captura de telas | 16/16, código 0 |
| Teste de navegação e lógica | 162/162, código 0 |
| Checagem ARM | sem erros; 2 avisos anteriores a este trabalho |

O percurso completo do equipamento — cadastro → calibração → monitoração →
gravação → finalização → listagem → exportação — foi executado manualmente por
operador, com o CSV conferido em editor.

### 4.3 Método adotado para casos de teste

**Todo caso novo é verificado desfazendo a correção que ele cobre**, e só é
aceito se falhar com código 1. O critério não é formalidade: um caso de teste
escrito durante esta fase passava com e sem a correção, porque acionava o
temporizador de calibração sem deixar o tempo correr. Sem a verificação
negativa, ele teria entrado como cobertura inexistente.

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

**Distribuição.** Os defeitos 1, 2, 3, 4 e 10 são de **integração** — o
componente funcionava isolado e falhava ligado ao resto. Nenhum deles é
detectável por compilação. Foi essa constatação que motivou construir o teste de
navegação, que hoje cobre todos.

Os defeitos 5, 6, 7 e 8 são de **coerência entre o que a tela mostra e o que o
sistema faz**. São os mais perigosos num equipamento médico, porque a tela
continua bonita e plausível enquanto informa errado.

---

## 6. Limitações conhecidas

Cada limitação é seguida da razão, para que a decisão possa ser revista com
conhecimento de causa.

**6.1 Nenhum teste em hardware.** Não há placa nem kit de desenvolvimento. A
consequência prática é que o desempenho gráfico, o consumo, a integridade da
SDRAM, o tempo real do laço e o alarme audível **não foram medidos no alvo**.

**6.2 A coordenada de toque não é exercitada automaticamente.** O teste de
navegação dispara eventos nos botões reais (`lv_obj_send_event`) em boa parte
dos casos, o que cobre o registro do callback e a decisão de para onde ir — foi
assim que os defeitos do caminho de gravar e apagar exame foram encontrados.
Mas **nenhum instrumento injeta coordenada de toque**: o alvo do dedo estar no
lugar certo, a ordem de foco e o teclado sobrepondo botão continuam sendo
verificados por uso, não por automação.

**6.3 Ausência de memória não volátil.** Configurações, contadores de uso e
histórico de calibração não sobrevivem ao desligamento. Depende de definição de
hardware.

**6.4 O alvo de compilação continua sendo o STM32H743.** O projeto do
STM32U5G9 ainda não existe: faltam o `.ioc`, a HAL do U5, o linker, o startup e
a inicialização do display. **O código de aplicação está pronto para a
migração** (ver 2.3), mas ela não foi feita.

O `LV_MEM_SIZE` está dimensionado para o U5. Enquanto era 1 MB, o build
completo do H7 comprovadamente não ligava: com `LV_MEM_ADR = 0` o pool é um
array estático em `.bss`, e no H743 o `.bss` cai numa região de 512 KB. Em
09/08/2026 o pool caiu para 384 KB, valor medido pelo pico real de uso; **se o
H7 volta a ligar com esse tamanho não foi verificado**, e não será, porque o H7
deixou de ser alvo de gravação. A verificação de compilação para ARM
(`check-arm.sh`) é por arquivo e não passa pela ligação.

**6.5 Orçamento de memória do U5G9.** Com 3.008 KB de SRAM contígua, 384 KB de
*heap* do LVGL e 1.500 KB de dois *framebuffers* RGB565 deixam cerca de
1.124 KB para pilha, estáticos e internos da biblioteca. O *heap* foi
dimensionado por medida — `lv_mem_monitor()` gravado tela a tela pela captura
aponta uso estável de ~212 KB e pico de 219 KB, sem crescimento ao longo da
sessão. O aperto anterior (256 KB) foi retirado: a 88% de ocupação a
fragmentação medida ia a 83% e a interface travava de forma intermitente.
Cabe, sem folga confortável. Se apertar na integração, a saída indicada é mover
os *framebuffers* para a memória externa da placa, não reduzir o *heap*.

**6.6 O arranque leva cerca de 1,7 s.** A construção das telas termina em
~220 ms; o restante é a animação de abertura. É escolha deliberada e reversível
numa constante (`SHINE_MS`). **Não** adia a capacidade de alarmar: `alarmsInit()`
e o temporizador de alarme são criados antes da tela de abertura.

**6.7 Inglês e espanhol não foram revisados, e a cobertura não é total.** A
interface tem tabela central de textos (`App/i18n.c`) e o seletor de idioma vale
na maioria das telas. **Duas exceções conhecidas:** oito rótulos de botão do
cadastro e da calibração (`testFlow.c`) continuam literais em português, e a
tela de ajustes gerais usa uma tabela própria, herdada do capnógrafo, em vez da
central. Nenhuma captura pega isso, porque captura não troca de idioma.
As traduções foram feitas por quem escreveu o código, **não** por falante nativo
nem por profissional da área. Frases como "RQ alto - avalie hiperalimentação"
carregam sentido clínico que tradução literal pode perder. Antes de uso fora de
bancada, precisam de revisão por alguém que domine o idioma **e** o domínio.

---

## 7. Pendências e dependências

### 7.1 Depende de definição de terceiros

| Item | Depende de | Impacto |
|---|---|---|
| FW02 energia | CIs de carga e chaveamento da placa nova | Módulo herdado, não adaptado |
| FW06 parser RS-232 | **Protocolo do MAG4** | Camada pronta, sem tradutor de quadro |
| Limiares de alarme | Planilha de ERU / equipe clínica | Mecanismo pronto, valores são sugestão |
| Backend FatFS | Definição do meio de armazenamento | Exportação testada só em disco de PC |
| Backend DAC | Circuito de áudio da placa | Sequência sonora testada por contadores |

### 7.2 Risco de escopo a resolver antes da integração

**Se o MAG4 entregar dados brutos em vez de valores calculados**, será
necessário implementar detecção de ciclo respiratório, integração de fluxo,
correção de Haldane e equação de Weir sobre sinal cru. Isso não existe no
código e não está dimensionado nas horas de "Desenvolvimento da aplicação". A
recomendação técnica é que esse processamento fique no microcontrolador que
está junto dos sensores.

**Esta é a pendência de maior impacto do projeto** e convém resolvê-la por
definição escrita antes do início da integração.

---

## 8. Conformidade normativa

### 8.1 IEC 60601-1-8 (alarmes)

O que já está implementado e verificável:

- **Três prioridades**, com intermitência visual e padrão sonoro distintos, de
  modo que o nível seja reconhecível sem leitura de texto.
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

### 8.2 IEC 62304 — SOUP

| Componente | Versão | Uso |
|---|---|---|
| LVGL | 9.5.0 | Biblioteca gráfica |
| ThorVG | 0.15.3 | Renderização vetorial (embarcado no LVGL) |
| stb_truetype | — | Motor de fontes TrueType |
| STM32 HAL | CubeIDE 2.2.0 | Camada de abstração do fabricante |

Qt e MinGW são ferramentas de simulação e **não integram o produto**.

A escolha de manter o sistema sem RTOS reduz deliberadamente a superfície de
SOUP (ver 2.2).

---

## 9. Reprodução da verificação

```bash
# Simulador (Qt Creator: abrir QtLvgl/QtLvgl.pro)
MDCAP_SHOTS=C:/dev/shots    ./QtLvgl.exe     # 13 PNGs, código 0
MDCAP_NAVTEST=C:/dev/nav.txt ./QtLvgl.exe    # 162 verificações, código 0
./check-arm.sh                                # sintaxe para o alvo ARM
```

O estado corrente, as decisões de projeto e as armadilhas conhecidas do
ambiente estão em `ESTADO_DO_PROJETO.md`, mantido no mesmo repositório.

---

## 10. Conclusão

Dos treze itens de SW e FW da proposta, **onze estão concluídos** e dois estão
com a camada de aplicação pronta aguardando definição de hardware (FW02 e
FW06). O equipamento pode ser percorrido integralmente em simulador, do
cadastro do paciente à exportação do exame em CSV.

A verificação disponível cobre navegação, máquina de estados, motor de alarmes,
supervisão do enlace de sensores e desenho das telas — 162 verificações
automáticas e 16 capturas, todas passando.

**O que falta para declarar o software verificado não é trabalho de software: é
hardware.** Desempenho no alvo, alarme audível, integridade de armazenamento em
pendrive e integração com o MAG4 só podem ser medidos sobre a placa.

---

*Documento gerado a partir do repositório `MDCAP_FW` em 09/08/2026.*
