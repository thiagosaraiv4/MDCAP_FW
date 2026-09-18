# As telas do William — o que são e o que muda

Três telas que o William desenhou para o Metabolix M1, entregues em 17/09/2026.
Guardadas aqui porque chegaram como anexo de conversa, e anexo de conversa se
perde.

> **A `02-monitoracao-painel.jpg` foi implementada em 17/09/2026.** O que não
> foi copiado dela — e o porquê de cada item — está no fim deste arquivo e no
> `ESTADO_DO_PROJETO.md`.

| arquivo | tela |
|---|---|
| `01-monitoracao-larga.jpg` | monitoração com os dois gráficos ocupando a largura toda |
| `02-monitoracao-painel.jpg` | monitoração com gráficos à esquerda e painel de números à direita |
| `03-apagar-exame.jpg` | diálogo de confirmação de apagar exame |

As três são **800×480**, a resolução exata do painel. É o melhor que um desenho
pode trazer: não há reinterpretação de tamanho no caminho.

## Dá para executar com 100% de fidelidade?

**Visualmente equivalente, sim. Pixel a pixel, não** — por três motivos medidos,
e não estimados.

1. **O painel é RGB565.** Medindo as cores do desenho e expandindo para o que o
   painel mostra, cada canal anda até **7 níveis**: o fundo `#161616` chega ao
   olho como `#101410`. Invisível, mas não é o mesmo número. (A mesma conta que
   explicou a divergência do A-04 — ver `ESTADO_DO_PROJETO.md`, 16/09.)
2. **A tipografia não é a do aparelho.** Hoje roda um subconjunto da Ubuntu com
   os ícones fundidos em Latin Extended-A. O tipo do desenho é outro. As fontes
   saem de um TrueType em tempo de execução (`Fonts/tt_font.c`), então **um
   tamanho novo é uma linha**; uma FAMÍLIA nova exige o arquivo da fonte,
   licença para uso embarcado comercial e conferir a cobertura de acentos com
   `tools/font-cmap.py`.
3. **Suavização de borda.** A ferramenta de desenho e a LVGL suavizam texto de
   jeitos diferentes. As letras não coincidem pixel a pixel nunca.

## O que já existe, e o que é rearranjo

Já montado e em uso: cartões arredondados com borda, gráfico com escala nos dois
lados (`calCharts.c`), arco com número dentro (`calorimeter.c`), diálogo modal
com fundo escurecido (`examList.c`), e os ícones `ICON_TRASH`, `ICON_HOME` e
`ICON_ATTENTION`.

Rearranjo, sem tecnologia nova: cabeçalho com dados do paciente, cartões de REE e
RQ no topo, eixo de VO2/VCO2 de 0 a 800 (hoje 100–400), RQ 0–1,6 com EE
1.000–5.000 à direita (hoje 0,6–1,4 e 0–3.000), fileira de cinco arcos, faixa
âmbar de aviso.

⚠️ **A sombra do cartão do diálogo é o único item com custo de CPU.** A LVGL
desenha, mas com desfoque; e o Ricardo já relatou ~30 fps na placa. Medir com
`g_perf` antes de prometer.

## Três coisas do desenho que NÃO devem ser copiadas

1. **"PROT 13"** — o aparelho não mede oxidação proteica: exige nitrogênio
   urinário de 24 h. A tela de hoje mostra "n/d" de propósito
   (`updateSubstrates`, em `calorimeter.c`). Um número ali é medida inventada.
2. **"1.63 cm"** de altura — são 163 cm, ou 1,63 m.
3. **"10 minutos" com o eixo indo até 20:00** na tela 1, e até 10:00 na tela 2,
   com o mesmo rótulo. Um dos dois está errado.

Menores: a data "Abr 24, 2026" está na ordem do inglês; e as curvas saem do zero
em rampa, que é forma de dado sintético — o exame real do loop nunca começa
assim.

## Como medir a fidelidade — feito, em 17/09/2026

A tela `02-monitoracao-painel.jpg` **está implementada**, e a medida existe:
`tools/fidelidade-desenho.py`, com controle negativo próprio (`--prova`).

    python tools/fidelidade-desenho.py <captura>.png HM_BL/Docs/desenho-william/02-monitoracao-painel.jpg

Ela NÃO compara pixel a pixel — as duas imagens têm pacientes, curvas e horários
diferentes, e isso dominaria o número sem dizer nada sobre layout. Compara a
geometria dos blocos pelo perfil de brilho, que sobrevive ao RGB565 e ao JPEG.

Resultado da tela 02: coluna da direita a **4 px** do desenho; primeiro cartão
**15 px** abaixo, por causa de uma faixa de estado e cronômetro que o desenho
não tem e o aparelho precisa. O que ficou de fora do desenho, e por quê, está no
`ESTADO_DO_PROJETO.md` de 17/09/2026.

As outras duas telas seguem sem implementação.
