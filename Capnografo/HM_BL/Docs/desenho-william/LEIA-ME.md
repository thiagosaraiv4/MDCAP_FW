# As telas do William — o que são e o que muda

Cinco telas que o William desenhou para o Metabolix M1: três entregues em
17/09/2026 e duas em 21/09/2026, com a mensagem de que o Paulo as aprovou para
os alinhamentos de espaçamento, tipografia e cor. Guardadas aqui porque chegaram
como anexo de conversa, e anexo de conversa se perde.

> **As cinco estão implementadas** — a 02 em 17/09, as outras quatro em 21/09 —
> e cada uma foi MEDIDA contra o desenho (tabela abaixo). O que não foi copiado,
> e o porquê de cada item, está no fim deste arquivo e no `ESTADO_DO_PROJETO.md`.

| arquivo | tela | captura do tour | medida contra o desenho |
|---|---|---|---|
| `01-monitoracao-larga.jpg` | monitoração com os gráficos na largura toda | 37 | pílula de REE **exata na horizontal**; **17 px acima** do desenho desde 22/09, quando a linha do paciente encolheu de 58 para 38 px a pedido da revisão (ver `PAT_H` em `calorimeter.c`). Era 1 px em 21/09 |
| `02-monitoracao-painel.jpg` | monitoração com gráficos à esquerda e números à direita | 02 | coluna da direita a **4 px**; 1º cartão 15 px abaixo (faixa de estado) |
| `03-apagar-exame.jpg` | diálogo de apagar exame | 17 | caixa a **1 px**, botão vermelho a **2 px**, faixa âmbar a **3 px** |
| `04-resumo-diario.jpg` | o painel do botão Info, agora "Resumo diário" | 14 | laterais e base a **até 2 px**; topo 19 px abaixo (barra de status acesa) |
| `05-nota-do-evento.jpg` | nota do marcador de evento | 27 (e 36, com teclado) | caixa **exata**, botão verde a **1 px** |

As cinco são **800×480**, a resolução exata do painel. É o melhor que um desenho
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

## Três coisas dos desenhos de 17/09 que NÃO devem ser copiadas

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

Para os diálogos há o modo `--dialogo`, que acha a caixa do diálogo (pela borda
de 1 px na captura; pelo degrau do véu no desenho, onde o véu é quase preto) e
os blocos de cor — botão vermelho, faixa âmbar, botão verde, bloco de acento —
por CLASSE de cor e não por valor, porque o desenho usa tons que a paleta do
aparelho não tem. Controles negativos: `--prova-dialogo` e
`--prova-borda <captura>`, ambos acusando os 12 px plantados.

    python tools/fidelidade-desenho.py <captura>.png HM_BL/Docs/desenho-william/03-apagar-exame.jpg --dialogo

## Mudanças de 22/09/2026 que afastam a monitoração do desenho, a pedido

Revisão clínica (pai do Thiago), com a tela vista a 1,5 m num painel de 7":

- **Os gráficos trocaram de lugar**: RQ/EE em cima, VO2/VCO2 embaixo. No desenho
  é o contrário.
- **A linha do paciente é mais baixa** (38 px, em vez dos 58 medidos no desenho),
  e os números das escalas estão em 12 px. O espaço foi para as curvas.
- **O EE ficou vermelho, como no desenho** — esta aproxima. Antes era o azul do
  VCO2.
- As faixas dos eixos são VO2 100–500 e EE 1.000–4.000. O desenho põe 0–800 e
  1.000–5.000.

As medidas da tabela lá em cima são de 21/09 e valem para a coluna da direita e
para os diálogos; o bloco do paciente não bate mais com o desenho, de propósito.

## O que dos desenhos de 21/09 NÃO foi copiado, e por quê

1. **A barra de status escurecida atrás dos diálogos.** Ela fica acesa: é ela
   que carrega a faixa de alarme, e a IEC 60601-1-8 quer o sinalizador visível
   com qualquer coisa aberta. É daí o topo 19 px abaixo no Resumo diário.
2. ~~**O âmbar escuro com texto branco** da faixa do apagar.~~ **Copiado em
   22/09/2026**, a pedido do William, junto com o branco no cartão de REE. As
   cores do desenho dão 4,27 e 4,22 com branco. Entraram as mais próximas delas
   que passam de 4,5 (`#108070` e `#906c10`, a 4,71). O custo em deuteranopia
   está no `ESTADO_DO_PROJETO.md`. O vermelho do "Apagar exame" continua sendo o
   da paleta, que é cor normativa de alarme.
3. **A sombra desfocada** dos cartões de diálogo: custo de CPU sem medida na
   placa. Borda de 1 px e véu fazem a separação.
4. **O texto de 8–10 px das pílulas da vista larga** ("predito indisponível",
   "normal 0,70–1,00"). Nesse tamanho não se lê a um metro num 7". As pílulas
   ficam com nome, valor e unidade; o contexto está nos cartões da vista de
   painel, a um toque.
5. **"VO₂" com subscrito e o "⚠" desenhado**: a fonte do aparelho não tem esses
   glifos (conferido com `tools/font-cmap.py`). Sai "VO2" e o ícone de alerta da
   própria fonte.
6. **O eixo de tempo sob os gráficos** (0, 2:00 … 20:00), nas duas monitorações.
   Continua de fora — e o desenho 01 diz "10 minutos" com o eixo indo a 20:00.
