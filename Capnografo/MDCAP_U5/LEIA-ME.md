# Firmware para o STM32U5G9J-DK2

Projeto do alvo novo. **Compila, linka e roda na placa** — em 28/08/2026 ele foi
gravado no DK2 e a tela acendeu com a interface, respondendo ao toque. O que
ainda ninguem viu e ele *medindo*: os numeros da tela sao sinteticos.

Antes de mexer, leia `../PORTE_U5.md`: ele explica o que veio de onde, o que
ainda é dívida, e o que não deve ser herdado do H743.

---

## ⚠️ Nao confunda os dois projetos

Existem **dois** projetos nesta arvore, e so um e o alvo:

| | Onde | Para que serve |
|---|---|---|
| **`MDCAP_U5`** | `MDCAP_U5/` (raiz do repositorio) | **ESTE.** STM32U5G9J-DK2. Compila e linka. |
| `MDCAP_FW_H743_LEGADO` | `MDCAP_FW/` | STM32H743. Saiu do projeto em 11/08/2026 e **nao linka**. Historico. |

> ⚠️ **Num workspace que ja importou o H743, ele continua aparecendo como
> `MDCAP_FW`.** O Eclipse fixa o nome do projeto **na importacao**; mudar o
> `<name>` do `.project` depois nao renomeia nada, e ele nao avisa. O nome novo
> so vale para quem importar de agora em diante. Para acertar num workspace
> antigo: botao direito no projeto -> *Rename* -> `MDCAP_FW_H743_LEGADO`. Ate
> la, **nao confie no nome** -- confie no log (proximo paragrafo).

> Os dois sao **irmaos**, e nao um dentro do outro. Enquanto o U5 morava em
> `MDCAP_FW/U5`, o Eclipse o mostrava como *subpasta* do projeto do H743 e nao
> havia como importa-lo — ele nao lida com projeto aninhado dentro de outro.

Se o log do build mostrar `stm32h7xx`, `-mcpu=cortex-m7` ou `STM32H743xx`, **voce
esta no projeto errado** — feche e abra o `MDCAP_U5`. **Esta e a regra que vale**,
porque ela olha para o que o build faz e nao para como o projeto se chama.

> ## 👉 Vai gravar pela primeira vez? Leia [PRIMEIRA-GRAVACAO.md](PRIMEIRA-GRAVACAO.md)
>
> Uma pagina so: o que olhar e em que ordem, o que ja se sabe que nao funciona
> (e por isso nao e defeito), e o que reportar. **Metade do que parece defeito
> na primeira gravacao e ausencia conhecida.**

## Compilar

Pela linha de comando:

```bash
cd MDCAP_U5
make -j8
```

### As bandeiras, e as quatro combinações que se usam

| | o que sai |
|---|---|
| `make` | o aparelho com **NeoChrom** — é o padrão, e a configuração pretendida do produto |
| `make LV_NEMA=0` | o aparelho por **software puro**. **Foi este que acendeu a tela em 28/08** |
| `make DEMO=0 LV_NEMA=0` | sem os dados de demonstração |
| `make DIAG=1 DEMO=0 LV_NEMA=0` | **LCD puro** — para depois do painel subir e pinta barras na mão. 18 KB, sem LVGL |

> ⚠️ **O `make clean` não é opcional ao trocar de bandeira.** Elas só vivem em
> `CFLAGS`, e mudar variável na linha de comando não invalida pré-requisito
> nenhum: sem limpar, nada recompila e você grava o binário anterior.

Ou pelo **STM32CubeIDE**: *File -> Import -> General -> Existing Projects into
Workspace* e aponte para `MDCAP_U5`. O projeto aparece com esse nome e o
botao Build chama este mesmo `make`.

### Se o Build reclamar

| A IDE diz | O que é | Onde arrumar |
|---|---|---|
| `Build not configured correctly` | o `.cproject` não casou com o CDT desta máquina | apague `.project` e `.cproject` e refaça por *File → Import → C/C++ → **Existing Code as Makefile Project***, toolchain **MCU ARM GCC**. Quem compila continua sendo o Makefile. |
| `Program "make" not found in PATH` | o `make` do CubeIDE **não está no `PATH`** — a IDE o embute num plugin e não o publica | já resolvido: o `.cproject` chama o `make` por `${eclipse_home}/plugins/...`. Se a sua versão do CubeIDE for outra, o nome do plugin muda — corrija em *Project Properties → C/C++ Build → **Build command*** |

> ⚠️ **O `.cproject` é o único arquivo daqui com versão de plugin cravada.** Não
> dá para usar curinga num XML do Eclipse. O `Makefile` **não** tem esse
> problema: ele procura o compilador e o gravador sozinho (veja abaixo).

