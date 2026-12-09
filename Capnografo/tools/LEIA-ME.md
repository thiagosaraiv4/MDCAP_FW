# Ferramentas de verificação

Scripts que acham defeito que **compilação, `navtest` e captura de tela não
acham**. Cada um nasceu de um defeito real; a razão está no cabeçalho do
próprio script.

Rodar a partir de `Capnografo/`, como nos exemplos (`python tools/...`); o
cabeçalho diz quando é outra pasta (`pilha-pior-caso.py` roda de dentro de
`HM_BL/`, e `sim-cobertura-resumo.py` sozinho, da pasta do build de cobertura).
Os `.py` precisam de Python 3 e, fora as exceções abaixo, só da biblioteca
padrão:

- `font-vs-oficial.py` usa `fontTools` (o `font-cmap.py` não: lê o `cmap` à
  mão, com `struct`);
- `toque-real-windows.py` e `compara-capturas.py` usam Pillow;
- `fidelidade-desenho.py` usa Pillow e numpy;
- `emulador-mag.py` usa pyserial (`import serial`), só com `--porta`; o
  `--teste` não precisa dele, mas compila `mag-interop.c` com o gcc do Qt
  (`C:\Qt\Tools\mingw1310_64`);
- `mag-por-swd.py` e `mag-mede-enlace.py` usam o OpenOCD e o `nm` que vêm no
  STM32CubeIDE, e o cabo do ST-LINK no kit;
- `pilha-pior-caso.py` lê os `.ci` de um build do firmware feito com
  `-fcallgraph-info=su` (a receita está no cabeçalho);
- `sim-cobertura.sh` compila com o Qt 6.11.1 e o MinGW `mingw1310_64`, e o
  `sim-cobertura-resumo.py` usa o `gcov` desse mesmo MinGW;
- `icons/gen.py` pede svglib, reportlab, Pillow e PyMuPDF;
- `auditoria-quiosque.ps1` é PowerShell 5.1, sem Python;
- `bancada-desempenho.py` usa o gravador e o `gdb` que vêm no STM32CubeIDE, e o
  Pillow só no `--tela`.

> Vieram de `MDCAP_FW/tools/` em 04/09/2026, resgatados antes de a pasta do
> H743 ser apagada: são da camada de **aplicação**, não do firmware antigo, e
> continuam valendo. Os arquivos de referência que eles usam (as duas `.ttf` e
> o `UFL-1.0.txt`) vieram junto, para `HM_BL/Docs/Font/`.

