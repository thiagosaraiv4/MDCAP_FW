# 08 — Verificação e rastreabilidade

| | |
|---|---|
| **Documento** | DOC-SW-08, Plano e relatório de verificação, com a matriz de rastreabilidade |
| **Cláusula** | IEC 62304 §5.5 (unidade), §5.6 (integração), §5.7 (sistema), §5.7.4 (rastreabilidade), §5.7.5 (registro dos testes) |
| **Base** | código e bateria da árvore do grupo 5 (primeira leva), de 13/10/2026; resultados de 24/09 a 08/10/2026 |
| **Situação** | os instrumentos e os resultados são reais e reproduzíveis. A matriz foi gerada do DOC-SW-03 |

## 1. Instrumentos

| Instrumento | Como roda | O que verifica | Camada |
|---|---|---|---|
| **Bateria de navegação e lógica** | `HM_BL_NAVTEST=<arquivo> QtLvgl.exe`, com `HM_BL_EXAMS` numa pasta vazia; sai com 0 se tudo passa | máquina de estados, alarmes, sensores, armazenamento, calendário, persistência de calibração, temas, toque geométrico, textos | simulador |
| **Captura de telas** | `HM_BL_SHOTS=<pasta> QtLvgl.exe` | as 43 telas em PNG 800×480, mais `heap.csv` com o uso de memória. **A conferência é por olho**: "38/38, código 0" diz que os arquivos saíram, e não o que mostram (§3, 06/10) | simulador |
| **Toque real do Windows** | `tools/toque-real-windows.py <exe> [modo]`, modos padrão, `--widgets`, `--saida`, `--barra`, `--nota`, `--usb`, `--arrasto`, `--abortar`. O `--arrasto` parte da tela 30 do roteiro de captura, que o simulador abre no arranque com `HM_BL_TOUR=30` | o toque pela pilha do Windows (`InjectTouchInput`), com o mouse como controle. `--nota`, `--arrasto` e `--abortar` rodam o mesmo percurso com o mouse e com o dedo, cada um num simulador novo | simulador no Windows |
| **Fidelidade ao desenho** | `tools/fidelidade-desenho.py` | geometria dos blocos contra os desenhos aprovados | captura |
| **Cor** | `tools/cor-de-curva.py`, `tools/tinta-sobre-preenchimento.py` | contraste WCAG e separação em daltonismo, com a cor como o painel RGB565 mostra | paleta |
| **Quiosque** | `tools/auditoria-quiosque.ps1 -Pacote <pasta>` | os `.bat` do pacote de apresentação | pacote extraído |
| **Compilação para o alvo** | `make` em `HM_BL/`, com o GCC do CubeIDE. É conferência independente: **o build oficial é o do CubeIDE** (DOC-SW-09 §3), sem prova de equivalência | que o firmware compila e liga, tamanho, warnings novos | ELF |
| **Controle negativo** | `python tools/controle-negativo.py tools/controles/<x>.py` | aplica uma sabotagem por build, roda a bateria, diz se algum caso do assunto pegou, restaura e confere o SHA-1 | simulador |
| **Controle negativo do toque real** | `python tools/controle-negativo-toque.py tools/controles/<x>.py` | o mesmo, rodando um modo do toque real no lugar da bateria: a regra desfeita tem de falhar com o mouse e com o dedo; o caminho do toque desfeito, só com o dedo. Inválido e abortado não contam como pega | simulador no Windows |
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

### 2.1 Por que o simulador serve de ambiente de teste, e até onde (§5.7.4)

- **Serve** para a lógica da aplicação: o simulador compila **a mesma árvore**
  `HM_BL/Application` que o firmware, sem cópia. Máquina de estados, alarmes,
  cálculos, armazenamento, telas e toque são o mesmo código-fonte.
- **Não serve** para o que está fora dessa árvore ou depende do alvo: o porte
  (`Core/Src`), a HAL, a GPU, o LTDC, as interrupções, o comportamento em
  falha, o tempo real, e as três bibliotecas de energia, que nem compilam no
  simulador (DOC-SW-06).
- **Diferenças conhecidas** entre os dois, que um resultado do simulador não
  cobre: DOC-SW-04 §9.
- **Consequência:** todo requisito cuja verificação é só no simulador está
  verificado **na aplicação**, e não no produto. A coluna "no alvo" do
  `RELATORIO_SW_FW.md` §3 diz o que falta.

Os registros de teste ainda não dizem **quem executou** cada rodada (§5.7.5):
hoje as rodadas são feitas pelo desenvolvimento assistido, sob o RT.

## 3. Resultados de 24/09 a 25/11/2026

**De 11 a 24/11: o que mudou de registro.** Até a revisão de 24/11 (D-10) este
parágrafo parava em 10/11, e o resto vivia só no ESTADO e nas pastas de bancada.
Cada rodada abaixo é a oficial do dia, com os nomes conferidos contra a anterior.

| Data | Bateria | Controles negativos pegos | No kit |
|---|---|---|---|
| 11/11 | 1448/0 | `bancada-2.py` | bancada 2: perfil por função (50 a 59 ms por página inteira) |
| 12/11 | — | — | bancada 3: invalidação das páginas escondidas (`d2f2380`) e rasgo nas trocas (`2a3e333`, `9686731`), vistos e medidos |
| 13/11 | 1450/0 e 1456/0 | `licencas-blocos.py` (B1, B2); `escalas-imagem.py` | bancada 4: ritmo do painel; as escalas como imagem levam a troca de gráficos de 31 para ~62 quadros/s |
| 14/11 | 1460/0 e 1465/0 | `brilho.py` (L1 a L4); `gesto-direcao.py` (T1 a T3) | brilho visto no painel |
| 17/11 | 1468/0 e 1473/0 | J1, J2 e K1 a K3; T1 a T5 | bancada 6: falta do núcleo, assert e GPU presa provocados por SWD, tela vermelha e LEDs; trava do gesto com o dedo do RT |
| 18/11 | 1473/0, 1493/0 e 1498/0 | `decisoes-rt.py` (11), `sem-medida.py` (14), `alarmes-armazenamento.py`, `resultado-janela.py` | bancadas 5 e 7: envio por lista da GPU e volta do contador (`9c4291e`); bancada 8: abertura vista fluida no build da sonda |
| 24/11 | 1504/0 (`a039fdc`), 1512/0 (exame ilegível, B-1 e B-2, `026564c`), 1514/0 (gravação atômica no simulador, B-4, `ae17463`), 1525/0 (plausibilidade, D-06, `d6d75b1`) e 1531/0 (sinalização de alarme, C-M4, `458ce35`) | `brilho.py` (L5, L6; L7 novo em `458ce35`), `alarmes-armazenamento.py` (K5, K6), `exame-ilegivel.py` (I1 a I6), `gravacao-atomica.py` (A1), `plausibilidade.py` (P1 a P10), `alarme-sinalizacao.py` (S1 a S6), todos pegos; âncoras dos 46 arquivos, 0 com problema. O caso de D-05 de `a039fdc` comparava o vetor de limites consigo mesmo (`auto` de vetor C copia o ponteiro) e passava sempre; corrigido em `458ce35`, com o L7 para essa checagem | nenhum: kit fora do PC |
| 25/11 | 1534/0 (Serviço, `e9434ae`), 1538/0 (C-B3, `154f2fc`), 1539/0 (B-3, `edf58e8`) e 1541/0 (B-7, `7e997e6`); numa rodada intermediária do B-7, 1540/1 com "heap: sete ciclos de uso nao perdem memoria", e a seguinte na mesma árvore 1541/0 (intermitente) | `servico-bancada9.py` V1 a V5 (o primeiro V2 passou verde e foi trocado), `brilho.py` L1 a L7 com âncoras novas, `disparo-fisiologico.py` X1 a X4, `recupera-tamanho.py` T1 e T2, `limites-repetidos.py` W1 (a primeira versão do caso passou verde pela checagem de faixa e foi refeita), todos pegos; âncoras dos 50 arquivos, 0 com problema | **bancada 9 no kit** (`D:\arquivo-capnografo\bancada-9\ROTEIRO.md`), em `458ce35` e `e9434ae`: passaram E1 a E6, K1, K2, K3, K6, K7 (pool), K9, K10 e K12; **K5 falhou** (relógio +0,954 %, P-45); K8 confirma o resíduo do P-02 (IRQ sem tratador congela sem tela vermelha); E7 não feito |

O `arrasto-toque.py` é do arnês de toque real e ainda não rodou pelo
`controle-negativo-toque.py`. Os detalhes de cada dia estão no ESTADO e em
`D:\arquivo-capnografo\bancada-1` a `bancada-8`.

**10/11: primeira sessão no kit (STM32U5G9J-DK2 ligado ao PC de desenvolvimento), com o
RT na frente dele.** Medido por SWD com `tools/bancada-desempenho.py`, sem parar o
processador; medidas em `D:\arquivo-capnografo\bancada-1\medidas.csv`, com os binários,
os `.elf` e as telas baixadas. No `0813f7b` (B0), 77 % do quadro cheio era o
`stb_truetype` rasterizando letra: 200 ms para redesenhar a tela inicial. Sem GPU
(`LV_NEMA=0`) e com `-O2` o número não mudou, e sem o esmaecimento o pior quadro não
caiu. Com cache de bitmap e de métrica em `Application/Fonts/tt_font.c` (B12, `.bin`
SHA-1 `b6658560`; o gravado ao fim é o B13, `16e42e69`, com a recusa de caixa diferente e os mesmos números): quadro cheio em 24,9 ms; tela inicial parada com pior quadro de
28 ms; troca de página com pior quadro de 63 a 92 ms (eram 283 a 350). **O critério do
roteiro (55 quadros/s, nenhum quadro acima de 33 ms) não foi atingido:** sobram a
monitoração com os gráficos (91 a 93 ms) e a abertura de exame com os melhores minutos,
em que o laço fica 246 ms sem desenhar (AUD-CORE-APP-020). Impressão do RT: "um pouco
mais fluida que a primeira". R16-05 medido: de 730 a 4.800 submissões da GPU por
segundo, a numeração de 24 bits volta entre 1 e 6,4 h. Defeito visto só no kit e
corrigido: símbolos do teclado como retângulos pretos (DOC-SW-06, S-01). No simulador:
sete casos novos, "cache de glifo: …" (`runCacheDeGlifoTests`); rodada oficial 1409 ok
/ 0 falhas, 0 sumiram e 6 novos (`navtest-1409-cache-glifo-oficial.log`), feita ANTES do
sétimo caso e da recusa de caixa diferente; depois deles, 1410 ok / 0 falhas só sem janela; 41 capturas,
iguais às do build sem cache tiradas no mesmo dia sem janela, e 13 diferentes da
referência de 31/10 só pela data (abertas a 08 e a 23; nova referência
`tiros-20261110-cache-glifo`). Seis controles negativos do cache (`tools/controles/cache-glifo.py`, G1 a G6), sem janela, todos pegos pelo caso esperado; no primeiro ensaio G1 e G3 derrubavam o simulador em vez de falhar num caso, e por isso a função passou a recusar caixa diferente da pedida. Os controles antigos não foram repetidos; as âncoras de todos conferem. Firmware com os 7 avisos de sempre; o `.bss`
cresceu 131 KB pelos caches. Não medidos: painel e teclado, lista e digitação (C4 a C6).

**31/10, noite: achados baixos sem decisão.** AUD-030 a AUD-034, AUD-037 a AUD-041
e AUD-043. Os casos entraram ANTES das correções: 17 falhas (`navtest-baixos-vermelho.log`),
das quais 16 da regra e 1 controle que dependia do 032. Uma expectativa minha estava
errada (resultado "predito indisponível", e não `--`) e foi corrigida. Resultado: 1403
ok / 0 falhas na **rodada oficial**, na plataforma normal (`navtest-1403-aud-baixos-oficial.log`),
0 sumiram e 32 novos contra os 1371. 30 controles negativos, sem janela, todos pegos pelo caso esperado: os 19 novos (B1 a B19), L4 e C5, com âncora nova, e os antigos dos caminhos alterados (P10, P11, P12, P19, P20, L3, L6, L7, L8); os demais controles antigos não foram repetidos, e as âncoras de todos conferem.
Capturas na plataforma normal: 41, com 7 diferenças contra `tiros-20261031-aud-p1`, as
mesmas da rodada sem janela. Abertas 14-info e 32: nos gráficos só a hora do rodapé, e
na 14 a variação em `0%`, e não `--`, porque o Info agora acompanha a medida. Nova
referência: `tiros-20261031-aud-baixos`. Firmware pelo Makefile: 518.076 B de código, `.bss` 2.474.816 B;
`DEMO=0` 515.908 B, 7 avisos. **Placa: pendente.**

