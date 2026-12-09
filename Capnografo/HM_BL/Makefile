# ESTE ARQUIVO NAO E O BUILD DO PROJETO.
#
# Desde 02/09/2026 quem compila e o STM32CubeIDE (Project > Build Project).
# O botao Build NAO chama este Makefile, e voce nao precisa dele para nada.
#
# Ele ficou como CONFERENCIA INDEPENDENTE: e comparando o binario dos dois
# caminhos que se sabe que a migracao para a build gerenciada nao mudou o que
# roda. Ate 01/09 ele ERA o build, e o cabecalho aqui dizia isso -- ficou para
# tras ate a revisao de 02/09.
#
# Se voce e o cliente e abriu este arquivo por curiosidade: pode fechar. Para
# compilar, importe a pasta no CubeIDE e aperte Build. Ver
# Docs/COMPILAR-NO-CUBEIDE.txt.
#
#   make            compila e linka -> build/HM_BL.elf, .bin, .hex
#   make size       quanto ocupou de flash e de RAM
#   make flash      grava pelo STLINK-V3EC embarcado
#   make clean
#
# A camada de aplicacao vive em Application/, aqui dentro, e e a MESMA arvore
# que o simulador Qt compila (por ../HM_BL/Application). Nao ha copia: duas
# divergiriam na primeira correcao.
#
# Ela morava em ../Aplicacao ate 04/09/2026, fora do projeto. Mudou porque um
# <linkedResources> apontando para fora impede o `Open Projects from File
# System` do CubeIDE de abrir o HM_BL sozinho -- os include paths de
# ${ProjName}/Application caem todos.

TARGET  = HM_BL
BUILD   = build

# --- O shell das receitas ---------------------------------------------------
#
# O CubeIDE chama o make por CAMINHO ABSOLUTO e nao poe o diretorio dele no
# PATH. O make no Windows procura o sh.exe pelo PATH; nao achando, cai no
# cmd.exe -- onde `mkdir -p` e `rm -rf` nao existem, e o build morre em cima da
# primeira receita, com mensagem que fala de sintaxe e nao de shell.
#
# O proprio diretorio do make traz sh.exe, mkdir.exe e rm.exe (BusyBox da ST).
# Entao derivamos dali, do $(MAKE) que nos invocou, em vez de cravar versao de
# plugin: quando o CubeIDE atualizar, isto continua valendo.
#
# Fixar o SHELL vale tambem no terminal: o build da IDE e o do terminal passam
# a rodar no MESMO shell. Guarda que roda com configuracao diferente da do
# build de verdade da confianca, nao seguranca -- ja custou caro aqui.
MAKE_DIR := $(patsubst %/,%,$(dir $(subst \,/,$(MAKE))))
ifneq ($(wildcard $(MAKE_DIR)/sh.exe),)
  SHELL := $(MAKE_DIR)/sh.exe
  export PATH := $(MAKE_DIR);$(PATH)
endif

