# Firmware para o STM32U5G9J-DK2

Projeto do alvo novo. **Compila, linka e roda na placa** — em 28/08/2026 ele foi
gravado no DK2 e a tela acendeu com a interface, respondendo ao toque. O que
ainda ninguem viu e ele *medindo*: os numeros da tela sao sinteticos.

Antes de mexer, leia `Docs/PORTE_U5.md`: ele explica o que veio de onde, o que
ainda é dívida, e o que não deve ser herdado do H743.

---

## ⚠️ Nao confunda os dois projetos

Existem **dois** projetos nesta arvore, e so um e o alvo:

| | Onde | Para que serve |
|---|---|---|
| **`HM_BL`** | `HM_BL/` | **ESTE.** STM32U5G9J-DK2. Compila, linka e roda. |
| `MDCAP_FW_H743_LEGADO` | *(apagado)* | STM32H743. Saiu do projeto em 11/08/2026, e a pasta foi apagada em 04/09/2026. Recuperável por `git show`. |

> ⚠️ **Num workspace que ja importou o H743, ele continua aparecendo como
> `MDCAP_FW`.** O Eclipse fixa o nome do projeto **na importacao**; mudar o
> `<name>` do `.project` depois nao renomeia nada, e ele nao avisa. O nome novo
> so vale para quem importar de agora em diante. Para acertar num workspace
> antigo: botao direito no projeto -> *Rename* -> `MDCAP_FW_H743_LEGADO`. Ate
> la, **nao confie no nome** -- confie no log (proximo paragrafo).

> Hoje ha **um projeto so**: o H743 foi apagado do repositorio em 04/09/2026. A
> nota acima continua valendo para quem tem workspace antigo, e o motivo de eles
> nunca terem sido aninhados fica registrado: enquanto o U5 morava em
> `MDCAP_FW/U5`, o Eclipse o mostrava como *subpasta* do projeto do H743 e nao
> havia como importa-lo — ele nao lida com projeto aninhado dentro de outro.

Se o log do build mostrar `stm32h7xx`, `-mcpu=cortex-m7` ou `STM32H743xx`, **voce
esta no projeto errado** — feche e abra o `HM_BL`. **Esta e a regra que vale**,
porque ela olha para o que o build faz e nao para como o projeto se chama.

> ## 👉 Vai gravar pela primeira vez? Leia [PRIMEIRA-GRAVACAO.md](PRIMEIRA-GRAVACAO.md)
>
> Uma pagina so: o que olhar e em que ordem, o que ja se sabe que nao funciona
> (e por isso nao e defeito), e o que reportar. **Metade do que parece defeito
> na primeira gravacao e ausencia conhecida.**

## Compilar

**No STM32CubeIDE**: *File -> Import -> General -> Existing Projects into
Workspace*, aponte para `HM_BL`, e aperte **Build** (Ctrl+B). Nao ha nada para
configurar antes.

> Desde **02/09/2026** este e um projeto de **build gerenciada**: quem gera o
> makefile e o proprio CubeIDE, a partir das opcoes do projeto. Antes ele era um
> *Makefile project*, e a IDE so apertava o botao.

> ℹ️ **"Copy projects into workspace" deixou de importar.** Até 04/09/2026
> marcar essa caixa era o erro número um de quem importava: a aplicação vivia
> FORA do projeto e era alcançada por caminho relativo, então só o `HM_BL` era
> copiado e o build parava com **três** erros *`fatal error: lvgl.h: No such
> file or directory`* — nenhum deles citando a aplicação. O projeto é
> **autocontido** desde então: a aplicação está em `HM_BL/Application/`.

Passo a passo, com as telas: [Docs/COMPILAR-NO-CUBEIDE.txt](Docs/COMPILAR-NO-CUBEIDE.txt).

### Uma configuração só na IDE; o resto sai do `Makefile`

Desde **02/09/2026** o projeto tem **uma** configuração, `Debug`: o aparelho
completo, **com a GPU NeoChrom**, com os dados de demonstração (`DEMO=1`). Não
há variante para escolher nem menu para trocar.

