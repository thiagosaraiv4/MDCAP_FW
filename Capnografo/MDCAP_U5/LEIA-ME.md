# Firmware para o STM32U5G9J-DK2

Projeto do alvo novo. **Compila e linka** — o binário existe. O que ele *faz* na
placa ninguém viu ainda, porque nunca foi gravado.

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

## Compilar

Pela linha de comando:

```bash
cd MDCAP_U5
make -j8
```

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

Medido em 21/08/2026, com `-Os`:

| | Ocupado | Disponível | |
|---|---|---|---|
| Flash | **433 KB** | 4 MB | 11% |
| RAM | **2.078 KB** | 3.008 KB | 69% |

A RAM é quase toda de duas coisas conhecidas: **dois framebuffers de 768 KB** e
o **pool do LVGL de 512 KB**. Sobram ~930 KB para pilha e crescimento.

> No H743 os framebuffers moravam em SDRAM externa. Aqui cabem dentro do chip —
> é o que dispensa o FMC e tudo que vinha com ele.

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
| **NeoChrom VG (NemaGFX)** | ⬜ preparado, desligado | Falta a **biblioteca**, nao o interruptor. Ver abaixo. |

#### NeoChrom: falta a biblioteca, e so ela

**Todo o resto ja esta escrito.** Medido em 21/08/2026: ligando
`LV_USE_NEMA_GFX 1` sem a biblioteca, falham exatamente **8 arquivos, todos pelo
mesmo include, e nenhum por codigo nosso**.

Ja esta no lugar:

| | Onde |
|---|---|
| `GPU2D_HandleTypeDef hgpu2d` declarado e inicializado | `Core/Src/board_shim.c` — a cola do LVGL declara `extern` e usa **esse nome** |
| `BoardShim_Gpu2dInit()` chamado antes do `lv_init()` | `Core/Src/main.c` |
| `LV_USE_NEMA_LIB` = variante **NEMAPVG** (a vetorial do U5G9) | `lv_conf.h` |
| `LV_USE_NEMA_HAL` = HAL da ST, e `LV_NEMA_STM32_HAL_INCLUDE` | `lv_conf.h` |
| DMA2D se desligando sozinho quando o NeoChrom acender | `lv_conf.h` |
| Gancho de `-L`/`-l` no build | `Makefile`, variavel `NEMA_DIR` |

**Onde NAO esta** — procurado em 21/08/2026, para ninguem repetir a busca:

| Onde | Resultado |
|---|---|
| GitHub da ST (`STM32CubeU5`, `Middlewares/ST`) | ❌ nao ha NemaGFX |
| **X-CUBE-DISPLAY 3.0.0** | ❌ pacote de modulos de display; `Middlewares` so tem threadx e FreeRTOS |
| **STM32CubeU5 1.9.0**, pacote completo do st.com | ❌ so o HAL `stm32u5xx_hal_gpu2d.c/h`; nenhum arquivo com "nema" no nome |

E revelador que **nenhum dos ~40 exemplos do DK2 no CubeU5 1.9.0 use GPU2D**: no
ecossistema da ST, quem fala com o NeoChrom e o **TouchGFX**. O candidato que
resta e o **X-CUBE-TOUCHGFX**, que e onde a NemaGFX costuma vir embarcada.

> 💡 Antes de caçar o pacote: **o Chrom-ART ja esta ligado e nada foi medido na
> placa**. A ordem que faz sentido e gravar, medir, e so entao decidir se o
> NeoChrom e necessario. Pode ser que a interface — que e de painel medico, com
> texto e curvas, nao com animacao vetorial — ja va bem sem ele.

> ✅ **A HAL que esta aqui e a mesma do 1.9.0.** Comparada arquivo a arquivo com o
> pacote oficial: identica, tirando fim de linha. Nao ha o que alinhar.

**⚠ Os headers tem de ser COPIADOS, `-I` nao resolve.** O LVGL os inclui por
caminho relativo (`../../../libs/nema_gfx/include/cortex_m33/nema_core.h`), entao
a arvore precisa ir para dentro de:

```
Core/Application/Library/lvgl/libs/nema_gfx/include/cortex_m33/
```

Depois disso: `make NEMA_DIR=/caminho/da/NemaGFX` para a biblioteca compilada, e
trocar `LV_USE_NEMA_GFX` para `1`. **E medir antes e depois** — acelerador que
ninguem mediu e fe, nao engenharia.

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
