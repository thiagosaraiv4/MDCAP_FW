# Primeira gravação no STM32U5G9J-DK2

Página única para quem for gravar. **Leia antes de ligar** — metade do que parece
defeito aqui é ausência conhecida, e está listada.

> ## O objetivo desta gravação é **ver a tela e tocar nela**.
>
> Não é ver o equipamento funcionar. Não há sensor de gás e não há memória
> permanente. O que está gravado é um **firmware de demonstração**, com dados
> sintéticos — a mesma cenografia do simulador.

---

## 0. Antes de gravar — **cinco minutos que podem poupar um dia**

### 0.1 Ligue o kit ANTES de gravar. Isto só dá para fazer uma vez.

A placa sai de fábrica com a **demonstração da ST gravada na flash** (DB5075,
seção 2.3). Ligue o cabo e veja essa demonstração rodar **antes de gravar
qualquer coisa**.

> É uma porta de mão única: o nosso `.elf` apaga a demonstração da ST. Depois
> disso não há mais como distinguir "a placa está boa" de "o nosso firmware está
> ruim" sem uma segunda placa.

Se a demonstração da ST **não** rodar, o problema é a placa, o cabo ou a
alimentação — e não faz sentido gravar nada ainda.

### 0.2 A placa são DUAS placas

| | |
|---|---|
| **MB1918** | placa principal, com o MCU |
| **MB1860** | **placa filha do LCD** |

Se a placa filha estiver solta ou mal encaixada, **a tela não acende** — e isso
é indistinguível de firmware que não arranca. Confira o encaixe antes.

### 0.3 Alimentação e conectores: **um cabo só, no lugar certo**

São **dois conectores USB Type-C**, e eles não são intercambiáveis:

| Conector | O que é | Serve para alimentar? |
|---|---|---|
| **CN8 — STLINK-V3EC** | gravador, depurador e porta serial virtual | ✅ **sim — é este que se usa** |
| **CN2 — USB da aplicação** | a porta USB do próprio STM32. Sobe uma porta serial virtual, que **desde 31/08 espelha** o que vai ao MAG pelo fio — ver a seção 1 | recebe 5 V, mas não é o caminho de gravar |

**Um cabo USB (Type-A ou Type-C) no CN8 faz tudo**: alimenta a placa, grava e dá
o console. Não precisa de fonte externa nem de sonda.

### 0.3-bis ⚠️ Dois jumpers precisam estar certos, ou a placa não liga

Esta é a armadilha que não aparece em lugar nenhum do código, e o sintoma é
**placa completamente morta** — idêntico a firmware que não arranca:

| Jumper | Posição | Para quê |
|---|---|---|
| **JP1** | **[1-2]** | seleciona os 5 V vindos do **STLINK-V3EC**. A serigrafia marca as três opções: **`STLK`**, `EXT` e `USB` — tem de estar em **`STLK`** |
| **JP4** | **ON** | fecha o circuito de `VDD_MCU`. Ele existe para **medir corrente**, e quem mediu pode ter deixado aberto — **com ele aberto o microcontrolador simplesmente não é alimentado** |

> ℹ️ **Não confunda o LD5 com os LEDs do firmware.** O **LD5** é verde e indica
> apenas que o **CN2** está recebendo energia de um *host* USB — não tem relação
> com o nosso código. Os LEDs que este roteiro cita (verde e vermelho) são os
> **LEDs de usuário**, acionados pelo firmware.

*Fonte: UM3223, o manual do usuário da placa. ⚠️ Obtido por busca, não lido
integralmente — os números de jumper e conector conferem entre si e com o data
brief, mas quem tiver o PDF vale confirmar antes de mexer no hardware.*

### 0.3-ter ⚠️ A chave **SW1** (BOOT0) — grava certo e o código não roda

| SW1 | O que acontece |
|---|---|
| **Posição 0 `[2-1]`** | o código roda da **flash interna** — ✅ **é o que precisamos** (padrão de fábrica) |
| Posição 1 `[1-3]` | roda o **bootloader** do sistema — a gravação funciona e **o nosso código nunca executa** |

Na posição 1 o sintoma é **exatamente** "gravou e a tela não acendeu", e nem a
demonstração de fábrica da ST roda.

> ✅ **Não precisa do manual para conferir: está escrito na placa.** A serigrafia
> ao lado do `SW1` traz **`Internal Flash`** e **`Bootloader`**, e o `BOOT0`
> logo abaixo. É só olhar para qual lado a chave aponta — tem de ser
> **`Internal Flash`**.

*UM3223 §7.8; serigrafia da MB1918C.*

### 0.4 Leia os *option bytes* — dois deles podem impedir o arranque

```bash
STM32_Programmer_CLI -c port=SWD -ob displ
```