# Caminho do arm-none-eabi. Muda a cada versao do CubeIDE -- ajuste aqui, ou
# passe na linha de comando: make GCC_PATH=/outro/lugar/bin
# Caminho em forma C:/... e nao /c/... : o make da ST usa um sh.exe proprio
# que nao entende caminho estilo MSYS, e o sintoma e "Error 127" -- que
# parece erro de compilacao e e "nao achei o compilador".
# PROCURA sozinho, em vez de cravar a versao do plugin: o nome do diretorio
# muda a cada versao do CubeIDE, e este codigo vai rodar em OUTRA maquina, com
# outra versao instalada. $(wildcard) aceita curinga; o `lastword` do que ele
# achar em ordem pega a versao mais nova quando ha duas instaladas.
#
# Achando nada, o valor fica vazio e o build para em "arm-none-eabi-gcc nao
# encontrado" -- que ao menos diz o que falta. Nesse caso, passe na mao:
#     make GCC_PATH=C:/caminho/para/gnu-tools/bin
# Procura em TODOS os lugares onde a ST costuma instalar, e nao so no C:/ST.
# Em 01/09/2026 o Ricardo nao conseguiu compilar na maquina dele, e este e um
# dos dois motivos: aqui so se olhava o caminho padrao. O outro esta no
# .cproject, e nao da para resolver por curinga -- ver Docs/COMPILAR-NO-CUBEIDE.txt.
#
# %LOCALAPPDATA%/Programs entra porque o CubeMX mora la nesta maquina, e a ST
# usa esse caminho quando se instala sem direito de administrador.
# ⚠ SO CAMINHOS SEM ESPACO, e isso e escolha e nao esquecimento.
#
# "C:/Program Files/..." nao entra porque nao funcionaria: $(wildcard) ate acha
# se o padrao for escrito literalmente, mas o resultado VOLTA COM O ESPACO e o
# make o parte em duas palavras na etapa seguinte -- e o compilador acabaria
# invocado pela metade do caminho. Suportar isso exigiria citar o caminho em
# todos os comandos de compilacao, o que mexe num build que funciona.
#
# Listar um caminho que nunca casa seria pior que nao listar: faria o proximo
# leitor pensar que o caso esta coberto. Quem instalar num diretorio com espaco
# usa a saida documentada abaixo -- make GCC_PATH=... -- e a mensagem de erro
# diz isso.
CUBE_RAIZES := C:/ST D:/ST E:/ST                $(subst \,/,$(LOCALAPPDATA))/Programs                $(subst \,/,$(USERPROFILE))/ST
CUBE_PLUGINS := $(wildcard $(addsuffix /STM32CubeIDE*/STM32CubeIDE/plugins,$(CUBE_RAIZES)))
CUBE_PLUGINS += $(wildcard $(addsuffix /STM32CubeIDE*/plugins,$(CUBE_RAIZES)))
GCC_ACHADO   := $(lastword $(sort $(wildcard $(addsuffix /com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32*.win32*/tools/bin,$(CUBE_PLUGINS)))))
GCC_PATH ?= $(GCC_ACHADO)

# ACHOU NADA? Fala agora, e diz o que fazer.
#
# Sem esta guarda o build segue e morre em `/arm-none-eabi-gcc.exe: not found`
# com `Error 127` -- e "Error 127" parece erro de compilacao para quem nao
# conhece. A procura acima olha so em C:/ST/STM32CubeIDE*, que e o lugar
# padrao; quem instalou noutro disco, ou noutra versao, cai aqui.
#
# O `clean` fica de fora de proposito: apagar nao precisa de compilador, e
# travar o clean deixa a arvore suja sem saida.
ifeq ($(strip $(GCC_PATH)),)
  ifneq ($(MAKECMDGOALS),clean)
    $(error Nao achei o arm-none-eabi. Procurei em C:/ST, D:/ST, E:/ST, %LOCALAPPDATA%/Programs e %USERPROFILE%/ST (caminhos sem espaco). \
Passe o caminho na mao, por exemplo: \
make GCC_PATH=D:/ST/STM32CubeIDE_2.2.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740/tools/bin \
-- e o diretorio que contem arm-none-eabi-gcc.exe)
  endif
endif

PREFIX   = arm-none-eabi-

# No Windows os binarios tem .exe e o make nao completa sozinho: sem isto o
# build morre com "Error 127", que parece erro de compilacao e e "nao achei o
# compilador".
EXE      = $(if $(findstring Windows,$(OS)),.exe,)

CC       = $(GCC_PATH)/$(PREFIX)gcc$(EXE)
CXX      = $(GCC_PATH)/$(PREFIX)g++$(EXE)
AS       = $(GCC_PATH)/$(PREFIX)gcc$(EXE) -x assembler-with-cpp
CP       = $(GCC_PATH)/$(PREFIX)objcopy$(EXE)
SZ       = $(GCC_PATH)/$(PREFIX)size$(EXE)

# A aplicacao vive AQUI DENTRO, em Application/, e e a MESMA arvore que o
# simulador Qt compila. Duas copias divergiriam na primeira correcao.
APP = Application