**O botão *Build* foi apertado e funcionou** — 26/08/2026, STM32CubeIDE 2.2.0:

```
"C:\ST\STM32CubeIDE_2.2.0\STM32CubeIDE\plugins\...make.win32_.../make.exe" -j8 all
 444972	    452	2128368	2573792	 2745e0	build/MDCAP_U5.elf
Build Finished. 0 errors, 0 warnings. (took 9s.431ms)
```

O `${eclipse_home}` do `.cproject` resolveu sozinho, e o tamanho bate **byte a
byte** com o do `make` na linha de comando. Importação, Build e ligação com o
Makefile: os três verificados na IDE de verdade, e não só reproduzidos.

Sai em `build/`: `MDCAP_U5.elf`, `.bin`, `.hex` e o `.map`.

Precisa só do **arm-none-eabi** e de um **make**, ambos já dentro do
STM32CubeIDE. Se o caminho não bater (muda a cada versão do CubeIDE):

```bash
make GCC_PATH=C:/caminho/para/gnu-tools/bin
```

> **Não precisa mais ajustar caminho nenhum na mão.** O `Makefile` procura o
> `arm-none-eabi` e o `STM32_Programmer_CLI` dentro de `C:/ST/STM32CubeIDE*/`
> sozinho, com curinga, e pega a versão mais nova quando há duas instaladas. O
> `GCC_PATH=` acima é só o escape para quando a instalação estiver fora dali.
>
> O `make` que funciona aqui é o do CubeIDE
> (`plugins/...externaltools.make.win32.../tools/bin`), e ele **traz junto o
> `sh.exe`, o `mkdir` e o `rm`** de que as receitas precisam — o `Makefile` os
> localiza a partir do próprio `make` que o invocou, então basta chamá-lo, esteja
> ele no `PATH` ou não.

## Gravar

O kit tem **STLINK-V3EC embarcado**: um cabo USB-C e pronto, sem sonda externa.

```bash
make flash
```

Usa o STM32CubeProgrammer que vem **dentro** do CubeIDE. Se você tiver o
instalador avulso, aponte para ele: `make flash PROG=/caminho/STM32_Programmer_CLI.exe`.

## Tamanho

Medido em 29/08/2026, com `-Os`:

| binário | Flash | RAM |
|---|---|---|
| `DIAG=1 DEMO=0 LV_NEMA=0` — LCD puro | **18 KB** | 1.511 KB |
| `LV_NEMA=0` — software puro | **447 KB** | 2.403 KB |
| `DEMO=0 LV_NEMA=0` | 445 KB | 2.083 KB |
| padrão, com NeoChrom | **470 KB** | 2.414 KB |

> Com `DEMO=1` a piscina de exames em RAM responde por 320 KB do total. Os
> binários do kit incluem a pilha USB CDC (~10 KB de flash) — ver abaixo.

A RAM é quase toda de duas coisas conhecidas: **dois framebuffers de 768 KB** e
o **pool do LVGL de 512 KB**. Sobram ~930 KB para pilha e crescimento.

> No H743 os framebuffers moravam em SDRAM externa. Aqui cabem dentro do chip —
> é o que dispensa o FMC e tudo que vinha com ele.

---

## A pilha USB, e por que ela está aqui

`Middlewares/ST/STM32_USB_Device_Library/` sobe uma **porta serial virtual pela
CN2** — o conector USB da aplicação, não o de gravar.

⚠️ **É andaime do kit.** A placa do produto não tem essa porta: lá o MAG entra
por serial de verdade. Tudo está guardado por
`#if defined(MDCAP_BOARD_DK2) && !MDCAP_DIAG_LCD`, e a segunda condição existe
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

**Não espere o aparelho funcionando.** Os marcos estão em `../PORTE_U5.md`,
seção 5. Deste projeto, o que dá para afirmar é que ele **linka** e que o
binário é coerente: entry em flash, primeira palavra do `.bin` igual ao topo da
RAM (`0x202F0000`) e a segunda igual ao `Reset_Handler`.

Nada além disso foi verificado — **não há placa aqui**.

### O que já se sabe que não vai funcionar

* **Alarme sonoro não soa.** O kit não tem buzzer. O alarme *visual* funciona.
  Num teste de alarme isso parece defeito e não é — ver `Core/Src/board_shim.c`.
* **Brilho não responde.** No produto é PWM por TIM15; no kit é
  `BSP_LCD_SetBrightness`. O timer roda e não chega a lâmpada nenhuma.
* **Sem bateria, sem carga.** Não há BQ24295 nem BQ27441 no kit.
* **Gases são simulados.** O protocolo do MAG4 não chegou; `App/sensors.c` gera
  o dado. O aparelho desenha curvas plausíveis **sem sensor nenhum ligado**.
