# Interface MAG4 → IHM — o que o firmware precisa receber

## Calorímetro Hospitalar (Metabolix M1)

| | |
|---|---|
| **Documento** | Especificação de interface, para preenchimento |
| **De** | Firmware / IHM |
| **Para** | Responsável pelo módulo de sensores (MAG4 / Nordic) |
| **Data** | 17/08/2026; atualizado em 29/08, 31/08, 14/10 e 26/11/2026 |
| **Referência** | `RELATORIO_SW_FW.md` §7.2 — pendência de maior impacto do projeto |

---

## ✅ 26/11/2026 — O PROTOCOLO CHEGOU: "Protocolo de Comunicacao Serial MAG - EVOG1", firmware B01.40

Documento de 10 páginas, datado de 26/11/2026, descrevendo o módulo
`ComHandler` do firmware B01.40 da placa MAG. **Cópia em
`D:\arquivo-capnografo\mag4\Protocolo_MAG_EVOG1_B0140.pdf`, fora do repositório**
(documento do fornecedor; o GitHub o publicaria). Este resumo é o que o
firmware usa; em divergência, vale o PDF, e a divergência é reportada ao
fornecedor antes de ser contornada (é o que o próprio documento pede).

**Daqui para baixo, as seções de 29/08 e 14/10 e as seções 1 a 7 são histórico**:
foram escritas antes do protocolo. O que cada uma perguntava e o que o B01.40
respondeu está na tabela abaixo.

### O enlace

- UART do MAG (XMEGA, USART1) a **115200 8N1, sem controle de fluxo, TTL 3,3 V**.
  Liga direto no CN1 do kit (pinos 16 TX e 18 RX, mais terra), sem conversor.
- O MAG é **escravo**: só responde a comando de um byte e, em exame, publica
  quadros sozinho. Nós somos a "DFI" (o host).
- **Sem checksum, sem comprimento, sem endereço, sem sequencial.**

### Mensagens

| Sentido | Forma | Exemplo |
|---|---|---|
| nós → MAG | `<cmd>` [argumento ASCII] [CR]; CR isolado é ignorado | `0xC1 CR` |
| MAG → nós, resposta | `<cmd + 0x10>` campo ASCII CR | `0xD1 "0" CR` = Autocal aceito |
| MAG → nós, evento | `0xF1 "0" CR` = voltei a IDLE; `0xE0 CR` = comando desconhecido | |
| MAG → nós, exame | `0x03` 9 campos com `;` CR LF, **um por ciclo respiratório** | abaixo |
| MAG → nós, VVM | `0x02 "<VE> <t>.00 <c>" CR` | |

Mudanças de estado respondem `"0"` (aceito) ou `"1"` (ocupado). 0xC4 e 0xC5
não respondem. Durante Autocal e Gascal passam **linhas de texto livre**
("Rep: 3", "Counts: …") que não são protocolo e devem ser descartadas.

**Quadro de exame:** `0x03 "<t>;<FC>;<VEcic>;<VO2>;<VCO2>;<VE>;<O2>;<CO2>;<FR>" CR LF`

| # | Campo | Formato | Unidade | No firmware (`sensorReading_t`) |
|---|---|---|---|---|
| 1 | tempo desde o início | `%04ld` | s | não usado (não é sequencial) |
| 2 | frequência cardíaca | `%03d` | bpm | não usado; 0 sem cinta |
| 3 | volume do ciclo | `%02.2f` | **L** | `VT` = × 1000 → mL |
| 4 | VO2 | `%01.2f` | **L/min** | `VO2` = × 1000 → mL/min |
| 5 | VCO2 | `%01.2f` | **L/min** | `VCO2` = × 1000 → mL/min |
| 6 | VE | `%02.2f` | L/min | `VE` |
| 7 | O2 expirado | `%02.2f` | % | `FeO2` |
| 8 | CO2 expirado | `%01.2f` | % | `FeCO2`; **0.00 = indisponível** |
| 9 | frequência respiratória | `%03d` | resp/min | `FR` |

Exemplo do documento: `0x03 "0042;072;0.68;0.31;0.26;10.20;16.84;4.82;015" CR LF`.
VE, VO2, VCO2 e FR saem **zerados** quando o ciclo não fecha.

### Comandos e sequência

