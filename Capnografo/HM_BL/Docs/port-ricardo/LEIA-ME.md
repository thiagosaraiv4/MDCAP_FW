# Integração no port do Ricardo — o caminho B

> **Isto não é o projeto entregue.** O projeto principal é o `HM_BL/`, uma pasta
> acima. Esta aqui guarda **só os arquivos que foram modificados** dentro do port
> de referência da LVGL que o Ricardo mandou, para que a integração não se perca.
>
> Feito em 08/09/2026, a pedido, para atender à receita original dele:
> *"joga os arquivos da aplicação que você fez no Qt nesse projeto e chama eles
> pelo main, tirando o lv_benchmark"*.

## Por que existem dois caminhos

Em 04/09 o Ricardo apontou que o nosso projeto não abria no padrão da IDE. Era
verdade **naquele dia**: havia um `<linkedResources>` no `.project` apontando
para fora. O commit `3c6bdf2` resolveu isso — o `HM_BL/` é autocontido desde
então.

~~e abre por `Open Projects from File System` sem atrito.~~ **Impreciso até
10/09/2026.** Abria, mas como projeto C genérico: o `.project` nunca teve as
naturezas `com.st.stm32cube.ide.mcu.*`. O build headless, que era a minha
verificação, não precisa delas e por isso não via. Corrigido em 10/09, por
serem o formato do assistente do CubeIDE.

> Achadas ao investigar um *"sem target"* do Ricardo com o pacote A — que,
> uma hora depois, ele mesmo explicou como erro de procedimento: *"eu tava
> compilando errado"*. O pacote **sem** as naturezas compilou e rodou na placa
> dele. Ver `ESTADO_DO_PROJETO.md`.

O caminho A (nosso projeto, corrigido) é o que vai para produção: LVGL **9.5.0**,
contra a qual as 654 asserções foram validadas, e HAL 1.6.3 coerente.

O caminho B (este) existe porque foi o que ele pediu, e porque tê-lo pronto
custa pouco e responde a pergunta *"e se usarmos o port dele?"* com medida em vez
de opinião.

## Como remontar

1. Extrair o `lv_port_stm32u5g9j-dk2-master` original do Ricardo.
2. Apagar o `Debug/` dele — 440 MB de artefato, com 38 `.o` de uma tentativa de
   integração anterior que foi desfeita.
3. Apagar `Core/Src/mag_uart.c` e `Core/Inc/mag_uart.h`: são **nossos**, na
   versão da era MDCAP, com os contadores ainda `uint16_t`.
4. Copiar `HM_BL/Application/` para dentro dele, **sem** `Library/lvgl` (a LVGL
   que compila é a dele; a nossa seria uma segunda cópia, 68 MB de peso morto e
   símbolo duplicado no link).
5. Copiar `HM_BL/Core/Src/board_shim.c` e `demo_backends.c`.
6. Copiar os drivers de HAL do **RTC** e da **UART** de `HM_BL/Drivers/` — o
   pacote dele traz 29 drivers, o nosso 118, e esses dois faltavam.
7. Sobrescrever com os arquivos desta pasta. O `cproject.xml` volta a ser
   `.cproject` (renomeado aqui só para não ficar oculto no repositório), e o
   `STM32U5G9J-DK2-ThreadX.launch.ref` volta a ser `.launch`.

   > O `.ref` é de 10/09/2026. Com a extensão `.launch`, este arquivo ia junto
   > no pacote A e o CubeIDE o listava como configuração de Run do **nosso**
   > projeto — apontando para um projeto `STM32U5G9J-DK2-ThreadX` que não existe
   > no workspace de quem abre o pacote A.

## O que cada arquivo desta pasta carrega