| O que olhar | Valor que precisamos | Se estiver diferente |
|---|---|---|
| **TZEN** | **0** (TrustZone desligada) | Com `TZEN=1` **toda a SRAM é segura após o reset** (DS14102, §3.5.2) e o nosso firmware, que é não-seguro, não roda. Pode ter ficado assim se alguém gravou um exemplo de TrustZone antes |
| **ECC da SRAM3** | **desligada** | Ligada, a SRAM3 cai de **832 para 768 Kbytes** — o datasheet dá "3026-Kbyte RAM" com ECC off contra "2962-Kbyte" com ECC on. O nosso *linker script* declara os **3.008 Kbytes contínuos**, e o `.bss` de 2,4 MB passa da SRAM3: com ECC ligada, parte dos dados cairia num buraco inacessível |

Os dois são **verificáveis em 30 segundos** e explicam falhas que, sem essa
checagem, pareceriam defeito do nosso código.

---

## 1. Gravar

Precisa do cabo USB-C no conector **STLINK** do kit (não o outro). O gravador
está embarcado na placa; não é preciso sonda.

> ### Dá para gravar **sem compilar** — e às vezes é o que se quer
>
> Em 28/08/2026 quem estava com a placa não conseguiu compilar, e a gravação
> parou junto. Não precisava: um `.hex` pronto se grava direto.
>
> E não é preciso instalar o STM32CubeProgrammer avulso — **ele já vem dentro do
> CubeIDE** (conferido: `STM32CubeProgrammer v2.23.0`), em
> `plugins/com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.win32_*/tools/bin/STM32_Programmer_CLI.exe`.
> O sufixo de versão muda a cada CubeIDE; para achar na máquina do outro:
>
> ```bash
> dir /s /b "C:\ST\STM32_Programmer_CLI.exe"
> ```
>
> Pela janela do CubeIDE também dá, sem compilar: importar o projeto, criar uma
> *Run Configuration* de **STM32 C/C++ Application**, apontar o campo
> "C/C++ Application" para o `.elf` já pronto e **desmarcar a compilação antes
> de rodar**.

### Grave direto: *Build* e *Run*

O projeto tem **uma** configuração, `Debug` — o aparelho completo com a GPU
NeoChrom. Importe, Ctrl+B, Run.

> 🔴 **CLIQUE NA SETA VERDE ▶ (Run), NÃO NO BESOURO 🐞 (Debug).**
>
> A configuração de lançamento tem `stopAt = main`. No **Debug**, a placa grava
> e **PARA no `main()`**: a tela fica preta esperando você apertar *Resume*
> (F8), e parece que não funcionou. No **Run** ela roda livre e a tela acende.
>
> Se você quer depurar mesmo, é Debug + Resume — mas para "ver funcionando", é a
> seta verde.

> ℹ️ **"Copy projects into workspace" tanto faz.** Até 04/09/2026 marcar essa
> caixa era o erro número um: a aplicação vivia fora do projeto e ficava para
> trás, com o build parando em três erros `fatal error: lvgl.h`. O projeto é
> **autocontido** desde então — a aplicação está em `HM_BL/Application/`, dentro
> dele — e não há mais nada fora para ficar para trás.

> ✅ **A GPU RODOU em silício.** Provada na placa em **29/08/2026**, e reconfirmada com números em 01/09: a placa foi lida por SWD com a
> variante **com** NeoChrom gravada: `g_bootStep = 8` (arranque completo),
> `g_falta = 0` (nenhum *HardFault*), **`g_gpu2dErro = 0`** — o NeoChrom não
> reclamou uma vez — e o *framebuffer* baixado mostra a interface **desenhada**
> ([captura](Docs/capturas/2026-09-01-tela-inicial-por-swd.png)).
>
> O que **continua sem prova** é o aparelho inteiro sob GPU: todas as telas, o
> fluxo de exame, toque prolongado. O que se viu foi o arranque e a tela
> inicial.

> ### ⚠️ E se a tela ficar preta com a luz acesa
>
> Foi assim até 01/09, e é a razão de o binário 1 (sem GPU) existir. A falha do
> NeoChrom é uma **espera sem teto**: `nema_wait_irq_cl` é
> `while(last_cl_id < cl_id)` chamando `lv_thread_sync_wait`, que com
> `LV_USE_OS == LV_OS_NONE` **retorna imediatamente**. Sem contador e sem saída,
> dependendo de uma interrupção chegar.
>
> Some a isso: o LVGL **descarta o retorno** de `nema_init()`, que devolve `-1`
> se o registrador `0x1EC` não trouxer `0x86362000`; há três `LV_ASSERT` →
> `while(1)` dentro do `lv_init`; e o Cube 1.9.0 **não traz um único exemplo de
> GPU2D** para comparar.
>
> **O que fazer:** grave o **binário 1** (`GRAVAR-1-PRIMEIRO.bat`), que é a
> mesma imagem por software puro. Se ele acender, o problema é a GPU e você tem
> a linha de base. Se ele **também** não acender, o problema não é a GPU — vá
> para o binário 0, o diagnóstico de painel, na seção 1-bis.

