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
| **CN2 — USB da aplicação** | a porta USB do próprio STM32, **modo *sink* apenas** | recebe 5 V, mas não é o caminho normal |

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

```bash
cd MDCAP_U5
make -j8
make flash
```

Ou pelo **STM32CubeIDE**: *File → Import → General → Existing Projects into
Workspace*, apontar para `MDCAP_U5`, e o botão **Build**. Se o Build reclamar,
veja a tabela no [LEIA-ME.md](LEIA-ME.md).

O arquivo sai em `build/MDCAP_U5.elf` (e `.bin`, `.hex`).

| | |
|---|---|
| Flash | 470 KB de 4 MB (**11,5 %**) |
| RAM | 2.410 KB de 3.008 KB (**80,1 %**) |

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
2. Esperar uns 5 segundos e clicar em **Suspend**
3. Olhar a aba **Call Stack** — o nome no topo é onde parou. Se for
   `Error_Handler`, a pilha mostra logo abaixo quem chamou
4. Reforço: *Window → Show View → **Live Expressions***, e adicionar `g_bootStep`

**Ou pela linha de comando**, sem depurador (o endereço sai do
`build/MDCAP_U5.map`, símbolo `g_bootStep`, e **muda a cada compilação**):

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

| `LD2` vermelho | O que significa |
|---|---|
| **Piscando** | O firmware **arrancou e parou** num `Error_Handler`. A placa está boa; o problema é de configuração e está na tabela abaixo |
| **Apagado** | O firmware passou da inicialização — siga a tabela |

Piscar só o processador vivo consegue fazer. **E tem de continuar piscando depois
que o gravador termina** — o `LD7` também pisca, mas só durante a comunicação com
o PC.

| # | O que deve acontecer | Se não acontecer, olhe primeiro |
|---|---|---|
| 1 | **A tela acende** (mesmo que preta) | **o HSE**, antes de tudo: o clock de pixel do LCD sai do **PLL3 a partir do HSE**, e não do MSI que move o sistema. Depois: `BSP_LCD_InitEx`, faixa de tensão 1, `PWR_SMPS_SUPPLY` |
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
`#if MDCAP_DEMO`. Para gravar sem ele: **`make clean && make DEMO=0`**.

> ⚠️ O `make clean` **não é opcional**. A flag só vive em `CFLAGS`, e mudar
> variável de linha de comando não altera pré-requisito nenhum: sem limpar,
> nada recompila e você grava o **binário anterior**, com a cenografia
> dentro — e conclui que “o `DEMO=0` não funciona”.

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