> **Posto em dia em 02/12/2026.** O firmware que fala com o MAG (`DEMO=0`,
> leitor do B01.40 desde 26/11/2026) e o de bancada pela CN2 (`DEMO=0
> MAG_USB=1`, desde 27/11) **só saem pelo `Makefile`**:
>
> ```
> make clean && make DEMO=0
> make clean && make DEMO=0 MAG_USB=1
> make clean && make            # DEMO=1, como a IDE
> ```
>
> O `make clean` não é opcional ao trocar de variante. O `make` e o compilador
> vêm dentro do CubeIDE; o caminho está em `Docs/COMPILAR-NO-CUBEIDE.txt`,
> seção 7. São essas três configurações que compilamos e conferimos a cada
> mudança.

> ✅ **A GPU RODOU em silício.** Provada na placa em **29/08/2026**, e reconfirmada com números em 01/09: a placa foi lida por SWD com a
> variante **com** NeoChrom gravada: `g_bootStep = 8` (arranque completo),
> `g_falta = 0` (nenhum *HardFault*), **`g_gpu2dErro = 0`** — o NeoChrom não
> reclamou uma vez — e o *framebuffer* baixado mostra a interface **desenhada**
> ([captura](Docs/capturas/2026-09-01-tela-inicial-por-swd.png)).
>
> O que **continua sem prova** é o aparelho inteiro sob GPU: todas as telas, o
> fluxo de exame, toque prolongado. O que se viu foi o arranque e a tela
> inicial.
>
> Se a tela **não** acender, compile `make LV_NEMA=0` (sem GPU) para
> comparação, e `make DIAG=1`, o diagnóstico de painel. Nenhum dos dois foi
> recompilado desde 02/09/2026. Ver `Docs/LEIA-PRIMEIRO.txt`, seção 2.

> ℹ️ **`binarios-prontos/` não está no repositório.** Era montada no
> **empacotamento** de setembro, por `Docs/gera-bats-de-gravacao.py`, e só
> existia dentro do zip entregue. Desde então os firmwares saem da compilação;
> o que segue sobre ela é **histórico** (anotado em 02/12/2026).
>
> ⚠️ O gerador escreve num **caminho absoluto cravado** (`.../u5-amanha/...`, na
> máquina de origem). Ele não roda em outra máquina sem edição. Dívida anotada.

**Histórico (02/09/2026):** as quatro variantes eram entregues como binários
prontos em `binarios-prontos/`, com `.hex` para gravar por duplo clique. Hoje
correspondem a `make DIAG=1` (0), `make LV_NEMA=0` (1), `make DEMO=0` (2, que
hoje é o firmware do MAG) e ao *Build* da IDE (3):

| binário | o que é |
|---|---|
| 0 | diagnóstico de tela — 18 KB, barras na mão, sem LVGL |
| 1 | o aparelho completo, **sem** a GPU — **foi este que acendeu a tela em 28/08** |
| 2 | sem os dados de demonstração |
| 3 | o aparelho completo, **com** a GPU — o mesmo que o *Build* produz hoje |

O que saiu foi **recompilá-las pela IDE**. Até 02/09 eram quatro configurações
(mais a `Release` do assistente da ST, que dava imagem byte a byte idêntica à
`Debug`); elas continuam na marca `passo-3-revisado` do repositório.

### Se o Build reclamar

| A IDE diz | O que é | Onde arrumar |
|---|---|---|
| **três** erros `fatal error: lvgl.h: No such file or directory` | até 04/09/2026, a pasta da aplicação ficando para trás na importação. Hoje, `HM_BL/Application/` faltando no pacote — nenhuma das três mensagens cita a aplicação, o que faz parecer falta do LVGL | confira que `HM_BL/Application/` existe, com `App/`, `Library/` e `Fonts/` dentro |
| `Cannot find the specified linker script` | o `STM32U5G9ZJTXQ_FLASH.ld` não está na raiz, ou o projeto não se chama `HM_BL` no workspace | a opção aponta para `${workspace_loc:/HM_BL/STM32U5G9ZJTXQ_FLASH.ld}` |
| `undefined reference to nema_...` | a biblioteca da GPU não foi achada | ela está em `Application/Library/lvgl/libs/nema_gfx/.../libnemagfx-float-abi-hard.a` — ela vem dentro do projeto; se faltar, o pacote veio incompleto |
| `Program "make" not found in PATH`, `Error 127` | **projeto antigo em cache** | eram erros do *Makefile project* e não existem mais. Reimporte |