| arquivo | o que foi mudado |
|---|---|
| `Core/Inc/main.h` | a **costura**: `MY_DISP_*_RES`, marcadores de arranque, handles, os pinos `PRH_EN`/`LTDC_EN`, `#include <lvgl.h>` |
| `Core/Inc/lv_conf.h` | heap **192K → 512K**, `LV_USE_NEMA_VG` **1 → 0**, `LV_COLOR_DEPTH` **24 → 16** |
| `Core/Inc/stm32u5xx_hal_conf.h` | módulos **RTC** e **UART** habilitados |
| `Core/Src/main.c` | `lv_demo_benchmark` fora, `main_app()` dentro; marcadores definidos; `MX_GPU2D_Init` desativado; `PixelFormat` → RGB565 |
| `Core/Src/lvgl_port.c` | `buf_direct_2` de `800*480*3` para `800*480*2` |
| `STM32U5G9ZJTXQ_FLASH.ld` | `RAM2` **1125K → 750K**, `RAM` para `0x200BB800`/**2258K** |
| `cproject.xml` | `Application` no `sourceEntries`, 9 include paths, 4 defines, conversores de `.hex`/`.bin` |
| `STM32U5G9J-DK2-ThreadX.launch.ref` | serial da sonda dele **removido**, `log_file` do `D:\` **removido** |

## As quatro correções que não estavam previstas

A receita dele era "só jogar os arquivos e chamar do main". Não foi:

1. **`LV_MEM_SIZE` 192K é menor que o nosso pico medido de 219K.** Não trava
   com erro: dispara o `LV_ASSERT_MALLOC` e o handler é `while(1)` — para sem
   crash e sem log, em tela diferente a cada execução. O valor dele servia ao
   `lv_demo_benchmark`, que não tem as 20 telas deste aparelho.
2. **`LV_USE_NEMA_VG=1` custa 385 KB** de pool, medido no `.map` do port
   original. Com RGB888 não cabia.
3. **RGB888 custa 375 KB a mais por framebuffer.** Com `DEMO=1` o link estourava
   em **154.056 bytes**. Daí a mudança para RGB565 — que é, aliás, o formato em
   que esta interface foi desenhada e validada.
4. **`MX_GPU2D_Init` e `BoardShim_Gpu2dInit` colidiam** (`multiple definition of
   'hgpu2d'`). Ficou o nosso, que é o provado na placa em 29/08 e que traz o
   `HAL_GPU2D_ErrorCallback` alimentando o `g_gpu2dErro`.

> ⚠️ **As quatro peças do RGB565 sobem juntas.** `lv_conf.h`, o `PixelFormat` do
> `MX_LTDC_Init`, o tamanho de `buf_direct_2` e o `.ld`. Mexer numa só dá
> **imagem embaralhada, não erro** — o LTDC lê com um formato o que o LVGL
> escreveu com outro.

## Medido

```
0 errors, 146 warnings
text 663.204   data 400   bss 1.697.832

RAM (região)  2258 KB      .bss  1658 KB      FOLGA  599 KB  (27% livre)
RAM2 (FB1)     750 KB      reservada, fora do .bss
FLASH       663.604 B de 4 MB   ->  15,8%
```

Conferido no `.map`: `RAM2 0x20000000/0xbb800`, `RAM 0x200bb800/0x234800`,
`_sbss 0x200bb9a0`.

## O que este caminho custa, e por que ele NÃO é o de produção

- **132 dos 146 avisos são API obsoleta da LVGL 9.6.0-dev**:
  `lv_obj_add_flag`, `lv_obj_remove_flag`, `lv_obj_has_flag`. Funcionam, mas as
  nossas 654 asserções foram validadas contra a **9.5.0**.
- **HAL misturada**: drivers 1.6.3 (RTC, UART) dentro de uma árvore 1.5.0.
  Compilou; compilar não é executar.
- ~~**Nunca rodou em placa.**~~ **Rodou em 10/09/2026**, na placa do Ricardo:
  arrancou, desenhou e respondeu ao toque — mas **pesado**, com fps baixo.
  Diferenças concretas deste pacote: `LV_DEF_REFR_PERIOD 33` (o nosso é 16)
  e os monitores de fps e memória ligados. Ver `ESTADO_DO_PROJETO.md`.

O pacote fica em `C:\dev\Capnografo\STM32U5G9J-DK2-ThreadX-HM_BL.zip` (**95,0 MB**)
e o projeto montado em `C:\dev\WORKSPACE\STM32U5G9J-DK2-ThreadX` — **os dois fora
do repositório**, porque carregam a LVGL dele inteira, 180 MB.

> ⚠️ **Extrair em pasta CURTA.** O caminho mais longo dentro deste zip tem 126
> caracteres, então a pasta de destino pode ter no máximo **133** — o limite de
> 260 do Windows. Acima disso o descompactador **para no meio e deixa a árvore
> pela metade**, com um erro fácil de fechar sem ler. `C:\WORKSPACE\` gasta 13.
>
> Medido em 08/09/2026: a primeira extração desta auditoria falhou exatamente
> assim, num arquivo de `lvgl/tests/`.

> ⛔ **Empacotar com `zipfile` do Python, não com `tar -a -c -f saida.zip`.** O
> `-a` não honra a extensão e produz TAR com nome `.zip` — que o Explorer do
> Windows recusa. Ver a seção do pacote de entrega no `ESTADO_DO_PROJETO.md`.