| Cmd | O quê | Resposta |
|---|---|---|
| 0xA0 | estado (0 IDLE … 5 exame … 16 zeramento) | `0xB0` + número |
| 0xAE / 0xAF | modelo e versão / série | `0xBE "C0140"` / `0xBF` + 6 car. |
| 0xC0 | aquecimento (~20 s) | `0xD0` 0/1; fim em `0xF1 "0"` |
| 0xC1 | Autocal (ar ambiente) | `0xD1` 0/1; fim em `0xF1 "0"` |
| 0xC4 / 0xC5 | faixa de VE alta / baixa | **nenhuma** |
| 0xCB | inicia exame (respiração a respiração) | quadros 0x03; `1` se ocupado |
| 0xCF | encerra exame | zera a câmara e só então `0xF1 "0"` |

Sequência de exame do documento: **0xC0** → esperar 0xF1; **0xC1** → esperar
0xF1; **0xC4 ou 0xC5** conforme o paciente; **0xCB**; quadros; **0xCF** →
esperar 0xF1. Gascal (cilindro) com 0xC2 + argumento, sempre seguido de Autocal.

⚠️ **Nunca mande texto pelo fio.** `a`–`f` e `s` são comandos de fábrica, e **`X`
põe o MAG no bootloader** (só sai regravando ou desligando). ⚠️ Os comandos com
argumento (0xAB, 0xC2, 0xC6, 0xC7) **travam o MAG** até o argumento chegar: mandar
comando e argumento juntos.

### O que o B01.40 respondeu, e o que continua aberto

| Pergunta (seção deste documento) | Resposta do B01.40 |
|---|---|
| §1 calculado ou cru | **Calculado**: VO2 e VCO2 vêm prontos, por ciclo |
| §2 layout e unidades | Respondido (tabela acima). **Não traz FiO2** |
| §3 cadência | **Um quadro por ciclo respiratório**, só entre 0xCB e 0xCF |
| §4.1 sequencial | **Não há** |
| §4.2 falha do sensor | Não há campo; CO2 0.00 = indisponível; zeros = ciclo não fechou |
| §4.3 integridade | **Não há checksum** ("o enlace pressupõe cabo curto") |
| §5 calibração | Autocal (0xC1) e Gascal (0xC2) no MAG; coeficientes por 0xAB |
| §6 transporte | 115200 8N1, TTL 3,3 V (confirma 31/08) |
| §7.1 ar ambiente | Fora do exame **não há telemetria** |
| A. STPD/ATPS/BTPS | **Não diz. Aberto** |
| B. validade da calibração | **Não diz. Aberto** |
| D. recusas | `"1"` = ocupado; o formato da recusa do 0xCB e do 0xCF não é explícito. **Aberto** |

**Novas perguntas ao fornecedor (26/11/2026):**
1. Condição do gás de VO2, VCO2 e VE (STPD, ATPS ou BTPS). É a de maior peso:
   ler um pelo outro erra o VO2 de 11 a 23 %.
2. Dá para incluir a **FiO2** no quadro? A IHM tem alarme, gráfico e motivo de
   amostra com ela.
3. Dá para mandar VO2 e VCO2 com **três casas** (ou em mL/min)? Com duas, o
   degrau é 10 mL/min: 4 % de um VO2 de repouso de 250 mL/min.
4. A recusa do 0xCB vem como `0xDB "1" CR`? E a do 0xCF ("nada em curso")?
5. Quanto dura o Autocal, e qual é o tempo do **desligamento por inatividade**?
6. VE é inspirado ou expirado?
7. Por quanto tempo a calibração vale, e o MAG avisa quando vence?
8. Quanto dura o **zeramento da câmara** depois do 0xCF, até o 0xF1 "0"? A IHM
   espera até 60 s (01/12/2026). E, zerando, o que responde a um 0xCF?

### O que o firmware fez em 26/11/2026

- Fila de recepção em `App/magRx.c` (C puro, testada no simulador), com
  **marca de corte** no lugar de byte com erro de quadro, ruído ou paridade, e
  no buraco de fila cheia.
- Leitor do protocolo em `App/magProto.c`: sincroniza pelo byte de início,
  descarta o texto de calibração, **formato estrito** (9 campos, só dígitos,
  ponto e sinal, até 3 casas), números lidos em milésimos inteiros, **sem
  `strtod`** (que pode chamar o `malloc`, e o `_sbrk` agora para o aparelho).