**O build foi executado e funcionou** — 02/09/2026, STM32CubeIDE 2.2.0, **duas
vezes**: em modo *headless* (o mesmo motor do botão, por linha de comando, em
workspace novo) e às 21:05 pelo **botão *Build* na janela**, sobre o pacote já
descompactado. Este é o log do segundo:

```
Build Finished. 0 errors, 7 warnings. (took 1m:45s)
   text	   data	    bss	    dec	    hex	filename
 488296	    676	2473144	2962116	 2d32c4	HM_BL.elf
```

> O `text` muda com a pasta em que se descompacta — um `assert` em
> `Application/Fonts/gl_true_type.c` embute o caminho do arquivo no binário. Aqui
> deu `488216`; na pasta acima, `488296`. `data` e `bss` são idênticos, e são
> eles que valem como conferência.

> **Esses tamanhos são de 02/09/2026 e não valem mais** (anotado em
> 02/12/2026). O `DEMO=1` de 02/12/2026, pelo `Makefile`, deu `text 535296`,
> `data 708`, `bss 2929336`; o `DEMO=0`, `535096 / 708 / 2929336`
> (`D:\arquivo-capnografo\bancada-12\pend0212\`, `build.txt` de cada pasta).
> `data` e `bss` também mudam a cada mudança de código: não reprove o build
> pelo número exato.

Os 7 avisos são de código preexistente — `const` em `stbtt`, variáveis não
usadas, um segmento RWX. Não são novos e não impedem nada.

Sai em `Debug/`: `HM_BL.elf`, `HM_BL.hex` e `HM_BL.bin`, mais o `.map` e o
`.list`. (Até 02/12/2026 aqui se dizia que o `.hex` era o que os `.bat` de
gravação usavam; os `.bat` saíram com `binarios-prontos/`.)

## Gravar

O kit tem **STLINK-V3EC embarcado**: um cabo USB-C no **CN8** e pronto, sem
sonda externa.

Pela IDE: clique no projeto `HM_BL`, depois **Run**. Vem **uma** configuração
de Run no pacote, `HM_BL`, que compila a `Debug` e grava `Debug/HM_BL.elf`.

> ✅ **É este o caminho:** *Build*, depois *Run*. A versão com GPU rodou na
> placa em 29/08/2026 e foi reconfirmada por SWD em 01/09 (`g_gpu2dErro = 0`).
>
> Se a tela ficar **preta com a luz acesa**, aí sim compile e grave o `make
> LV_NEMA=0`: é a mesma imagem por software puro, e serve de comparação. (Até
> 02/12/2026 aqui se mandava gravar o binário 1 de `binarios-prontos/`, que não
> existe mais.)

> 💡 Se você pegou um pacote entre 01/09 e 02/09, **apague as configurações de
> Run antigas**: houve uma versão que compilava a variante ativa e gravava
> sempre a `Debug`, e outra com quatro configurações.

> ⚠️ Clique no projeto **antes** de apertar *Run*. Sem isso o
> Eclipse usa a primeira da lista, e em 01/09/2026 isso lançou a configuração do
> H743 legado — que aponta para sonda J-Link na porta 2331 e falha com
> *"Connection timed out"*, parecendo problema de cabo. O ST-LINK usa a 61234.

Sem IDE nenhuma: `make flash` depois do `make`, ou `STM32_Programmer_CLI -c
port=SWD -w HM_BL.hex -v -rst`. (Até 02/12/2026 aqui se falava dos `.bat` de
`binarios-prontos/`, que saíram.)

## Tamanho

Medido em **02/12/2026**, pelo `Makefile`, `arm-none-eabi-gcc` 14.3, `-Os`
(`D:\arquivo-capnografo\bancada-12\pend0212\`, `build.txt` de cada pasta):

| | Flash (`text`) | `data` | RAM (`bss`) |
|---|---|---|---|
| `DEMO=1` — o mesmo que o *Build* da IDE | 535.296 | 708 | 2.929.336 |
| `DEMO=0` — o firmware do MAG | 535.096 | 708 | 2.929.336 |
| `DEMO=0 MAG_USB=1` — bancada pela CN2 | 528.576 | 708 | 2.928.664 |

Servem para saber se deu certo, não para reprovar o build pelo byte: cada
commit muda os três números.

**Histórico.** Medido em 02/09/2026, nas quatro configurações de então, com
`-Os`:

| | Flash (`text`) | RAM (`bss`) |
|---|---|---|
| **`Debug`** — a configuração do projeto | **488.232** | 2.473.144 |
| binário 0 — LCD puro | 18.960 | 1.546.984 |
| binário 1 — sem GPU | 464.964 | 2.462.360 |
| binário 2 — sem demonstração | 462.932 | 2.133.872 |

A primeira linha é o que o *Build* produz; as outras três são os binários
prontos, que saíram do Makefile em 01/09 e por isso não batem exatamente com o
que a IDE geraria.

> Com os dados de demonstração ligados, a piscina de exames em RAM responde por
> **321 KB** (328.512 bytes) — é a diferença de `bss` entre `Debug` e
> o binário 2. Os binários do
> kit incluem a pilha USB CDC (~10 KB de flash) — ver abaixo.

> 🔎 **A migração foi conferida contra o Makefile.** Ele dá `488260` de texto; a
> build gerenciada dá `488232`. Os 28 bytes têm **duas causas que quase se
> cancelam** — eu escrevi "uma flag só" até a revisão de 02/09 mostrar a segunda:
>
> | seção | Makefile | gerenciada | |
> |---|---|---|---|
> | `.text` | 380.712 | 380.668 | **−44** — `-fno-use-cxa-atexit`: `__cxa_atexit` e `__aeabi_atexit` (38 B) somem, e aparecem dois `_GLOBAL__sub_D_` (40 B) |
> | `.rodata` | 106.912 | 106.928 | **+16** — um `__FILE__` **absoluto**, de um `assert` em `gl_true_type.c` |
>
> Os destrutores de objetos globais não rodam num firmware que nunca retorna de
> `main`. Já o `+16` é uma pendência real: a build gerenciada embute o caminho de
> onde o repositório foi clonado, então **não é reprodutível** — noutro diretório
> dá 488.224. O build do Makefile é. Está detalhado em `Docs/PORTE_U5.md` (o `ESTADO_DO_PROJETO.md` é interno e não vai no pacote).
>
> `data` e `bss` batem no total, mas por compensação entre seções (`.data` −8 e
> `.fini_array` +8; `.bss` −4 e `._user_heap_stack` +4), não seção a seção.

A RAM é quase toda de duas coisas conhecidas: **dois framebuffers de 768 KB** e
o **pool do LVGL de 512 KB**. ~~Sobram ~930 KB para pilha e crescimento.~~
**Corrigido em 02/12/2026:** no `.map` do `DEMO=0` de 02/12/2026 o `.bss`
termina em `0x202C7178` e a RAM em `0x202F0000`: sobram **167.560 B (~164 KB)**
para a pilha, que cresce para baixo a partir do topo. A ligação exige pelo
menos 16 KB (`_Min_Stack_Size`, desde 02/12/2026).

> No H743 os framebuffers moravam em SDRAM externa. Aqui cabem dentro do chip —
> é o que dispensa o FMC e tudo que vinha com ele.

---

## A pilha USB, e por que ela está aqui

`Middlewares/ST/STM32_USB_Device_Library/` sobe uma **porta serial virtual pela
CN2** — o conector USB da aplicação, não o de gravar.

⚠️ **É andaime do kit.** A placa do produto não tem essa porta: lá o MAG entra
por serial de verdade. Tudo está guardado por
`#if defined(HM_BL_BOARD_DK2) && !HM_BL_DIAG_LCD`, e a segunda condição existe
porque o binário de diagnóstico precisa continuar sendo o menor possível.

A biblioteca veio do pacote do **H7 1.11.2**, não do U5: para o U5 a ST só
publica a **USBX**, que exige o ThreadX — um RTOS debaixo de um LVGL bare-metal
seria troca de arquitetura. A clássica é independente de família; o que muda é a
cola sobre `HAL_PCD`, e a HAL do U5 tem o driver.

A nossa parte são três arquivos em `Core/Src`: `usbd_conf.c` (a cola),
`usbd_desc.c` (descritores) e `usbd_cdc_if.c` (a interface e o transporte do
MAG). **A CN2 foi provada na placa em 29/08/2026** — a porta COM apareceu
sozinha e os comandos saíram por ela, capturados no RealTerm. O que continua
sem prova é a **UART4 do CN1**, que é por onde o MAG vai falar de verdade.

---

## O que esperar da primeira gravação

**Não espere o aparelho funcionando.** Os marcos estão em `Docs/PORTE_U5.md`,
seção 5. Deste projeto, o que dá para afirmar é que ele **linka** e que o
binário é coerente: entry em flash, primeira palavra do `.bin` igual ao topo da
RAM (`0x202F0000`) e a segunda igual ao `Reset_Handler`.

Nada além disso foi verificado. A placa **acendeu** em 28/08 e responde ao
toque; o que continua sem prova é ela **medindo**. (Até 02/12/2026 esta frase
dizia também que o binário da build gerenciada ainda não tinha sido gravado em
silício; ele rodou na placa em 10/09/2026, na máquina do Ricardo — ver
`Docs/COMPILAR-NO-CUBEIDE.txt`, seção 5.)

### O que já se sabe que não vai funcionar

* **Alarme sonoro não soa.** O kit não tem buzzer. O alarme *visual* funciona.
  Num teste de alarme isso parece defeito e não é — ver `Core/Src/board_shim.c`.
* **Brilho não responde.** No produto é PWM por TIM15; no kit é
  `BSP_LCD_SetBrightness`. O timer roda e não chega a lâmpada nenhuma.
* **Sem bateria, sem carga.** Não há BQ24295 nem BQ27441 no kit.
* **No `DEMO=1`, gases são simulados.** O backend de demonstração gera o dado, e
  o aparelho desenha curvas plausíveis **sem sensor nenhum ligado**. (Até
  02/12/2026 aqui se dizia que o protocolo do MAG4 não tinha chegado: chegou em
  26/11/2026, e o `DEMO=0` lê o MAG pelo B01.40 — ver
  `Docs/UART-DO-MAG-COMO-USAR.txt`. Nunca foi ligado a um MAG de verdade.)
* **Exames não persistem.** Falta o `examBackend_t` para a Octo-SPI — o kit tem
  1 Gbit soldado esperando. Ver `Docs/PORTE_U5.md`, seção 3.4.

### Aceleracao grafica

O U5G9 tem dois aceleradores. **Um esta ligado, o outro depende de biblioteca que
nao esta aqui.**

| Acelerador | Estado | |
|---|---|---|
| **Chrom-ART (DMA2D)** | ⬜ **desligado** | Entrou em 21/08/2026 e foi tirado depois: o `lv_conf.h` define `LV_USE_DRAW_DMA2D 0` sob `#if defined(STM32U5G9xx)`, **incondicionalmente** — não depende do NeoChrom. Conferido em 02/09: **zero** símbolos `lv_draw_dma2d` nos cinco `.elf`. Quem depurar a versão sem GPU procurando o DMA2D não o encontra, e é por isto. |
| **NeoChrom VG (NemaGFX)** | ✅ **ligado** | A GPU de verdade. Entrou em 26/08/2026. Ver abaixo. |

> ⚠️ **Os dois nao convivem, e isso e proposital.** Com o NeoChrom ligado, o
> `lv_conf.h` desliga o DMA2D sozinho: dois donos do mesmo pixel dao artefato
> intermitente. Conferido no binario — **zero** simbolos `lv_draw_dma2d`.

#### NeoChrom: ligado, e onde a biblioteca realmente estava

**Chrom-ART e NeoChrom nao sao a mesma coisa.** Sao perifericos independentes:
bases distintas (AHB1 `+0x0B000` e `+0x0F000`), interrupcoes distintas (118
contra 132/133) e clocks distintos. O DMA2D voce **configura** — 141
registradores — e ele move um retangulo. O GPU2D nao tem sequer mapa de
registradores na HAL (`typedef uint32_t GPU2D_TypeDef`), porque nao se dirige
por registrador: ele consome **listas de comando** montadas pela NemaGFX.

**Por que vale a pena aqui**, contado no codigo e nao estimado:

| | Chrom-ART | NeoChrom |
|---|---|---|
| Tipos de tarefa de desenho aceitos | **2** (preencher, imagem) | **9** |
| Texto, borda e linha | ❌ ficam no Cortex-M33 | ✅ |

E esta interface tem **139 rotulos, 100 bordas e 80 cantos arredondados** — o
grosso do desenho era exatamente o que o Chrom-ART deixava para o processador.
Os glifos caem direto no caminho acelerado, sem regerar fonte nenhuma. ⚠️ Uma
correcao: a versao anterior deste texto dizia "as fontes sao 4 bpp
(`NEMA_A4`)" -- errado. A fonte `tt_font.c` e 4 bpp, mas **o motor principal de
texto e o stb_truetype**, que emite **A8**. O desenho do NemaGFX aceita os dois
(`NEMA_A4` e `NEMA_A8`), entao a conclusao continua valendo -- mas descrevia a
fonte errada. E nao ha sombra em lugar nenhum, entao nao ha
retorno silencioso ao software por causa disso.

**Onde a biblioteca estava.** Em 21/08 este arquivo afirmava que ela nao existia,
depois de eu procurar no GitHub da ST, no X-CUBE-DISPLAY 3.0.0 e no STM32CubeU5
1.9.0. **Estava dentro do proprio LVGL**, em `libs/nema_gfx`, e esta na tag
`v9.5.0` — a mesma versao que usamos. A nossa copia do LVGL e que tinha sido
trazida **sem o diretorio `libs/`**, so com `src/` e a raiz.

> A licao, que vale alem deste caso: eu procurei no lugar onde a peca **deveria
> estar**, e nao no lugar **de onde ela veio**. Quem consome e distribui a
> NemaGFX aqui e o LVGL, nao a ST.

So o que serve ao M33 entrou; M55 e M7 seriam megabytes inuteis:

| | |
|---|---|
| `libs/nema_gfx/lib/core/cortex_m33_NemaPVG/gcc/libnemagfx-float-abi-hard.a` | 298.818 bytes |
| `libs/nema_gfx/include/cortex_m33/` | 27 cabecalhos |

**O sufixo do arquivo nao e enfeite.** Conferido com `readelf`: os objetos sao
`Cortex-M33`, `FPv5/FP-D16` e `VFP registers` — exatamente os nossos `-mcpu`,
`-mfpu` e `-mfloat-abi`. Linkar a variante de *float* por software da erro de
**ABI incompativel**, que fala de ponto flutuante e nao de biblioteca trocada.

#### O que custou

| | Chrom-ART | NeoChrom | |
|---|---|---|---|
| *text* | 445.436 | **466.876** | +21.440 (+4,8%) |
| `.bss` | 2.128.624 | **2.139.360** | +10.736 |

> Estes numeros sao da medida do NeoChrom isolada. O firmware de quando isto
> foi escrito, com o modo de demonstracao ligado, estava em 477 KB de flash e
> 2.416 KB de RAM (80,3%). **Em 02/12/2026**, o `DEMO=1` tem `text` 535.296 e
> `bss` 2.929.336 (~2.861 KB, 95 % dos 3.008 KB) -- ver "Tamanho", acima.

Os +10.736 de RAM batem com o previsto: a cola da ST reserva
`NEMAGFX_MEM_POOL_SIZE`, que **sem vetorial** e 10.240 bytes, mais o *ring
buffer* e o handle.

> 🔴 **O ganho nao foi medido no alvo.** *(Corrigido em 22/09/2026: esta nota
> dizia "porque nada foi gravado", o que deixou de ser verdade em 29/08. A
> variante COM GPU rodou na placa nesse dia, e a leitura por SWD de 01/09 deu
> `g_gpu2dErro = 0`, ver acima. O que continua sem medida e a comparacao do
> tempo de quadro com e sem GPU.)* O ganho e
> estruturalmente provavel e **pode ser invisivel**: se o tempo de quadro ja
> estiver folgado, acelerar nao muda o que alguem percebe. Para comparar quando
> houver kit: `make LV_NEMA=0` (sem GPU; era o "binário 1"), que desliga os
> dois lados de uma vez — o `LV_USE_NEMA_GFX` no `lv_conf.h` e a biblioteca.

#### Vetorial continua DESLIGADO, e e outra decisao

`LV_USE_NEMA_VG` cobra um pool de `RESX*RESY+10K` — **385 KB** a 800×480 — para
estencil, e a RAM ja estava em 69% quando isto foi escrito (95 % em
02/12/2026: nao cabe). Hoje `LV_USE_VECTOR_GRAPHIC` tambem e 0 e o SVG
saiu do projeto, entao o "VG" do NeoChrom esta ligado no silicio e **sem uso**.

> ⚠️ Armadilha para quem for ligar: o padrao de `LV_NEMA_GFX_MAX_RESY` e **600**,
> nao 480. Esquecer de fixa-lo desperdica ~94 KB de RAM sem nenhum aviso.

#### Tres alcapoes que ja estao desarmados, e nenhum aparecia na compilacao

| | O que aconteceria |
|---|---|
| **Interrupcao do GPU2D** | A cola do LVGL espera o fim da lista de comandos por `HAL_GPU2D_CommandListCpltCallback`, chamada de dentro de `HAL_GPU2D_IRQHandler`. Sem tratador e sem NVIC, os vetores 132 e 133 caem no `Default_Handler` — um `while(1)` — e a tela **congela na primeira operacao acelerada**, calada. |
| **`LIBS +=` antes de `LIBS =`** | O bloco do NeoChrom fica acima da linha que define `LIBS`, e aquele `=` apagava o acrescimo. Dava `undefined reference to nema_cl_submit`, que **parece biblioteca faltando** e era ordem de atribuicao. |
| **Interruptor sem guarda de `QT_SIM`** | O `lv_conf.h` e compartilhado com o simulador, que desenha por software num PC. Sem o `#ifdef QT_SIM`, ele tentaria linkar um `.a` de Cortex-M33. |

#### Licenca: obrigacao nova

A NemaGFX e **binario proprietario da Think Silicon**. O cabecalho pede que o
aviso acompanhe *"all copies or substantial portions"* — e firmware gravado e
copia. Entrou como quinto bloco da tela de Licencas, com dois casos de
verificacao.

> ⚠️ **Em aberto:** o texto reproduzido e o dos **cabecalhos**. O `.a` nao vem
> com arquivo de licenca no repositorio do LVGL, e redistribuir binario fechado
> dentro de equipamento medico e pergunta para a qualidade.

> ✅ **A HAL que esta aqui e a mesma do CubeU5 1.9.0.** Comparada arquivo a
> arquivo: identica, tirando fim de linha.

#### Duas armadilhas do DMA2D que ja estao desarmadas

Conferidas em 21/08/2026, e nenhuma das duas daria erro de compilacao:

* **O clock.** O LVGL liga o clock do DMA2D com `#if defined(STM32U5)` — e o
  nosso build define `STM32U5G9xx`. Parecia que ia cair no `#else`, que so emite
  um `#warning` e **nao liga clock nenhum** (registrador sem clock = falha de
  barramento). Conferido: o proprio header da ST define `STM32U5`, entao o ramo
  certo e tomado. Estava certo — mas por sorte de nomenclatura, e agora esta
  escrito.
* **A interrupcao.** `lv_draw_dma2d_init()` chama `NVIC_EnableIRQ(DMA2D_IRQn)`
  **incondicionalmente**, mas so arma o `TCIE` se `LV_USE_DRAW_DMA2D_INTERRUPT`
  for 1 (padrao: 0). Hoje nao dispara. No dia em que alguem ligar aquele define,
  sem tratador o vetor cairia no `Default_Handler` — um `while(1)` — e o
  aparelho travaria na primeira operacao acelerada, sem log. Por isso
  `Core/Src/stm32u5xx_it.c` ja tem um `DMA2D_IRQHandler`.

### O primeiro suspeito, se a tela vier errada

`HAL_ICACHE_Enable()` em `Core/Src/main.c`. No H743 as caches ficaram
**desligadas** porque apareciam falhas pretas na tela — disputa de banda com a
SDRAM. Aqui não há SDRAM e o exemplo da própria ST liga a ICACHE, então ela está
ligada. Se aparecer artefato, desligue e compare.

---

## Como isto está organizado

```
HM_BL/
  .cproject                 as opcoes da build gerenciada
  Makefile                  conferencia independente, nao e mais o build
  STM32U5G9ZJTXQ_FLASH.ld   mapa de memória (conferido no CMSIS)
  Core/Inc, Core/Src        o que é escrito à mão para este alvo
  Core/Startup              startup da ST, sem modificação
  Drivers/                  HAL, CMSIS e BSP da ST, sem modificação
```

**A camada de aplicação vive aqui dentro, em `Application/`.** É a mesma árvore
que o simulador Qt compila, por `../HM_BL/Application`. Duas cópias
divergiriam na primeira correção — e a correção costuma vir do simulador, onde
há **1713 casos automáticos** (bateria de 02/12/2026; eram 654 quando este
parágrafo foi escrito) e as capturas de tela comparadas contra referência.

### O que é nosso, e por quê

| Arquivo | Por que existe |
|---|---|
| `Core/Src/main.c` | clock, LVGL, `flush_cb`, toque, laço principal |
| `Core/Src/board_shim.c` | os símbolos de placa que a aplicação usa e o kit não tem |
| `Core/Src/stm32u5xx_it.c` | vetores. ⚠ **Não chame o LVGL daqui** — ver o topo do arquivo |
| `Core/Src/stm32u5xx_hal_msp.c` | enxuto: quem configura painel e toque é o BSP |
| `Core/Inc/*_conf.h` | gerados dos `_template` da ST |
| `STM32U5G9ZJTXQ_FLASH.ld` | RAM como **um bloco** de 3.008 KB (SRAM1+2+3+5+6 são contíguas) |

### O `Makefile`, e por que ele continua aqui

> **Corrigido em 02/12/2026:** para o `DEMO=1` ele não é o build, mas para o
> `DEMO=0` (o firmware do MAG) e o `DEMO=0 MAG_USB=1` ele é o **único** caminho:
> a IDE só tem a configuração `Debug`, de `DEMO=1`. O resto deste trecho é de
> 02/09/2026.

**Ele não é mais o build.** Desde 02/09/2026 quem compila é o CubeIDE, e o
`Makefile` ficou como **conferência independente**: é comparando os dois
binários que se sabe que a migração não mudou o que roda — foi assim que os 28
bytes de diferença viraram uma causa com nome em vez de um susto.

Ele também continua sendo o caminho que roda **sem IDE nenhuma**, numa
integração contínua, com só o `arm-none-eabi` na máquina.

> ⚠️ Se um dia os dois discordarem, a diferença é **informação, não defeito** —
> confira os `-D` dos dois antes de concluir qualquer coisa. Em 31/08 um
> `-DMDCAP_DEMO` que não casou com `\b` tirou 320 KB do binário sem um aviso, e
> só a régua de tamanho pegou.

Quatro armadilhas de Windows estão resolvidas dentro dele. **Todas as quatro
dão uma mensagem que aponta para o lugar errado** — é por isso que cada uma tem
o motivo escrito ao lado do remédio, no próprio `Makefile`:

* **`Error 127`** — o `sh.exe` do make da ST não entende caminho `/c/...`. Por
  isso os caminhos estão na forma `C:/...`.
* **`Error 206`** — são ~1.700 objetos e o Windows corta a linha de comando em
  32 KB. O link vai por **arquivo de resposta**, escrito pelo próprio `make`.
* **Lista de fontes vazia, sem erro nenhum** — a pior das quatro. O `Makefile`
  usava `find` para varrer a aplicação. O `PATH` da IDE **não tem o `find` do
  Unix**, e o Windows tem um `C:\Windows\system32\find.exe` que é o comando de
  **procurar texto**: ele assume o lugar, lê `-name '*.c'` como texto a procurar,
  responde *"Arquivo não encontrado - \*.c"* e devolve **nada**. Não é um erro de
  "`find` não encontrado" — é um build que segue em frente sem fontes. Hoje a
  varredura é feita em `make` puro (`rwildcard`), sem shell nenhum. Conferido
  comparando as duas listas: **572 fontes, idênticas**.
* **Receita morrendo no `mkdir -p`** — a IDE chama o `make` por caminho absoluto
  e não põe o diretório dele no `PATH`; o `make` não acha o `sh.exe` e cai no
  `cmd.exe`, onde `mkdir -p` e `rm -rf` não existem. O `Makefile` deriva o
  `SHELL` do próprio `$(MAKE)` que o invocou — o que também faz o build da IDE e
  o do terminal rodarem no **mesmo** shell.