| Script | Pergunta que responde |
|---|---|
| `i18n-vocab.py` | Que palavras da tabela ainda estão sem acento? |
| `i18n-coluna.py` | A coluna de um idioma mudou desde tal commit? |
| `font-cmap.py` | A fonte cobre os glifos que a interface usa? |
| `font-vs-oficial.py <Ubuntu-R.ttf oficial>` | Quanto a fonte embutida difere da Ubuntu Regular 0.83 oficial (tabela `name`, cobertura, glifo a glifo)? |
| `ufl-verbatim.py [calLicenses.c]` | O texto da UFL na tela de licenças é igual, caractere a caractere, ao `UFL-1.0.txt` oficial? Código 1 se difere; o argumento serve para testar numa cópia sabotada |
| `verifica-nul.sh` | Algum arquivo de texto de `HM_BL` ou de `tools` tem byte NUL? Antes de varrer, fabrica um arquivo com NUL e exige que o detector o ache |
| `toque-real-windows.py` | Um toque de dedo no simulador vira clique? |
| `toque-real-windows.py --widgets` | Dropdown, slider, teclado e gráfico reagem ao dedo? (fumaça) |
| `toque-real-windows.py --saida` | A seta e a saída sem teclado se comportam? Sem mouse ligado (`SM_MOUSEPRESENT` = 0) o Windows esconde a seta no sistema inteiro: as checagens dela saem INCONCLUSIVO e o modo, INVÁLIDO (3), desde 14/10/2026 |
| `toque-real-windows.py --escala N` | E com a interface encolhida, o dedo cai no lugar? |
| `toque-real-windows.py --usb` | O seletor de exames do pendrive abre sozinho, e um toque escolhe? |
| `toque-real-windows.py --arrasto` | O dedo arrasta o gráfico ampliado no tempo, no gráfico e na faixa da escala — igual ao mouse? |
| `toque-real-windows.py --barra` | Os botões da barra de status respondem na monitoração e **só** nela? |
| `toque-real-windows.py --nota` | A nota do evento abre sem teclado, o campo sobe o teclado e "Anotar" fecha tudo pelo dedo — igual ao mouse? |
| `toque-real-windows.py --abortar` | Gravando, o botão vermelho **só pergunta** pelo dedo, o véu engole o toque em "Finalizar teste", "Manter Exame" mantém e "Descartar Exame" descarta sem salvar — igual ao mouse? |
| `controle-negativo-toque.py controles/<x>.py [T1 …]` | O modo do toque real **falha** com a regra desfeita, e falha **só com o dedo** quando o desfeito é o caminho do toque? Antes de sabotar, roda a linha de base (build limpo e o modo; sai com 1 se não passar, desde 03/12/2026, PEN-139). Uma sabotagem por build; restaura e confere o SHA-1 |
| `unit.sh [--referencia]` | Os módulos de perigo (`magProto`, `magRx`, `substrates`, `sensors`, `calibration`), em C puro e sem LVGL, passam nos testes de unidade de `test/unit/`? Confere também a lista de casos contra `test/unit/referencia.txt` (PEN-065, 03/12/2026) |
| `unit-controle-negativo.py` | Cada teste de unidade falha com a regra desfeita? Sete sabotagens, uma por vez, restaurando byte a byte. Fica fora de `controles/` porque roda ao ser importado |
| `tinta-sobre-preenchimento.py` | Algum texto foi posto sobre cor sólida com a tinta errada? |
| `misra-busca.py [HM_BL] [HM_BL.map]` | O código próprio em C usa alguma construção que o MISRA C:2025 proíbe e que nunca aparece aqui (`union`, `_Generic`, threads, `ctype.h`, `malloc`...)? Todo `.h` tem guarda de inclusão? Lista também o que é desvio (intrínsecos CMSIS, `__attribute__`, alocação do LVGL). Com o `.map`, confere quem puxa o `malloc`. Código 1 se falhar. Portão 2 do DOC-SW-16, desde 08/12/2026 |
| `fidelidade-desenho.py` | Quantos pixels a tela implementada está fora do desenho do William? |
| `cor-de-curva.py` | A cor de uma curva cumpre semântica, separação em daltonismo e contraste nos três temas? |
| `auditoria-quiosque.ps1` | Os `.bat` do modo quiosque funcionam a partir do pacote extraído, e o PC fica como estava? |
| `gera-rastreabilidade.py` | As tabelas de rastreabilidade da documentação (requisito → teste, perigo → requisito) estão em dia com os requisitos e os perigos? `--confere` só confere |
| `sim-construir.sh` | O simulador de depuração compila **e liga**? (ligação em duas etapas: o `ld` pode sair com erro calado e deixar um `.exe` zerado) |
| `sim-rodar.ps1 -bateria [-referencia <log>]` | A bateria passa, com dados isolados, e os **nomes** dos casos são os da rodada de referência? Desde 02/12/2026 apaga o registro antes, sai 2 sem registro novo, 1 com falha ou caso que sumiu, e senão o código do simulador |
| `sim-rodar.ps1 -tiros [-tema <t>]` | As 43 capturas do roteiro saem (uma por entrada de `s_tour`, em `Simulador/lvglsimulator.cpp`)? Grava também `estado.csv`: o estado do exame, os alarmes e a primeira amostra de cada foto. Desde 14/10/2026 a captura é **reproduzível**: o simulador conta o tempo em tiques fixos, e a mesma árvore dá as mesmas fotos (fora o relógio de parede) |
| `compara-capturas.py <referência> <nova>` | Alguma tela mudou desde a rodada de referência, fora do relógio de parede? Código 1 e a lista das que mudaram; `--prova <pasta>` é o controle negativo. Com ele, olha-se uma rodada inteira e, nas seguintes, só as telas acusadas |
| `controle-negativo.py controles/<x>.py [S1 …]` | Cada caso novo **falha** com a regra desfeita? Desde 02/12/2026 roda antes a bateria limpa e não sabota se ela tiver qualquer falha. Uma sabotagem por build; restaura e confere o SHA-1. Chama o `sh` do Git: rodar do Git Bash |
| `bancada-desempenho.py` | **Na placa, pelo cabo do CN8:** quantos quadros por segundo, quanto dura o pior quadro, quanto do tempo vai na fonte, quanto demora o toque e em quanto tempo a numeração da GPU dá a volta (R16-05)? Lê o `g_perf` sem parar o processador, com os endereços tirados do `.elf` pelo `gdb`, e para se o `.elf` não for o do binário gravado. `--zera`, `--estresse 1`, `--estado`, `--tela <png>`; `--confere` confere o `.elf` e as contas sem placa. Roteiro em `HM_BL/Docs/ROTEIRO-BANCADA-1-DEVKIT.md` (24/10/2026). **Desde 11/11/2026** lê também os 20 contadores da bancada 2 (áreas invalidadas e estouros, leiaute, pixels, espera da GPU, duração das tarefas das telas) e o cache de glifo quando o `.elf` os tem, segue lendo o `.elf` antigo, e grava em `D:\arquivo-capnografo\bancada-2\medidas.csv`; roteiro da bancada 2 em `D:\arquivo-capnografo\bancada-2\ROTEIRO.md`, controles em `controles/bancada-2.py` |
| `controle-negativo.py --ancoras` | A âncora de toda sabotagem de `tools/controles/` aparece uma vez só no código? Sem compilar, em segundos. Vale depois de mexer em código que algum controle sabota: em 16/10/2026 o S2 do `roteiro.py` estava com a âncora duplicada e não rodava |
| `autoteste-controles.py` | As ferramentas de controle negativo funcionam? Sem simulador e sem compilar: a troca de toda sabotagem de `controles/` em LF e em CRLF, a linha de base do `controle-negativo.py` (sai com 1 antes de sabotar se a bateria tiver falha) e o aborto do `controle-negativo-toque.py` com id inexistente. Nada é gravado na árvore; código 0 se tudo passou |
| `controles/` | Não é script: 60 arquivos de sabotagem, um por assunto, cada um com a lista `SABOTAGENS` (`id`, `o_que`, `arquivo`, `de`, `para`, `espera`) que o `controle-negativo.py` lê. Os três do toque real (`abortar-toque.py`, `nota-toque.py`, `arrasto-toque.py`) trazem também `MODO` e o campo `onde`, e são do `controle-negativo-toque.py` |
| `sim-cobertura.sh [medir]` | Que linhas e desvios de `HM_BL/Application/App` a bateria **não** alcança? Build próprio com `--coverage` em `Simulador/build/cobertura`, roda a bateria sem janela e resume pelo `sim-cobertura-resumo.py`; com `medir`, só mede de novo. Linha executada não é linha verificada: isso é dos controles negativos. No Git Bash |
| `sim-cobertura-resumo.py <pasta App>` | O resumo por arquivo (linhas e desvios tomados) a partir dos `.gcno`/`.gcda` da pasta corrente. Chamado pelo `sim-cobertura.sh`; sozinho, de dentro de `Simulador/build/cobertura/debug` |
| `pilha-pior-caso.py [build/pilha] [-nN]` | Qual o pior caso **estático** da pilha do firmware, pelo grafo de chamadas do GCC? Dá o pior caminho direto do `main` e de cada interrupção, o de cada candidata a callback e um limite composto para N níveis de chamada indireta (`-n`, 2 se omitido). Não é prova: a prova é medir no alvo. Sai com 0 e não julga |
| `emulador-mag.py --porta COMx [--fr N]` | O fluxo e a tela andam com um MAG (protocolo B01.40) emulado no PC, sem o analisador? Pela CN2 (build `DEMO=0 MAG_USB=1`) ou por adaptador USB-serial de 3,3 V no CN1, 115200 8N1. Também `--autocal`, `--zeramento` e `--co2-frio`, em segundos. Não valida medida |
| `emulador-mag.py --teste` | O que o emulador manda é lido pelo leitor do firmware? Roda uma sessão inteira em tempo virtual e passa os bytes por `magRx.c`, `magProto.c` e `magSensor.c`, compilados com o `mag-interop.c`. Código 0 se bate |
| `mag-interop.c` | Não se roda sozinho: o programa de C que o `emulador-mag.py --teste` compila com o leitor do firmware; lê um arquivo de bytes e imprime o que saiu, em chave=valor |
| `mag-por-swd.py --elf <HM_BL.elf> [--fr N] [--dura s]` | O emulador do MAG falando com o kit **só pelo cabo do ST-LINK**, sem CN2 nem adaptador: grava os bytes na fila do `magRx.c` com o programa rodando. Prova do `magRx` para dentro; não prova UART4, CN1, USB nem o que o kit transmite. Exige o build `DEMO=0 MAG_USB=1`, a CN2 desligada, e confere que a flash do kit é a do `.elf`. Também `--autocal`, `--zeramento`, `--co2-frio` e `--so-um-quadro` |
| `mag-mede-enlace.py --elf <HM_BL.elf> [--fr N] [--respiracoes N]` | Quanto tempo o enlace dos sensores fica caído com o MAG emulado mandando um quadro por respiração, e em quanto tempo cai depois que ele para? Por SWD, sem tela; mesmas exigências do `mag-por-swd.py` |
| `icons/gen.py` | Gera os bitmaps A8 de `HM_BL/Application/App/gui/lucide.c` a partir dos SVG da pasta |