* **Exames não persistem.** Falta o `examBackend_t` para a Octo-SPI — o kit tem
  1 Gbit soldado esperando. Ver `../PORTE_U5.md`, seção 3.4.

### Aceleracao grafica

O U5G9 tem dois aceleradores. **Um esta ligado, o outro depende de biblioteca que
nao esta aqui.**

| Acelerador | Estado | |
|---|---|---|
| **Chrom-ART (DMA2D)** | ✅ **ligado** | Preenchimento, copia e mistura. Entrou em 21/08/2026 e esta no binario -- os objetos de `draw/dma2d` compilam 1.862 bytes de codigo. |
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

> Estes numeros sao da medida do NeoChrom isolada. O firmware **de hoje**, com
> o modo de demonstracao ligado, esta em **471 KB de flash e 2.415 KB de RAM
> (80,3%)** -- ver [PRIMEIRA-GRAVACAO.md](PRIMEIRA-GRAVACAO.md).

Os +10.736 de RAM batem com o previsto: a cola da ST reserva
`NEMAGFX_MEM_POOL_SIZE`, que **sem vetorial** e 10.240 bytes, mais o *ring
buffer* e o handle.

> 🔴 **Nada foi medido no alvo, porque nada foi gravado.** O ganho e
> estruturalmente provavel e **pode ser invisivel**: se o tempo de quadro ja
> estiver folgado, acelerar nao muda o que alguem percebe. Para comparar quando
> houver kit: `make LV_NEMA=0` **e** trocar `LV_USE_NEMA_GFX` para 0 no
> `lv_conf.h` — sao os dois lados.

#### Vetorial continua DESLIGADO, e e outra decisao

`LV_USE_NEMA_VG` cobra um pool de `RESX*RESY+10K` — **385 KB** a 800×480 — para
estencil, e a RAM ja esta em 69%. Hoje `LV_USE_VECTOR_GRAPHIC` tambem e 0 e o SVG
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
U5/
  Makefile                  build e gravação
  STM32U5G9ZJTXQ_FLASH.ld   mapa de memória (conferido no CMSIS)
  Core/Inc, Core/Src        o que é escrito à mão para este alvo
  Core/Startup              startup da ST, sem modificação
  Drivers/                  HAL, CMSIS e BSP da ST, sem modificação
```

**A camada de aplicação não é copiada para cá.** O `Makefile` a compila de
`../MDCAP_FW/Core/Application`, que é a mesma árvore que o simulador Qt usa. Duas cópias
divergiriam na primeira correção — e a correção costuma vir do simulador, onde
há 534 casos automáticos e 35 capturas.

### O que é nosso, e por quê

| Arquivo | Por que existe |
|---|---|
| `Core/Src/main.c` | clock, LVGL, `flush_cb`, toque, laço principal |
| `Core/Src/board_shim.c` | os símbolos de placa que a aplicação usa e o kit não tem |
| `Core/Src/stm32u5xx_it.c` | vetores. ⚠ **Não chame o LVGL daqui** — ver o topo do arquivo |
| `Core/Src/stm32u5xx_hal_msp.c` | enxuto: quem configura painel e toque é o BSP |
| `Core/Inc/*_conf.h` | gerados dos `_template` da ST |
| `STM32U5G9ZJTXQ_FLASH.ld` | RAM como **um bloco** de 3.008 KB (SRAM1+2+3+5+6 são contíguas) |

### Por que Makefile e não projeto do CubeIDE

Porque o Makefile é legível, entra no controle de versão como texto e roda em
qualquer máquina com o `arm-none-eabi` — inclusive numa integração contínua, sem
IDE. Quem preferir o CubeIDE importa este diretório como *Makefile project*.

Quatro armadilhas de Windows já estão resolvidas dentro dele. **Todas as quatro
dão uma mensagem que aponta para o lugar errado** — é por isso que cada uma tem
o motivo escrito ao lado do remédio, no próprio `Makefile`:

* **`Error 127`** — o `sh.exe` do make da ST não entende caminho `/c/...`. Por
  isso os caminhos estão na forma `C:/...`.
* **`Error 206`** — são ~1.700 objetos e o Windows corta a linha de comando em
  32 KB. O link vai por **arquivo de resposta**, escrito pelo próprio `make`.
* **Lista de fontes vazia, sem erro nenhum** — a pior das quatro. O `Makefile`
  usava `find` para varrer a aplicação. O `PATH` da IDE **não tem o `find` do
  Unix**, e o Windows tem um `C:\Windows\system32ind.exe` que é o comando de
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