> 💡 **Depois que a tela acender com o binário 1**, aí sim: *Build* e *Run* no
> projeto, que produzem e gravam a `Debug` — a versão com a GPU. Aí a GPU vira
> um experimento de 60 segundos contra uma linha de base conhecida, que é o que
> esta página inteira defende.

O *Build* escreve em `Debug/HM_BL.elf`, e junto saem o `.hex` e o `.bin`.

> 📦 **As outras variantes não se recompilam mais pela IDE.** O projeto tem uma
> configuração só desde 02/09/2026. Elas continuam no pacote como binários
> prontos (0 diagnóstico, 1 sem GPU, 2 sem demonstração, 3 com GPU), e as
> configurações que as geravam estão na marca `passo-3-revisado`.

> **Os três formatos, e qual mandar.** Em 28/08/2026 o pacote saía só com `.elf`
> — e quem estava com a placa pediu `.bin`, porque a ferramenta dele queria
> isso. Agora vão os três, e a diferença importa:
>
> | | |
> |---|---|
> | **`.hex`** | **é o que se manda por padrão.** Carrega o endereço dentro: abrir e gravar |
> | `.elf` | equivalente para gravar, e ainda traz os símbolos para o depurador |
> | `.bin` | imagem crua, **sem endereço** — exige digitar `0x08000000` na hora. Errar isso grava no lugar errado |
>
> Conferido nos arquivos entregues: o `.bin` é byte a byte a imagem do `.elf`, e
> o `.hex` abre com `:020000040800`, que é o endereço-base `0x08000000`.

| | binário 1, sem GPU | `Debug`, com NeoChrom |
|---|---|---|
| Flash | 455 KB de 4 MB (**11,1 %**) | 477 KB (**11,7 %**) |
| RAM | 2.405 KB de 3.008 KB (**80,0 %**) | 2.416 KB (**80,3 %**) |

> ### 🔌 Uma porta serial aparece na CN2
>
> Desde 29/08/2026 os binários com aplicação sobem uma **porta serial virtual**
> pelo **CN2** — o outro USB-C, o que **não** é o de gravar. Ligando um cabo
> ali, o computador reconhece uma porta COM sem instalar driver.
>
> Por ela se veem os comandos do analisador de gases: `0xC1` ao calibrar,
> `0xCB` ao iniciar exame, `0xCF` ao encerrar, cada um seguido de `0x0D`.
>
> ⚠️ **Eram `0xE2`/`0xEA`/`0xED` até 31/08/2026.** Se a sua captura mostra os
> antigos, o binário é velho — não é defeito do analisador.
>
> **Desde 31/08 ela é ESPELHO, não o caminho principal.** O Ricardo pediu que a
> conversa com o MAG fosse pelos pinos de RX/TX, e ele tem razão: o aparelho
> final fala por fio, e a USB era andaime de bancada. O fio agora é **UART4 em
> `PC10`/`PC11`**, e tudo o que sai por ele é repetido na CN2 — senão o tráfego
> ficaria invisível para quem não tem conversor USB-serial. **Para quem grava,
> nada muda**: a porta COM continua aparecendo e mostrando o mesmo.
>
> 🔴 **Para quem for ligar o fio no MAG, muda tudo — leia antes de encostar.**
> Os pinos `PC10`/`PC11` são 5V-tolerantes (datasheet, p.105 e p.124), e o kit
> **não tem transceptor**: o data brief diz *"VDD at 3.3 V only"*. Isso quer
> dizer que aceitam um parceiro de 3,3 V ou 5 V ligado direto — e que **não**
> aceitam RS-232 de verdade, de ±5 a ±15 V, que mata o pino. Se a saída do MAG
> for um DB9 de RS-232, **tem de entrar um MAX3232 no meio**. E a velocidade
> era chute até 31/08/2026, quando a foto do RealTerm fechou em **115200 8N1**
> (`HM_BL_MAG_BAUD`, em `Core/Src/mag_uart.c`). Sem a resposta do item 6.2, não vai
> funcionar no fio, embora não danifique nada.
>
> **O binário de diagnóstico não tem isso** — ele continua sendo o menor
> firmware possível.
>
> E dá para ver o estado do protocolo **sem terminal nenhum**, por SWD: o
> símbolo `s_estado` (0 parado, 1 calibrando, 2 pronto, 3 em exame) e
> `s_falhasEnvio`, que sobe quando ninguém está escutando — com o cabo fora, ele
> subir é o **esperado**, e é a prova de que o aparelho tentou falar. Os
> endereços vão no `LEIA-PRIMEIRO.txt` de cada pacote, porque mudam a cada
> compilação.
>
> ⚠️ **Nada disso foi provado em silício.** Se a porta não aparecer, não é
> defeito de quem está gravando, e **não atrapalha nada** — o aparelho funciona
> igual.