```bash
python tools/i18n-vocab.py --ascii es     # palavras sem acento no espanhol
python tools/i18n-coluna.py en HEAD~1     # código 1 se o inglês mudou
python tools/font-cmap.py nova.ttf --compara
python tools/toque-real-windows.py caminho/QtLvgl.exe   # código 0 se todo toque clicou
python tools/toque-real-windows.py pacote/MetabolixM1.exe --saida --sem-qt-no-path
python tools/tinta-sobre-preenchimento.py --prova   # código 1 se achou
python tools/compara-capturas.py <referência> %TEMP%/hmbl-tiros   # código 1 se alguma tela mudou
python tools/compara-capturas.py --prova <referência>             # controle negativo
python tools/controle-negativo.py --ancoras   # código 1 se alguma âncora sumiu ou duplicou
python tools/autoteste-controles.py           # as ferramentas de controle, sem simulador
python tools/emulador-mag.py --teste          # código 0 se o leitor do firmware bate
python tools/emulador-mag.py --porta COM7 --fr 6   # MAG emulado, respiração lenta
sh tools/sim-cobertura.sh                     # cobertura da bateria (Git Bash)
python tools/fidelidade-desenho.py captura.png desenho.jpg [--dialogo]
python tools/fidelidade-desenho.py --prova          # controle negativo
python tools/cor-de-curva.py --confere              # a CURVE_RQ de mdiTheme.c
python tools/cor-de-curva.py --prova                # controle negativo
powershell -File tools/auditoria-quiosque.ps1 -Pacote <pasta extraída do ZIP>
```

