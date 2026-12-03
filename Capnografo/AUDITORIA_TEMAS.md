# Auditoria adversarial do mecanismo de temas

> **Commit auditado:** `e3f2190` (tag `tres-temas`) · **Data:** 10/09/2026
>
> **Estado: OITO APLICADOS.** A-01 em 11/09/2026, A-03 e A-04 em 15/09/2026;
> A-07, A-09, A-10, A-11 e A-13 em 14/10/2026. Abertos: A-02, A-05, A-06, A-08
> e A-12.
> O resto continua registrado e não aplicado — para retomar, ver
> [Como retomar](#como-retomar).
>
> **Revisto em 22/09/2026:** nenhum item novo foi aplicado desde 15/09. Os
> papéis de cor, que o A-04 levou a quinze, agora são **vinte**. Em 21/09
> entraram `ON_WARN` e `CURVE_RQ`. Em 22/09 entraram `ACCENT_DEEP`, `WARN_DEEP`
> e `ON_DEEP`, e o `ON_WARN` saiu (ver a nota no fim do A-04); à noite, `CURVE_EE`,
> a cor da curva de EE, que era o mesmo azul do VCO2. É vermelha, a pedido, e a
> bateria cobra que fique a ΔE ≥ 10 do `ALARM` em visão normal. A auditoria
> externa de 22/09 mediu ~9,1–9,4 do `ALARM` com daltonismo, e 5,0–5,6 das
> barras verdes de marcador em deuteranopia: está no backlog.
>
> **Revisto em 02/12/2026, no código:** a contagem não mudou. Seguem abertos
> A-02, A-05, A-06, A-08 e A-12. No A-02, o `demo_backends.c` deixou de ser
> protegido em 13/11/2026 (não pede mais autorização), mas os ajustes continuam
> em RAM no aparelho, nos dois builds, e a dica da tela segue "Vale no proximo
> arranque do aparelho." (`i18n.c`, `STR_GEN_THEME_HINT`). Desde 25/11/2026 o
> tema é gravado ao escolher; no simulador ele vale ao reabrir, e no aparelho
> se perde no reinício.
>
> Artefatos em [`HM_BL/Docs/auditoria-temas/`](HM_BL/Docs/auditoria-temas/):
> o patch, o arnês de reprodução e a foto antes/depois.

---

## Veredito

| | |
|---|---|
| **Firmware, caminho A — bancada** | ✅ **LIBERADO, com ressalvas** |
| **Tema claro** | ✅ **A-01, A-03 e A-04 CORRIGIDOS** (11 e 15/09/2026). Nenhum papel de fundo é mais usado como tinta; pior par tinta/preenchimento agora **4,94** |
| **Apresentação na Advantech** | ✅ liberado — o A-01 foi aplicado e provado pelo caminho de produção |
| **Pacote B (port do Ricardo) — bancada** | ⚠️ não recomendado — A-06 |

**Por que a bancada está liberada:** no código de tema não há caminho para
HardFault, e no MCU o tema é **sempre ardósia** — a persistência é em RAM e não
sobrevive ao reinício (A-02), então o A-01 não é alcançável lá. A regressão zero
do ardósia foi provada na rodada anterior.

**As ressalvas:** A-03 e A-05 são falhas de legibilidade do tema de **produção**,
anteriores aos temas. Não impedem o bring-up, mas entram no arquivo de risco. E
nada disto rodou em placa.

---

## Matriz de achados

| ID | Sev. | Local | Gatilho | Impacto |
|---|---|---|---|---|
| ~~**A-01**~~ | ~~**CRÍTICO**~~ | `app.cpp:536-538`, `splash.c:287` | tema "claro" gravado + reinício | ~~cinco botões em **1,00:1**, barra de status escura~~ ✅ **CORRIGIDO 11/09/2026** |
| A-02 | Médio | `demo_backends.c:22` | escolher tema no MCU | escolha perdida no reinício; o aviso da tela é falso |
| ~~A-03~~ | ~~Médio~~ | `examList.c:444` | confirmar "Apagar exame" | ~~ação destrutiva em **3,97:1 no ardósia**~~ ✅ **CORRIGIDO 15/09/2026** — 4,94 com `COL_ON_ALARM` |
| ~~A-04~~ | ~~Médio~~ | **15** pontos (não 8), `text_color = COL_BG_APP` | tema claro | ~~acento 3,98 · OK 4,11 · alarme 3,72~~ ✅ **CORRIGIDO 15/09/2026** — três papéis novos |
| A-05 | Médio | barra de status, tela 11 | alarme ativo | mensagem de alarme **3,74 ardósia / 4,32 claro** |
| A-06 | Médio | pacote B (fora da tag) | UART no pacote B | UART 1.6.3 sobre cabeçalhos DMA/RCC 1.5.0 que diferem |
| ~~A-07~~ | Baixo | `mdiTheme.c:228` | edição por teclado/encoder | ~~contorno de foco **vermelho de alarme**~~ ✅ **14/10/2026**: secundária é o `ACCENT_2`; caso "A-07: …" |
| A-08 | Baixo | curvas VO₂/VCO₂ | escala de cinza | tema contraste: ΔE **4,3** entre as curvas |
| ~~A-09~~ | Baixo | `mdiTheme.c:233` | 2ª chamada de `themeInstallLvgl` | ~~`lv_memzero` em estilo em uso~~ ✅ **14/10/2026**: o estilo é iniciado uma vez; sem caso (latente) |
| ~~A-10~~ | Baixo | `mdiTheme.c:167` | `.bss` corrompido (REV-34) | ~~leitura fora de `s_temas`~~ ✅ **14/10/2026**: `themeCol()` confere o tema ativo; sem caso (só com `.bss` corrompido) |
| ~~A-11~~ | Baixo | `general.c:480`, `i18n.c:628` | reordenar temas | ~~"Claro" aplica outro tema, sem teste que pegue~~ ✅ **14/10/2026**: caso "A-11: …" casa cada opção pelo nome, nos três idiomas |
| A-12 | Baixo | `*.launch` | duas ST-LINK ligadas | pode gravar a placa errada; não verificado |
| ~~A-13~~ | Baixo | comentários | — | ~~dois comentários descrevem o A-01 como correto~~ ✅ **14/10/2026**: reescritos (`settingsStore.c`, `lv_conf.h`) |

---

## A-01 · ✅ CORRIGIDO em 11/09/2026

> O patch desta seção (`patch-A01.diff`) foi aplicado, a pedido, para a
> apresentação na Advantech. **Provado pelo caminho de produção**, com o
> `settings.bin` forjado no tema claro e arranque normal
> (`forja-settings.py` + `reproduz-A01.ps1`):
>
> - **sem o patch**: os cinco botões da tela de configurações saem brancos
>   sobre branco, e a barra de estado fica escura — o 1,00:1 desta seção;
> - **com o patch**: os cinco aparecem legíveis e a barra clareia;
> - **controle do ardósia**: as duas telas diferem em **0,000%** fora da barra
>   de estado (o que difere é o relógio, 52×22 px).
>
> Bateria 731 ok / 0 falhas nos dois estados do arquivo de exames; firmware
> 0 errors, 7 warnings, `text 488.688` (+208 bytes). Vai no pacote
> `MetabolixM1_simulador_v1.0.4.zip`.
>
> ⚠️ **O `reproduz-A01.ps1` ganhou uma guarda no mesmo dia.** Ele ativava a
> janela com `AppActivate` e fotografava sem conferir: nesta rodada fotografou
> o **Firefox** quatro vezes, e o `F7` que ele manda abriu a "Navegação com
> cursor do teclado" do navegador. Agora ele traz a janela para a frente e
> **aborta** se ela não vier.

### O achado original — o tema salvo é aplicado tarde demais

### O mecanismo

A ordem real de arranque:

```
main_app()                                   app.cpp
  themeInstallLvgl()        :536   <- s_ativo ainda e ARDOSIA (inicializacao estatica)
  appInit()                 :538
    mainPageStyle.bg        :261   <- resolvido no ARDOSIA
    StatusStyle.bg          :269   <- resolvido no ARDOSIA
    SplashInit()            :373
      settingsStoreLoad()   splash.c:287  -> themeSet(tema salvo)   <- TARDE DEMAIS
```

Com "claro" gravado, o tema embutido da LVGL fica escuro, o estilo de tinta dos
botões fica com o `COL_TEXT` do ardósia (`#f0f4f8`), e a barra de status e a
página ficam com as cores do ardósia. Só as telas montadas **depois** pegam o
tema claro.

O `#f0f4f8` do ardósia e o `BG_PANEL` do claro (`#f0f4f8`) arredondam para o
**mesmo** `#f7f7ff` no RGB565. Texto e fundo ficam idênticos: **1,00:1**.

### Reproduzido pelo caminho de produção

Um `settings.bin` com CRC válido, forjado por `forja-settings.py`, lido pelo
`settingsStoreLoad()` de verdade — simulador em modo normal, com
`HM_BL_EXAMS` apontando para uma pasta de rascunho, sem tocar no AppData.

| região da tela de configurações | `e3f2190` | com o patch | controle ardósia |
|---|---|---|---|
| botão "Calibração" | **1,00** | **14,89** | 15,04 → 15,04 |
| botão "Voltar" | **1,00** | **13,95** | 14,37 → 14,37 |
| fundo da barra de status | `#101418` escuro | `#efeff7` claro | inalterado |

![A-01 antes e depois](HM_BL/Docs/auditoria-temas/A01-antes-depois.png)

### Por que nada pegou

As 105 capturas da rodada de 10/09 usaram `HM_BL_THEME`, que chama `themeSet()`
**antes** do `main_app()` — um caminho que a produção nunca toma. As 725
asserções também não passam por lá: o navtest e a captura **desligam** a
persistência de propósito. Toda a verificação visual do tema claro foi feita por
um atalho de teste que contornava exatamente o defeito.

### Alcance

- **Simulador com persistência** — que é o que a Advantech da apresentação roda
  — basta escolher "Claro" e reiniciar.
- **MCU, hoje:** não alcançável. A persistência é em RAM (A-02).
- **MCU, no dia em que houver persistência em flash:** vira falha de campo —
  botões invisíveis num aparelho médico.

### O conserto — validado

[`patch-A01.diff`](HM_BL/Docs/auditoria-temas/patch-A01.diff) · 3 arquivos,
+55/−8 · aplica limpo no `e3f2190` (conferido com `git apply --check`).

Ler o tema salvo **antes** do `themeInstallLvgl()`:

```c
{
    uint8_t salvo;
    if(settingsStorePeekTheme(&salvo)) themeSet((themeId_t)salvo);
}
themeInstallLvgl(lv_display_get_default());
appInit();
```

**Não** serve mover o `themeInstallLvgl()` para depois: o
`lv_display_set_theme()` (`lv_display.c`) só re-tematiza a tela ativa enquanto
ela **não tem filhos**. Tem de ser o tema que sobe, não a instalação que desce.

O `settingsStorePeekTheme()` passa pela mesma validação do load — magic,
versão, tamanho, CRC e plausibilidade —, extraída para um `readValidRecord()`
único que os dois usam. Nenhuma checagem duplicada.

**Validação executada**, numa `git worktree` isolada em `C:\wtaud` (caminho
curto por causa do MAX_PATH), removida depois:

- build completo do simulador a partir da worktree;
- `reproduz-A01.ps1` pelo caminho real: claro **1,00 → 14,89**, ardósia idêntico;
- bateria: **725 ok / 0 falhas** sobre o binário corrigido.

**Não validado:** o build do firmware com o patch. O `settingsStorePeekTheme()`
é C puro e o `app.cpp` já inclui cabeçalhos da aplicação, então o risco é baixo
— mas não foi compilado para ARM.

---

## Os médios

### A-02 · O aviso "vale no próximo arranque" é falso no MCU

`demo_backends.c:22`: *"AJUSTES — Persistência em RAM. Sobrevive a navegação,
NÃO sobrevive ao reinício."* No aparelho, escolher um tema não tem efeito
nenhum, nunca. A tela promete algo que o firmware não cumpre.

**Direção:** esconder o seletor quando não houver persistência de verdade, ou
trocar o aviso. O backend em flash/Octo-SPI já é pendência conhecida.

### A-03 · "Apagar exame" em 3,97:1 no tema de produção

`examList.c:444` — o botão de confirmação tem fundo `COL_ALARM` e tinta
`COL_BG_APP`. No ardósia isso dá **3,97:1**, abaixo de 4,5 para texto de 20 px.
É uma ação **destrutiva**. Anterior aos temas.

> ✅ **CORRIGIDO em 15/09/2026**, junto com o A-04 e pelo mesmo mecanismo: a
> tinta passou a ser `COL_ON_ALARM`, que é branco (`#f8fcf8`) no ardósia e no
> claro — e chega à tela como `#ffffff`. Medido nos pixels: **4,94** nos dois,
> 5,95 no contraste.
>
> 🔍 **Um número parecia não bater, e a explicação virou teste.** Ao refazer a
> conta pela paleta deu **3,81**, e não os 3,97 daqui. A causa: esta auditoria
> mediu a **tela**, e eu medi a **tabela**. O painel tem 5/6/5 bits, e a volta
> para 8 bits replica os bits altos nos baixos — `#d02c28` chega ao olho como
> `#d62c29`. Confirmado lendo os pixels de uma captura: **3,97**, o número
> desta auditoria, ao decimal.
>
> Medir a paleta **subestima** o contraste em até 0,31. A asserção da bateria
> passou a expandir para RGB565 antes de medir, e os seis casos de contraste
> agora reportam o que se vê: pior par tinta/preenchimento **4,94**.

### A-04 · Falta um papel de "tinta sobre preenchimento"

O `COL_BG_APP` é usado como tinta sobre cor sólida em **8 lugares**:

| preenchimento | onde | ardósia | claro | contraste |
|---|---|---|---|---|
| `ACCENT` | Iniciar gravação, Iniciar teste, Ao vivo, Melhores, rolete e lista selecionados | 6,79 | **3,98** | 9,47 |
| `OK` | Anotar (nota do marcador) | 5,73 | **4,11** | 6,13 |
| `ALARM` | Apagar exame | **3,97** | **3,72** | 5,95 |

Funciona no escuro porque lá `BG_APP` é escuro. No claro ele é claro, e o
sentido inverte. Branco daria 5,29 sobre o acento e 4,94 sobre o alarme no claro.

**Direção:** um 13º papel (`T_ON_ACCENT`, talvez `T_ON_ALARM`). O X-macro foi
feito para isso — esquecer o valor num tema vira erro de compilação.

> ✅ **CORRIGIDO em 15/09/2026**, na direção que este item apontou e com os
> nomes que ele propôs: três papéis novos — `T_ON_ACCENT`, `T_ON_OK` e
> `T_ON_ALARM` — levando a lista de doze para quinze.
>
> Contrastes como o painel os mostra (RGB565 expandido), que é a medida que
> esta auditoria usou:
>
> | preenchimento | tinta ardósia | claro | contraste | pior caso |
> |---|---|---|---|---|
> | `ACCENT` | `#000000` 7,27 | `#f8fcf8` 5,29 | `#000000` 9,47 | **5,29** |
> | `OK` | `#000000` 6,13 | `#f8fcf8` 5,45 | `#000000` 6,13 | **5,45** |
> | `ALARM` | `#f8fcf8` 4,94 | `#f8fcf8` 4,94 | `#000000` 5,95 | **4,94** |
>
> Antes o pior caso era **3,72**. O `ALARM` é o que tem menos folga: 4,94 é o
> melhor que este vermelho aceita com qualquer tinta da grade, e abrir mais
> exigiria mexer no `COL_ALARM`, que é cor normativa.
>
> **Eram 15 sítios, e não 8.** Este item contou 8; a varredura achou 15. Os
> sete a mais: o "Exportar" da lista de exames, o botão primário do
> `testFlow.c`, os quatro pares de alternância (Ventilador/Espontâneo,
> Pontual/Contínuo) e o **ícone** do botão de gravar — cujo comentário dizia,
> textualmente, "o escuro sobre o botão de acento", que é a suposição do
> ardósia escrita no código. Quatro deles escaparam do primeiro grep só por
> estarem quebrados em duas linhas.
>
> **Depois, os papéis foram a 19:**
>
> - **`ON_WARN`** (21/09, saiu em 22/09): tinta sobre o âmbar, para a faixa
>   sólida do diálogo de apagar exame (desenho 03 do William). Era preta no
>   ardósia e no contraste e quase branca no claro.
> - **`ACCENT_DEEP`, `WARN_DEEP` e `ON_DEEP`** (22/09): o William pediu tinta
>   BRANCA no cartão de REE e na faixa. Branco sobre o `ACCENT` e o `WARN` do
>   ardósia dá 2,89 e 2,47, então os dois ganharam preenchimentos escuros perto
>   dos do desenho (`#108070` e `#906c10`), com branco a **4,71**. No claro
>   repetem o `ACCENT` e o `WARN`, que já eram escuros. No contraste também
>   repetem, e a tinta continua preta (9,47 e 8,49). A bateria mede o par na
>   paleta **e nos objetos da tela**. **Custo registrado:** em deuteranopia, o
>   âmbar escuro fica a ΔE 2,3 do vermelho de alarme (o claro ficava a 15,8), e
>   a decisão sobre a faixa ficou com o Thiago. O botão "Apagar" continua sendo
>   `ALARM` com `ON_ALARM` (4,94), como fechado acima.
> - **`CURVE_RQ`**: cor própria da curva do RQ. É lavanda `#d8b4f8` no ardósia,
>   violeta `#7810f8` no claro e lilás `#e8d8f8` no contraste, com contraste
>   mínimo de **4,71**. Ela se separa da curva EE em protan e em deutan (ΔE ≥ 15,6).
>   Foi escolhida e conferida pela `tools/cor-de-curva.py`. Não resolve o
>   **A-08**, que é sobre o par VO₂/VCO₂ e continua aberto.
>
> O buraco da bateria também fechou: ela agora mede os três pares
> tinta/preenchimento, e não só tinta sobre fundo. E a regra ganhou uma
> ferramenta própria, `tools/tinta-sobre-preenchimento.py`, com controle
> negativo — a asserção trava os VALORES da paleta, mas não impede alguém de
> escrever `COL_BG_APP` num botão novo; o script impede.

**E um buraco na bateria:** a asserção de contraste confere tinta sobre
**fundo**, nunca tinta sobre **preenchimento**. Foi assim que os 3,98 passaram.

### A-05 · A mensagem de alarme está abaixo do piso no tema de produção

Medido na tela 11, na mensagem da barra de status ("Sem comunicação com os
sensores"):

| ardósia | claro | contraste |
|---|---|---|
| **3,74** | **4,32** | 5,24 |

É a dívida do `ALARM` como texto que já estava registrada — agora localizada no
texto mais crítico do aparelho. A **IEC 60601-1-8 não fixa razão numérica** de
contraste; exige que o alarme seja legível da posição do operador. O 4,5:1 é
referência de usabilidade (IEC 62366-1). Tem de entrar no arquivo de risco.

### A-06 · HAL misturada no pacote B

**O caminho A — a árvore da tag — tem HAL 1.6.3 coerente.** A mistura existe só
no pacote B (`C:\dev\WORKSPACE\STM32U5G9J-DK2-ThreadX`), base **1.5.0**.

Os drivers injetados de UART e RTC são idênticos aos 1.6.3. Mas o UART chama
`HAL_RCCEx_GetPeriphCLKFreq`, `HAL_DMA_Start_IT` e `HAL_DMAEx_List_*`, e os
cabeçalhos da base que os definem **diferem** entre 1.5.0 e 1.6.3:
`hal_dma.h`, `hal_dma_ex.h`, `hal_rcc.h`, `ll_rcc.h`, `hal_def.h`. Linkar prova
presença de símbolo, não compatibilidade. E com `DEMO=1` a UART talvez nem seja
exercitada — a bancada não revelaria.

---

## Os baixos

- **A-07** — `themeInstallLvgl()` passa `T_ALARM` como cor **secundária** do
  tema base, que a LVGL usa no contorno de foco em `LV_STATE_EDITED`. Widget
  editado por teclado/encoder ganha contorno vermelho de alarme. Era vermelho
  antes também (padrão da LVGL); foi perpetuado. Trocar para `T_ACCENT_2`.
- **A-08** — as curvas VO₂/VCO₂ se distinguem **só por matiz**. Protan e deutan
  passam folgado (ΔE ≥ 21). Mas em escala de cinza o tema **contraste** dá ΔE
  **4,3**, e o claro 9,8. Esse tema é para olho présbita — e o cristalino que
  envelhece amarela e perde justamente o eixo azul-amarelo, o único que separa
  estas curvas. Codificação redundante (tracejado na VCO₂) resolve.
- **A-09** — `lv_style_init()` faz `lv_memzero` na estrutura. Uma segunda
  chamada de `themeInstallLvgl()` vazaria a propriedade e deixaria cache velho
  nos objetos. O comentário do código afirma reaproveitamento seguro. Latente:
  hoje há uma chamada só.
- **A-10** — `themeCol()` guarda o papel mas confia em `s_ativo`. Com o `_sbrk`
  sem limite (REV-34), um `.bss` corrompido leria fora de `s_temas` — em flash,
  então cor lixo e não falha. Endurecimento de uma linha.
- **A-11** — o índice do seletor vira `themeId_t` direto. A ordem do texto em
  `i18n.c:628` e a do `THEME_LIST` são contrato só por comentário.
- **A-12** — os `.launch` usam `stlink_check_serial_number = false`. Com uma
  sonda é o caso previsto; com duas, pode gravar a placa errada. Porta serial
  virtual não entra na seleção de sonda. Não verificado em hardware.
- **A-13** — dois comentários descrevem o A-01 como correto: o do
  `settingsStoreLoad()` ("aplicar aqui é seguro e obrigatório") e o do
  `LV_THEME_DEFAULT_DARK` no `lv_conf.h` ("todas as telas usam mainPageStyle
  com fundo transparente", o que deixou de ser verdade).

---

## Vetores refutados, com a prova

| vetor | por que não é problema |
|---|---|
| vazamento do tema-filho | alocado uma vez, guarda em `mdiTheme.c:239` |
| ponteiro pendente do estilo | `s_estiloBotao` é `static` |
| `apply_cb` sobrescrevendo estilo intencional | camada de tema fica abaixo da local; os 8 botões de preenchimento definem a cor do rótulo |
| `themeId` corrompido lendo fora da tabela | CRC (`settingsStore.c:148`) e `isPlausible()` (`:133`) recusam o bloco; `themeSet()` (`mdiTheme.c:178`) e `themeCol()` (`:167`) validam |
| condição de corrida | `LV_OS_NONE`; nenhum acesso a tema em interrupção; o `calorimeterTask` é `lv_timer` no mesmo laço |
| daltonismo protan/deutan | ΔE ≥ 21 nos três temas |
| efeito colateral do brilho da abertura | animação de disparo único com `completed_cb` |
| HAL misturada no caminho A | não existe — 1.6.3 coerente |

---

## Como retomar

> **Atualizado em 22/09/2026.** A-01, A-03 e A-04 já estão na árvore; o
> `patch-A01.diff` e o `reproduz-A01.ps1` ficam como registro do que foi feito
> e **não** devem ser aplicados de novo.

O que falta, na ordem de valor:

1. **A-05**: a mensagem de alarme da barra de status (3,74 no ardósia). É o
   único médio que ainda toca o tema de produção. A direção é a mesma do A-04:
   tinta de papel `ON_*` sobre preenchimento, e não texto colorido sobre o fundo.
2. **A-02**: tema no MCU guardado em RAM. O aviso "vale no próximo arranque" é
   falso no aparelho. A correção mexe em `demo_backends.c`, que **não pode ser
   sobrescrito** sem autorização do Thiago. *(Em 02/12/2026: essa regra caiu
   em 13/11/2026; o `demo_backends.c` muda como qualquer outro arquivo,
   DOC-SW-09 regra 4. O A-02 continua aberto.)*
3. **A-08** (tracejado na VCO₂) e **A-07** (contorno de foco que não seja o
   vermelho de alarme). *(O A-07 foi feito em 14/10/2026.)*
4. Os outros baixos (A-09 a A-13) e o A-06 (pacote B). *(A-09, A-10, A-11 e
   A-13 feitos em 14/10/2026; seguem o A-12 e o A-06.)*

Para qualquer um deles:

- **Tocar o `.pro`** se algum arquivo for acrescentado em `App/gui/` (ver a
  memória do glob do qmake).
- **Validar pelo caminho real**, e não pelo `HM_BL_THEME`, que aplica o tema
  antes do `main_app()`.
- **Rodar a bateria** (888 em 22/09, plataforma normal),
  `tools/tinta-sobre-preenchimento.py` e **o build do firmware**.

---

## Lições de método desta auditoria

- **Atalho de teste que contorna o caminho de produção esconde exatamente o
  defeito do caminho de produção.** O `HM_BL_THEME` foi criado para capturar
  temas, e fez isso chamando `themeSet()` num ponto onde a produção nunca chama.
  As 105 capturas estavam certas sobre o que mostravam, e erradas sobre o
  aparelho.
- **Um comentário que justifica a ordem pode ser a documentação do defeito.** O
  "aplicar aqui é seguro e obrigatório" do `settingsStoreLoad()` estava escrito
  em cima do bug.
- **Validar o conserto de um achado crítico, e não só apontá-lo.** A worktree
  isolada custou um build completo e manteve a árvore auditada intacta.