> ### `LV_NEMA=0` só virou software puro em 28/08/2026
>
> Até então **não era**. O `#undef LV_USE_DRAW_DMA2D` que tira o Chrom-ART de
> cena mora **dentro** do `#if LV_USE_NEMA_GFX` do `lv_conf.h` — então com
> `LV_NEMA=0` aquele bloco não roda e o **DMA2D ficava ligado**, justamente nos
> binários que esta página chamava de "sem GPU".
>
> Conferido no binário, não no raciocínio: os ELF com `LV_NEMA=0` tinham **10**
> símbolos `lv_draw_dma2d_*` e o ELF com NeoChrom tinha **zero** — invertido em
> relação ao que os nomes prometiam.
>
> Isso importava porque o `lv_draw_dma2d` também espera o fim da transferência
> por **sondagem sem teto**, dentro do `lv_refr` — o mesmo modo de falha que
> motivou a existência do `LV_NEMA=0`. **A bissecção não tinha degrau de
> software puro.** Agora tem: zero símbolos de acelerador nos quatro binários.
>
> *Achado por revisão independente.*

---

## 1-bis. **Antes de tudo: o binário 0** — o LCD puro

> Se a tela não acende, **este é o primeiro binário a gravar**, não o normal.

"A tela não acendeu" cobre **duas cadeias inteiras** que produzem exatamente o
mesmo quadro preto:

| | |
|---|---|
| **física** | HSE → PLL3 → LTDC → `PE4` (`DISP_EN`) → `PE6` (retroiluminador) |
| **software** | `lv_init` → fontes → GPU → aplicação → primeiro `flush_cb` |

**Nenhum binário normal separa as duas**, porque todos sobem o LVGL antes de
escrever o primeiro pixel. Este escreve no *framebuffer* na mão.

Duplo clique em `binarios-prontos/GRAVAR-0-DIAGNOSTICO.bat`.

São 18.960 bytes de flash, contra 488.232 do que o *Build* produz — se o tamanho
não caiu, você gravou o arquivo errado.

> Este binário **não se recompila pela IDE** desde 02/09/2026: o projeto tem uma
> configuração só. Ele vem pronto no pacote, que é o que importa aqui — se a
> tela não acende, você não quer estar compilando.

Ele para logo depois do `BSP_LCD_SetBrightness` e não inicializa mais nada.
Que é mesmo só isso está provado no binário: **18 KB** de código contra 455 KB
do normal, **zero** símbolos `lv_`, sem `main_app`, sem `BSP_TS_Init` — o
compilador prova que a função não retorna e o linker descarta o resto.

**Espera-se:** quatro barras horizontais — vermelho, verde, azul, branco — que
**se invertem a cada segundo**, com os dois LEDs piscando juntos.

| O que aparece | O que está provado |
|---|---|
| **barras alternando** | a cadeia física inteira funciona, **inclusive o recarregamento que o `flush_cb` usa**. O defeito está no software |
| **barras paradas** | o LTDC varre, mas o recarregamento não acontece |
| **nada, com luz** | LTDC ou painel |
| **nada, sem luz** | retroiluminador: `PE6`/TIM3 canal 4, ou `PE4`/`DISP_EN` |
| **cores trocadas** | formato de pixel, ou o chicote do painel — **não** `PD0`/`PD1` (ver abaixo) |

A inversão é o ponto: barras **paradas** e barras **alternando** são
diagnósticos diferentes. Alternar exercita o mesmo caminho de três passos do
desenho real — `Reload(NONE)` → `SetLayerAddress` → `Reload(VBR)`.

`g_diagTrocas` é legível por SWD, mas conta **voltas do laço**, não trocas
bem-sucedidas: os retornos do `BSP_LCD_Reload` são descartados, então ele sobe
igual se o recarregamento estiver falhando. Se ele aumenta com a tela preta,
está provado que o `HAL_Delay` volta — ou seja, que o SysTick está vivo. Nada
além disso.

> **`PD0`/`PD1` não trocam cor, e esta página mandava procurar lá.** São
> `LCD_B4` e `LCD_B5` — dois bits do meio do barramento **azul**. Em RGB565 o
> LTDC expande `blue[4:0]` para `B[7:3]`, então perder B4 e B5 leva o azul cheio
> de `0xF8` para `0xC8`: um azul **mais fraco**, jamais uma cor trocada. Além
> disso, neste caminho ninguém os rouba — o `LTDC_MspInit` os põe em AF8.
> Corrigido em 28/08/2026 após revisão independente.

> **Se o diagnóstico de LCD não acender, pare de mexer no software.** Passa a ser medição:
> `PE6` (PWM do retroiluminador, AF2, que o BSP arranca a 50%) e `PE4`
> (`LCD_DISP_EN`, que o BSP põe em HIGH duas vezes). Sem PWM em `PE6` não há
> luz, e nada mais importa; sem `PE4` a tela fica apagada **mesmo com o LTDC
> funcionando**.

*Proposto por revisão externa em 28/08/2026. É o teste que faltava — todos os
binários anteriores misturavam as duas cadeias.*

---