## Por que existem

**`i18n-vocab.py`** — em 17/08/2026 a acentuação passou por `navtest` 362/362 e
por 75 capturas com **onze palavras ainda sem acento**. `Manutencao` sem
cedilha ocupa a mesma largura, cabe no cartão e não chama atenção em foto
nenhuma. Listar o vocabulário de uma coluna põe as palavras ainda em ASCII puro
lado a lado, onde elas não se escondem.

**`i18n-coluna.py`** — ao mexer numa coluna, o risco não é o erro que aparece: é
o `replace` que vaza para a coluna vizinha. Vazamento para o inglês não quebra
compilação, não derruba o `navtest` e não aparece na captura.

**`font-cmap.py`** — glifo ausente não vira erro de compilação, vira **caixa
vazia na tela**. E os ícones da interface foram fundidos na fonte em codepoints
de Latin Extended-A (51 dos 128 ocupados), então trocar de tipografia sem levar
os ícones junto apaga todos eles de uma vez — com o `navtest` passando verde.

> ⚠️ `Docs/Font/Ubuntu-Regular.ttf` **não é a Ubuntu original**: é byte a byte
> igual ao `SystemFont_extraido.ttf`, ou seja, o subconjunto já com os ícones.

**`font-vs-oficial.py`** — mede *quanto* a fonte embutida difere da Ubuntu
oficial, em vez de deixar isso como nota. Baixe a `ubuntu-font-family-0.83` da
Canonical e aponte para ela: o script compara tabela `name`, cobertura e o
desenho glifo a glifo. Em 21/08/2026 mostrou 240 codepoints contra 1.194 e **50
dos 51 glifos do Latin Extended-A trocados**, com o texto corrido idêntico — que
é o que caracteriza a fonte como *Modified Version* para efeito da UFL.