- Backend `App/magSensor.c`: L → mL, L/min → mL/min; CO2 0.00 e ciclo não
  fechado saem com `fault`; **FiO2 suposta de 20,93 %, provisória** (decisão
  do RT em aberto); sequencial nosso, um por quadro.
- `mag.c` lê as respostas e conta recusas, "voltei a IDLE", comandos
  desconhecidos e o estado informado pelo 0xA0. **O fluxo ainda não muda por
  causa delas**: os 40 s às cegas continuam, e a sequência completa (0xC0,
  0xC1 até o 0xF1, faixa de VE, 0xCB) é o passo seguinte.
  > **Mudou em 01/12/2026** (só no `DEMO=0`, onde `magEsperaConfirmacao(true)`
  > é ligado): duas respostas passaram a mexer no fluxo. Depois do 0xCF, o
  > 0xCB seguinte espera o **0xF1 "0"** (o MAG terminou de zerar; teto de
  > 60 s, `MAG_ZERAMENTO_MAX_MS`, e aviso se ele não vier), e o botão diz
  > "Aguarde, zerando". E o **0xDB "1"** até 5 s depois do 0xCB, sem quadro
  > nenhum do exame, desfaz o início (`MAG_RECUSA_JANELA_MS`). Além disso,
  > quadro de exame com o kit fora de exame reenvia o 0xCF
  > (`MAG_REENVIA_FIM_MS`). Continua igual: os 40 s da calibração são pelo
  > relógio, e não pelo 0xF1; o 0xC0 e a faixa de VE não são emitidos.
  > Conferido em `HM_BL/Application/App/mag.h` e `mag.c` em 02/12/2026.
- O build `DEMO=0` passou a instalar o backend do MAG, a memória em RAM e o
  tique de 500 ms dos sensores.
- O "pedir amostra" (0xEB do documento antigo) saiu: não existe no B01.40.

**Riscos que o documento revela**, para a eletrônica e para o fluxo:
- O **TX do nosso lado flutua** no reset e na gravação; o MAG pode ler lixo
  como comando, e `X` o põe no bootloader. Na placa do produto, resistor de
  puxada para 3,3 V no TX (e no RX, R16-35).
- O MAG **não tem timeout**: se o nosso aparelho reiniciar no meio do exame,
  ele segue publicando. No arranque, consultar 0xA0 e, se em exame, mandar 0xCF.
- Um quadro por respiração: com FR 10 é um a cada 6 s, e o `SENSOR_TIMEOUT_MS`
  de 3 s acusaria enlace caído o tempo todo. A saída que o protocolo permite é
  consultar 0xA0 a cada 1 a 2 s como batimento do enlace (também mantém o MAG
  longe do desligamento por inatividade). O batimento **ainda não foi feito**; em
  30/11/2026 o valor passou a valer 2,5 respirações, com teto de 15 s (decisão
  do RT), e o alarme deixou de piscar no exame.

---

## ⚠️ ATUALIZAÇÃO DE 14/10/2026 — seis semanas sem o formato dos dados

O formato dos quadros de dados foi prometido para **01/09/2026** e não chegou.
Enquanto ele não chega, **nenhum dado real do MAG4 aparece na tela**: o
firmware só conversa os três comandos (§ abaixo) e guarda os bytes recebidos sem
interpretá-los. Tudo o que a IHM mostra hoje é dado de demonstração.

Continuam abertas as seções 1 a 5 e 7. Depois de 17/08 surgiram mais quatro
perguntas, que dependem do MAG4 e não da IHM:

**A. Condição do gás.** Os volumes e fluxos que o MAG4 entrega estão em STPD,
ATPS ou BTPS? A correção de Haldane e a conversão para VO2 dependem disso.
- [ ] STPD   - [ ] ATPS   - [ ] BTPS   - [ ] Outra: ______________

**B. Validade da calibração.** Por quanto tempo uma calibração vale? O MAG4
avisa quando ela venceu, ou a IHM conta o tempo?
Resposta: ______________________________________________