**31/10: prioridade 1 da auditoria e achados médios sem decisão.** Os casos
entraram ANTES das correções: 28 falhas no código de 30/10, entre elas o
"R16-07: …", que passou a arrancar na ordem do aparelho. Na segunda leva, 14
falhas: 9 sumiram com a correção, e 5 eram montagem minha (`navtest-p2-vermelho.log`):
três da equação, que rodavam sem backend de ajustes e foram refeitos (quem prova
a regra são os controles M10 a M13), um caso inválido, retirado, e o piso de heap,
que era chute. Resultado: 1371 ok / 0 falhas na plataforma normal, 0 sumiram e 61 novos (`navtest-1371-aud-medios-oficial.log`), os 1310 de 28/10 conferidos pelo nome.
Controles negativos (`tools/controles/auditoria-p1.py` e
`auditoria-medios.py`): 37 sabotagens novas pegas (23 em `auditoria-p1.py`, 14 em `auditoria-medios.py`), mais 13 antigas refeitas.
Capturas na plataforma normal: 41, das quais 24 idênticas à referência de 28/10,
7 só com a data do dia e 10 gráficos com o rodapé novo, as 17 abertas; referência
nova em `tiros-20261031-aud-p1`. Firmware pelo Makefile: 516.604 B de código
(+896 B), `.bss` 2.474.832 B (+16 B), os 7 avisos de sempre; `DEMO=0` compila
(514.436 B de código).
**Heap do LVGL medido:** 20 ciclos de uso sem vazamento (6.857 a 6.865 blocos),
mas só 43 KB livres de 465, com maior bloco de 15 KB e pico de 448 KB, em ponteiro
de 8 bytes; a placa não foi medida. Os casos "heap: …" guardam os dois, provados
pelos controles M15 e M16. Vazamento grande não chega a eles: tirar o
`lv_obj_delete_async(kb)` do painel do nitrogênio esgota o pool antes e a bateria
cai sem registro (136 B livres, assert do LVGL ao criar o teclado).
**Placa: pendente.**

**30/10: auditoria de `Core` e `Application/App`, sem mudança de código.** Sobre o
`c856017`: 58 achados, quatro altos (`HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md`).
**Muda o que esta seção dizia:** o caso "R16-07: …" passava numa ordem de arranque
que o aparelho não usa, e o aviso da D-14 não atua no arranque real. Sete achados
foram reproduzidos em cópia do simulador, com controle; bateria com verificação de
comportamento indefinido: 1310 ok / 0 falhas, 0 deteções, com controle positivo;
`-fanalyzer` em 51 fontes C, nenhum aviso. Conferência contra DS14102, UM3223,
ES0595 e RM0456 e o passo a passo das reproduções: DOC-SW-14. **Nenhum achado foi
corrigido.** Nada disso rodou na placa.

**28/10, madrugada: D-20, o PROT pelo nitrogênio urinário digitado.** Bateria
**1310 ok / 0 falhas** na plataforma normal, duas vezes: os 1262 de antes
conferidos pelo nome, e os 48 novos ("D-20: …", `runProteinaTests()`). Os números
esperados foram calculados fora do firmware, em Python, com as mesmas
constantes. Firmware pelo Makefile, numa cópia limpa: 515.708 B de código
(+5.296 B sobre o `d64474f`), `.bss` 2.474.816 B (+80 B), os 7 avisos de sempre.

- *Controle negativo:* 31 sabotagens em `tools/controles/proteina.py`, todas
  pegas pelo caso certo, e as quatro antigas re-ancoradas em `substrates.c` (S1,
  S3 e S5 do `substratos.py`, A11 do `grupo3a.py`), pegas. Na primeira rodada,
  seis não compilaram (o exe preso; o `sim-construir.sh` passou a tentar de
  novo), duas derrubaram a bateria antes do registro (os auxiliares mexiam no
  painel já fechado; agora não mexem, e isso só muda o caminho que derrubava),
  e duas passaram verde por erro da sabotagem ou guarda dupla: o N17 tirava um
  flag que a célula já tem, e virou duas sabotagens; no N9 o crc também recusava
  o v2, e o arquivo forjado passou a trazer o crc que a leitura errada conferiria.
- *Arquivos forjados:* um v2 byte a byte, com a área de notas e 36 amostras,
  lido sem o nitrogênio e recusado sem mudar um byte; o cabeçalho v3 lido cru
  do arquivo, com o crc conferido fora do `examStore`.
- *Toque do Windows:* o painel aberto pelo toque no arco, os dígitos, o
  Salvar, a recusa fora da faixa e o Remover, com janela e as guardas do toque
  real; fotos olhadas.
- *Capturas:* 41, comparadas com as de 17/10 (`tiros-20261017-lote3b1`): 13
  mudaram, todas olhadas: sete pela fileira de arcos (o PROT em "--", os outros
  quatro com os mesmos números), o resultado (a linha da composição e o quarto
  botão) e cinco só pela data. Referência nova em `tiros-20261028-d20`.
- *O que não cobre:* as constantes clínicas (a conferir pela equipe); o
  teclado do painel no toque do painel de verdade; o firmware na placa.

**17/10, madrugada, perto das 4 h: R16-28, R16-29, R16-30 e R16-36.** Bateria **1262 ok / 0
falhas** na plataforma normal, duas vezes: os 1253 de antes conferidos pelo
nome, e os novos ("R16-28: …", "R16-29: …", "R16-30: …", "R16-36: …").
Firmware pelo Makefile: 510.092 B de código, `.bss` 2.474.688 B, nenhum
warning novo.

- *Controle negativo:* 8 sabotagens, todas pegas, sem janela
  (`tools/controles/grupo3b2.py`).
- *Arquivos forjados:* o cabeçalho com o nome sem terminador e o sexo 7, e
  amostras com VO2 e REE NaN, escritos direto no armazenamento do simulador,
  com o CRC refeito pelo `crc32()` do projeto.
- *Capturas:* as 41 capturas iguais às do grupo 3b1 (`tiros-20261017-lote3b1`), fora o relógio: o teto do rasterizador não mudou nenhum pixel das telas do roteiro, e a referência continua aquela.
- *O que não cobre:* um setor estragado de verdade. No firmware de
  demonstração os exames ficam numa piscina em RAM (`demo_backends.c`), e a
  memória do produto ainda não existe.

**17/10, madrugada, mais tarde: R16-20, R16-21, R16-23, R16-24 e R16-25.** Bateria **1253 ok
/ 0 falhas** na plataforma normal, duas vezes: os 1242 de antes conferidos
pelo nome, e os novos ("R16-20: …", "R16-21: …", "R16-23: …", "R16-24: …",
"R16-25: …"). Firmware pelo Makefile: 509.916 B de código, `.bss` 2.474.688 B,
nenhum warning novo.

- *Controle negativo:* 13 sabotagens, todas pegas, sem janela: as de
  `tools/controles/grupo3b1.py` e o S6 do `substratos.py`, cuja âncora a cor
  do RQ arredondado mudou.
- *Ganchos novos no armazenamento do simulador:* tentativas de escrita
  contadas, falha de escrita que mantém a criação do arquivo, e contagem dos
  arquivos de exame.
- *Capturas:* as 41 capturas comparadas com as do grupo 3a (`tiros-20261017-lote3a`): mudou só a 22, o resultado, olhada: a janela passou de "00:00 - 04:50" a "00:10 - 05:00", porque a primeira amostra do exame do roteiro está gravada em 10 s, e a tela agora mostra os instantes gravados, os mesmos da tabela do CSV. Referência nova em `D:/arquivo-capnografo/referencias/tiros-20261017-lote3b1`.
- *O que não cobre:* um atraso de verdade do laço no alvo (no simulador o
  laço parado é um `examTimerTick(35000)`), e a planilha de verdade: o CSV foi
  conferido pelo texto, e não aberto no Excel.

**17/10, madrugada: R16-19 (D-16), R16-22 (D-17), R16-26 (D-18) e R16-27 (D-19).**
Bateria **1242 ok / 0 falhas** na plataforma normal, duas vezes: os 1219 de
antes conferidos pelo nome, e os novos ("R16-19: …", "D-16: …", "R16-22: …",
"D-17: …", "R16-26: …", "D-18: …", "R16-27: …", "D-19: …"). Firmware pelo
Makefile: 509.460 B de código, `.bss` 2.474.688 B, nenhum warning novo.

- *Controle negativo:* 17 sabotagens, todas pegas, sem janela: as 11 de
  `tools/controles/grupo3a.py` e, de novo, as do `substratos.py`, porque o
  P-12 passou a esperar 33 % de carboidrato em RQ 0,80 (a reta dava 32).
  **O A4 passou verde na primeira rodada.** Ele faz a faixa vazia não esquecer
  o leiaute do "+N", e o caso apagava tudo logo depois do laço dos três
  idiomas: a volta ao português trocava o ponteiro da mensagem e refazia o
  leiaute de qualquer jeito. Com um redesenho em português antes de apagar, o
  A4, repetido sozinho, foi pego (as outras dez são de casos que vêm antes).
- *O que a bateria mudou de caso antigo:* o RS-ALM-07 compara a faixa com a
  mensagem aceitando o começo dela com reticências, que o LVGL escreve no
  próprio texto do rótulo; a sequência de persistência que salva logo depois
  de começar espera o segundo da trava; o P-12, a fração da energia.
- *Achado no caminho:* com largura fixa e altura livre, o LVGL 9 quebra a
  faixa em duas linhas, por cima da borda da barra. O RS-ALM-07 acusou nas 41
  telas, e um registro provisório mostrou a faixa de y = -5 a 44. Com "+N" a
  faixa tem a altura de uma linha.
- *Capturas:* as 41 capturas comparadas com as da noite de 16/10 (`tiros-20261016-lote2b`): mudaram doze, todas olhadas. Seis pelos arcos de substrato (02, 03, 14, 27, 34 e 40: em RQ 0,78, GORD 74 % e CARB 26 % passaram a 73 % e 27 %, o que a tabela de Lusk dá), e sete só pela data, que passou da meia-noite e a máscara não cobre (06, 08, 14, 17, 22, 23 e 38). Nenhuma faixa de alarme do roteiro tem "+N": lá há um alarme por vez. Referência nova em `D:/arquivo-capnografo/referencias/tiros-20261017-lote3a`.
- *O que não cobre:* o toque real no painel (a trava foi vista pelo evento do
  botão, com o relógio do LVGL adiantado); e os coeficientes das equações de
  predito, que seguem sem conferência por profissional da área.

**16/10, noite: R16-11 (D-15), R16-09 (D-11) e R16-18 (D-12).** Bateria
**1219 ok / 0 falhas** na plataforma normal, duas vezes: os 1189 de antes
conferidos pelo nome, menos dois do RS-FLX-01 que a D-12 renomeou ("retomar
leva FINISHED a READY" virou "retomar mantem FINISHED (D-12)", e "de READY grava
de novo", "de FINISHED, Novo exame grava de novo"), e os novos ("R16-11: …",
"D-15: …", "R16-09: …", "D-11: …", "R16-18: …", "D-12: …", e um "P-25: …").
Firmware pelo Makefile: 508.756 B de código, `.bss` 2.474.672 B, nenhum
warning novo.

- *Controle negativo:* 20 sabotagens, todas pegas, sem janela:
  `tools/controles/relogio.py` (9), `estavel.py` (5) e `retomar.py` (2), e o
  `p25.py` de novo (4), cuja âncora S3 a D-12 mudou. **O S3 passou verde**: o
  caso que o pegava voltava à monitoração depois de finalizar, e desde a D-12
  esse caminho não passa mais por READY. Entrou o caso "P-25: voltar a
  monitoracao em Pronto mantem as curvas do paciente", e o S3, repetido
  sozinho, foi pego (S1, S2 e S4 já tinham sido pegos na mesma árvore, e caso a
  mais só acrescenta falha). O S14 do `r5.py` saiu: ele
  tirava a guarda `!semCv` do "estável", e com a D-11 todo trecho sem CV é
  curto ou só de suspeitas, e nenhum caso o vê; a regra que o cobre agora é o
  E1 do `estavel.py`. O `r5.py` não foi repetido: das sabotagens dele, só a S13
  cai no `calResults.c`, e o caso que a pega lê o ramo das suspeitas, que a
  D-11 não tocou (o `--ancoras` confere as 14).
- *A ferramenta:* na primeira rodada o `p25.py` caiu com `OSError 22` ao
  abrir o `examFlow.c`, logo depois de o `retomar.py` restaurá-lo. A
  sabotagem nem entrou, e o arquivo ficou intacto (conferido no `git diff`).
  Mas falhar só na restauração deixaria a árvore sabotada para o build
  seguinte: o `controle-negativo.py` passou a gravar com novas tentativas,
  e o `p25.py` foi rodado de novo.
- *A fronteira do CV:* k amostras a 275, k a 225 e uma a 250 têm desvio de
  exatamente 25 sobre 250, e o CV sai 10,0 % exato: é o que separa "até 10 %"
  de "abaixo de 10 %".
- *Capturas:* as 41 capturas comparadas com as da tarde (`tiros-20261016-lote2a`): mudou só a 08, o seletor de ano, que agora começa em 2026 (sem o 2025 acima), olhada; a 22, o resultado, não mudou, porque a janela dela tem 30 amostras de 10 s e segue "estável"; referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-lote2b`.
- *O que não cobre:* o RTC de verdade. No simulador o relógio vai a 2000 pelo
  `updateDateTime()` da tela de ajustes; a placa volta a 2000 sozinha a cada
  desligamento enquanto o VBAT do DK2 não tiver bateria.

**16/10, tarde: R16-13 (D-13), R16-15 e R16-07 (D-14).** Bateria **1189 ok /
0 falhas** na plataforma normal, duas vezes: os 1165 de antes conferidos pelo
nome e os novos ("D-13: …", "R16-13: …", "R16-15: …", "R16-07: …", "D-14: …").
Firmware pelo Makefile: 508.396 B de código, `.bss` 2.474.664 B, nenhum warning
novo.

- *Controle negativo:* 22 sabotagens, todas pegas, sem janela: as de
  `tools/controles/gravacao.py` e, de novo, as do `persistencia.py`, cujas
  âncoras S2 e S3 o R16-13 mudou (o `--ancoras` acusou).
- *Capturas:* as 41 capturas comparadas com as do fim da manhã (`tiros-20261016-d10`): nenhuma mudou fora das máscaras de relógio, e nenhuma faltou; referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-lote2a`.
- *O que não cobre:* memória não volátil de verdade. O reinício foi simulado
  reiniciando o armazenamento e o fluxo do exame sem fechar nada, e a falha de
  gravação foi injetada nos backends em RAM.