**`ufl-verbatim.py`** — desmonta os literais em C de `calLicenses.c`, remonta o
texto e compara com `Docs/Font/UFL-1.0.txt`, que é o arquivo oficial da
Canonical. Aviso legal alterado por descuido não quebra compilação nem teste;
este script quebra. De 13/11 a 02/12/2026 ele mesmo estava quebrado: a regex
não casava com `static const char licencas[]` e o script parava antes de
comparar.

**`toque-real-windows.py`** — em 10/09/2026 o simulador exigia **dois toques**
por botão no painel de toque, com o `navtest` verde e o mouse funcionando. A
bateria aperta o dedo por evento sintético, dentro do Qt; o painel passa pela
pilha de toque do Windows, onde o toque virava mouse fabricado pelo Qt e o
aperto chegava **depois** da soltura. Este script injeta toque pelo próprio
Windows (`InjectTouchInput`) e conta cliques, com o **mouse como controle
positivo**: se o mouse não clica 6 de 6, o alvo está errado e o resultado sai
INVÁLIDO. Abre o simulador em tela cheia por ~1 min e mexe no cursor. Guarda:
só toca se a janela da frente for a do simulador.

> Ganhou modos depois disso, e o cabeçalho do script descreve cada um: `--widgets`
> (controles da apresentação — é **fumaça**, não guarda de regressão: o binário
> sabotado passa nele), `--saida` (seta do mouse e saída sem teclado, medida pelos
> **pixels** do cursor), `--usb` (seletor de exames do pendrive, com um CSV ruim e
> um bom; pendrive de verdade fica de fora), `--escala N` (interface encolhida), `--sem-qt-no-path`
> (pacote do `windeployqt`, sem Qt no PATH). Em 17/09 ganhou `--arrasto`: anda
> pelo tour uma tecla por vez e confere no log do app a tela da frente, porque
> as teclas em rajada fizeram o teste arrastar a tela de calibração achando que
> era o gráfico. Também ganhou `--barra`, que confere o oposto do óbvio: depois
> de sair da monitoração, tocar no ponto do botão de abortar exame não pode
> fazer nada. Em 21/09 ganhou `--nota`. Os pontos de toque saem do objeto na
> tela; `lv_obj_align` é relativo à área de conteúdo do pai, e a coordenada
> calculada à mão errou 22 px. Códigos: 0 ok, 1 falhou, 3 inválido,
> 4 **abortado** — este último separado de propósito, para uma contra-prova que
> aborta não ser lida como uma que falhou.
>
> Em 07/10 ganhou `--abortar`, para a pergunta de abortar do R-8, que a bateria
> só exercita com `lv_obj_send_event`. Roda o percurso duas vezes, cada uma num
> simulador novo: com o mouse (controle) e com o dedo. Não usa gancho novo no
> simulador: "está gravando?" sai de uma tecla do tour, que o app recusa por
> escrito quando há gravação; "há exame salvo?" sai dos arquivos da pasta de
> dados; "a pergunta está aberta?" sai do botão vermelho e da faixa âmbar na
> tela. Três escolhas que o cabeçalho explica: o exame começa pelo botão
> "Iniciar gravação" e **não** pela tela 39 do tour, que abre a pergunta pelo
> mesmo botão que se quer testar; "a tela mudou" não vale como "a pergunta
> abriu", porque no comportamento antigo a tela também muda; e a preparação é
> sempre com o mouse, para um toque que não chega **falhar** em vez de sair
> inválido.
>
> Em 08/10 o `--nota` e o `--arrasto` **voltaram a chegar ao que testam**. Os
> dois andavam pelo tour com PageDown. A tela 14 do tour deixa um exame
> gravando, e desde o R8-02 (24/09) as teclas do tour são recusadas gravando:
> em 07/10 o `--nota` saiu inválido, parado na 14. O `--arrasto` tinha um
> segundo defeito atrás desse: depois da tela 30 ele apertava F9, que desde
> 06/10 aborta o exame e monitora sem gravar. Cada um ganhou o caminho que lhe
> serve:
>
> - o `--nota` chega pelo **fluxo real**: F2 e dois cliques de mouse, em
>   "Iniciar gravação" e em "Marcar evento". É o caminho do operador, e a regra
>   que trancou o tour não tranca o botão. O campo chega vazio, então "Anotar"
>   só fecha; gravar a nota é caso da bateria;
> - o `--arrasto` chega por um **gancho novo do simulador**, `HM_BL_TOUR=30`,
>   que abre a tela 30 do tour quando o splash acaba. Arrastar para o passado
>   exige mais de uma janela de exame gravado, e desde o R-4 o relógio do exame
>   é o tempo real: pelo fluxo real seriam mais de dez minutos por percurso. O
>   gancho passa pela mesma guarda das teclas (`LvglSimulator::tourOpen`) e só
>   vale no arranque, quando não há exame.
>
> Os dois passaram a rodar em **dois percursos**, mouse e dedo, cada um num
> simulador novo, como o `--abortar`, e a ler o estado pela assinatura do que
> se espera ver (o "Anotar" verde, que muda de lugar com o teclado; o botão AO
> VIVO, que só existe fora do agora). Os três modos de dois percursos pedem
> binário de 24/09 em diante ("está gravando?" sai da recusa das teclas do
> tour), e o `--arrasto` de 08/10 em diante: num pacote mais antigo saem
> **inválidos**, e não falham.
>
> Resultado de 08/10, build de depuração, 1920×1080: `--nota` **código 0**, 4
> checagens com o mouse e 4 com o dedo; `--arrasto` **código 0**, 3 e 3. Cinco
> rodadas com 0 de cada um, quatro na escala 2,25 e uma com `--escala 0.8`. No
> pacote 1.0.13, de 22/09, os dois saem com código 3, dizendo por quê.