## 2. O que olhar, **nesta ordem**

Isto importa. Olhando tudo de uma vez, uma falha no passo 2 parece falha no
passo 5, e se perde o dia procurando no lugar errado.

### Antes de tudo: **leia o marcador de arranque**

O firmware escreve numa variável, antes de cada etapa, em que ponto está. Ela
responde de uma vez a pergunta que "a tela não acendeu" não responde: **até onde
o firmware chegou?**

**Pelo STM32CubeIDE** (é o caminho melhor — dá a linha do fonte):

1. **Debug** (F11), depois **Resume** (F8)
2. Esperar **10 segundos** e clicar em **Suspend**

   > Eram 5, e 5 não bastam. O arranque pode gastar **até 6 segundos** antes
   > de a luz acender: ~1 s zerando 2,4 MB de `.bss` a 4 MHz, mais os 5.000 ms
   > do `LSE_STARTUP_TIMEOUT` **se o cristal de 32 kHz não partir** — e o RTC
   > é inicializado antes do LCD. Suspender cedo demais mostra o arranque no
   > meio e faz parecer travamento onde há espera.
3. Olhar a aba **Call Stack** — o nome no topo é onde parou. Se for
   `Error_Handler`, a pilha mostra logo abaixo quem chamou
4. Reforço: *Window → Show View → **Live Expressions***, e adicionar `g_bootStep`

**Ou pela linha de comando**, sem depurador (o endereço sai do
`Debug/HM_BL.map` — ou o `.map` da configuração que você gravou —
símbolo `g_bootStep`, e **muda a cada compilação**):

```bash
STM32_Programmer_CLI -c port=SWD mode=hotplug -r32 <endereco> 1
```

| `g_bootStep` | Onde parou |
|---|---|
| **1** | **clock** — HSE ou PLL |
| **2** | cache |
| **3** | GPIO, temporizadores, **RTC (o LSE)** |
| **4** | **LCD** — `BSP_LCD_InitEx`, PLL3 do LTDC |
| **5** | toque GT911 |
| **6** | LVGL e fontes |
| **7** | montando a aplicação |
| **8** | **chegou ao laço principal** — o arranque foi inteiro, e o problema é o painel ou o retroiluminador |
| **9** | **no diagnóstico de LCD puro** (binário 0) — é onde ele fica para sempre, de propósito |

> ⚠️ **O `3` deixou de ser fatal em 28/08/2026.** Antes, um LSE que não partisse
> chamava `Error_Handler` e o painel **nunca** era inicializado — cinco segundos
> de espera e a placa apagava para sempre. Agora o RTC fica **ausente** e o
> arranque continua. Ver a seção 5.

### E o outro número: **o firmware caiu?**

O `g_bootStep` diz até onde o arranque **foi**. Não diz se o firmware **morreu
depois** — e uma falha de memória depois do LCD produz exatamente o mesmo quadro
que "ainda não desenhou": preta, iluminada, calada.

Por isso existe o `g_falta`, escrito pelos seis tratadores de falha do
processador (símbolo `g_falta` no `.map`, **também muda a cada compilação**):

| `g_falta` | O que foi |
|---|---|
| **0** | não caiu |
| **1** | **HardFault** — o caso comum: ponteiro inválido |
| **2** | MemManage (MPU) |
| **3** | BusFault — periférico sem clock, endereço morto |
| **4** | UsageFault — instrução ou alinhamento |
| **5** | SecureFault (TrustZone) |
| **6** | NMI |

O detalhe não precisa de firmware: os registradores de falha do Cortex-M ficam
em **endereço fixo de arquitetura** e o ST-LINK lê direto.

```bash
STM32_Programmer_CLI -c port=SWD mode=hotplug -r32 0xE000ED28 1   # CFSR
STM32_Programmer_CLI -c port=SWD mode=hotplug -r32 0xE000ED2C 1   # HFSR
```

> **Por que isto entrou.** Os seis tratadores eram `while(1) { }` mudos. Foi por
> esse cano que o defeito do toque (`Ts_Drv` nulo) ia se disfarçar de "não
> arrancou" — e teria custado outra manhã. Achado pela 4ª revisão independente.