# ---------------------------------------------------------------- fontes
#
# A lista de fontes e montada com `make` PURO, sem chamar `find`.
#
# Nao e preciosismo: o CubeIDE compila com um PATH proprio, que NAO tem o `find`
# do Unix -- e o Windows tem um `C:\Windows\system32\find.exe`, que e o
# comando de PROCURAR TEXTO. Ele entra no lugar, le `-name '*.c'` como texto a
# procurar, responde "Arquivo nao encontrado - *.c" e devolve NADA. O resultado
# nao e um erro de "find nao encontrado": e uma lista de fontes VAZIA, e o build
# segue em frente. Conferido em 26/08/2026 rodando o make com o PATH da IDE.
#
# `rwildcard` desce a arvore usando so $(wildcard), que e do proprio make e nao
# depende de shell nenhum.
rwildcard = $(foreach d,$(wildcard $1/*),$(call rwildcard,$d,$2))             $(wildcard $(addprefix $1/,$2))

# Tira da lista $2 tudo cujo caminho contenha o texto $1. E o que substitui o
# `-not -path` do find. ($(filter-out) nao serve: o padrao dele aceita um % so.)
semCaminho = $(foreach f,$2,$(if $(findstring $1,$f),,$f))
C_SOURCES  = $(wildcard Core/Src/*.c)
C_SOURCES += $(filter-out %_template.c, $(wildcard Drivers/STM32U5xx_HAL_Driver/Src/*.c))
C_SOURCES += $(wildcard Drivers/BSP/STM32U5G9J-DK2/*.c)
C_SOURCES += $(wildcard Drivers/BSP/Components/*/*.c)

# Pilha USB Device da ST -- ANDAIME DO KIT.
#
# Nao e da placa do produto: la o MAG entra por serial e a CN2 nao existe. Os
# arquivos de cola em Core/Src (usbd_conf, usbd_desc, usbd_cdc_if) sao todos
# guardados por HM_BL_BOARD_DK2 e compilam para nada fora do kit -- estes aqui
# sao da ST e ficam sempre, mas sem ninguem os chamar o --gc-sections os tira.
#
# Veio do pacote do H7 1.11.2, porque a ST NAO empacota a pilha classica para o
# U5: la so ha a USBX, que exige o ThreadX. Ver o cabecalho de usbd_conf.h.
C_SOURCES += $(wildcard Middlewares/ST/STM32_USB_Device_Library/Core/Src/*.c)
C_SOURCES += $(wildcard Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Src/*.c)

# Application: a mesma arvore do simulador.
C_SOURCES += $(call rwildcard,$(APP)/App,*.c)
C_SOURCES += $(wildcard $(APP)/Fonts/*.c)
C_SOURCES += $(wildcard $(APP)/Commons/*.c)
# FT5xx6 FICA DE FORA: e o controlador de toque da placa do produto. No kit o
# toque e um GT911, e quem fala com ele e o BSP da ST (stm32u5g9j_discovery_ts).
# Compilar os dois daria dois donos para o mesmo lv_indev.
C_SOURCES += $(call semCaminho,FT5xx6,$(call rwildcard,$(APP)/Devices,*.c))
# src/drivers do LVGL fica de fora INTEIRO, menos UM diretorio.
#
# Fora: sao drivers de plataforma alheia (NuttX, SDL, X11, Wayland, Windows...).
# TENTEI reabrir a pasta toda em 04/09/2026, apostando que cada um se protege
# atras do proprio `#if LV_USE_<algo>` -- que e o que a maioria faz. O build
# derrubou a aposta na hora:
#
#   drivers/nuttx/../../lvgl_private.h:16:10: fatal error:
#   ../lvgl_private.h: No such file or directory
#
# O lv_nuttx_libuv.c inclui antes da guarda. Basta um assim para a aposta cair,
# e por isso a lista abaixo e dirigida em vez de generica.
#
# Dentro: display/st_ltdc, o driver de LTDC da propria LVGL. Ele COMPILA desde
# 04/09/2026, mas ainda nao entrega quadro nenhum: quem faz isso continua sendo
# o flush_cb do Core/Src/main.c, pelo BSP. Sem chamador, o --gc-sections o
# descarta e o binario nao muda. Ver o cabecalho de Core/Inc/lvgl_port.h para as
# quatro coisas que faltam antes da troca, e por que ela espera a bancada.
C_SOURCES += $(call semCaminho,/src/drivers/,$(call rwildcard,$(APP)/Library/lvgl/src,*.c))
C_SOURCES += $(wildcard $(APP)/Library/lvgl/src/drivers/display/st_ltdc/*.c)

CXX_SOURCES  = $(call rwildcard,$(APP)/App,*.cpp)
CXX_SOURCES += $(call rwildcard,$(APP)/Library/String,*.cpp)
CXX_SOURCES += $(call rwildcard,$(APP)/Devices,*.cpp)
CXX_SOURCES += $(call rwildcard,$(APP)/Drivers,*.cpp)

ASM_SOURCES = Core/Startup/startup_stm32u5g9xx.s

# ---------------------------------------------------------------- opcoes
CPU     = -mcpu=cortex-m33
FPU     = -mfpu=fpv5-sp-d16
FLOAT   = -mfloat-abi=hard
MCUOPTS = $(CPU) -mthumb $(FPU) $(FLOAT)

# MCU=stm32u5xx nao e enfeite: commons.hpp monta o include da HAL com
# HAL_PATH(TARGET(MCU)). Sem valor, -DMCU vira 1 e ele procura "1_hal.h".
# --- Firmware de DEMONSTRACAO -----------------------------------------------
#
# LIGADO por padrao, e isto e uma escolha consciente: hoje NAO EXISTE outro
# firmware util para gravar. Sem MAG4 nao ha gas, e sem meio de armazenamento
# nao ha exame -- com DEMO=0 o aparelho acende a tela e mostra uma interface
# vazia, com alarme tecnico de enlace caido em poucos segundos. Correto diante
# da ausencia, e inutil para avaliar a interface no painel.
#
# (10/09/2026: o "alarme de enlace caido" NAO vale mais neste codigo. Com
# DEMO=0, sensorsInit e sensorsTick -- os unicos que ligam esse alarme -- nem
# entram no binario: conferido com nm no build do CubeIDE. Nao conferido em
# tela o que aparece no lugar.)
#
# O que ele instala esta em Core/Src/demo_backends.c: sensores sinteticos (a
# mesma conta do simulador) e persistencia em RAM, que some no reinicio.
#
#     make clean && make DEMO=0        firmware sem cenografia nenhuma
#
# ⚠ O `make clean` NAO e opcional. A flag so vive em CFLAGS, e mudar variavel
# de linha de comando nao altera pre-requisito nenhum: sem limpar, nada
# recompila, nem o link roda, e voce grava o BINARIO ANTERIOR -- com a
# cenografia dentro -- concluindo que "o DEMO=0 nao funciona". Vale igual para
# LV_NEMA. Achado por revisao independente em 26/08/2026.
#
# ⚠ NAO E O PRODUTO. Quando existir o driver do MAG4 e o backend da Octo-SPI,
# o padrao aqui vira 0 e este bloco sai.
DEMO ?= 1

# HM_BL_BOARD_DK2 diz QUAL PLACA e, e nao qual microcontrolador.
#
# Existe porque o kit e a placa do produto compartilham o MCU mas NAO os
# perifericos: no kit o TIM3 e o retroiluminador do LCD, no produto seria o
# buzzer. Guardar por STM32U5G9xx calaria o bipe de arranque, que tambem sera
# U5. O alarme nao passa por beep(): nao tem backend de som (AUD-CORE-APP-024).
# Quem criar o projeto da placa definitiva NAO define isto.
DEFS = -DUSE_HAL_DRIVER -DSTM32U5G9xx -DMCU=stm32u5xx -DLV_LVGL_H_INCLUDE_SIMPLE -DHM_BL_DEMO=$(DEMO) -DHM_BL_BOARD_DK2=1 $(NEMA_DEFS) $(DIAG_DEFS)

INCLUDES  = -ICore/Inc
INCLUDES += -IDrivers/STM32U5xx_HAL_Driver/Inc
INCLUDES += -IDrivers/CMSIS/Device/ST/STM32U5xx/Include
INCLUDES += -IDrivers/CMSIS/Include
INCLUDES += -IDrivers/BSP/STM32U5G9J-DK2
INCLUDES += -IDrivers/BSP/Components
INCLUDES += -IMiddlewares/ST/STM32_USB_Device_Library/Core/Inc
INCLUDES += -IMiddlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc
INCLUDES += -I$(APP)/App -I$(APP)/Commons -I$(APP)/Fonts
INCLUDES += -I$(APP)/Library -I$(APP)/Library/lvgl
INCLUDES += -I$(APP)/Devices -I$(APP)/Drivers

# --- NeoChrom VG (NemaGFX) --------------------------------------------------
#
# LIGADO em 26/08/2026.
#
# A biblioteca vem DENTRO DO PROPRIO LVGL, em libs/nema_gfx -- e nao no pacote
# da ST, que foi onde eu procurei em 21/08 e conclui, errado, que nao existia.
# A nossa copia do LVGL tinha sido trazida SEM o diretorio libs/, so com src/ e
# a raiz, entao aqui ela nao aparecia. Reposta a partir da tag v9.5.0, a mesma
# versao que usamos, e so o que serve ao M33: as variantes M55 e M7 seriam
# megabytes inuteis.
#
# NAO HA -I AQUI, DE PROPOSITO. O LVGL inclui os headers por caminho RELATIVO
# -- "../../../libs/nema_gfx/include/cortex_m33/nema_core.h" --, entao o que
# importa e o diretorio EXISTIR no lugar certo:
#
#     Core/Application/Library/lvgl/libs/nema_gfx/include/cortex_m33/
#
# Acrescentar -I nao resolveria nada.
#
# O sufixo do arquivo nao e enfeite. Conferido com readelf, os objetos de
# libnemagfx-float-abi-hard.a sao Cortex-M33, FPv5/FP-D16 e "VFP registers" --
# exatamente os nossos -mcpu, -mfpu e -mfloat-abi. Linkar a variante de float
# por software da erro de ABI incompativel, que fala de ponto flutuante e nao
# de biblioteca trocada.
#
# Para comparar tamanho e desempenho sem o NeoChrom:  make LV_NEMA=0
# (um flag so: ver a nota logo abaixo).
#
# VARIAVEL PROPRIA, e nao `LIBS +=` aqui. Este bloco vem ANTES da linha que
# define `LIBS =`, e aquele `=` apaga o que tiver sido acrescentado antes: o
# build compilava e morria em "undefined reference to nema_cl_submit", que
# parece biblioteca faltando e era ordem de atribuicao no Makefile.
NEMA_DIR  ?= $(APP)/Library/lvgl/libs/nema_gfx
LV_NEMA   ?= 1

# A variavel se chama LV_NEMA. Quem escrever `make NEMA=0` recebe o CONTRARIO
# do que pediu -- o make aceita variavel desconhecida calado, LV_NEMA fica no
# padrao 1, e sai um binario COM NeoChrom chamado "sem GPU". Aconteceu em
# 31/08/2026, e so apareceu porque os binarios 1 e 3 deram o mesmo tamanho.
ifdef NEMA
  $(error a variavel e LV_NEMA, nao NEMA -- use "make LV_NEMA=$(NEMA)")
endif
ifneq ($(LV_NEMA),0)
  NEMA_LDLIBS := -L$(NEMA_DIR)/lib/core/cortex_m33_NemaPVG/gcc -lnemagfx-float-abi-hard
  NEMA_DEFS   :=
else
  # UM flag so desliga os DOIS lados: o -D apaga o LV_USE_NEMA_GFX no lv_conf.h
  # (que passou a respeitar HM_BL_NO_NEMA) e aqui some o -l da biblioteca.
  # Antes eram duas edicoes em arquivos diferentes, e esquecer uma dava erro de
  # link confuso ou cola compilada sem biblioteca.
  NEMA_LDLIBS :=
  NEMA_DEFS   := -DHM_BL_NO_NEMA=1
endif

# DIAG=1 -- LCD PURO. O firmware para logo depois do painel subir.
#
# Existe porque "a tela nao acendeu" cobre duas cadeias inteiras que dao o
# mesmo sintoma: a FISICA (PLL3, LTDC, PE4/DISP_EN, PE6/backlight, painel) e a
# de SOFTWARE (LVGL, fontes, GPU, aplicacao). Nenhum binario normal separa as
# duas, porque todos sobem o LVGL antes de desenhar o primeiro pixel.
#
# Com DIAG=1, depois do BSP_LCD_SetBrightness NAO se inicializa mais NADA --
# sem toque, sem GPU, sem lv_init, sem aplicacao. O firmware pinta os dois
# framebuffers na mao e fica alternando entre eles.
#
#     make clean && make DIAG=1
#
# O que a tela mostrar responde de uma vez:
#   barras alternando  -> a cadeia fisica INTEIRA funciona, inclusive o
#                         recarregamento que o flush_cb usa. O defeito e depois.
#   barras paradas     -> LTDC varre, mas o recarregamento nao acontece
#   nada, com luz      -> LTDC ou painel
#   nada, sem luz      -> retroiluminador: PE6/TIM3 canal 4, ou PE4/DISP_EN
#   cores trocadas     -> formato de pixel ou mapeamento de canal (PD0/PD1)
#
# Proposto por revisao externa em 28/08/2026. E o teste que faltava.
DIAG ?= 0
ifneq ($(DIAG),0)
  DIAG_DEFS := -DHM_BL_DIAG_LCD=1
else
  DIAG_DEFS :=
endif

# --- MAG pela CN2, para bancada com o emulador (27/11/2026) -----------------
#
#     make clean && make DEMO=0 MAG_USB=1
#
# A porta virtual da CN2 passa a ser o FIO do MAG: o que o PC escreve nela
# entra na fila em que a UART4 poria os bytes do analisador (magRx), e os
# comandos ao MAG saem por ela. A UART4 NAO e ligada neste modo. Serve para o
# tools/emulador-mag.py falar com o kit sem adaptador nenhum:
#
#     python tools/emulador-mag.py --porta COMx     (x = a porta da CN2)
#
# Prova o fluxo e a tela no aparelho. NAO prova a interrupcao da UART4, os
# pinos do CN1 nem byte estragado pelo fio -- para isso, o adaptador no CN1.
#
# So com DEMO=0: no DEMO=1 o sensor e a cenografia e os quadros seriam lidos e
# jogados fora, e o teste "passaria" sem o MAG ter entrado na tela.
MAG_USB ?= 0
ifdef MAG_PELO_USB
  $(error a variavel e MAG_USB, nao MAG_PELO_USB -- use "make MAG_USB=$(MAG_PELO_USB)")
endif
ifneq ($(MAG_USB),0)
  ifneq ($(DEMO),0)
    $(error MAG_USB=1 so com DEMO=0: no DEMO=1 os quadros do emulador nao chegam a tela)
  endif
  ifneq ($(DIAG),0)
    $(error MAG_USB=1 nao combina com DIAG=1: o binario de diagnostico nao tem USB)
  endif
  DIAG_DEFS += -DHM_BL_MAG_PELO_USB=1
endif

OPT = -Os -g3

# -specs=nano.specs TAMBEM na compilacao, nao so no link. Sem ele o compilador
# usa os cabecalhos do newlib COMPLETO e o link junta a libc_nano: struct
# _reent tem 288 bytes para o compilador e 76 na biblioteca. Hoje nao morde
# (nenhum simbolo de dado difere entre os dois builds), mas e divergencia
# armada, e sem isto os dois builds nao sao comparaveis. Achado na revisao
# de 02/09/2026.
NANO     = -specs=nano.specs

# -Wextra desde 14/10/2026. Medido numa copia antes de ligar: com -Wextra a
# arvore inteira deu 15 avisos, 8 deles de parametro sem uso (quase todos no
# LVGL e na HAL, que nao sao nossos) e os outros os mesmos de sempre; uma
# segunda passada com -Wshadow, -Wformat=2, -Wduplicated-cond/-branches,
# -Wlogical-op, -Wnull-dereference e -Wdouble-promotion nao achou defeito no
# codigo proprio. Com -Wno-unused-parameter, o build sai com os mesmos avisos
# de antes, e daqui para a frente pega comparacao com e sem sinal, case que
# cai no seguinte e afins em codigo novo. O build do CubeIDE segue so com -Wall.
WARN     = -Wall -Wextra -Wno-unused-parameter

# AVISOS SO DO CODIGO PROPRIO (MISRA, PEN-058, 07/12/2026). Cada um cobre uma
# regra MISRA C sem ferramenta paga: -Wshadow (5.3), -Wswitch-default (16.4),
# -Wimplicit-fallthrough (16.3), -Wvla (18.8), -Wundef (20.9: macro nao
# definida num #if vale 0 calada, a familia da PEN-112). Medido antes de
# ligar: no codigo proprio, um -Wundef (stm32u5xx_it.c) e um -Wshadow
# (Application/Drivers/Rtc/Rtc.hpp), ambos corrigidos; no de terceiros
# (LVGL, HAL e USB da ST, BSP, BQ27441 da SparkFun, porte do stb_truetype)
# dariam 46 -- por isso so para os fontes de Application/App,
# Application/Commons e Core/Src. Ficam de fora Application/Fonts (porte do
# stb) e Application/Devices (bibliotecas de terceiros). So o make: o build
# do CubeIDE (.cproject) nao recebe estes avisos nem o -isystem abaixo. Ver
# D:\arquivo-capnografo\cppcheck\gcc-avisos\RESULTADO-2026-12-07.md.
WARN_PROPRIO = -Wshadow -Wswitch-default -Wimplicit-fallthrough -Wvla -Wundef
# Os cabecalhos da HAL e do USB da ST que o codigo proprio inclui entram como
# de sistema SO nessa compilacao, para o aviso apontar o nosso codigo e nao o
# #if deles (sem isto o build deu 224 avisos, nenhum de codigo nosso:
# D:\arquivo-capnografo\bancada-12\sem-kit-0312\fw-misra-1). Application/Drivers
# NAO entra: o Rtc.hpp e nosso, e esconde-lo calou um -Wshadow real (revisao
# de 07/12/2026). O -isystem tambem cala aviso dentro de macro desses
# cabecalhos expandida no nosso codigo; os .c da HAL e do USB continuam
# compilando sem ele.
# Com -isystem o mesmo -I e ignorado e a pasta e procurada depois das outras;
# nenhum nome de cabecalho se repete entre elas, e o binario saiu identico
# (mesmo sha256 nas tres configuracoes).
SISTEMA_PROPRIO = -isystem Drivers/STM32U5xx_HAL_Driver/Inc \
                  -isystem Middlewares/ST/STM32_USB_Device_Library/Core/Inc \
                  -isystem Middlewares/ST/STM32_USB_Device_Library/Class/CDC/Inc
# PORTAO DO MISRA (adotado o MISRA C:2025 em 08/12/2026, DOC-SW-16): no codigo
# proprio QUALQUER aviso para o build (-Werror), os de -Wall/-Wextra e os cinco
# acima. Sem isto "o GCC cobre a regra" queria dizer "se alguem ler o log"
# (revisao adversarial de 07/12). Antes de ligar, o codigo proprio tinha 2
# avisos (screenTemplateTask e lb_continue, codigo morto), removidos. Para
# compilar mesmo assim numa emergencia: make PORTAO=0 -- e o binario nao vai
# para o cliente. O build do CubeIDE nao tem este portao.
#
# PORTAO=0 compila noutra pasta (build-sem-portao/). Sem isso, os objetos feitos
# sem -Werror ficavam em build/ e o proximo `make` normal saia verde com o
# aviso dentro do binario: a flag so vive na linha de compilacao, e mudar
# variavel nao refaz objeto nenhum (a mesma armadilha do DEMO, acima; achada
# pela revisao de 08/12/2026). E avisa, porque PORTAO=0 esquecido no ambiente
# desligaria o portao calado.
PORTAO ?= 1
ifeq ($(filter 0 1,$(PORTAO)),)
  $(error PORTAO e 0 ou 1, veio "$(PORTAO)")
endif
ifeq ($(PORTAO),0)
  BUILD := build-sem-portao
  $(warning PORTAO=0: portao do MISRA desligado, saida em $(BUILD)/; este binario nao vai para o cliente)
endif
ERRO_PROPRIO = $(if $(filter 1,$(PORTAO)),-Werror)
proprio = $(if $(filter Application/App/% Application/Commons/% Core/Src/%,$<),$(WARN_PROPRIO) $(ERRO_PROPRIO) $(SISTEMA_PROPRIO))

CFLAGS   = $(MCUOPTS) $(DEFS) $(INCLUDES) $(OPT) $(NANO) $(WARN) -fdata-sections -ffunction-sections
CFLAGS  += -std=gnu11
CXXFLAGS = $(MCUOPTS) $(DEFS) $(INCLUDES) $(OPT) $(NANO) $(WARN) -fdata-sections -ffunction-sections
CXXFLAGS += -std=gnu++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics
ASFLAGS  = $(MCUOPTS) $(OPT) -Wall -fdata-sections -ffunction-sections

LDSCRIPT = STM32U5G9ZJTXQ_FLASH.ld
LIBS     = -lc -lm -lnosys $(NEMA_LDLIBS)
# nosys.specs alem de nano.specs: sem ele o link falha em _read, _write, _sbrk
# (hoje os stubs, _sbrk inclusive, estao em Core/Src/syscalls.c; da libnosys
# so entra o _exit)
# e companhia -- e o ld nao diz "falta stub de sistema", diz "dangerous
# relocation: unsupported relocation", que manda procurar no lugar errado.
LDFLAGS  = $(MCUOPTS) -specs=nano.specs -specs=nosys.specs -T$(LDSCRIPT) $(LIBS) \
           -Wl,-Map=$(BUILD)/$(TARGET).map,--cref -Wl,--gc-sections

# ---------------------------------------------------------------- objetos
OBJECTS  = $(addprefix $(BUILD)/,$(patsubst %.c,%.o,$(subst ../,up/,$(C_SOURCES))))
OBJECTS += $(addprefix $(BUILD)/,$(patsubst %.cpp,%.o,$(subst ../,up/,$(CXX_SOURCES))))
OBJECTS += $(addprefix $(BUILD)/,$(patsubst %.s,%.o,$(ASM_SOURCES)))

# O caminho do objeto espelha o do fonte -- inclusive para ../ , que vira up/.
# Sem isso, dois fontes de mesmo nome em pastas diferentes colidiriam no mesmo
# .o e um deles sumiria do binario em silencio (a mesma armadilha que o
# check-arm.sh guarda no lado do simulador).

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin size

$(BUILD)/up/%.o: ../%.c Makefile
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS) -MMD -MP -MF"$(@:%.o=%.d)" $< -o $@

$(BUILD)/up/%.o: ../%.cpp Makefile
	@mkdir -p $(dir $@)
	$(CXX) -c $(CXXFLAGS) -MMD -MP -MF"$(@:%.o=%.d)" $< -o $@

$(BUILD)/%.o: %.c Makefile
	@mkdir -p $(dir $@)
	$(CC) -c $(CFLAGS) $(proprio) -MMD -MP -MF"$(@:%.o=%.d)" $< -o $@

$(BUILD)/%.o: %.cpp Makefile
	@mkdir -p $(dir $@)
	$(CXX) -c $(CXXFLAGS) $(proprio) -MMD -MP -MF"$(@:%.o=%.d)" $< -o $@

$(BUILD)/%.o: %.s Makefile
	@mkdir -p $(dir $@)
	$(AS) -c $(ASFLAGS) $< -o $@

# Linka com g++: ha C++ no projeto, e o gcc nao traz o runtime dele.
#
# Por ARQUIVO DE RESPOSTA (@lista) e nao pela linha de comando: sao ~1.700
# objetos, e o Windows corta a linha em 32 KB. O sintoma e "Error 206", que nao
# menciona tamanho nenhum e parece falha do linker.
$(BUILD)/$(TARGET).elf: $(OBJECTS) $(LDSCRIPT)
	@mkdir -p $(dir $@)
	$(file >$(BUILD)/objects.rsp,$(OBJECTS))
	$(CXX) @$(BUILD)/objects.rsp $(LDFLAGS) -o $@

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(CP) -O ihex $< $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(CP) -O binary -S $< $@

size: $(BUILD)/$(TARGET).elf
	@echo
	@$(SZ) $<
	@echo "  flash: 4 MB   RAM: 3008 KB (SRAM1+2+3+5+6, contiguas)"

# Grava pelo STLINK-V3EC do proprio kit. Precisa do STM32CubeProgrammer.
# O CubeProgrammer vem DENTRO do CubeIDE; nao precisa instalar a parte. Se
# voce tiver o instalador avulso, aponte PROG para ele.
PROG ?= $(lastword $(sort $(wildcard $(addsuffix /com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.win32*/tools/bin/STM32_Programmer_CLI.exe,$(CUBE_PLUGINS)))))
flash: $(BUILD)/$(TARGET).elf
	"$(PROG)" -c port=SWD -w $< -v -rst

clean:
	rm -rf $(BUILD)

.PHONY: all clean size flash

-include $(call rwildcard,$(BUILD),*.d)