**`controle-negativo-toque.py`** — o `controle-negativo.py` roda a bateria, e a
bateria não passa pelo Windows. Este roda um modo do toque real para cada
sabotagem (`controles/abortar-toque.py`, `controles/nota-toque.py`,
`controles/arrasto-toque.py`), e distingue dois tipos: a **regra**
desfeita tem de falhar com o mouse e com o dedo, pela checagem esperada; o
**caminho do toque** desfeito tem de falhar só com o dedo. Código 3 (inválido)
e 4 (abortado) não contam como "pega": um modo que não mediu nada não provou
que veria. Abre o simulador em tela cheia uma vez por sabotagem. Em 08/10: as
cinco do `--nota` e as quatro do `--arrasto` foram pegas, uma por build, cada
uma pela checagem esperada. Desde 02/12/2026 a âncora pode atravessar a
quebra de linha também em arquivo CRLF (o `calCharts.c`): a conferência e a
troca são as mesmas do `controle-negativo.py` (`conta()` e `aplica()`, que
normalizam CRLF para LF, trocam e devolvem o CRLF), e o `--ancoras` de lá
confere também estes controles. Antes, quatro deles (T1, T4, T5 e N1) passavam
no `--ancoras` e saíam "NÃO APLICADA" aqui. Id inexistente aborta, como no
irmão. `python tools/autoteste-controles.py` confere tudo isso sem simulador.

**`controles/tour.py`** — é do `controle-negativo.py`, o da bateria. Em 08/10
a guarda do R8-02 saiu de `tourKey` e foi para `tourOpen`, por onde passam as
teclas e o `HM_BL_TOUR`. Com a guarda tirada do lugar novo caem dois casos, e
só eles, ambos "R8-02: …".

**`tinta-sobre-preenchimento.py`** — a auditoria A-04 achou `COL_BG_APP`
servindo de **tinta sobre cor sólida** em botões: "Apagar exame" dava 3,72 no
tema claro e 3,97 no ardósia, que é o tema que vai para a placa. O raciocínio
por trás do defeito é sedutor — o fundo do app é o oposto de luminância do
acento, logo serve de tinta sobre ele — e é falso, porque no tema claro o
acento é um teal ESCURO. A bateria não pegava: ela varre tinta sobre **fundo**,
e preenchimento não é fundo. Captura de tela também não pega: texto com
contraste ruim continua legível para quem já sabe o que está escrito. A busca
atravessa quebra de linha de propósito — na correção, **quatro dos quinze**
sítios escaparam do primeiro grep só por estarem escritos em duas linhas.