**C. Leitura de ar ambiente** (máscara fora, no cadastro e na calibração). O MAG4
publica VO2 e VCO2 zero, **negativos**, ou não publica? (Ver também 7.1.) Hoje a
IHM não calcula RQ nem gasto energético com VO2 abaixo de 1 mL/min, mas ainda não
recusa valor negativo na entrada: depende desta resposta.
Resposta: ______________________________________________

**D. Recusa de comando.** Se o MAG4 não puder cumprir `0xC1`, `0xCB` ou `0xCF`
(aquecendo, já calibrando, sem gás), ele responde alguma coisa? O quê? Hoje
qualquer resposta é descartada, e a calibração mostrada na tela sempre aprova.
Resposta: ______________________________________________

---

## ⚠️ ATUALIZAÇÃO DE 29/08/2026 — o protocolo chegou, e há um conflito

**O documento "Protocolo da Comunicação MAG I" foi recebido**, e uma primeira
camada já está implementada em `HM_BL/Application/App/mag.c`, testada
byte a byte (29 casos no simulador). O que está abaixo continua valendo como
pergunta de **conteúdo** — o protocolo diz como conversar, não o que os números
significam.

### O que o protocolo define

| grupo | nós (RASP) | ele (MAG) |
|---|---|---|
| reconhecimento | `0xA0`–`0xA2` | `0xB0`–`0xB2` |
| estado | `0xC0`–`0xCA` | `0xD0`–`0xDA` |
| comandos | `0xE0`–`0xEF` | `0xF0`–`0xFF` |

Toda mensagem termina em **CR (`0x0D`)**.

Os comandos que o firmware emite hoje: `0xE2` autocalibração, `0xEA` inicia
exame, `0xED` encerra. Mais `0xEB`, pedir amostragem contínua, implementado mas
ainda não usado — só faz sentido com o analisador respondendo.

### ✅ O conflito, resolvido em 31/08/2026

O documento dizia `0xE2` / `0xEA` / `0xED`. Por mensagem vieram outros. Quem
conhece o módulo decidiu, e a decisão inclui o documento:

> *"comandos são só 3 — `0xC1` inicia calibração e aguarda 40 seg, `0xCB` inicia
> exame, `0xCF` finaliza exame. Só isto. Vamos arrumar assim **até arrumarem o
> documento do protocolo**."*

Ou seja: **o documento está errado e será corrigido.** Valem os três, e só eles.
Já estão no `mag.h`, e os testes passaram a guardar o valor com literal — antes
comparavam a constante contra ela mesma, o que mantinha tudo verde a qualquer
troca de `#define`.

> ⚠️ **A estranheza fica registrada de propósito**, porque é ela que explica por
> que o documento vai mudar: `0xC1` cai na faixa que o próprio documento chama
> de **estado** (`0xC0`–`0xCA`) e lá significa *"RASP PRONTA"*; e `0xCB`/`0xCF`
> não caem em faixa nenhuma dele — ficam no vão entre `0xCA` e `0xD0`. Quem
> ler só o documento vai achar que o firmware está errado. Não está.

**`0xEB` (amostragem contínua) não está entre os três** e segue sem ser
emitido. Se o MAG mandar dados sozinho, o comando não precisa existir.

### O que ainda falta, e é o assunto original deste documento

O protocolo resolve o **transporte**. Continua em aberto o que as tabelas de
dados trazem — VO2/VCO2 calculados, ou sinal cru para integrar aqui. É a
pergunta das seções seguintes, e ela **não foi respondida** pelo documento
recebido.

---

## Por que este documento existe

O firmware da IHM está pronto para consumir dados de sensor **desde 09/08/2026**,
atrás de uma interface trocável (FW06). Falta uma coisa só: **saber o que o MAG4
entrega.**

A pergunta está em aberto há semanas na forma "valores calculados ou dados
brutos?", e ela decide muito mais que um parser:

> **Se o MAG4 entregar sinal cru**, alguém precisa implementar detecção de ciclo
> respiratório, integração de fluxo, correção de Haldane e equação de Weir.
> **Isso não existe no código e não foi dimensionado nas horas de
> "Desenvolvimento da aplicação".**
>
> A recomendação técnica é que esse processamento fique **no microcontrolador
> que está junto dos sensores** — ele tem o sinal na taxa original, sem passar
> por serial, e é onde a calibração dos analisadores já mora.

