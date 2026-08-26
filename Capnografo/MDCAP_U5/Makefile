# Build do firmware para o STM32U5G9J-DK2.
#
# Makefile e nao projeto do CubeIDE de proposito: o Makefile e legivel, entra
# no controle de versao como texto e roda em qualquer maquina com o
# arm-none-eabi. O CubeIDE importa este diretorio depois, se alguem preferir.
#
#   make            compila e linka -> build/MDCAP_U5.elf, .bin, .hex
#   make size       quanto ocupou de flash e de RAM
#   make flash      grava pelo STLINK-V3EC embarcado
#   make clean
#
# A camada de aplicacao NAO e copiada: vem de ../Core/Application, a mesma que
# o simulador compila. Duas copias divergiriam na primeira correcao.

TARGET  = MDCAP_U5
BUILD   = build

# Caminho do arm-none-eabi. Muda a cada versao do CubeIDE -- ajuste aqui, ou
# passe na linha de comando: make GCC_PATH=/outro/lugar/bin
# Caminho em forma C:/... e nao /c/... : o make da ST usa um sh.exe proprio
# que nao entende caminho estilo MSYS, e o sintoma e "Error 127" -- que
# parece erro de compilacao e e "nao achei o compilador".
GCC_PATH ?= C:/ST/STM32CubeIDE_2.2.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740/tools/bin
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

# A aplicacao vive no outro diretorio, e nao aqui: e a MESMA arvore que o
# simulador Qt compila. Duas copias divergiriam na primeira correcao.
APP = ../MDCAP_FW/Core/Application

# ---------------------------------------------------------------- fontes
C_SOURCES  = $(wildcard Core/Src/*.c)
C_SOURCES += $(filter-out %_template.c, $(wildcard Drivers/STM32U5xx_HAL_Driver/Src/*.c))
C_SOURCES += $(wildcard Drivers/BSP/STM32U5G9J-DK2/*.c)
C_SOURCES += $(wildcard Drivers/BSP/Components/*/*.c)

# Aplicacao: a mesma arvore do simulador.
C_SOURCES += $(shell find $(APP)/App -name '*.c')
C_SOURCES += $(wildcard $(APP)/Fonts/*.c)
C_SOURCES += $(wildcard $(APP)/Commons/*.c)
# FT5xx6 FICA DE FORA: e o controlador de toque da placa do produto. No kit o
# toque e um GT911, e quem fala com ele e o BSP da ST (stm32u5g9j_discovery_ts).
# Compilar os dois daria dois donos para o mesmo lv_indev.
C_SOURCES += $(shell find $(APP)/Devices -name '*.c' -not -path '*FT5xx6*')
# src/drivers do LVGL fica de fora: sao drivers de plataforma alheia (NuttX,
# SDL, X11, Wayland...) que nem compilam fora do sistema deles. Quem entrega o
# quadro aqui e o flush_cb de Core/Src/main.c, pelo BSP.
C_SOURCES += $(shell find $(APP)/Library/lvgl/src -name '*.c' -not -path '*/src/drivers/*')

CXX_SOURCES  = $(shell find $(APP)/App -name '*.cpp')
CXX_SOURCES += $(shell find $(APP)/Library/String -name '*.cpp' 2>/dev/null)
CXX_SOURCES += $(shell find $(APP)/Devices -name '*.cpp')
CXX_SOURCES += $(shell find $(APP)/Drivers -name '*.cpp')

ASM_SOURCES = Core/Startup/startup_stm32u5g9xx.s

# ---------------------------------------------------------------- opcoes
CPU     = -mcpu=cortex-m33
FPU     = -mfpu=fpv5-sp-d16
FLOAT   = -mfloat-abi=hard
MCUOPTS = $(CPU) -mthumb $(FPU) $(FLOAT)

# MCU=stm32u5xx nao e enfeite: commons.hpp monta o include da HAL com
# HAL_PATH(TARGET(MCU)). Sem valor, -DMCU vira 1 e ele procura "1_hal.h".
DEFS = -DUSE_HAL_DRIVER -DSTM32U5G9xx -DMCU=stm32u5xx -DLV_LVGL_H_INCLUDE_SIMPLE

INCLUDES  = -ICore/Inc
INCLUDES += -IDrivers/STM32U5xx_HAL_Driver/Inc
INCLUDES += -IDrivers/CMSIS/Device/ST/STM32U5xx/Include
INCLUDES += -IDrivers/CMSIS/Include
INCLUDES += -IDrivers/BSP/STM32U5G9J-DK2
INCLUDES += -IDrivers/BSP/Components
INCLUDES += -I$(APP)/App -I$(APP)/Commons -I$(APP)/Fonts
INCLUDES += -I$(APP)/Library -I$(APP)/Library/lvgl
INCLUDES += -I$(APP)/Devices -I$(APP)/Drivers

# --- NeoChrom VG (NemaGFX) --------------------------------------------------
#
# Desligado hoje porque a BIBLIOTECA nao esta no repositorio -- so a cola vem no
# LVGL. Ela e da ST/Think Silicon; conferido em 21/08/2026 que NAO esta no GitHub
# da ST nem no X-CUBE-DISPLAY 3.0.0, entao vem do pacote completo do STM32CubeU5
# (baixado pelo STM32CubeMX).
#
# ATENCAO AO CAMINHO DOS HEADERS. O LVGL os inclui por caminho RELATIVO --
# "../../../libs/nema_gfx/include/cortex_m33/nema_core.h" --, entao acrescentar
# -I NAO resolve: os headers TEM de ser copiados para dentro da arvore, em
#
#     Core/Application/Library/lvgl/libs/nema_gfx/include/cortex_m33/
#
# Medido: com LV_USE_NEMA_GFX em 1 e sem a biblioteca, falham exatamente 8
# arquivos, todos por esse include, e NENHUM por codigo nosso. O lado de ca esta
# completo.
#
# NEMA_DIR serve so para a BIBLIOTECA compilada (-L e -l):
#
#     make NEMA_DIR=/caminho/da/NemaGFX
#
# e trocar LV_USE_NEMA_GFX para 1 no lv_conf.h.
NEMA_DIR ?=
ifneq ($(NEMA_DIR),)
  LIBS += -L$(NEMA_DIR)/lib -lnemagfx
endif

OPT = -Os -g3

CFLAGS   = $(MCUOPTS) $(DEFS) $(INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections
CFLAGS  += -std=gnu11
CXXFLAGS = $(MCUOPTS) $(DEFS) $(INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections
CXXFLAGS += -std=gnu++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics
ASFLAGS  = $(MCUOPTS) $(OPT) -Wall -fdata-sections -ffunction-sections

LDSCRIPT = STM32U5G9ZJTXQ_FLASH.ld
LIBS     = -lc -lm -lnosys
# nosys.specs alem de nano.specs: sem ele o link falha em _read, _write, _sbrk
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
	$(CC) -c $(CFLAGS) -MMD -MP -MF"$(@:%.o=%.d)" $< -o $@

$(BUILD)/%.o: %.cpp Makefile
	@mkdir -p $(dir $@)
	$(CXX) -c $(CXXFLAGS) -MMD -MP -MF"$(@:%.o=%.d)" $< -o $@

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
PROG ?= C:/ST/STM32CubeIDE_2.2.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.win32_2.2.500.202603051304/tools/bin/STM32_Programmer_CLI.exe
flash: $(BUILD)/$(TARGET).elf
	"$(PROG)" -c port=SWD -w $< -v -rst

clean:
	rm -rf $(BUILD)

.PHONY: all clean size flash

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)