**`fidelidade-desenho.py`** — em 17/09/2026 a pergunta era se as telas estavam
"100% iguais" ao desenho do William. A resposta não sai de diferença pixel a
pixel: as duas imagens mostram pacientes, curvas e horários diferentes. O
script mede a **geometria dos blocos** por perfil de brilho, que sobrevive ao
RGB565 e ao JPEG. Com `--dialogo`, mede a caixa de cada classe de cor (botão
vermelho, faixa âmbar, botão verde, acento). Tem três controles negativos:

- `--prova`: o desenho contra ele mesmo deslocado 20 px;
- `--prova-dialogo`: deslocado 12 px;
- `--prova-borda`: a captura deslocada 12 px.

Cada detector tem de acusar o deslocamento, senão está cego. Os números de cada
tela estão em `HM_BL/Docs/desenho-william/LEIA-ME.md`.

**`cor-de-curva.py`** — em 21/09/2026 a curva de RQ usava o mesmo verde-azulado
da curva de VO₂ (ΔE **0,0**), e verde é a cor de "normal". O script cobra em
número os três critérios do Thiago:

- matiz violeta (250–285°), fora do alarme e do aviso da IEC 60601-1-8;
- ΔE 2000 ≥ 20 da curva de EE em visão normal e ≥ 15 simulada em protan,
  deutan e tritan (Machado 2009);
- contraste ≥ 4,5:1, porque a legenda é texto.

A paleta é lida de `mdiTheme.c`, para nenhum número copiado envelhecer. O
`--prova` simula vermelho de alarme × verde de OK em deuteranopia, e o ΔE tem
de desabar. A bateria refaz as mesmas contas em C++, e as duas batem até a
primeira casa.

**`auditoria-quiosque.ps1`** — os três `.bat` do pacote 1.0.11 só podem ser
provados a partir da cópia **extraída**, com PATH mínimo e dados isolados. Em
24 verificações, confere:

- que o simulador roda com a pasta de trabalho no pacote, venha a chamada de
  onde vier (a prova é o `navtest.log` gravado lá);
- tela cheia e uma cópia só;
- a recusa sem o `.exe`;
- o atalho na Inicializar, aberto como o Windows abre no login;
- uma pasta com acento, espaço, parênteses e `&`;
- o desinstalar.

Recusa começar se já houver atalho ou simulador aberto, e termina conferindo
que o PC ficou como estava. Armadilha registrada no cabeçalho: no PowerShell
5.1, `Start-Process -Wait` espera também os processos filhos, e a primeira
versão travou ali.

Ver também `verifica-nul.sh`, aqui nesta pasta: procura byte NUL em arquivo de
texto — um NUL faz `grep` e `ripgrep` pularem o arquivo **calados**, e "nenhum
resultado" vira "não procurei". Ele traz controle negativo próprio: planta um
NUL e exige que o detector o ache antes de reportar árvore limpa.

> Este parágrafo apontava para `../check-arm.sh` e `../size-arm.sh` até
> 05/09/2026. Os dois viviam em `MDCAP_FW/` e foram apagados junto com a pasta
> em `252c6f6` — o mesmo commit que trouxe estes utilitários para cá. A guarda
> de NUL do `check-arm.sh` foi resgatada antes, e é o `verifica-nul.sh`.

**`sim-construir.sh`, `sim-rodar.ps1`, `controle-negativo.py`** — viviam na pasta
temporária da sessão e foram apagados pelo Windows entre 25/09 e 06/10/2026,
junto com os registros de referência da bateria. São o que toda rodada usa:
compilar, rodar a bateria comparando os **nomes** dos casos (em 24/09 um caso
deixou de rodar sem falhar, e o total sozinho não mostrou) e desfazer cada
regra para ver o caso falhar. Em 06/10 a sabotagem da tela 34 do roteiro
**passou verde** depois de uma mudança num auxiliar de teste: o caso cobrava
"> 0" e o auxiliar passou a pôr uma leitura na janela. Mexeu no auxiliar,
repete os controles dos casos que dependem dele.

**`estado.csv` da captura** — "38 png, código 0" diz que os arquivos saíram, e
não o que mostram. Por onze dias as telas com exame foram fotografadas com o
ar no lugar do paciente, e duas traziam "Falha ao gravar" na faixa pelo menos desde 22/09.
O arquivo põe ao lado de cada foto o que o aparelho tinha na hora; e
`runRoteiroTests()`, na bateria, percorre o mesmo roteiro e recusa essas telas.
**As fotos continuam tendo de ser olhadas.**