Cada semana sem resposta é uma semana em que a integração pode estar sendo
preparada sobre uma suposição errada.

**Pedimos que este documento volte preenchido**, mesmo que parcialmente. Campo
respondido "não sei ainda" é informação útil; campo em branco não.

---

## 1. A pergunta que decide o resto

**1.1 O MAG4 entrega VO2 e VCO2 já calculados?**

- [ ] **Sim** — valores prontos, em unidade fixa, uma amostra por quadro.
- [ ] **Não** — entrega sinal cru (fluxo e frações instantâneas) e o cálculo é da IHM.
- [ ] **Parcialmente** — descrever: ________________________________________

**Se a resposta for "não" ou "parcialmente", as demais seções mudam de
significado e precisamos conversar antes de qualquer implementação.** O restante
deste documento assume "sim".

---

## 2. O quadro que a IHM já sabe consumir

A aplicação tem um dono único da leitura (`sensors.c`), e a estrutura abaixo é
**o que a tela e o arquivo de exame consomem**. Ela não precisa ser o formato do
seu quadro serial: a conversão é feita no nosso lado, no *backend*. O que
precisamos saber é **como converter**.

| Campo | Unidade que a IHM usa | Faixa que consideramos plausível | O MAG4 entrega? | Em que unidade? |
|---|---|---|---|---|
| `VO2` | **mL/min** | 30 a 1200 | [ ] | ____________ |
| `VCO2` | **mL/min** | — | [ ] | ____________ |
| `FiO2` | **%** (0-100) | 15 a 100 | [ ] | ____________ |
| `FeO2` | **%** (0-100) | — | [ ] | ____________ |
| `FeCO2` | **%** (0-100) | — | [ ] | ____________ |
| `VE` | **L/min** | — | [ ] | ____________ |
| `VT` | **mL** (inteiro) | — | [ ] | ____________ |
| `FR` | **irpm** (inteiro) | — | [ ] | ____________ |

> ⚠️ **Unidade errada é o defeito mais caro desta lista**, porque não trava nada
> e não parece defeito: VO2 em L/min em vez de mL/min faz o gasto energético sair
> **mil vezes menor** e ainda assim plausível para quem não conferir. Por favor
> preencha a coluna de unidade mesmo quando ela coincidir com a nossa.

**2.1 O que a IHM NÃO espera receber, porque calcula:**

- **RQ** = VCO2 / VO2
- **REE** = `(3,941 × VO2 + 1,106 × VCO2) × 1,44` — Weir abreviada, sem o termo
  de nitrogênio urinário (erro abaixo de 2%, e coleta de 24 h não acontece à
  beira do leito).

Se o MAG4 também calcular esses dois, diga — usaremos os seus e descartaremos o
nosso cálculo, para não existirem duas respostas para o mesmo número.

- [ ] O MAG4 também entrega RQ e/ou REE. Quais: ______________________________

---

## 3. Cadência

**3.1 De quanto em quanto tempo o MAG4 publica um quadro?**

Resposta: __________ ms

O que já está implementado do nosso lado, para calibrar a expectativa:

- A aplicação **processa** a cada 500 ms.
- A aplicação **grava** no arquivo de exame a cada 10, 30 ou 60 s, à escolha do
  operador — a gravação é independente da taxa de chegada.
- **Não precisamos de taxa alta.** Um quadro por segundo já é folgado. Taxa
  muito acima disso só aumenta tráfego e consumo sem melhorar a medida.

**3.2 O quadro é enviado espontaneamente (*streaming*) ou sob requisição?**

- [ ] Espontâneo, em intervalo fixo
- [ ] Sob requisição da IHM (*polling*)
- [ ] Outro: ______________________________

> Preferimos **espontâneo**. Nosso laço já trata "não há quadro novo" como
> condição normal, e polling acrescenta um caminho de falha (requisição perdida)
> sem benefício.

---

## 4. Como saber que o enlace está bom

Estes três campos já existem na nossa estrutura e alimentam a tela de serviço e
o sistema de alarmes. **Se o quadro não os trouxer, perdemos supervisão de
enlace** — e no lugar dela sobra só o silêncio total, que demora a ser notado.

**4.1 Sequencial de quadro**