> ## ✅ O defeito da tela apagada, encontrado em 27/08/2026 — e ele dava **7**
>
> **A semeadura dos exames de demonstração rodava antes de a interface existir.**
>
> O `main_app()` **não monta as telas**: ele cria o *splash* e um timer, e as
> quinze telas são construídas **uma por tique** desse timer — ou seja, só dentro
> do `lv_timer_handler()`. O `demoSeedExams()` era chamado **antes** disso,
> navegava para a tela do calorímetro e fazia `lv_timer_resume(calTimer)` com o
> `calTimer` ainda nulo. `LV_ASSERT_NULL` → `while(1)`.
>
> **Trava sem falta, sem log e sem piscar o LED.** O LTDC fica ligado, o
> retroiluminador aceso e o *framebuffer* zerado: **tela preta e iluminada**,
> indistinguível de "não arrancou". Conferido até o opcode — `cbnz r0` seguido de
> um salto para si mesmo, dentro do `lv_timer_resume`.
>
> **Corrigido:** a semeadura espera o *splash* sumir, com teto de 15 s.
>
> ⚠️ **Uma hipótese anterior foi REFUTADA, e vale saber para não voltar a ela:**
> eu tinha anunciado que o `beep()` do *splash* apagava a luz, porque no kit o
> TIM3 é o PWM do retroiluminador e no produto é o buzzer. O mecanismo é falso —
> a macro `__HAL_TIM_DISABLE` **é condicional** e só para o contador se todos os
> canais estiverem desligados, e o canal 4 do BSP fica ligado. Além disso, o
> `beep()` nem chegava a ser chamado. O guarda do TIM3 permanece como
> **precaução** (compartilhar o timer continua ruim), não como correção.

---

### E: **o LED vermelho está piscando?**

Essa é a pergunta zero, e ela vale mais que todas as outras.

> ⚠️ **É o `LD2`, e mais nenhum.** A placa tem seis LEDs e só dois são nossos.
> Olhar o errado leva a conclusão errada — já aconteceu aqui.

| LED | O que é | Nosso? |
|---|---|---|
| **`LD2`** | **vermelho, no `PD2`** | ✅ **é este** |
| **`LD3`** | **verde, no `PD4`** | ✅ nosso |
| `LD1` | verde, indica os 5 V presentes | ❌ hardware |
| `LD5` | verde, indica *host* USB no CN2 | ❌ hardware |
| `LD6` | **energia do ST-LINK** | ❌ nada a ver com o firmware |
| `LD7` | **comunicação do ST-LINK** — pisca ao gravar | ❌ **falso positivo clássico** |

*UM3223 §7.9.*

| O que os LEDs fazem | O que significa |
|---|---|
| **`LD2` vermelho piscando, sozinho** | O firmware **arrancou e parou** num `Error_Handler`. A placa está boa; o problema é de configuração e está na tabela abaixo |
| **`LD2` e `LD3` ALTERNANDO** | O firmware **caiu** — falha de memória. Leia o `g_falta` |
| **`LD2` e `LD3` ACESOS FIXOS** | só no binário 0: parou dentro de um `HAL_Delay` — **o SysTick morreu** |
| **`LD3` verde aceso FIXO** | O toque não respondeu. A tela funciona assim mesmo |
| **Nenhum** | O firmware passou da inicialização — siga a tabela |

⚠️ **Fixo e piscando não são a mesma coisa.** Verde parado = só o toque falhou.
Verde revezando com o vermelho = queda. Confundir os dois manda o diagnóstico
para o lado errado.

Piscar só o processador vivo consegue fazer. **E tem de continuar piscando depois
que o gravador termina** — o `LD7` também pisca, mas só durante a comunicação com
o PC.

| # | O que deve acontecer | Se não acontecer, olhe primeiro |
|---|---|---|
| 1 | **A tela acende** (mesmo que preta) | **o HSE**, antes de tudo: o clock de pixel do LCD sai do **PLL3 a partir do HSE**; desde 03/12/2026 o sistema também (PLL1 do HSE, antes do MSI). Depois: `BSP_LCD_InitEx`, faixa de tensão 1, `PWR_SMPS_SUPPLY` |
| 2 | **Aparece a tela inicial**, com o cartão de estado | `.bss` de 2,4 MB, os dois *framebuffers*, `_estack` |
| 3 | **A imagem é estável** — sem lixo, sem faixas, sem rasgo | ⚠️ ver a seção 4 |
| 4 | **O LED verde está APAGADO** | LED verde aceso = `BSP_TS_Init` falhou → é o **toque**, não a tela |
| 5 | **O toque responde** e a navegação anda | GT911, pelo I²C do BSP |
| 6 | **Os números se mexem sozinhos** na monitoração | os sensores sintéticos; ver seção 3 |
| 7 | **A lista de exames tem 2 linhas**, um Contínuo e um Pontual | a semeadura do demo |

> **Por que o HSE encabeça o passo 1.** Numa revisão independente de 26/08/2026
> descobriu-se que o firmware **não ligava o HSE** — e o BSP do kit monta o PLL3
> do LTDC a partir dele. A tela não acendia de jeito nenhum. Está corrigido, mas
> a linha fica aqui porque **a versão anterior desta tabela mandava olhar "clock
> a 160 MHz e `PWR_SMPS_SUPPLY`", e os dois estavam certos**: a causa não estava
> na lista. Um roteiro de diagnóstico também erra, e este errou.

Vale **fotografar cada passo**, mesmo os que derem certo. Uma foto do passo 2 é
o que permite dizer depois se um defeito do passo 5 já estava ali.

---

## 3. O que o firmware de demonstração faz