**16/10: R16-03 com a decisão D-10, depois do teto o paciente segue ligado.**
Bateria **1165 ok / 0 falhas** na plataforma normal, duas vezes: os
1155 de antes conferidos pelo nome e os novos ("D-10: …"). Firmware pelo
Makefile: 507.076 B de código, `.bss` 2.474.656 B, nenhum warning novo.

- *Controle negativo:* 6 sabotagens em `tools/controles/d10.py`, todas
  pegas, sem janela; o `p23.py` repetido, porque o exame que chega ao teto
  nos casos do P-23 passou a ter leitura pelo sensor.
- *Capturas:* as 41 capturas comparadas com as do meio da manhã: mudaram a 40 e a 41, que vêm depois do teto (o paciente no sensor, e não o ar), olhadas; e a 06, só porque a hora passou de 09 para 10 e a máscara de 14/10 começava em x = 140, com o "1" em x = 136 (corrigida para 132, depois do fim da data); referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-d10`.

**16/10: R16-04, R16-06, R16-08, R16-10 e R16-12, o que vai para o laudo e
para o CSV.** Bateria **1155 ok / 0 falhas** na plataforma normal, duas
vezes: os 1141 de antes conferidos pelo nome e os novos ("R16-04: …" a
"R16-12: …"). Firmware pelo Makefile: 507.052 B de código, `.bss` 2.474.656 B,
nenhum warning novo.

- *Controle negativo:* 14 sabotagens em `tools/controles/laudo.py`, todas
  pegas, sem janela.
- *Capturas:* as 41 capturas comparadas com as da manhã: mudou só a 22 (o nome e o início do exame na linha do título), olhada; a hora desse rótulo entrou nas máscaras de `tools/compara-capturas.py`, como a das telas 06, 08, 12 e 17; referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-laudo`.
- *O que não cobre:* o pendrive de verdade (RS-ARM-08: a CN2 do kit não
  hospeda). A falha de escrita e de leitura foi injetada no backend do
  simulador.

**16/10: R16-01 e R16-02, a medida que não existe.** Com o enlace caído ou
com o quadro recusado do sensor, o último valor aceito deixou de passar por
leitura: na monitoração, na janela de 5 min, na energia, nas curvas, no
painel Info e na amostra gravada. Bateria **1141 ok / 0 falhas** na
plataforma normal, duas vezes: os 1121 de antes conferidos pelo nome e 20
novos ("R16-01: …", "R16-02: …"). Firmware pelo Makefile: 506.196 B de
código, `.bss` 2.474.640 B, nenhum warning novo.

- *Controle negativo:* 14 sabotagens em `tools/controles/sem-medida.py`,
  todas pegas, sem janela. O `p23.py` foi repetido, porque um caso do P-23
  mudou de preparação (gravava sem enlace); e o S2 do `roteiro.py`, que não
  rodava desde que a âncora passou a aparecer duas vezes, ganhou âncora
  única. `tools/controle-negativo.py --ancoras` confere agora todas as
  âncoras sem compilar.