- [ ] O quadro tem um contador sequencial que incrementa a cada envio
- Tamanho do campo: ______ bits, e o que acontece ao estourar: ______________

> Para que serve: distinguir três estados que parecem iguais na tela — enlace
> saudável, enlace **vivo mas parado** (mesmo número repetido) e enlace mudo.
> Sem sequencial, um MAG4 travado publicando o último valor é indistinguível de
> um paciente estável.

**4.2 Indicação de falha do próprio sensor**

- [ ] O quadro tem um campo que diz "não confio no que medi"
- Como é codificado: ______________________________

> É diferente de valor implausível, e a IHM trata os dois de forma diferente:
> falha declarada pelo sensor vira alarme técnico de **prioridade alta**
> (medida impossível); valor fora de faixa fisiológica vira alarme de
> **prioridade média** (medida duvidosa).

**4.3 Integridade do quadro**

- [ ] CRC / checksum. Qual polinômio ou algoritmo: ______________________
- [ ] Delimitador de início e fim: ______________________
- [ ] Comprimento fixo ou variável: ______________________

**4.4 Tempo máximo de silêncio aceitável**

A IHM declara o enlace caído após **3 s** sem quadro, e isso levanta alarme
técnico de prioridade alta. O valor é nosso e pode ser mudado — mas precisa ser
maior que o intervalo normal de publicação com folga confortável.

- [ ] 3 s serve
- [ ] Deveria ser: __________ , porque ______________________________

---

## 5. Calibração — de quem é?

A IHM tem uma tela de fatores de calibração dos analisadores, com os 12 fatores
do equipamento de referência (COSMED Q-NRG): trimmers, ganhos, linhas de base de
O2 e CO2, pressões e ar ambiente lido na última calibração. Desde 14/08/2026 a
aplicação grava esses fatores com verificação de integridade. **No simulador eles
sobrevivem ao reinício; no kit de desenvolvimento ainda ficam em RAM**, porque o
meio não volátil depende da eletrônica do produto (correção de 14/10/2026: o
texto anterior dizia que já sobreviviam, sem essa ressalva).

O que não está decidido é quem os produz.

**5.1 O procedimento de calibração com gás de referência roda onde?**

- [ ] No MAG4 — a IHM apenas exibe os fatores resultantes
- [ ] Na IHM — precisamos de comandos para conduzir o procedimento
- [ ] Não definido

**5.2 Se roda no MAG4, como a IHM recebe os fatores?**

- [ ] No mesmo quadro periódico
- [ ] Sob requisição
- [ ] Outro: ______________________________

**5.3 O MAG4 sabe quando foi calibrado pela última vez?**

- [ ] Sim, e informa a data/hora
- [ ] Não — nesse caso a IHM carimba a data em que recebeu os fatores

> Isso importa porque a tela de serviço mostra "última calibração" e a norma
> trata calibração vencida como condição de alarme. Hoje o campo existe e
> **ninguém o preenche**, então o equipamento diz "nunca calibrado", que é
> verdade e é o comportamento seguro.

---

## 6. Transporte

Registrado aqui porque afeta o mesmo trabalho, e a recomendação já foi enviada
antes sem retorno.

**6.1 Serial direta entre o MAG e o STM32U5, sem FTDI.**

- [x] **Confirmado de viva voz em 31/08/2026** — "o dev kit tem saída RX TX,
      pode usar aquela para comunicar com o MAG"
- [ ] Haverá FTDI no caminho

> ⚠️ **O alvo é a MAG ANTIGA, de `ATxmega` — não a do Nordic.** Este item foi
> escrito supondo o Nordic; a unidade que se quer usar é a anterior. Muda a
> pergunta elétrica, e para melhor: o `ATxmega` é uma família de **1,6 a
> 3,6 V**, então a UART dele já sai no nível que os nossos pinos aceitam
> direto. *(Confirmar o `VDD` daquela placa mesmo assim.)*

**Como o MAG está montado, pelo que se sabe em 31/08:** um **CI de RS-232**
levando a conversa até a tela de outro equipamento, e um **FTDI** para
depuração. São três lugares de onde tirar a mesma serial, e eles não são
equivalentes:

| onde encostar | nível | serve? |
|---|---|---|
| **UART do `ATxmega`, antes do CI** | ≤ 3,6 V | ✅ **é o certo** — fio direto ao CN1, sem peça nenhuma |
| saída do CI de RS-232 | ±5 a ±15 V | ⚠️ só **com MAX3232** no meio; sem ele, mata o pino |
| o FTDI | USB | ❌ ver o parágrafo abaixo |

> Há um motivo **além** do elétrico para preferir a UART do `ATxmega`: se o
> RS-232 já conversa com a tela do outro equipamento, entrar nessa mesma linha
> é dividir barramento — dois falantes, colisão, e defeito que só aparece de
> vez em quando. Uma UART dedicada evita isso inteiro.

### ✅ Respondido em 31/08/2026, 21h18 — e resolve o item inteiro

> *"Na MAG tem como acessar UART antes do RS-232?"* — **"Tem sim."**
> E o microcontrolador é o **`ATxmega128A4U`**.

Com isso **cai o MAX3232**, cai o risco de queimar pino, e cai o problema de
dividir barramento com a tela do outro equipamento. É fio direto:

```
ATxmega TX  ──────>  CN1 pino 18   (PC11, nosso RX)
ATxmega RX  <──────  CN1 pino 16   (PC10, nosso TX)
GND         ──────   CN1 pino 15   (ou qualquer ímpar)
```

**Por que é seguro, com margem dos dois lados.** O `ATxmega128A4U` é família de
**1,6 a 3,6 V**, e o sufixo `U` é de USB, que exige 3,0–3,6 V — logo aquela
placa opera em 3,3 V. As margens sobram:

| sentido | quem entrega (mín. garantido) | quem exige | folga |
|---|---|---|---|
| **nós → MAG** | `VDDIOx − 0,4` = **2,9 V** (DS14102 T.94) | XMEGA `VIH` = **2,0 V**, limiar LVTTL (DS40002166A T.36-7) | **900 mV** ✅ |
| **MAG → nós** | XMEGA `VOH` = **2,4 V** a 2 mA (mesma tabela) | STM32 `VIH` = 0,7 × 3,3 = **2,31 V** (T.95) | **90 mV** ⚠️ |

> ⚠️ **A folga de volta é fina no papel — 90 mV — e vale saber disso antes de
> perder tempo procurando defeito no software.** Na prática ela é bem maior:
> os 2,4 V do XMEGA são garantidos **drenando 2 mA**, e uma linha de UART
> entregando a uma entrada CMOS drena microampères. Sem carga o próprio
> documento dá `0,94 × VCC` típico, isto é ~3,1 V, o que devolve ~800 mV de
> folga real.
>
> O `VIH` do STM32 também tem um valor **caracterizado** mais folgado —
> `0,5 × VDDIOx + 0,2` = 1,85 V — mas ele carrega a nota *"not tested in
> production"*. Para dimensionar, vale o garantido.
>
> **Consequência prática: não muda nada agora.** Mas se aparecer recepção
> intermitente, é aqui que se olha primeiro — e a causa provável seria carga
> extra no pino do XMEGA (LED, divisor, cabo longo), não o firmware.

> 📏 **A 115200, o cabo importa mais que esses milivolts.** Fio curto e o par
> com o terra junto. Se precisar de distância, aí sim volta a conversa do
> RS-232 — que existe justamente para isso.

**O que a MAG precisa configurar:** `115200`, 8 bits, sem paridade, 1 stop, sem
controle de fluxo. Igual ao nosso — já está no firmware.

> ⚠️ **Uma conferência de dez segundos antes de ligar**, porque ela também
> confirma que a ponta está no pino certo: medir o TX do `ATxmega` em repouso
> contra o terra. Tem de dar **≈ 3,3 V**. Se der 5 V há buffer no meio; se der
> negativo, é o lado do RS-232 e não a UART; se der 0 V, é outro pino.