Está em [`Core/Src/demo_backends.c`](Core/Src/demo_backends.c), inteiro dentro de
`#if HM_BL_DEMO`. Para gravar sem ele, use o **binário 2** de
`binarios-prontos/`.

> 💡 Até 01/09/2026 isso exigia `make clean`, e esquecer significava gravar o
> **binário anterior** com a cenografia dentro — e concluir que “o `DEMO=0` não
> funciona”. Com configurações separadas o risco sumiu: cada uma tem sua pasta.
>
> A conferência continua sendo o tamanho: o binário 2 tem **321 KB a menos de
> RAM** que a `Debug` (2.144.632 contra 2.473.144 de `bss`). Se não caiu, a
> configuração ativa não é a que você pensa.

| | O que instala |
|---|---|
| **Sensores** | Valores plausíveis de adulto ventilado, com deriva lenta. **A mesma conta do simulador**, de propósito: se a curva no painel não parecer a do simulador, a diferença está no desenho, não no dado |
| **Ajustes, calibração, alarmes** | Persistência **em RAM** — sobrevive à navegação, **some no reinício** |
| **Exames** | Piscina em RAM: 4 exames de até 80 KB (1.487 amostras, ~4 h cada). Somem no reinício |
| **Semeadura** | Dois exames gravados no arranque — um contínuo de 2 h e um pontual de 25 min — para a lista, o resultado e os gráficos terem o que mostrar |

A semeadura passa pelo **mesmo caminho que o operador percorre** (`examFlow`), e
não escrevendo por baixo: o que aparecer na tela é o que apareceria de verdade.

> ⚠️ **Isto não é o produto.** Quando existir o driver do MAG4 e o meio de
> armazenamento, o padrão vira `DEMO=0` e este arquivo sai.

---

## 4. Se a imagem vier corrompida

**O cache já está resolvido, e vale entender por quê** — porque a pergunta
"não é melhor ligar os caches?" é razoável e a resposta é *depende de qual*.

O U5 **não tem cache L1 de dados no núcleo**. Tem três controladores separados:

| | O que cobre | Aqui |
|---|---|---|
| **ICACHE** | busca de instrução (flash interna) | ✅ **ligado** — ganho puro, código é só leitura, não há coerência a manter |
| **DCACHE1** | memórias **externas** (Octo-SPI) | ⬜ desligado — hoje não usamos a Octo-SPI para nada |
| **DCACHE2** | pode cachear a **SRAM interna** | ⬜ desligado, e **de propósito** |

Os dois *framebuffers* são SRAM interna, e quem os **lê é o LTDC** — um mestre de
barramento que **não passa** pela DCACHE2. Cacheados, as escritas ficariam no
cache e o painel mostraria memória velha.

E não dá para cachear só o resto: `SYSCFG_CFGR1_SRAMCACHED` é **um bit só**,
global para a SRAM inteira. Ou tudo, ou nada — e com o *framebuffer* dentro, é
nada. Por isso o `main.c` chama `HAL_SYSCFG_DisableSRAMCached()`
**explicitamente**, em vez de confiar no valor de reset: no dia em que alguém
ligar a DCACHE2 para a Octo-SPI, que é o uso legítimo dela, o *framebuffer*
continua coerente sem depender de ninguém lembrar.

Ainda assim, se a imagem vier com **lixo ou faixas**, o cache é um dos lugares a
olhar. **Rasgo horizontal na imagem em movimento é outra coisa** — é o
recarregamento do LTDC, no `flush_cb`, e não o cache.

> **Sobre a `ICACHE` em 1 via**, que o projeto de referência configura e nós não:
> a resposta está no próprio datasheet. As tabelas de consumo da ST (DS14102,
> tabela 38 e seguintes) são medidas com *"ICACHE ON in 1-way, prefetch ON"* —
> é a **configuração de caracterização** da ST, e é o que o CubeMX gera. **Não é
> errata e não é requisito**: `ICACHE_2WAYS` é o padrão do silício e costuma ter
> melhor taxa de acerto. Ficamos no padrão. É escolha de desempenho, sem medida
> dos dois lados — e medir depende do kit.

---

## 4-bis. ⚠️ Não aperte o botão de usuário

O botão de usuário do kit está no **PC13**. A errata **ES0595 rev 4, §2.2.1**
diz que, em encapsulamento **LQFP** — e este kit é LQFP144 —, *"the LSE crystal
oscillator clock frequency can be incorrect when PC13 is toggling in input or
output"*. **Contorno: nenhum.** A errata só manda evitar.

E o LSE é a fonte do nosso RTC, que carimba **a hora dos exames**.

Por isso o firmware **não inicializa o botão** (`BSP_PB_Init` não é chamado em
lugar nenhum) e mantém `RTC_OUTPUT_DISABLE` — `RTC_OUT1` também sai no PC13.

> Quem for usar o botão para navegar — que é a primeira ideia de qualquer um num
> kit — vai fazer o relógio derivar, e o sintoma será **hora de exame errada**.
> Ninguém liga uma coisa na outra.

---