- *Capturas:* as 41 capturas comparadas com as de 14/10: mudou a 11 (alarme ativo: `--` e "Sem comunicação", onde antes ficavam os últimos números com "Pronto para iniciar"), e seis só na data do calendário (06, 08, 14, 17, 23 e 38), todas olhadas; referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-sem-medida`.
- *O que não cobre:* o cabo solto e o quadro inválido de verdade, no MAG.
  A bateria calou um backend próprio e mandou NaN.

**14/10, noite: a captura do roteiro passa a ser reproduzível.** Entre abrir a
tela e fotografar havia 1,5 s de relógio real, e os temporizadores do aparelho
disparavam duas ou três vezes conforme a máquina. Agora, só na captura, o
relógio do LVGL anda 16 ms por tique do simulador, e a captura espera 94
tiques por tela; todos os temporizadores continuam rodando (alarme,
calibração, barra de status, monitoração). Bateria **1121 ok / 0 falhas**, os
mesmos nomes.

- *Medida:* três rodadas seguidas da mesma árvore, sem janela, iguais duas a
  duas fora do relógio de parede (`tools/compara-capturas.py`).
- *Controle:* com o relógio virtual desligado, duas rodadas deram 2 telas
  diferentes; antes, até 6. A variação sem ele é intermitente.
- *Tentativa descartada:* pausar os temporizadores do aparelho na captura
  tirou a faixa de alarme das telas 11, 24, 25 e 34 e pôs valores ao vivo na
  tela 40, do exame encerrado. As capturas existem para mostrar o que o
  aparelho mostra com o tempo passando.
- *Plataforma normal × sem janela:* a captura com janela saiu igual, pixel a pixel, à sem janela (0 telas mudadas fora do relógio de parede).

**14/10, tarde: a verificação que não era refeita desde 22/09.** Bateria
**1121 ok / 0 falhas**: os 1118 da quinta leva conferidos pelo nome e 3 novos
("plural: …"). Firmware pelo Makefile: 505.708 B de código, `.bss` 2.474.640 B, nenhum
warning novo. Quatro sabotagens em `tools/controles/plural.py`, todas pegas,
sem janela.

- *Capturas em inglês, espanhol e nos temas claro e contraste:* 41 telas em
  cada, 164 olhadas uma a uma. Achado: "1 exames" na busca de paciente, nos
  três idiomas, corrigido. Fora isso, só o corte já aceito do texto longo de
  alarme sob os botões da barra (telas 11, 24 e 34).
- *Capturas em português:* comparadas pixel a pixel com as da rodada
  anterior (`D:/arquivo-capnografo/trabalho/compara_capturas.py`); mudou a
  23, a do plural, e o que depende da hora e do laço simulado.
- *Toque real do Windows:* sete dos oito modos passaram: o padrão (mouse e toques de 10, 80 e 150 ms e duplo, 6 de 6 cada, nenhum clique de mouse duplicando toque), --widgets, --usb e --barra; --nota, --abortar e --arrasto com mouse e dedo iguais em todas as checagens. No --saida as sete checagens do gesto passaram, e as cinco da seta do mouse ficaram inconclusivas: o Windows não via mouse ligado (SM_MOUSEPRESENT = 0) e assim esconde a seta no sistema inteiro; refazer com o mouse ligado
- *Conferências estáticas:* `tinta-sobre-preenchimento.py` limpo, com o
  controle da ferramenta; `cor-de-curva.py --confere`, todas as regras.
- *Fidelidade ao desenho do William* (`fidelidade-desenho.py`, com o
  `--prova` acusando os 20 px plantados): tela 02 com a coluna da direita a
  4 px e o primeiro cartão 15 px abaixo; apagar exame a 1, 2 e 3 px; resumo
  diário a até 2 px nas laterais e na base; nota do evento exata, botão a
  1 px. Os mesmos números de 21-22/09. A pílula da vista larga está exata na
  horizontal e 17 px acima: a linha do paciente encolheu 20 px em 22/09, a
  pedido da revisão, e o LEIA-ME dos desenhos ainda dizia "1 px".
- *Quiosque:* não refeito. A auditoria roda sobre o pacote extraído, e o
  pacote é o 1.0.13, sem mudança desde 22/09; vale a de lá até sair pacote
  novo.

**14/10, grupo 5, quinta leva:** bateria **1118 ok / 0 falhas**: os 1111 da terceira
leva conferidos pelo nome, 5 novos "RS-IHM-06: …" e 2 da auditoria de temas
("A-07: …", "A-11: …"). Firmware pelo Makefile: 505.684 B de código, `.bss` 2.474.640 B,
nenhum warning novo. Sabotagens em `tools/controles/teclados.py` (5) e
`tools/controles/temas.py` (4), uma por build, todas pegas, rodadas na plataforma sem janela em 14/10, cujos veredictos bateram com os da normal em 08/10 e 12/10; a bateria (duas vezes) e a captura oficiais rodaram na plataforma normal.

- *RS-IHM-06 nas telas modais.* Um teclado é um objeto só para a varredura de
  toque, e as teclas não eram medidas. O caso lê a área de cada tecla que a
  matriz de botões guarda e aplica a mesma folga que o LVGL usa no toque, em
  todos os modos dos dois teclados: a menor tem 64×58 px.
- *A-07.* A cor secundária do tema da LVGL é a do contorno de edição, e era o
  vermelho de alarme. As 41 capturas, comparadas pixel a pixel com as de antes,
  só mudam no que depende da hora e na energia da tela 29 (ver ESTADO).
- *A-11.* Cada opção do seletor de tema é casada pelo nome com o tema que
  escolhe, nos três idiomas, pelo evento real do seletor.

**14/10, grupo 5, terceira leva:** bateria **1111 ok / 0 falhas**: os 1103 da
segunda leva conferidos pelo nome e os novos de `runSubstratosTests()` ("P-12: …")
e do R-9 (a guarda de `MemVertex`). Firmware pelo Makefile: 505.668 B de código, `.bss`
2.474.640 B, nenhum warning novo. Sabotagens em `tools/controles/substratos.py` e
`tools/controles/r9.py`, uma por build, todas pegas, rodadas na plataforma sem janela em 14/10, cujos veredictos bateram com os da normal em 08/10 e 12/10; a bateria (duas vezes) e a captura oficiais rodaram na plataforma normal.

- *P-12, sem RQ.* `derive()` devolve RQ zero sem VO2 mensurável (R-5), e a tela
  levava o zero ao pé da letra: "GORD 100 %", "CARB 0 %" e o RQ "0,00" em âmbar.
  Agora os três mostram `--` em cor neutra; um caso confere que RQ medido fora da
  faixa continua em âmbar, para a correção não apagar o achado clínico.
- *R-9, MemVertex.* A guarda estava sem caso porque nenhuma fonte da bateria tem
  glifo de mais de 511 vértices. O caso começa com o vetor quase cheio (`MemHead`
  posto à mão) e pede o "O" da fonte do aparelho: o glifo não é desenhado, a
  recusa é contada como de vértices, e o vetor volta a zero. A guarda do glifo
  composto continua sem caso.

**14/10, grupo 5, segunda leva:** bateria **1103 ok / 0 falhas**: os 1099 de
13/10 conferidos pelo nome e 4 novos, "RS-IHM-10: …". Firmware pelo Makefile:
505.428 B de código, `.bss` 2.474.640 B, nenhum warning novo. Cinco sabotagens em
`tools/controles/licencas.py`, uma por build, todas pegas, rodadas na plataforma sem janela em 14/10, cujos veredictos bateram com os da normal em 08/10 e 12/10; a bateria (duas vezes) e a captura oficiais rodaram na plataforma normal.

- *P-21, os drivers antigos de SpO2 e EtCO2.* Apagados do repositório, com os
  substitutos do simulador. Verificado no binário: nenhum símbolo deles no ELF
  (`arm-none-eabi-nm`), e a mesma busca acha 8 símbolos `SensorSpo2` no objeto
  antigo, o que mostra que ela os acharia. Não há caso de bateria: o simulador
  não compila o firmware.
- *RS-IHM-10, a tela de Licenças.* `String`, `BQ24295` e `BQ27441` citadas,
  um caso para cada; e um caso que rola a caixa até o fim e confere que a
  última linha cai dentro da área visível, porque estar na string não é estar
  na tela.

**13/10, grupo 5, primeira leva:** bateria **1099 ok / 0 falhas**: os 1074 de
12/10 conferidos pelo nome (dois mudam de nome, pela contagem de telas, de 39
para 41), 8 novos em `runP23Tests()`, 14 em `runPersistenciaTests()` e 3 em
`runAlarmeVisivelTests()`. Captura: 41/41, código 0, e olhada. Firmware pelo
Makefile: 503.548 B de código, `.bss` 2.475.064 B, nenhum warning novo. Quinze
sabotagens, uma por build, todas pegas, rodadas na plataforma sem janela em 13/10, cujos veredictos bateram com os da normal em 08/10 e 12/10; a bateria (duas vezes) e a captura oficiais rodaram na plataforma normal, na madrugada de 14/10.

- *P-23, o aviso do teto de 24 h.* Texto e cor conferidos na monitoração e na
  tela inicial, nos três idiomas; um caso confere que o texto cabe numa linha
  da faixa estreita. Duas telas novas no roteiro (40 e 41).
- *Persistência de ajustes e de limites.* Estava sem verificação automática.
  Dois backends em RAM que o teste lê e corrompe; "reiniciar" é
  `resetSettings()` seguido de `SplashRestoreSaved()`, o que o arranque faz.
  **Sem sabotagem:** o caso do bloco cortado, que o CRC recusa antes de a
  conferência do tamanho ser necessária.
- *RS-ALM-07.* Em cada uma das telas do roteiro (43 em 03/12/2026) se levanta uma condição
  técnica e se confere que a faixa aparece, com a mensagem, e que nada
  desenhado por cima da barra a cobre. O texto longo passa por baixo dos
  botões da própria barra em todas as telas: anomalia conhecida, só no
  registro.

**12/10, P-25:** bateria **1074 ok / 0 falhas**: os 1065 de 08/10 conferidos
pelo nome, 8 novos em `runP25Tests()` e 1 em `runRoteiroTests()`. Quatro sabotagens
(`tools/controles/p25.py`), todas pegas; uma delas é a alternativa recusada
(zerar ao entrar na monitoração), que derruba o caso de quem volta para olhar
um exame finalizado. Um caso do R-5 enchia a janela de 5 min no cadastro, que
saiu do histórico: passou a enchê-la com o exame encerrado, e as três
sabotagens do R-5 que o derrubam foram refeitas. Captura: 39/39, código 0, e
olhada. Firmware pelo Makefile: 503.092 B de código, `.bss` 2.475.064 B, o mesmo tamanho
de 08/10 (a chamada nova entrou como salto de cauda; conferido no ELF).
A bateria e as sabotagens foram ensaiadas antes na plataforma sem janela
(`QT_QPA_PLATFORM=offscreen`); os números daqui são os da plataforma normal,
rodada em 13/10 com a tela liberada pelo RT.

*Roteiro de captura.* A tela 35 media 30 s e contava com as curvas que a
tela 34 deixava. Com o P-25, abortar a gravação limpa a história, e a
primeira captura saiu com um risco na borda direita. Só olhando se viu: a
bateria estava verde. A tela passou a medir os próprios dez minutos, e
`runRoteiroTests()` ganhou um caso para ela, com sabotagem
(`tools/controles/roteiro.py`, S6), pega.

**08/10, Fase 2 (R-5 e R-9):** bateria **1065 ok / 0 falhas**: os 1034 de 07/10
conferidos pelo nome, 22 novos em `runFase2R5Tests()` e 9 em
`runFase2R9Tests()`. Captura: 39/39, código 0, e olhada. Firmware pelo
Makefile: 503.092 B de código, `.bss` 2.475.064 B, nenhum warning novo; o build oficial,
do CubeIDE, não foi refeito.

*R-5.* As leituras entram por um backend próprio do teste, para passar por
`sensors.c` inteiro. Quinze sabotagens (`tools/controles/r5.py`). **Uma passou
verde na primeira rodada**: eu tinha posto em `sensors.c` um teto de módulo
que o predicado compartilhado (`calFactorsIsMeasurable`, ±10⁶) já tinha, e
tirar o meu não mudava nada. A duplicata saiu, os dois casos ficaram (a regra
não tinha caso no sensor) e a sabotagem passou a ser no predicado: refeita,
é pega. As quinze são pegas.

*R-9.* O rasterizador é chamado direto (`stbtt_Rasterize`), com formas feitas
para passar de cada limite por pouco. Cinco sabotagens
(`tools/controles/r9.py`), todas pegas; a quinta saiu "passou verde" na
primeira rodada por defeito da ferramenta (âncora de duas linhas num
arquivo CRLF não era aplicada), e foi refeita com a ferramenta corrigida.
**Sem caso em 08/10:** a guarda de `MemVertex` (caso desde 14/10, com o vetor
posto quase cheio à mão; ver abaixo) e a conta em
bytes do alocador (o vetor só comporta um bloco, e com o limite o segundo
nunca é pedido). Medido de passagem: em toda a bateria, três idiomas e três
temas, o heap das arestas ativas chegou a 2.056 de 4.096 bytes e nenhum
glifo do aparelho foi recusado. **No alvo falta ler** o contador de recusas
e o pico, por SWD: lá o vetor tem 2.048 bytes e o bloco, 1.796.

**08/10, `--nota` e `--arrasto` com toque real do Windows, consertados**
(`tools/toque-real-windows.py <exe> --nota` e `--arrasto`; build de depuração
da árvore do `b8e9105` com as mudanças desta data, monitor 1920×1080):
**código 0 nos dois**. Cinco rodadas com 0 de cada modo: quatro na escala
2,25 (antes dos controles, no build limpo de cada controle e duas depois de
todos) e uma com `--escala 0.8`. Nenhuma rodada no build de depuração abortou
nem saiu inválida.

| Modo | O que se cobra | Mouse | Dedo |
|---|---|---|---|
| `--nota` | o painel da nota abre **sem teclado** | ok | ok |
| | tocar no campo sobe o teclado, e o painel sobe junto | ok | ok |
| | "Anotar" fecha o painel e o teclado, e a monitoração volta | ok | ok |
| | cada entrada chegou uma vez só, pelo dispositivo certo | ok | ok |
| `--arrasto` | arrastar o gráfico para a direita mostra o passado (o botão AO VIVO aparece) | ok | ok |
| | arrastar na faixa da escala, fora do gráfico, também anda no tempo | ok | ok |
| | cada entrada chegou uma vez só, pelo dispositivo certo | ok | ok |

*O que mudou nos dois modos.* Até 22/09 eles andavam pelo roteiro de captura
com PageDown. Deixaram de chegar (achado de 07/10, abaixo) e ganharam cada um
o caminho que lhe serve:

- **`--nota`, pelo fluxo real:** F2, e dois cliques de mouse, em "Iniciar
  gravação" e em "Marcar evento". O campo chega vazio, e "Anotar" com o campo
  vazio só fecha: o modo cobre abrir, subir e fechar pelo dedo, e a gravação
  da nota continua sendo caso da bateria ("nota do marcador").
- **`--arrasto`, por um gancho de teste do simulador:** `HM_BL_TOUR=30` abre a
  tela 30 do roteiro quando o splash acaba. Arrastar para o passado exige mais
  de uma janela de exame gravado (60 amostras), e desde o R-4 o relógio do
  exame é o tempo real: pelo fluxo real seriam mais de dez minutos por
  percurso. Um clique de mouse em AO VIVO devolve o gráfico ao agora antes de
  cada arrasto, e o modo só mede depois de ver o botão sumir.
- **Dois percursos**, mouse (controle) e dedo, cada um num simulador novo, como
  o `--abortar`; a preparação é sempre com o mouse. O estado é lido pela
  assinatura do que se espera ver: o "Anotar" verde, que muda de lugar com o
  teclado; a cor das teclas na faixa de baixo; o botão AO VIVO, que só existe
  fora do agora. As fotos foram olhadas.

*O gancho e a guarda do R8-02.* A regra "nenhuma tela do roteiro abre com
exame gravando" saiu de `LvglSimulator::tourKey` e foi para `tourOpen`, por
onde passam as teclas e o gancho. O gancho vale uma vez, no arranque, quando
não há exame, e fica fora da captura e da bateria; número inválido encerra o
simulador com código 2. `HM_BL/Application` não mudou. **Bateria: 1034 ok / 0
falhas**, na plataforma normal, com os 1034 nomes de 07/10 conferidos (0
sumiram, 0 novos). Com a guarda tirada de `tourOpen`
(`tools/controles/tour.py`) caem dois casos, e só eles: "R8-02: e o exame
continua gravando, no mesmo arquivo" e "R8-02: nenhum exame apagado e nenhum
tempo injetado".

*Controle negativo* (`tools/controle-negativo-toque.py`, uma sabotagem por
build, **nove novas, todas pegas**, cada uma pela checagem esperada):

| Arquivo | Sabotagem | Falha com | Checagem que cai |
|---|---|---|---|
| `controles/nota-toque.py` | o painel abre com teclado, como era até 21/09 | mouse e dedo | abre sem teclado |
| | tocar no campo não sobe o teclado | mouse e dedo | o campo sobe o teclado |
| | "Anotar" não fecha | mouse e dedo | "Anotar" fecha |
| | o aperto do dedo não chega ao LVGL | só dedo | o campo sobe o teclado |
| | o clique de mouse fabricado do toque é aceito | só dedo | contagem de entradas (2 toques, 5 cliques) |
| `controles/arrasto-toque.py` | arrastar o gráfico não anda no tempo | mouse e dedo | o gráfico mostra o passado |
| | a faixa da escala fica muda, como era até 17/09 | mouse e dedo | a faixa da escala anda no tempo |
| | o movimento do dedo não chega ao LVGL | só dedo | o gráfico mostra o passado |
| | o clique de mouse fabricado do toque é aceito | só dedo | contagem de entradas (2 toques, 5 cliques) |

A primeira do `--nota` mexe no que o botão "Marcar evento" abre, que é por
onde o modo chega ao painel: saiu **falhou** na primeira checagem, e não
inválido. Nas duas do clique fabricado o percurso inteiro passa neste PC, e
só a contagem de entradas acusa. Os fontes sabotados voltaram idênticos
(`git diff` vazio em `HM_BL/`; SHA-1 conferido pela ferramenta a cada
sabotagem), e no build limpo os dois modos voltaram a sair com 0.

*O `--abortar` depois da mudança.* O corpo do modo não foi tocado; o despacho
dos dois percursos virou função, comum aos três modos. Refeito: **código 0**,
12 checagens com o mouse e 12 com o dedo, e duas das sete sabotagens de 07/10
repetidas e pegas, uma de cada tipo (o primeiro toque descarta: mouse e
dedo; o aperto do dedo não chega: só dedo).

*Limites.* Os de 07/10: toque **injetado**, e não um painel físico nem o
alvo; tema padrão. Os modos de dois percursos pedem binário de 24/09 em
diante ("está gravando" sai da recusa das teclas do roteiro), e o `--arrasto`
de 08/10 em diante. Rodados contra o pacote 1.0.13, de 22/09 (SHA-1 do ZIP
`795c239b…`), os dois saem **inválidos** (código 3), cada um dizendo por
quê: é o resultado esperado, e não um resultado sobre o pacote. Os outros
modos (padrão, `--widgets`, `--saida`, `--barra`, `--usb`) não foram refeitos.

**07/10, R-8 e P-24:** bateria **1034 ok / 0 falhas**: os 1014 de 06/10
conferidos pelo nome (dois mudam de nome porque levam a contagem de telas,
que passou de 38 a 39), 20 novos em `runFase1R8Tests()`. Dez sabotagens (`tools/controles/r8.py`), uma por build, todas pegas.
Captura: 39/39, código 0, e olhada; a tela 39 é a pergunta de abortar.
Firmware pelo Makefile: 502.532 B de código, `.bss` 2.475.072 B, nenhum warning novo; o
build oficial, do CubeIDE, não foi refeito. **No alvo a pergunta de abortar
não foi exercitada.** Com o toque real do Windows, foi: parágrafo seguinte.

**07/10, a pergunta de abortar com toque real do Windows**
(`tools/toque-real-windows.py <exe> --abortar`, modo novo; build de depuração
da mesma árvore, monitor 1920×1080): **código 0**, 12 checagens no percurso
do mouse (controle) e 12 no do dedo, as mesmas nos dois. Quatro rodadas com
0: três na escala 2,25 e uma com `--escala 0.8`. Cada percurso roda num
simulador novo, com dados novos, e começa pelo botão "Iniciar gravação".

| Passo | O que se cobra | Mouse | Dedo |
|---|---|---|---|
| 1 | um toque no botão vermelho da barra **abre a pergunta** e não descarta: o exame segue gravando, no mesmo arquivo | ok | ok |
| 2 | com a pergunta aberta, o toque onde fica "Finalizar teste" não finaliza, e a pergunta continua aberta | ok | ok |
| 3 | "Manter Exame" fecha a pergunta, e o exame segue gravando, com a monitoração de volta | ok | ok |
| 4 | botão vermelho e "Descartar Exame": tela inicial, **nenhum arquivo de exame**, nenhuma gravação em curso | ok | ok |
| 5 | cada entrada chegou uma vez só, pelo dispositivo certo: 5 toques como 5 toques, e os 5 cliques de mouse que o Windows fabrica deles ignorados | ok | ok |

O estado é lido sem gancho novo no simulador: "está gravando" por uma tecla
do tour, que o simulador recusa por escrito quando há gravação (a regra do
R8-02); "exame salvo" pelos arquivos `exame-*.bin` da pasta de dados;
"pergunta aberta" pelo botão vermelho e pela faixa âmbar na tela. As fotos
foram olhadas.

*Controle negativo* (`tools/controle-negativo-toque.py
tools/controles/abortar-toque.py`): **sete sabotagens, uma por build, todas
pegas**, cada uma pela checagem esperada. Cinco desfazem a regra e falham com
o mouse e com o dedo: o primeiro toque descarta; o véu não engole o toque;
"Manter" descarta; "Descartar" só fecha a pergunta; "Descartar" salva em vez
de apagar (a tela fica certa, e só a contagem de arquivos vê). Duas desfazem
o caminho do toque no simulador e falham **só com o dedo**: o aperto do dedo
não chega ao LVGL; e o clique de mouse fabricado do toque é aceito (o
percurso inteiro passa, e só a contagem de entradas acusa: 5 toques, 7
cliques). Os dois fontes sabotados voltaram com SHA-1 idêntico, e no build
limpo o modo voltou a sair com 0. Uma rodada abortou (código 4) porque outra
janela tomou a frente; a guarda não mandou nada para ela, e a sabotagem foi
repetida sozinha.

*Limites.* É o simulador no Windows com toque **injetado**
(`InjectTouchInput`), e não um painel de toque físico nem o alvo. Toque de
80 ms, sem toque longo; tema padrão.

*Achado de passagem, corrigido em 08/10.* O modo `--nota` saiu **inválido**
(código 3) em 07/10: ele andava pelo tour com PageDown, a tela 14 deixa um
exame gravando, e desde o R8-02 (24/09) as teclas do tour são recusadas
gravando. O `--arrasto` usava o mesmo laço, até a tela 30 (não rodado nesta
data). Os últimos resultados válidos dos dois eram os de 22/09. O conserto e
o resultado estão no primeiro parágrafo desta seção.

**06/10, R-4 e roteiro de captura:** bateria **1014 ok / 0 falhas**: os 988 de
25/09 conferidos pelo nome (`tools/sim-rodar.ps1 -referencia`), 21 novos em
`runFase1R4Tests()` e 5 em `runRoteiroTests()`. Captura: 38/38, código 0, e
olhada. Firmware pelo Makefile: 500.540 B de código, `.bss` 2.475.032 B, nenhum warning
novo; o build oficial, do CubeIDE, não foi refeito.

*R-4.* O mesmo tempo em passos de 500, 480/520 e 37 ms dá o mesmo exame (61
amostras, 12,0000 kcal); amostra única depois de 35 s parado; teto de 24 h.
Cinco sabotagens por `tools/controle-negativo.py tools/controles/r4.py`, todas
pegas. A ligação do relógio no laço do simulador não é alcançada pela bateria,
que roda de dentro dele: foi conferida pela captura da tela 34, cujo
cronômetro passa dos 10:00 injetados.

*Roteiro de captura.* Olhar as capturas refeitas mostrou defeitos do
**instrumento**, e não do produto. A captura dava 38/38 e código 0, e a
bateria seguia verde, com:

- **o ar no lugar do paciente** nas telas com exame, desde o R-2 (25/09): o
  simulador só entrega o paciente com o exame ao vivo, e os roteiros que
  gravam em laço fechado gravavam a leitura deixada pela tela anterior (a
  26, com as curvas no piso do eixo);
- **gráficos vazios** nas telas 09, 10 e 34, desde o R-3 (25/09): a
  gravação zera o histórico, e essas telas contavam com o que sobrava;
- **"Falha ao gravar" na faixa** das telas 19 e 22, pelo menos desde 22/09
  (está nas capturas do pacote 1.0.12): a tela 14 fica gravando, a 15 trocava
  o estado sem fechar a gravação, e o armazenamento recusava as seguintes.

Corrigido no roteiro. `runRoteiroTests()` percorre o roteiro na ordem e
recusa tela que grave o ar, que termine com falha de gravação ou que abra o
gráfico sem curva; cinco sabotagens (`tools/controles/roteiro.py`), todas
pegas. A captura passou a gravar `estado.csv`, com o estado do exame, os
alarmes e a primeira amostra de cada foto. **Captura feita antes de 06/10
não vale para as telas com exame.** O terceiro defeito expôs um ponto do
produto, registrado como P-24 (DOC-SW-10 §3).

**25/09, R-2 e R-3:** bateria 988 ok / 0 falhas; cinco sabotagens.
**Nota de 24/11/2026 (revisão D-03):** estas cinco sabotagens, as oito do
parágrafo seguinte, as cinco da Fase 1 de 24/09 e o controle do REV-35 de 06/09
foram feitos fora de `tools/controles/` e **não existem mais**: não se refazem.
Os requisitos de controle de risco que ficaram sem controle reproduzível
(RS-ALM-01, RS-ALM-04, RS-ALM-13, RS-FLX-13, RS-MED-06 e o limiar de 10 % do
RS-MED-04) estão no relatório D, `revisoes-2026-11-24\D-rastreabilidade-62304.md`.

**25/09, depois da auditoria da documentação:** bateria **966 ok / 0 falhas**.
São os 932 de antes, conferidos pelo nome, e 34 casos novos em
`runAuditoriaTests()`, para os requisitos que a auditoria mostrou sem
verificação de verdade (RS-FLX-01, RS-MED-04, RS-MED-08, RS-ALM-01, RS-ALM-04,
RS-FLX-09). Oito sabotagens, uma por build, cada uma derrubando só os casos do
próprio requisito. Firmware pelo Makefile: 500.180 B de código.

**24/09 (commit `c556901`):**

| Instrumento | Resultado |
|---|---|
| Bateria | **932 ok / 0 falhas**, código 0. Os 913 casos anteriores conferidos pelo nome; 19 novos |
| Controles negativos da Fase 1 | 5 sabotagens, uma por build; cada uma derrubou só os casos do próprio item (4, 3, 3, 1 e 2 falhas); fontes restaurados com SHA-1 idêntico |
| Captura | **38/38 telas**, código 0 |
| Compilação para o alvo (Makefile) | **500.172 B** de código, `.data` 676 B, `.bss` 2.474.928 B; nenhum warning novo. O build oficial, do CubeIDE, não foi refeito nesta data |
| Toque real, fidelidade, cor, quiosque | não refeitos em 24/09. Últimos resultados: pacote 1.0.13 (22/09), 7 modos de toque aprovados, quiosque 24/24 |

O histórico de resultados por emissão está no `RELATORIO_SW_FW.md` §4.2.

## 4. O que não está verificado

| Área | Por quê |
|---|---|
| **Qualquer medida real** | não há analisador ligado nem gás |
| Recepção da UART4 | nunca ligada a um analisador |
| Alarme sonoro | não há som no firmware nem buzzer no kit |
| Comportamento em falha no alvo | sem watchdog. Provocado na placa em 17/11 (bancada 6): falta do núcleo, assert e GPU presa deixam a tela vermelha e os LEDs. IRQ sem tratador, `nema_wait_irq_brk` e laço vivo não têm tela de falha |
| Desempenho no alvo com as telas atuais | medido nas bancadas 1 a 8 (10 a 18/11). As decisões de 18/11 e as correções de 24/11 não foram gravadas |
| Persistência no alvo | backends em RAM no firmware de demonstração |
| Persistência de ajustes e limites, **no alvo** | verificada na aplicação em 13/10, com backend em RAM; no firmware não há meio não volátil |
| Relógio do exame em tempo real, **no alvo** | no simulador o delta é injetado (06/10); na placa ele vem de `HAL_GetTick`, e só lá se mede |

Provado em silício até hoje: tela e toque (28/08), GPU NeoChrom (29/08), porta
serial virtual USB (29/08), leitura do estado por SWD com o framebuffer baixado
em PNG (01/09), `HAL_GetTick` a 1 kHz e `SystemCoreClock` a 160 MHz. Desde 10/11,
no kit: desempenho e cache de glifo (10/11), invalidação e rasgo (12/11), ritmo
do painel (13/11), brilho (14/11), paradas visíveis e trava do gesto (17/11),
envio por lista da GPU e volta do contador (18/11).

## 5. Matriz de rastreabilidade

Requisito → verificação, gerada do DOC-SW-03 por `tools/gera-rastreabilidade.py`
(não editar a mão). As seções da bateria são citadas
pelo título do comentário em `Simulador/lvglsimulator.cpp`; as referências
foram conferidas no código em 24/09 e revistas depois da auditoria de 25/09,
que achou quatro citadas errado (DOC-15).

| Requisito | Resumo | Verificação | Situação |
|---|---|---|---|
| RS-FLX-01 | O exame segue seis estados: IDLE, SETUP, CALIBRATING, READY, RECORDING e FINISHED, com… | runAuditoriaTests ("RS-FLX-01: …", as transições uma a uma, com controle negativo) | ✅ |
| RS-FLX-02 | Iniciar a monitoração só com todos os sensores aprovados na calibração | **sem caso**: nenhum caso confere que o botão só libera com todos aprovados | 🟡 a aprovação é encenada (sempre aprova) até haver MAG4 |
| RS-FLX-03 | Gravar uma amostra a cada intervalo escolhido pelo operador (10, 30 ou 60 s)… | "cadencia das series de tendencia", "o passo do mais/menos acompanha o exame" | ✅ |
| RS-FLX-04 | Marcar um evento na próxima amostra, com nota de texto opcional que sai no CSV; duas… | "marcador de evento", "nota do marcador", "O ✓ DO TECLADO TEM DE SALVAR"; o painel da nota pelo dedo: toque real `--nota` (08/10, com controle negativo); runBaixosTecnicosATests ("R16-23: …", com controle negativo) | ✅ 31/10: a marca e a nota pendentes vão ao arquivo ao finalizar e no teto; texto ainda em digitação no teto diz que não gravou (AUD-CORE-APP-006) |
| RS-FLX-05 | Iniciar e finalizar a gravação; ao finalizar, salvar e mostrar o resultado antes da lista | "resultado do exame: janela de media e melhores 5 minutos" | ✅ |
| RS-FLX-06 | Abortar a gravação descarta o exame depois de uma confirmação: o primeiro toque abre a… | runFase1Tests (R8-02); runFase1R8Tests ("R-8: …", com controle negativo); toque real `--abortar` (07/10, com controle negativo) | ✅ desde 07/10, no simulador. Guardar o exame abortado como "interrompido" fica como débito (D-5) |
| RS-FLX-07 | Um exame interrompido por falta de energia continua legível | "o exame sobrevive a interrupcao" | ✅ |
| RS-FLX-08 | O exame é pontual ou contínuo, escolhido no cadastro e gravado no cabeçalho | "tipo de exame: pontual ou continuo" | ✅ |
| RS-FLX-09 | Dois modos, Ventilador e Espontâneo; VT, VE e RF só aparecem com ventilador | runAuditoriaTests ("RS-FLX-09: …": os rótulos e a caixa da RF em cada modo, com controle negativo) | ✅ |
| RS-FLX-10 | O cronômetro da monitoração mostra o tempo do exame em curso | runFase1Tests (R3-05), "o relogio do exame conta dias" | ✅ |
| RS-FLX-11 | Nada do exame anterior (resumo diário, marcadores, curvas e janela de 5 min) aparece… | runDailyTests (R3-04); runFase1R2R3Tests ("R-3: …", com controle negativo); runP25Tests ("P-25: …", com controle negativo) | ✅ desde 25/09 na gravação (D-3) e desde 12/10 em "Pronto" (D-9, P-25), no simulador |
| RS-FLX-12 | O tempo do exame é tempo real: entra por `examTimerTick(deltaMs)`, chamado do laço… | runFase1Tests (R4-02); runFase1R4Tests ("R-4: …", com controle negativo) | ✅ no simulador, com o delta injetado. No alvo o delta vem de `HAL_GetTick`, que desde 03/12/2026 sai do cristal: +0,001 % em 605 s no kit (bancada 12) |
| RS-MED-01 | REE pela equação de Weir abreviada, `(3,941·VO2 + 1,106·VCO2)·1,44` kcal/dia, e RQ =… | "os dados do simulador: o exame real em loop" (±1 kcal/d contra o valor calculado); "camada de sensores (FW06)" (faixa larga) | ✅ |
| RS-MED-02 | Leitura não finita (NaN, infinito) do sensor é recusada antes de chegar ao modelo, e a… | "REV-35: leitura NAO-FINITA vinda do sensor"; runFase2R5Tests ("R-5: grandeza finita e absurda…") | ✅ |
| RS-MED-03 | Com o paciente ligado (exame ao vivo, READY ou RECORDING, e o encerrado pelo teto de… | "sem exame, o sensor le o AR"; runPlausibilidadeTests ("RS-MED-03: …", com o teto da FiO2 desde 02/12/2026, com controle negativo) | ✅ números provisórios |
| RS-MED-04 | Estado estacionário: janela de 5 min cheia da gravação em curso e CV de VO2 e de VCO2… | "estado estacionario"; runAuditoriaTests ("RS-MED-04: …": o limiar de 10 % dos dois lados e as duas grandezas, com controle negativo); runFase2R5Tests ("R-5: janela cheia de zeros…") | ✅ número provisório |
| RS-MED-05 | Amostra com motivo de invalidez (sinal, enlace, quadro recusado do sensor, FiO2 > 60… | "periodos invalidos" ("RS-MED-05: FiO2 de 61 % …" e "… 59 % nao", em número desde 02/12/2026, com controle negativo); runSemMedidaTests ("R16-01: …", com controle negativo) | ✅ o quadro recusado desde 16/10 (R16-01); o motivo "calibração vencida" nunca ocorre hoje (ver RS-ALM-12) |
| RS-MED-06 | Energia acumulada do exame, zerada a cada gravação nova, sem deriva por arredondamento | "FiO2 e energia acumulada", runFase1Tests (R4-03) | ✅ |
| RS-MED-07 | Predito por seis equações selecionáveis; a tela diz o que falta para cada uma. No… | "equacoes de predito"; runLaudoTests ("R16-06: …", com controle negativo); runPreditoAdultoTests ("R16-26: …", "D-18: …", com controle negativo); runAuditoriaBaixosTests ("AUD-037: …", "AUD-040: …", com controle negativo) | 🟡 coeficientes não conferidos por profissional |
| RS-MED-08 | Resultado: média de um intervalo escolhido e busca automática dos melhores 5 min… | runAuditoriaTests ("RS-MED-08: …": um trecho estável entre dois instáveis, com controle negativo); "resultado do exame: janela de media e melhores 5 minutos"; runLaudoTests ("R16-04: …", "R16-12: …", com controle negativo); runEstavelResultadoTests ("D-11: …", "R16-09: …", com controle negativo); runBaixosTecnicosATests ("R16-21: …", com controle negativo); "melhores minutos: …" (a 60 s por amostra, amostra ilegível, empate) e "resultado: amostra que nao foi lida", com os controles J1 a J3 de `resultado-janela.py` e M1 a M6 de `bancada-2.py` (D-13) | ✅ 31/10: exame sem amostras mostra "--" e "0 amostras", com o nome dele (AUD-CORE-APP-007) |
| RS-MED-09 | Resumo do exame por dia de calendário local: média do REE das amostras válidas… | runDailyTests | ✅ |
| RS-MED-10 | Conferir o VO2 recebido contra FiO2, FeO2, FeCO2 e VE (Haldane) | — | ⛔ R-6, Fase 3 |
| RS-MED-11 | Sem medida de agora (enlace caído ou último quadro recusado), o último valor aceito… | runSemMedidaTests ("R16-02: …", com controle negativo); runAuditoriaBaixosTests ("AUD-034: …", "AUD-038: …", com controle negativo) | 🟡 no simulador, 16/10 e 31/10 |
| RS-MED-12 | Composição da energia com a proteína: com o nitrogênio urinário de 24 h digitado pelo… | runProteinaTests ("D-20: …", com controle negativo) | ✅ no simulador, 27/10; constantes a conferir pela equipe clínica. 31/10: o painel fecha ao sair da tela (AUD-CORE-APP-005) |
| RS-MED-13 | Quadro em que o sensor acusa falha propria (`fault`) não é medida: vale a regra do… | runDecisoesRtTests ("decisao 6: …", com controle negativo) | ✅ no simulador; **a confirmar com o contrato do MAG4** o que o `fault` dele quer dizer |
| RS-MED-14 | O "% do predito" do resultado diz qual equação usou, pela sigla (HB, ESPEN, Mifflin… | runDecisoesRtTests ("decisao 5: …", com controle negativo) | ✅ no simulador, com a largura medida: a sigla mais longa (Schofield) acaba antes da composição do RQ nos três idiomas; por isso, só nesta linha, "of pred." e "del pred." em vez de "of predicted" e "de lo predicho" (por extenso iam a x = 217 e 228, e a composição começa em x = 214). A equação no cabeçalho do exame fica para a próxima mudança de formato do arquivo |
| RS-ALM-01 | Três prioridades (alta, média, baixa), com sinal visual e padrão sonoro distintos | runAuditoriaTests ("RS-ALM-01: …": meio período do pisca e pulsos por rajada de cada prioridade, com controle negativo); "D5: …" e "A-M1: …": a rajada recomeça a cada troca de prioridade (controles K2 e K4 de `alarmes-armazenamento.py`; revisão de 24/11/2026, D-13) | 🟡 o padrão está verificado no simulador; **não há som no firmware**. 31/10: com o tique de 100 ms do produto, a média é a do projeto, e cada fase oscila um tique (AUD-CORE-APP-019); valores contra a IEC 60601-1-8 seguem com o RT |
| RS-ALM-02 | Condições técnicas separadas das fisiológicas, com a prioridade da tabela do DOC-SW-05 §3 | "alarmsHighestTech() ignora o fisiologico" | ✅ prioridades a confirmar na análise de risco |
| RS-ALM-03 | Pausa do som por no máximo 120 s, com retorno automático; alarme de prioridade maior… | "alarmes (FW03)"; "RS-ALM-03: a pausa ainda vale aos 119,9 s" e "… acaba sozinha aos 120 s" (em número desde 02/12/2026, com controle negativo) | ✅ |
| RS-ALM-04 | Limites mínimo e máximo por variável, independentes, que não se cruzam, ajustáveis em tela | "limites de alarme (FW03)"; runAuditoriaTests ("RS-ALM-04: …": a trava pelo botão de passo, com controle negativo); "C-B3: …": as duas pontas de VO2, VCO2, REE, RQ, FiO2 e FR, com mensagem e prioridade (VCO2, REE e FR desde 02/12/2026, com controle negativo) | ✅ |
| RS-ALM-05 | Os valores dos limites de fábrica | — | ⛔ planilha nunca chegou; os sugeridos são provisórios |
| RS-ALM-06 | O volume do alarme não desce a zero por configuração | "alarmes (FW03)" ("volume zero ainda emite pulso") | ✅ |
| RS-ALM-07 | O sinalizador de alarme fica visível em qualquer tela | runAlarmeVisivelTests ("RS-ALM-07: …", com controle negativo) | ✅ desde 13/10 em todas as telas do roteiro (43 em 03/12/2026), no simulador. O texto longo passa por baixo dos botões da própria barra: anomalia conhecida e aceita |
| RS-ALM-08 | Alarmes fisiológicos só com o exame ao vivo (READY, RECORDING), pelo contexto único do… | "a guarda de estado, nos dois sentidos"; runFase1R2R3Tests ("D-1: …", com controle negativo); runD10Tests ("D-10: …", idem) | ✅ desde 25/09; o teto de 24 h desde 16/10 (D-10) |
| RS-ALM-09 | Sem quadro do sensor além da validade do último, alarme técnico de enlace. A validade… | "camada de sensores (FW06)"; runMagValidadeTests ("validade MAG: …", com controle negativo) | 🟡 no simulador e cronometrado no kit com o MAG emulado em 30/11/2026; nunca com o MAG |
| RS-ALM-10 | Falha de gravação é alarme técnico e fica até a próxima gravação começar | "falha de armazenamento: os tres retornos que ninguem lia"; "RS-ALM-10: …" (fica acesa até a gravação seguinte, que a apaga) e "D1: …" (sai junto com o exame descartado), com os controles K1, K5 e K6 de `alarmes-armazenamento.py` (D-13) | ✅ |
| RS-ALM-11 | Limites gravados recusados na leitura voltam ao padrão e levantam alarme técnico | runPersistenciaTests ("RS-ALM-11: …", com controle negativo) | ✅ desde 13/10, no simulador: limite corrompido volta ao padrão e o arranque levanta o alarme técnico; aparelho novo não alarma |
| RS-ALM-12 | Calibração vencida (24 h, provisório) levanta alarme técnico | "validade da calibracao"; "RS-ALM-12: com 23 h …" e "… com 25 h …" (em horas escritas desde 02/12/2026, com controle negativo) | 🟡 **não dispara em build nenhum**: `calFactorsMarkDone` só é chamado ao restaurar o que foi salvo (`calStoreLoad`, `calStore.c`); a bateria fabrica a condição |
| RS-ALM-13 | A FR só é julgada contra os limites no modo Ventilador; no Espontâneo, que não mede… | runFase1R2R3Tests ("D-2: …", com controle negativo) | ✅ |
| RS-ALM-14 | Gravação de limites, ajustes ou calibração que falha é alarme técnico de prioridade… | runGravacaoConfigTests ("D-13: …", "R16-13: …", com controle negativo) | ✅ no simulador, 16/10 |
| RS-ALM-15 | Relógio sem hora válida (domínio de backup perdido, ou ano antes de 2026) é alarme… | runRelogioSemHoraTests ("R16-11: …", "D-15: …", com controle negativo) | ✅ no simulador, 16/10. No alvo falta o fio do VBAT (bancada) |
| RS-ALM-16 | Com mais de uma condição de alarme ativa, a faixa mostra a mais grave seguida de "+N"… | runAlarmeContagemTests ("R16-19: …", "D-16: …", com controle negativo) | ✅ no simulador, 17/10 |
| RS-ALM-17 | Os limites de alarme são do paciente: o cadastro de paciente novo ("Novo exame") os… | runDecisoesRtTests ("decisao 2: …", com controle negativo) | ✅ no simulador |
| RS-ALM-18 | A tela de limites é alcançável da monitoração em qualquer estado, inclusive gravando… | runDecisoesRtTests ("decisao 4: …", com controle negativo) | ✅ no simulador; **não visto no kit** |
| RS-ALM-19 | Sem medida de agora (enlace caído, quadro recusado ou com `fault`), a faixa de alarme… | runDecisoesRtTests ("decisao 7: …", com controle negativo) | ✅ no simulador |
| RS-FLX-13 | Um contexto único de exame (`examFlowContext`: sem exame, preparação, ao vivo… | runFase1R2R3Tests ("R-2: …", com controle negativo) | ✅ |
| RS-FLX-14 | Uma sessão de exame tem teto de 24 h: ao chegar nele o exame é finalizado e salvo… | runFase1R4Tests ("R-4: …", com controle negativo); runP23Tests ("P-23: …", com controle negativo); runBaixosTecnicosATests ("R16-20: …", com controle negativo) | ✅ no simulador. Desde 13/10 o encerramento pelo teto tem aviso próprio, na monitoração e na tela inicial (P-23). ⚠️ O exame contínuo de vários dias segue sem recomeço automático: a decidir |
| RS-FLX-15 | Com gravação em curso, o cadastro e a calibração não são alcançados… | runFase1R8Tests ("P-24: …", com controle negativo) | ✅ desde 07/10 |
| RS-FLX-16 | "Retomar" um exame encerrado abre a monitoração no exame encerrado: não volta a… | runRetomarEncerradoTests ("R16-18: …", "D-12: …", com controle negativo); runAuditoriaTests ("RS-FLX-01: retomar mantem FINISHED (D-12)") | ✅ no simulador, 16/10 |
| RS-FLX-17 | O botão de gravar ignora toques no primeiro segundo depois de trocar de função… | runToqueDuploTests ("R16-22: …", "D-17: …", com controle negativo) | ✅ no simulador, 17/10. O toque real no painel não foi refeito |
| RS-FLX-18 | O cadastro de exame novo ("Novo exame") abre vazio: nada do paciente anterior (nome… | runDecisoesRtTests ("decisao 1: …", com controle negativo) | ✅ no simulador |
| RS-FLX-19 | No exame encerrado, o botão de gravar da monitoração diz "Repetir exame" e o primeiro… | runDecisoesRtTests ("decisao 3: …", "D-12: …", "R16-22: …", com controle negativo) | ✅ no simulador; **não visto no kit** |
| RS-ARM-01 | Formato binário versionado, com número mágico e travas de layout em compilação; o… | "exame gravado no formato ANTIGO continua legivel"; runBaixosTecnicosBTests ("R16-28: …", "R16-29: …", com controle negativo); runProteinaTests ("D-20: …": o cabeçalho v3 lido cru do arquivo, e um v2 forjado); "D6: …": o id de exame não se repete depois de apagar (controle K3 de `alarmes-armazenamento.py`; D-13) | ✅ 31/10: a conferência de amostra vale para resultado, gráfico ampliado e CSV (AUD-CORE-APP-013) |
| RS-ARM-02 | Formato antigo continua legível | "cabecalho v1 continua validando", "a contagem v1 nao e inflada pelas notas", "amostra v1 sai do deslocamento antigo", "exportar exame v1" | ✅ |
| RS-ARM-03 | CSV em pt-BR (`;`, vírgula decimal, CRLF), com dados do paciente, data e hora do… | "marcador de evento" (CSV), "periodos invalidos" (coluna Motivo); runLaudoTests ("R16-10: …", "R16-12: …"); runBaixosTecnicosATests ("R16-25: …", com controle negativo); runProteinaTests ("D-20: …", com controle negativo) | ✅ |
| RS-ARM-04 | Lista de exames com paginação e exclusão; a confirmação nomeia o exame; exame em… | "apagar exame", "paginacao" | ✅ |
| RS-ARM-05 | Ajustes, calibração e limites persistem entre reinícios, cada um com CRC; registro… | Calibração: "REV-30: o caminho de LEITURA do calStore". Ajustes: runPersistenciaTests, 8 casos "RS-ARM-05: …" (fábrica sem nada gravado, gravar, não regravar sem mudança, voltar depois de reiniciar, bloco corrompido e bloco cortado recusados, gravação que falha não conta como feita e entra na tentativa seguinte). Limites: na mesma função, os casos "RS-ALM-11: …" (gravar, voltar depois de reiniciar, corrompidos recusados com `LIMITS_LOST`), "B-7: …" (variável repetida), "B-4: …" (troca do bloco no disco) e "PEN-116: …" (mágico próprio MDCL; o antigo MDCA ainda carrega e é regravado; o de outro store é recusado; 03/12/2026). Controles negativos em `tools/controles/persistencia.py`, `limites-repetidos.py`, `gravacao-atomica.py` e `pendencias-0312b.py` (S116a/b). Equação do predito: runAuditoriaMediosTests ("AUD-012: …") | 🟡 na aplicação desde 13/10: gravar, reler, recusar bloco corrompido e não dar por gravado o que falhou, para ajustes e para limites, no simulador com backend em RAM. 🟡 No firmware de demonstração os backends continuam em RAM: nada persiste no alvo. 31/10: a equação do predito persiste com os ajustes (AUD-CORE-APP-012) |
| RS-ARM-06 | Lista de pacientes derivada dos exames, por nome e data de nascimento; peso e altura… | "arquivo de pacientes", runPatientPersistTests; "D-15: a busca de paciente diz 'sem data' …" (02/12/2026, com controle negativo) | ✅ |
| RS-ARM-07 | Armazenamento de exames em memória não volátil no produto | — | ⛔ não há backend no firmware com `DEMO=0` |
| RS-ARM-08 | Exportar os exames em CSV via USB | — | ⛔ a CN2 do kit só é dispositivo e não hospeda pendrive. Pede USB host na placa do produto, ou a placa aparecer como disco no PC |
| RS-ARM-09 | Exportação que falha no meio, na escrita ou na leitura, devolve falha, e a tela não… | runLaudoTests ("R16-08: …", com controle negativo); runAuditoriaBaixosTests ("AUD-031: …", com controle negativo) | 🟡 no simulador, 16/10 e 31/10 |
| RS-ARM-10 | Exame que um reinício interrompeu fica marcado no arquivo e sai "interrompido" na… | runInterrompidoTests ("R16-07: …", "D-14: …", com controle negativo) | ✅ no simulador: corrigido no arranque real em 31/10 (AUD-CORE-APP-001). No alvo, só com memória não volátil (P-18) |
| RS-IHM-01 | Cadastro por sessão com teclado virtual; data `dd/mm/aaaa` com máscara; antropometria… | "validacao do cadastro", "barra automatica na data", "a tela sobe para o teclado nao cobrir o campo"; runBaixosTecnicosBTests ("R16-36: …", com controle negativo) | ✅ |
| RS-IHM-02 | Calibração com estado por sensor (OK, em andamento, falha) e veredito geral | **sem caso do estado por sensor**; "voltar da calibracao para o cadastro" confere só a navegação (revisão de 24/11/2026, D-17) | 🟡 cenográfica |
| RS-IHM-03 | Monitoração com o REE em destaque, tendências, arcos de variabilidade e composição de… | "painel de informacoes", "a vista larga (desenho 01)"; runSubstratosEnergiaTests ("R16-27: …", "D-19: …", com controle negativo); runProteinaTests ("D-20: …", com controle negativo) | ✅ |
| RS-IHM-04 | Tendências com cinco níveis de janela (o primeiro tem 60 amostras: 10 min a 10 s, 30… | "janela de dias: afastar a lente", "arrastar o grafico para ver o passado"; o arrasto pelo dedo: toque real `--arrasto` (08/10, com controle negativo); runEspelhoGraficosTests ("R16-15: …": o espelho do arquivo para ao sair da tela); runBaixosTecnicosATests ("R16-24: …", com controle negativo); "graficos: a 10/30/60 s o primeiro nivel diz …" (02/12/2026, com controle negativo) | ✅ 31/10: toda abertura diz de quem é o gráfico, exame salvo lê sempre o arquivo, e o rodapé mostra paciente e data (AUD-CORE-APP-002 e AUD-CORE-APP-003). O total de energia de exame salvo fica "--" |
| RS-IHM-05 | Navegação central com pilha de retorno | "voltar do cadastro para a inicial" | ✅ 31/10: "Voltar" da busca volta ao cadastro, com o digitado (AUD-CORE-APP-018) |
| RS-IHM-06 | Todo elemento tocável tem pelo menos 44 px e recebe o próprio toque | "todo clicavel das N telas recebe o proprio toque" e "todo comando tem alvo de 44 px", nas telas do roteiro que não são modais; nas três modais (27, 28 e 36), runTecladosTests ("RS-IHM-06: …"): cada tecla dos dois teclados, em todos os modos, pela área de clique que o LVGL usa; os controles do painel da nota com o teclado aberto; e o campo em edição do cadastro | ✅ desde 14/10, no simulador; a menor tecla tem 64×58 px de toque |
| RS-IHM-07 | Textos em português, inglês e espanhol; a troca alcança todas as telas | "idiomas", "a troca de idioma alcanca TODAS as telas"; "plural: …" (a contagem de exames no singular, 14/10) | ✅ |
| RS-IHM-08 | Três temas de cor com contraste mínimo medido como o painel mostra | runThemeTests | ✅ |
| RS-IHM-09 | Ajuste de data, hora e formato de hora (12 ou 24 h), gravado no relógio. O fuso é fixo… | "ajustar o relogio muda o relogio", runCivilTimeTests; runRelogioSemHoraTests ("D-15: …": o seletor de ano); runTelaDoRelogioTests ("relogio: …", com controle negativo) | ✅ |
| RS-IHM-10 | Avisos de licença do software de terceiros | "avisos de licenca"; "RS-IHM-10: …" (5 casos: um confere na tela que a última linha aparece com a caixa rolada até o fim; outro, desde 13/11, que os blocos do texto, juntados, são a constante legal caractere a caractere); "licencas: o texto e dividido em blocos …"; controles `tools/controles/licencas.py` e `licencas-blocos.py` | ✅ desde 14/10: as três que faltavam (`String` e `BQ24295`, LGPL; `BQ27441`, MIT) citadas com o aviso de cada uma. ⚠️ O texto completo da LGPL não está na tela; se basta é da análise jurídica (DOC-SW-06 §1.1) |
| RS-IHM-11 | Tela de serviço: diagnóstico do enlace, identificação, teste do alto-falante… | "tela de servico (SW06)" | ✅ |
| RS-IHM-12 | Fatores de calibração dos analisadores, com faixas e referências do cilindro | "fatores de calibracao dos analisadores" | 🟡 30/10: tela e persistência sem produtor nem consumidor: nenhuma conta lê os fatores (AUD-CORE-APP-026) |
| RS-MAG-01 | UART4 a 115200 8N1 em PC10/PC11 | — (só no alvo) | 🟡 compila; nunca ligada a um analisador. Desde 26/11/2026 a recepção é lida (`magUartDrena` → `magProto`) e o byte com erro de quadro, ruído ou paridade não entra (vira corte) |
| RS-MAG-02 | Comandos `0xC1` (autocalibração), `0xCB` (inicia exame), `0xCF` (encerra), terminados… | runMagTests | ✅ no simulador |
| RS-MAG-03 | Iniciar exame é recusado antes de 40 s de autocalibração | runMagTests ("a espera de 40 s e uma REGRA") | ✅ |
| RS-MAG-04 | Transporte que falha não congela a máquina de estados | runMagTests ("TRANSPORTE QUE FALHA NAO PODE CONGELAR A MAQUINA") | ✅ |
| RS-MAG-05 | Interpretar os quadros de dados do analisador | runMagB0140Tests ("MAG B01.40: …", com controle negativo) | 🟡 desde 26/11/2026, pelo protocolo B01.40 (`ESPEC_INTERFACE_MAG4.md`): quadro de exame lido e convertido, no simulador; nunca com o MAG; FiO2 suposta (decisão do RT em aberto) |
| RS-MAG-06 | Tratar a recusa do analisador a um comando. No `DEMO=0`: depois de encerrar, o exame… | runMagB0140Tests ("MAG B01.40: …") e runMagZeramentoTests ("MAG zerando: …"), com controle negativo | 🟡 no simulador e no kit (01/12/2026), com o MAG emulado; nunca com o MAG. A recusa do 0xC1 ainda é só contada: a calibração anda por relógio |
| RS-PLT-01 | Execução sem RTOS, em laço único cooperativo | inspeção de código (`LV_USE_OS` = `LV_OS_NONE` no `lv_conf.h`, `main.c`) | ✅ por inspeção |
| RS-PLT-02 | Marcadores de arranque legíveis por SWD (`g_bootStep`) | leitura por SWD na placa, em 01/09/2026 e de novo na bancada 9, 24 e 25/11/2026, com o `e9434ae` em `DEMO=1` e `DEMO=0` (`g_bootStep` = 8, `g_falta` = 0) | ✅ no alvo, no `e9434ae` |
| RS-PLT-03 | Detectar travamento e reagir (watchdog) | **sem caso na bateria** (o simulador não tem falta do núcleo nem GPU); no kit, por SWD, em 17/11/2026 (bancada 6): `g_falta` 1 e 7 e o bit 31 de `g_gpu2dErro`, tela vermelha e LEDs | 🟡 parcial: a parada por falta, assert, `Error_Handler` e espera da GPU fica visível (tela vermelha). Laço eterno fora disso e o watchdog continuam ⛔ R-1, Fase 3; mudar a classificação do P-02 é decisão do RT |
| RS-PLT-04 | O simulador compila a mesma árvore de aplicação do firmware | a própria bateria | ✅ |
| RS-PLT-05 | Proteções numéricas: com VO2 abaixo de 1 mL/min, ou VCO2 negativo, RQ e REE valem zero… | runFase2R5Tests ("R-5: …", com controle negativo); runSubstratosTests ("P-12: …", idem) | ✅ desde 08/10, no simulador. ⚠️ O sinal negativo **não** é recusado na entrada, de propósito: um analisador lendo o ar pode entregá-lo, e a regra depende do contrato do MAG4 (R-6). Durante o exame quem o julga é a plausibilidade |
| RS-PLT-06 | Monitorar e gerenciar a energia do equipamento (carga, bateria, alimentação) | — | 🟡 código herdado, não adaptado; o kit não tem os chips de carga e bateria. 30/10: `powerOff` não tem chamador, e o desligamento não fecharia o exame (AUD-CORE-APP-025) |
| RS-PLT-07 | Com o build de demonstração (`DEMO=1`), a tela diz que os dados são de demonstração | — | ⛔ não implementado. Até 13/11/2026 esperava autorização para mexer em `demo_backends.*`; desde então o arquivo não é mais protegido (DOC-SW-09, regra 4) e o item depende só de ser priorizado |
| RS-PLT-08 | Memória protegida: pilha com guarda, heap com limite, nenhum vetor escrito fora do… | runFase2R9Tests ("R-9: …", com controle negativo); runBaixosTecnicosBTests ("R16-30: …", com controle negativo) | 🟡 desde 08/10 os vetores do rasterizador de fontes têm limite conferido (R-9), no simulador; a guarda de `MemVertex` tem caso desde 14/10 (a do glifo composto, não). Pilha com guarda e `MSPLIM` seguem na Fase 3; o heap da newlib tem limite zero desde 26/11/2026 (`_sbrk` de `syscalls.c` recusa e para com `g_falta` 8; conferido no mapa e na desmontagem, sem caso de bateria: o simulador não liga esse `_sbrk`) |

## 6. Requisitos sem verificação automática

10 dos 88 requisitos não têm caso na bateria: os que só se verificam no alvo, os pendentes e os de persistência que a bateria não instala. Outros 11 têm caso, mas o caso não verifica tudo o que o requisito diz (situação 🟡 na matriz).

| Requisito | Resumo | Situação |
|---|---|---|
| RS-FLX-02 | Iniciar a monitoração só com todos os sensores aprovados na calibração | 🟡 a aprovação é encenada (sempre aprova) até haver MAG4 |
| RS-MED-10 | Conferir o VO2 recebido contra FiO2, FeO2, FeCO2 e VE (Haldane) | ⛔ R-6, Fase 3 |
| RS-ALM-05 | Os valores dos limites de fábrica | ⛔ planilha nunca chegou; os sugeridos são provisórios |
| RS-ARM-07 | Armazenamento de exames em memória não volátil no produto | ⛔ não há backend no firmware com `DEMO=0` |
| RS-ARM-08 | Exportar os exames em CSV via USB | ⛔ a CN2 do kit só é dispositivo e não hospeda pendrive. Pede USB host na placa do produto, ou a placa aparecer como disco no PC |
| RS-IHM-02 | Calibração com estado por sensor (OK, em andamento, falha) e veredito geral | 🟡 cenográfica |
| RS-MAG-01 | UART4 a 115200 8N1 em PC10/PC11 | 🟡 compila; nunca ligada a um analisador. Desde 26/11/2026 a recepção é lida (`magUartDrena` → `magProto`) e o byte com erro de quadro, ruído ou paridade não entra (vira corte) |
| RS-PLT-03 | Detectar travamento e reagir (watchdog) | 🟡 parcial: a parada por falta, assert, `Error_Handler` e espera da GPU fica visível (tela vermelha). Laço eterno fora disso e o watchdog continuam ⛔ R-1, Fase 3; mudar a classificação do P-02 é decisão do RT |
| RS-PLT-06 | Monitorar e gerenciar a energia do equipamento (carga, bateria, alimentação) | 🟡 código herdado, não adaptado; o kit não tem os chips de carga e bateria. 30/10: `powerOff` não tem chamador, e o desligamento não fecharia o exame (AUD-CORE-APP-025) |
| RS-PLT-07 | Com o build de demonstração (`DEMO=1`), a tela diz que os dados são de demonstração | ⛔ não implementado. Até 13/11/2026 esperava autorização para mexer em `demo_backends.*`; desde então o arquivo não é mais protegido (DOC-SW-09, regra 4) e o item depende só de ser priorizado |

## 7. Cadeia de risco: perigo → requisito → verificação

Gerada por `tools/gera-rastreabilidade.py` a partir do DOC-SW-07 §1 e do
DOC-SW-03 (§5.2.3 e §7.3.3). A situação de cada requisito é a da matriz acima.

| Perigo | Falha | Requisito | Situação do requisito | Situação do perigo |
|---|---|---|---|---|
| P-01 | O build padrão (`DEMO=1`) mostra valores inventados pelo gerador… | RS-PLT-07 | RS-PLT-07: ⛔ não implementado. Até 13/11/2026 esperava autorização para mexer em `demo_backends.*`; desde então o arquivo não é mais protegido (DOC-SW-09, regra 4) e o item depende só de ser priorizado | 🔴 |
| P-02 | Travamento em laço infinito com a última imagem congelada, números… | RS-PLT-03 | RS-PLT-03: 🟡 parcial: a parada por falta, assert, `Error_Handler` e espera da GPU fica visível (tela vermelha). Laço eterno fora disso e o watchdog continuam ⛔ R-1, Fase 3; mudar a classificação do P-02 é decisão do RT | 🔴 |
| P-03 | Não há som de alarme no firmware (sem backend de áudio) | RS-ALM-01 | RS-ALM-01: 🟡 o padrão está verificado no simulador; **não há som no firmware**. 31/10: com o tique de 100 ms do produto, a média é a do projeto, e cada fase oscila um tique (AUD-CORE-APP-019); valores contra a IEC 60601-1-8 seguem com o RT | 🔴 |
| P-04 | Nenhum alarme fisiológico em SETUP e CALIBRATING, nem o de FiO2 | RS-ALM-08 | RS-ALM-08: ✅ desde 25/09; o teto de 24 h desde 16/10 (D-10) | ⚪ |
| P-05 | Em FINISHED, o alarme fisiológico vale e o técnico de… | RS-ALM-08, RS-FLX-13, RS-ALM-19 | RS-ALM-08: ✅ desde 25/09; o teto de 24 h desde 16/10 (D-10); RS-FLX-13: ✅; RS-ALM-19: ✅ no simulador | 🟢 simulador, 25/09 |
| P-06 | A flag "estável" do exame novo vem da janela de 5 min do exame… | RS-MED-04, RS-FLX-11 | RS-MED-04: ✅ número provisório; RS-FLX-11: ✅ desde 25/09 na gravação (D-3) e desde 12/10 em "Pronto" (D-9, P-25), no simulador | 🟢 simulador, 25/09 |
| P-07 | O painel Info mostrava o resumo de outro exame com o nome do… | RS-FLX-11 | RS-FLX-11: ✅ desde 25/09 na gravação (D-3) e desde 12/10 em "Pronto" (D-9, P-25), no simulador | 🟢 simulador, 24/09 |
| P-08 | O tempo do exame é contagem de tiques de 500 ms, e não tempo real… | RS-FLX-12 | RS-FLX-12: ✅ no simulador, com o delta injetado. No alvo o delta vem de `HAL_GetTick`, que desde 03/12/2026 sai do cristal: +0,001 % em 605 s no kit (bancada 12) | 🟡 simulador, 06/10; no alvo falta medir |
| P-09 | Entrar na tela somava 500 ms ao exame e podia gravar amostra (R4-02) | RS-FLX-12 | RS-FLX-12: ✅ no simulador, com o delta injetado. No alvo o delta vem de `HAL_GetTick`, que desde 03/12/2026 sai do cristal: +0,001 % em 605 s no kit (bancada 12) | 🟢 simulador, 24/09 |
| P-10 | Energia acumulada com deriva de arredondamento em float32 (R4-03) | RS-MED-06 | RS-MED-06: ✅ | 🟢 simulador, 24/09 |
| P-11 | Um toque, curto ou longo, no botão de 36×30 px apaga o exame em… | RS-FLX-06 | RS-FLX-06: ✅ desde 07/10, no simulador. Guardar o exame abortado como "interrompido" fica como débito (D-5) | 🟢 simulador, 07/10 |
| P-12 | VO2 minúsculo dá RQ infinito; valores negativos passam; CV sem… | RS-PLT-05, RS-MED-02 | RS-PLT-05: ✅ desde 08/10, no simulador. ⚠️ O sinal negativo **não** é recusado na entrada, de propósito: um analisador lendo o ar pode entregá-lo, e a regra depende do contrato do MAG4 (R-6). Durante o exame quem o julga é a plausibilidade; RS-MED-02: ✅ | 🟢 simulador, 08/10 e 14/10 |
| P-13 | Corrupção de memória latente no rasterizador de fontes (R-9) | RS-PLT-08 | RS-PLT-08: 🟡 desde 08/10 os vetores do rasterizador de fontes têm limite conferido (R-9), no simulador; a guarda de `MemVertex` tem caso desde 14/10 (a do glifo composto, não). Pilha com guarda e `MSPLIM` seguem na Fase 3; o heap da newlib tem limite zero desde 26/11/2026 (`_sbrk` de `syscalls.c` recusa e para com `g_falta` 8; conferido no mapa e na desmontagem, sem caso de bateria: o simulador não liga esse `_sbrk`) | 🟢 simulador, 08/10; no alvo falta ler |
| P-14 | A calibração da tela sempre aprova; "MAG pronto" é só o fim de 40… | RS-FLX-02, RS-MAG-05, RS-MAG-06 | RS-FLX-02: 🟡 a aprovação é encenada (sempre aprova) até haver MAG4; RS-MAG-05: 🟡 desde 26/11/2026, pelo protocolo B01.40 (`ESPEC_INTERFACE_MAG4.md`): quadro de exame lido e convertido, no simulador; nunca com o MAG; FiO2 suposta (decisão do RT em aberto); RS-MAG-06: 🟡 no simulador e no kit (01/12/2026), com o MAG emulado; nunca com o MAG. A recusa do 0xC1 ainda é só contada: a calibração anda por relógio | 🔴 |
| P-15 | A condição do gás (STPD ou ATPS) não está definida no contrato com… | RS-MED-10 | RS-MED-10: ⛔ R-6, Fase 3 | ⚪ |
| P-16 | Os limites de alarme sugeridos não são clínicos (planilha nunca… | RS-ALM-05 | RS-ALM-05: ⛔ planilha nunca chegou; os sugeridos são provisórios | ⚪ |
| P-17 | A FR é julgada no modo Espontâneo, onde não aparece na tela (R2-02) | RS-ALM-13 | RS-ALM-13: ✅ | 🟢 simulador, 25/09 |
| P-18 | No firmware de demonstração, ajustes, limites e calibração ficam… | RS-ARM-05, RS-ARM-07 | RS-ARM-05: 🟡 na aplicação desde 13/10: gravar, reler, recusar bloco corrompido e não dar por gravado o que falhou, para ajustes e para limites, no simulador com backend em RAM. 🟡 No firmware de demonstração os backends continuam em RAM: nada persiste no alvo. 31/10: a equação do predito persiste com os ajustes (AUD-CORE-APP-012); RS-ARM-07: ⛔ não há backend no firmware com `DEMO=0` | 🔴 |
| P-19 | O relógio do kit nunca foi acertado (nasce em 2000) | RS-IHM-09, RS-ALM-15 | RS-IHM-09: ✅; RS-ALM-15: ✅ no simulador, 16/10. No alvo falta o fio do VBAT (bancada) | 🟡 simulador, 16/10: a regra (D-15); o fio do VBAT do DK2, na bancada |
| P-20 | Pilha sem guarda; `_sbrk` sem limite; pool do LVGL que acaba cai… | RS-PLT-08 | RS-PLT-08: 🟡 desde 08/10 os vetores do rasterizador de fontes têm limite conferido (R-9), no simulador; a guarda de `MemVertex` tem caso desde 14/10 (a do glifo composto, não). Pilha com guarda e `MSPLIM` seguem na Fase 3; o heap da newlib tem limite zero desde 26/11/2026 (`_sbrk` de `syscalls.c` recusa e para com `g_falta` 8; conferido no mapa e na desmontagem, sem caso de bateria: o simulador não liga esse `_sbrk`) | 🔴 |
| P-21 | Drivers antigos `SensorSpo2` e `EtCO2` sobre a mesma UART4 | — (DOC-SW-06 §3) | — | 🟢 firmware pelo Makefile, 14/10 |
| P-22 | No simulador, as teclas do tour apagavam o exame em gravação (R8-02) | — | — | 🟢 simulador, 24/09 |
| P-23 | O teto de 24 h (D-4) finaliza o exame sozinho, sem aviso próprio… | RS-FLX-14 | RS-FLX-14: ✅ no simulador. Desde 13/10 o encerramento pelo teto tem aviso próprio, na monitoração e na tela inicial (P-23). ⚠️ O exame contínuo de vários dias segue sem recomeço automático: a decidir | 🟡 simulador, 13/10: o aviso está feito; o recomeço segue em aberto |
| P-24 | `examFlowEnterSetup` e `examFlowEnterCalibration` trocam o estado… | RS-FLX-15 | RS-FLX-15: ✅ desde 07/10 | 🟢 simulador, 07/10 |
| P-25 | Em "Pronto", antes de gravar, a monitoração mostra as curvas do… | RS-FLX-11 | RS-FLX-11: ✅ desde 25/09 na gravação (D-3) e desde 12/10 em "Pronto" (D-9, P-25), no simulador | 🟢 simulador, 12/10 |
| P-26 | Sem medida de agora (enlace caído ou quadro recusado do sensor), o… | RS-MED-05, RS-MED-11, RS-MED-13 | RS-MED-05: ✅ o quadro recusado desde 16/10 (R16-01); o motivo "calibração vencida" nunca ocorre hoje (ver RS-ALM-12); RS-MED-11: 🟡 no simulador, 16/10 e 31/10; RS-MED-13: ✅ no simulador; **a confirmar com o contrato do MAG4** o que o `fault` dele quer dizer | 🟢 simulador, 16/10 |
| P-27 | O resultado e o CSV podiam levar o número de outro trecho, de… | RS-MED-07, RS-MED-08, RS-ARM-03, RS-ARM-09 | RS-MED-07: 🟡 coeficientes não conferidos por profissional; RS-MED-08: ✅ 31/10: exame sem amostras mostra "--" e "0 amostras", com o nome dele (AUD-CORE-APP-007); RS-ARM-03: ✅; RS-ARM-09: 🟡 no simulador, 16/10 e 31/10 | 🟢 simulador, 16/10 |
| P-28 | Depois do teto de 24 h (D-4), o exame encerrado sozinho levava ao… | RS-ALM-08 | RS-ALM-08: ✅ desde 25/09; o teto de 24 h desde 16/10 (D-10) | 🟢 simulador, 16/10 |
| P-29 | Gravação de limites, ajustes ou calibração que falhava passava… | RS-ALM-14 | RS-ALM-14: ✅ no simulador, 16/10 | 🟢 simulador, 16/10 |
| P-30 | Reinício no meio da gravação (energia, travamento, um watchdog no… | RS-ARM-10 | RS-ARM-10: ✅ no simulador: corrigido no arranque real em 31/10 (AUD-CORE-APP-001). No alvo, só com memória não volátil (P-18) | 🟢 simulador, 31/10 (AUD-CORE-APP-001) |
| P-31 | A tela de resultado dizia "estável" de qualquer trecho com CV… | RS-MED-08 | RS-MED-08: ✅ 31/10: exame sem amostras mostra "--" e "0 amostras", com o nome dele (AUD-CORE-APP-007) | 🟢 simulador, 16/10 |
| P-32 | "Retomar" um exame encerrado o levava a "Pronto": apagava o aviso… | RS-FLX-16 | RS-FLX-16: ✅ no simulador, 16/10 | 🟢 simulador, 16/10 |
| P-33 | Com mais de uma condição de alarme ativa, a faixa mostrava só a… | RS-ALM-16 | RS-ALM-16: ✅ no simulador, 17/10 | 🟢 simulador, 17/10 |
| P-34 | "Iniciar gravação" e "Finalizar" são o mesmo botão, sem trava: um… | RS-FLX-17 | RS-FLX-17: ✅ no simulador, 17/10. O toque real no painel não foi refeito | 🟢 simulador, 17/10 |
| P-35 | As equações de predito eram aplicadas a criança, e cadastro… | RS-MED-07 | RS-MED-07: 🟡 coeficientes não conferidos por profissional | 🟢 simulador, 17/10 |
| P-36 | Os arcos GORD/CARB eram a fração do O2, lida como fração da… | RS-IHM-03 | RS-IHM-03: ✅ | 🟢 simulador, 17/10 |
| P-37 | O CSV levava o nome do paciente cru e as notas sem tratar aspas… | RS-ARM-03 | RS-ARM-03: ✅ | 🟢 simulador, 17/10 |
| P-38 | O que vinha do disco entrava sem conferência: nome e nascimento do… | RS-ARM-01 | RS-ARM-01: ✅ 31/10: a conferência de amostra vale para resultado, gráfico ampliado e CSV (AUD-CORE-APP-013) | 🟢 simulador, 31/10 (AUD-CORE-APP-013) |
| P-39 | O nitrogênio urinário é digitado pelo operador (D-20): um número… | RS-MED-12 | RS-MED-12: ✅ no simulador, 27/10; constantes a conferir pela equipe clínica. 31/10: o painel fecha ao sair da tela (AUD-CORE-APP-005) | 🟡 simulador, 27/10 |
| P-40 | A tela de gráficos ampliados guarda o exame de que leu por último… | RS-IHM-04 | RS-IHM-04: ✅ 31/10: toda abertura diz de quem é o gráfico, exame salvo lê sempre o arquivo, e o rodapé mostra paciente e data (AUD-CORE-APP-002 e AUD-CORE-APP-003). O total de energia de exame salvo fica "--" | 🟢 simulador, 31/10 |
| P-41 | Exame que não carrega abre o resultado com os números e o nome do… | RS-MED-08 | RS-MED-08: ✅ 31/10: exame sem amostras mostra "--" e "0 amostras", com o nome dele (AUD-CORE-APP-007) | 🟢 simulador, 31/10 |
| P-42 | O cadastro de um exame novo abre com nascimento, sexo, peso e… | RS-IHM-01, RS-FLX-18 | RS-IHM-01: ✅; RS-FLX-18: ✅ no simulador | 🟢 simulador, 18/11 (caso e controle R1); falta o kit |
| P-43 | Limites de alarme ajustados para um paciente seguem para o… | RS-ALM-04, RS-ALM-17 | RS-ALM-04: ✅; RS-ALM-17: ✅ no simulador | 🟢 simulador, 18/11 (R2 e R2b); falta o kit |
| P-44 | Sem `sensorsTick` periódico não há alarme de enlace: em `DEMO=0`… | RS-ALM-09 | RS-ALM-09: 🟡 no simulador e cronometrado no kit com o MAG emulado em 30/11/2026; nunca com o MAG | 🟡 o tique roda nos dois builds desde 26/11/2026; trazido ao registro em 30/10 |
| P-45 | O relógio do sistema saía do MSI (R16-17): limite de pior caso de… | RS-FLX-12 | RS-FLX-12: ✅ no simulador, com o delta injetado. No alvo o delta vem de `HAL_GetTick`, que desde 03/12/2026 sai do cristal: +0,001 % em 605 s no kit (bancada 12) | 🟡 medido no kit em 03/12 (bancada 12): +0,001 % em 605 s, contra +0,91 % com o MSI; falta o baud da UART4 com o MAG real e a reação do CSS a uma falha provocada |
| P-46 | No exame encerrado, o botão de gravar da monitoração começava… | RS-FLX-19 | RS-FLX-19: ✅ no simulador; **não visto no kit** | 🟢 simulador, 18/11 (R3 a R3e); falta o kit |
| P-47 | Gravando, os limites de alarme só se alcançavam saindo da… | RS-ALM-18 | RS-ALM-18: ✅ no simulador; **não visto no kit** | 🟢 simulador, 18/11 (R4); falta o kit |