> ✅ **Feito do nosso lado.** UART4 em `PC10`/`PC11`, em
> `HM_BL/Core/Src/mag_uart.c`. Compila e o transporte troca — conferido no
> opcode —, mas **nunca foi ligado num MAG**.
>
> 🔴 **Falta uma resposta para o fio não morrer.** "RS-232" nomeia duas coisas
> diferentes, e a escolha errada queima o pino:
>
> | o que sai do MAG | o que fazer |
> |---|---|
> | serial no nível do microcontrolador (3,3 V, ou 5 V) | **liga fio a fio** — os pinos são 5V-tolerantes |
> | RS-232 de verdade (±5 a ±15 V, num DB9) | **tem de haver um MAX3232 no meio** |
>
> O kit **não** tem transceptor — o data brief diz *"VDD at 3.3 V only"*. Em
> RS-232 de verdade a tensão negativa polariza o diodo de substrato: não é
> "talvez funcione", é dano. **Qual dos dois é?**

> O FTDI existia para falar com PC. Entre dois microcontroladores, ele
> transforma UART em USB e de volta em UART, sem ganho. Pior: **o driver *host*
> de FTDI não existe na biblioteca da ST** — seria desenvolvimento de risco. E
> ocupa o único controlador USB OTG, que precisamos livre para o pendrive de
> exportação de exames.

**6.2 Parâmetros da serial** — ✅ **respondido em 31/08/2026**

Velocidade: **115200** bps · Paridade: **nenhuma** · Bits de parada: **1**
· Controle de fluxo: **nenhum**

> Veio com foto da tela do terminal: *"Port: 4 115200 8N1 Non"*. Já está no
> firmware (`HM_BL_MAG_BAUD`), e o `Non` corresponde ao `UART_HWCONTROL_NONE`
> que já estava configurado.

**6.3 Isolamento galvânico** na linha serial entre os módulos, exigido pela
IEC 60601-1 conforme a topologia de alimentação.

- [ ] Previsto
- [ ] A definir

---

## 7. O que acontece nos casos ruins

Estes não são detalhes: são o que separa um equipamento que falha visivelmente
de um que informa errado em silêncio.

**7.1 Sensor desconectado do paciente (circuito aberto), com o MAG4 saudável.**
O que o quadro traz? _______________________________________________

**7.2 Durante o aquecimento dos analisadores** (o Q-NRG pede 20 min), o MAG4
publica quadros? Eles vêm marcados de alguma forma?
_______________________________________________

**7.3 Se um analisador falhar e o outro não**, há como saber qual?
_______________________________________________

---

## 8. Resumo do que precisamos para começar a integração

Em ordem de bloqueio:

| # | Item | Sem isso |
|---|---|---|
| 1 | Resposta da seção 1 (calculado ou cru) | Risco de escopo não dimensionado; pode invalidar o planejamento |
| 2 | Layout do quadro e unidades (seção 2) | Não há parser possível |
| 3 | Sequencial, falha e CRC (seção 4) | Há parser, mas sem supervisão de enlace |
| 4 | Cadência (seção 3) | Ajuste fino; assumimos 1 Hz e corrigimos depois |
| 5 | Calibração (seção 5) | A tela existe e fica sem dados; não bloqueia a medida |

**Os itens 1 e 2 bloqueiam.** Os demais podem vir depois, em ordem.

---

## 9. O que já está pronto do nosso lado

Para deixar claro que o pedido não é para começar do zero:

- **A interface de entrada existe** e é trocável: um `init`, um `poll`, um
  `deinit`. Hoje o simulador implementa os três e o equipamento inteiro roda
  sobre ela — cadastro, calibração, monitoração, gravação, exportação.
- **A supervisão de enlace existe**: contagem de quadros, contagem de perdas por
  buraco no sequencial, tempo desde o último quadro, e alarme técnico ao
  estourar o silêncio. Tudo visível na tela de serviço.
- **A validação de plausibilidade existe**, independente do que o sensor diz de
  si: VO2 de 30 a 1200 mL/min, RQ de 0,60 a 1,30, FiO2 de 15 a 100 %.
- **O armazenamento e a exportação existem** e estão verificados de ponta a
  ponta no simulador: 1111 verificações automáticas e 41 telas capturadas, em
  14/10/2026 (eram 654 e 35 em 17/08).

O que falta é o tradutor do quadro serial. **Com as seções 1 e 2 respondidas,
ele é trabalho de dias, não de semanas.**

---

*Documento gerado a partir do estado real do firmware em 17/08/2026. As
unidades, faixas e tempos citados foram lidos do código, não de memória. Em
14/10/2026 foram conferidos de novo no código (500 ms, 3 s, as faixas de
plausibilidade) e continuam valendo.*