## 5. O que já se sabe que **não** funciona — não reportar como defeito

| | Por quê |
|---|---|
| **Alarme não emite som** | O kit **não tem buzzer**. O alarme visual funciona. Num teste de alarme isto parece defeito e não é |
| **Brilho não responde** como no produto | No produto é PWM por TIM15; no kit é o BSP |
| **Sem bateria e sem carga** | Não há BQ24295 nem BQ27441 na placa |
| **Nenhum gás real** | O protocolo do MAG4 não chegou. Os números são cenografia |
| **Nada sobrevive ao reinício** | A persistência é em RAM |
| **Exportar CSV falha** | Não há porta USB A nem pendrive. A tela mostra a mensagem certa |
| **A aparência difere do simulador** | O NeoChrom desenha bordas e texto com antisserrilhado próprio; ver [LEIA-ME.md](LEIA-ME.md) |
| **Datas de exame erradas, ou 1970** | O relógio de 32 kHz pode não partir. **Isto é degradação proposital** — ver abaixo |

#### O relógio não impede mais a tela de acender

Até 28/08/2026 `BoardShim_RtcInit()` chamava `Error_Handler()` em cinco pontos, e
ela roda **antes** do `BSP_LCD_InitEx`. Um LSE que não partisse gastava os 5.000
ms do `LSE_STARTUP_TIMEOUT`, desligava as interrupções e **o painel nunca era
inicializado**. Trocávamos "datas erradas" por "aparelho escuro".

O risco não era teórico: o cristal existe (**X1**, 32,768 kHz, UM3223 §7.6.1),
mas **nenhum projeto da ST para o STM32U5G9J-DK2 no Cube 1.9.0 usa o LSE**. No
exemplo `PWR_LPMODE_RTC` a própria ST trocou o LSE por LSI justamente nesta
placa, e o README diz *"LSE (when available on board)"*.

Agora, falhando, o RTC fica **ausente**: `hrtc.Instance` volta a `NULL` e o
`Rtc.hpp` testa isso antes de tocar no periférico — o que também evita ler
registrador com o clock `RTCAPB` desligado. `appNowEpoch()` devolve `0`, que é o
mesmo caminho que o simulador já exercita por `Rtc::failing()`.

> **A correção estrutural, para depois:** o RTC não deveria ser inicializado
> antes do LCD. Um relógio que carimba exame não pode ter poder de veto sobre a
> tela. E o `LSEDRIVE` merece subir para `MEDIUMHIGH`, como a ST faz — com a
> placa na mão, não na véspera de uma gravação.

### Erratas de silício que já estão contornadas

Conferidas contra a **ES0595 rev 4** em 26/08/2026, item a item:

| Errata | Situação |
|---|---|
| **RTC calendar read may return transient incorrect value (BYPSHAD=0)** | ✅ contornada — `BYPSHAD` ligado **e** dupla leitura com comparação. A errata exige as duas |
| **LSE disturbed by transitions on PC13** | ⚠️ **sem contorno possível** — ver a seção 4-bis |
| **Full JTAG without NJTRST** | ✅ não se aplica — gravamos por **SWD** |
| **Too low MSI frequency after Standby/Stop 3** | ⚠️ até 25 % mais baixa por até 200 µs após sair de Standby. Só afeta precisão, e o kit não tem bateria para exercitar isso |
| **HardFault on wake-up from Stop in debug** | ✅ não se aplica — não usamos Stop, e sim Standby |
| **Spurious MSI PLL unlock** | ✅ não se aplica — não usamos o MSI em modo PLL |
| **LTDC, GPU2D, DMA2D, GFXMMU, ICACHE, DCACHE** | ✅ **nenhuma errata** — o caminho gráfico inteiro está limpo |

| **I2C** (2 erratas) | ⚠️ **é usado** — o toque GT911 fala pelo I²C do BSP. As duas foram lidas e são inócuas aqui: o *kernel clock* a 160 MHz fica muito acima dos mínimos de `tSU;DAT`, e o BERR espúrio não afeta a transferência em modo controlador |

As demais são de periféricos que este firmware não usa: OCTOSPI, HSPI, ADC, DSI,
SPI, LPTIM, UCPD, FMC, VREFBUF, SAES, FDCAN, USART/LPUART e IWDG.

> A versão anterior desta lista dizia que o I²C não era usado. Era falso — e a
> conclusão certa (inócuo) tinha vindo de premissa errada.

O [`Core/Src/board_shim.c`](Core/Src/board_shim.c) tem **onze símbolos de placa
que são dívidas anotadas**, não implementações. Vale ler antes de qualquer
ensaio.

---

## 6. O que reportar, e como

Para um relato ser útil, precisa dizer **em que passo da seção 2 parou**. Um
"não funcionou" não distingue tela morta de toque morto, e são caminhos de
investigação completamente diferentes.

O melhor relato é: **a foto do último passo que deu certo, e a foto do que
apareceu no passo seguinte.**
