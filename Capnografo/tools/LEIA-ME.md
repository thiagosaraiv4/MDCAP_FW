# Ferramentas de verificação

Scripts que acham defeito que **compilação, `navtest` e captura de tela não
acham**. Cada um nasceu de um defeito real; a razão está no cabeçalho do
próprio script.

Rodar a partir de `Capnografo/tools/`. Precisam só de Python 3 — sem
dependências, exceto `font-vs-oficial.py` e `font-cmap.py`, que usam
`fontTools`, e `toque-real-windows.py`, que usa Pillow.

> Vieram de `MDCAP_FW/tools/` em 04/09/2026, resgatados antes de a pasta do
> H743 ser apagada: são da camada de **aplicação**, não do firmware antigo, e
> continuam valendo. Os arquivos de referência que eles usam (as duas `.ttf` e
> o `UFL-1.0.txt`) vieram junto, para `HM_BL/Docs/Font/`.

| Script | Pergunta que responde |
|---|---|
| `i18n-vocab.py` | Que palavras da tabela ainda estão sem acento? |
| `i18n-coluna.py` | A coluna de um idioma mudou desde tal commit? |
| `font-cmap.py` | A fonte cobre os glifos que a interface usa? |
| `toque-real-windows.py` | Um toque de dedo no simulador vira clique? |
| `toque-real-windows.py --widgets` | Dropdown, slider, teclado e gráfico reagem ao dedo? (fumaça) |
| `toque-real-windows.py --saida` | A seta e a saída sem teclado se comportam? |
| `toque-real-windows.py --escala N` | E com a interface encolhida, o dedo cai no lugar? |
| `toque-real-windows.py --usb` | O seletor de exames do pendrive abre sozinho, e um toque escolhe? |
| `tinta-sobre-preenchimento.py` | Algum texto foi posto sobre cor sólida com a tinta errada? |

```bash
python tools/i18n-vocab.py --ascii es     # palavras sem acento no espanhol
python tools/i18n-coluna.py en HEAD~1     # código 1 se o inglês mudou
python tools/font-cmap.py nova.ttf --compara
python tools/toque-real-windows.py caminho/QtLvgl.exe   # código 0 se todo toque clicou
python tools/toque-real-windows.py pacote/MetabolixM1.exe --saida --sem-qt-no-path
python tools/tinta-sobre-preenchimento.py --prova   # código 1 se achou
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
este script quebra.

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
> (pacote do `windeployqt`, sem Qt no PATH). Códigos: 0 ok, 1 falhou, 3 inválido,
> 4 **abortado** — este último separado de propósito, para uma contra-prova que
> aborta não ser lida como uma que falhou.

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

Ver também `verifica-nul.sh`, aqui nesta pasta: procura byte NUL em arquivo de
texto — um NUL faz `grep` e `ripgrep` pularem o arquivo **calados**, e "nenhum
resultado" vira "não procurei". Ele traz controle negativo próprio: planta um
NUL e exige que o detector o ache antes de reportar árvore limpa.

> Este parágrafo apontava para `../check-arm.sh` e `../size-arm.sh` até
> 05/09/2026. Os dois viviam em `MDCAP_FW/` e foram apagados junto com a pasta
> em `252c6f6` — o mesmo commit que trouxe estes utilitários para cá. A guarda
> de NUL do `check-arm.sh` foi resgatada antes, e é o `verifica-nul.sh`.
