QT       += core gui serialport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# ---------------------------------------------------------------------------
# Caminhos de include
#
# Antes estes eram escritos como "$$PWD/ ../Core/..." — o espaco fazia o qmake
# entender duas entradas, uma delas relativa ao diretorio de build. Funcionava
# por acaso; agora cada caminho e absoluto via $$PWD.
# ---------------------------------------------------------------------------
INCLUDEPATH += $$PWD
INCLUDEPATH += $$PWD/Drivers
INCLUDEPATH += $$PWD/../HM_BL/Application/App
INCLUDEPATH += $$PWD/../HM_BL/Application/Commons
INCLUDEPATH += $$PWD/../HM_BL/Application/Fonts
INCLUDEPATH += $$PWD/../HM_BL/Application/Library
INCLUDEPATH += $$PWD/../HM_BL/Application/Library/lvgl

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += QT_SIM LV_LVGL_H_INCLUDE_SIMPLE MCU

# ---------------------------------------------------------------------------
# LVGL 9.2.2
#
# A lista literal de ~330 arquivos que existia aqui era da arvore plana do
# LVGL 8 (lvgl/core, lvgl/draw, lvgl/extra...). O LVGL 9 usa lvgl/src/**, e
# todo arquivo e protegido internamente por #if do lv_conf.h — compilar a
# arvore inteira e seguro e evita que a lista volte a ficar defasada.
# ---------------------------------------------------------------------------
LVGL_DIR = $$PWD/../HM_BL/Application/Library/lvgl

# --- Contorno do limite MAX_PATH (260) do Windows ---------------------------
# Os headers do LVGL se incluem por caminho relativo ("../../lv_conf_internal.h")
# e o GCC resolve isso concatenando, sem normalizar, a partir do caminho pelo
# qual abriu o arquivo. Como o qmake passa os fontes relativos ao diretorio de
# build, uma cadeia como
#   <build>/../../../Core/.../src/others/sysmon/../../others/observer/
#           ../../core/../misc/../layouts/flex/../../lv_conf_internal.h
# chega a 261 caracteres com o diretorio de build padrao do Qt Creator, e a
# abertura falha com "No such file or directory" — embora o arquivo exista.
#
# Quando a busca relativa falha, o GCC tenta o mesmo sufixo em cada -I. Estes
# INCLUDEPATH sao absolutos e curtos, um para cada profundidade em que o LVGL
# referencia o header (../ ate ../../../../), entao a segunda tentativa acha.
#
# Isto da folga, mas nao remove a causa: o projeto esta num caminho de 71
# caracteres antes de QtLvgl/ (OneDrive + "Área de Trabalho" + Capnografo
# duplicado). Move-lo para algo como C:\dev\HM_BL elimina o problema de vez.
INCLUDEPATH += $$LVGL_DIR/src
INCLUDEPATH += $$LVGL_DIR/src/core
INCLUDEPATH += $$LVGL_DIR/src/draw/nxp
INCLUDEPATH += $$LVGL_DIR/src/draw/nxp/pxp
INCLUDEPATH += $$LVGL_DIR/src/draw/sw/blend/arm2d

SOURCES += $$files($$LVGL_DIR/src/*.c, true)
# ThorVG e C++: sem esta linha os 47 .cpp dele ficam de fora e o link quebra
# assim que LV_USE_VECTOR_GRAPHIC entra.
SOURCES += $$files($$LVGL_DIR/src/*.cpp, true)
HEADERS += $$files($$LVGL_DIR/src/*.h, true)

# Motor de fonte TrueType e fontes geradas
SOURCES += $$files($$PWD/../HM_BL/Application/Fonts/*.c, true)
HEADERS += $$files($$PWD/../HM_BL/Application/Fonts/*.h, true)

# Telas (compartilhadas com o firmware)
# ⚠ O $$files() e expandido NA HORA DO QMAKE, nao na hora do make.
#
# Consequencia: quem ja tem pasta de build gerada ANTES de um arquivo novo
# aparecer aqui continua compilando a lista velha. O arquivo novo nao entra, e o
# link morre com dezenas de "undefined reference" apontando para os arquivos que
# o USAM -- nunca para o que faltou. Aconteceu em 09/09/2026 com o mdiTheme.c:
# 61 erros, nenhum deles no arquivo ausente.
#
# QUEM ACRESCENTAR ARQUIVO EM App/gui/ TEM DE TOCAR ESTE .pro.
# Basta mudar qualquer coisa (um comentario serve): o Qt Creator compara o
# carimbo de tempo do .pro com o do Makefile e re-roda o qmake sozinho. Sem
# isso, so manualmente em Build > Run qmake.
#
# Tentei fazer o Makefile depender do DIRETORIO com
# QMAKE_INTERNAL_INCLUDED_FILES; nao funciona -- o qmake nao poe o caminho na
# regra de regeneracao. Medido, nao suposto.
SOURCES += $$files($$PWD/../HM_BL/Application/App/gui/*.c, true)

SOURCES += \
    ../HM_BL/Application/App/app.cpp \
    ../HM_BL/Application/App/appDefaults.c \
    ../HM_BL/Application/App/alarms.c \
    ../HM_BL/Application/App/calibration.c \
    ../HM_BL/Application/App/predicted.c \
    ../HM_BL/Application/App/examResults.c \
    ../HM_BL/Application/App/substrates.c \
    ../HM_BL/Application/App/patientArchive.c \
    ../HM_BL/Application/App/audio.c \
    ../HM_BL/Application/App/sensors.c \
    ../HM_BL/Application/App/mag.c \
    ../HM_BL/Application/App/magRx.c \
    ../HM_BL/Application/App/magProto.c \
    ../HM_BL/Application/App/magSensor.c \
    ../HM_BL/Application/App/i18n.c \
    ../HM_BL/Application/App/examStore.c \
    ../HM_BL/Application/App/examFlow.c \
    ../HM_BL/Application/App/examDaily.c \
    ../HM_BL/Application/App/civilTime.c \
    ../HM_BL/Application/App/crc32.c \
    ../HM_BL/Application/App/settingsStore.c \
    ../HM_BL/Application/App/calStore.c \
    ../HM_BL/Application/App/alarmStore.c \
    ../HM_BL/Application/Commons/perf_measure.c

# Os dados de sensor que o simulador reproduz em loop: um exame real, 106
# amostras de 10 s. Recurso do Qt, e nao arquivo ao lado do .exe -- ver o
# comentario em dados.qrc e em sim_stubs.cpp.
RESOURCES += dados.qrc

# powerManager.cpp fica de fora de proposito: fala com os CIs BQ24295/BQ27441
# por I2C. sim_stubs.cpp fornece initPowerManager() e BatteryStats() no lugar.
#
# examStore_sim.cpp e o backend de armazenamento do simulador, gravando no
# disco do PC. No equipamento entra um sobre FatFS e examStore.c nao muda.
SOURCES += \
    sim_stubs.cpp \
    examStore_sim.cpp \
    settingsStore_sim.cpp \
    calStore_sim.cpp \
    alarmStore_sim.cpp \
    Drivers/DRV_BASE/drv_base.cpp \
    Drivers/DRV_PIT/drv_pit.cpp \
    Drivers/DRV_UART/drv_uart.cpp \
    lvglsimulator.cpp \
    main.cpp \
    mainwindow.cpp \
    exames_usb.cpp \
    usb_win.cpp

HEADERS += \
    ../HM_BL/Application/App/app.h \
    ../HM_BL/Application/App/civilTime.h \
    ../HM_BL/Application/App/crc32.h \
    ../HM_BL/Application/App/settingsStore.h \
    ../HM_BL/Application/App/calStore.h \
    ../HM_BL/Application/App/alarmStore.h \
    ../HM_BL/Application/App/substrates.h \
    ../HM_BL/Application/App/gui/nitroPanel.h \
    ../HM_BL/Application/App/gui/general.h \
    ../HM_BL/Application/App/gui/calHome.h \
    ../HM_BL/Application/App/gui/calCharts.h \
    ../HM_BL/Application/App/gui/calService.h \
    ../HM_BL/Application/App/gui/calAlarms.h \
    ../HM_BL/Application/App/gui/screenTemplate.h \
    ../HM_BL/Application/App/gui/splash.h \
    ../HM_BL/Application/Commons/commons.hpp \
    ../HM_BL/Application/Commons/perf_measure.h \
    ../HM_BL/Application/Commons/types.hpp \
    ../HM_BL/Application/Library/lv_conf.h \
    Drivers/DRV_BASE/drv_base.hpp \
    Drivers/DRV_PIT/drv_pit.hpp \
    Drivers/DRV_UART/drv_uart.hpp \
    Drivers/Rtc/Rtc.hpp \
    Drivers/drivers.hpp \
    lvglsimulator.h \
    main.h \
    mainwindow.h \
    exames_usb.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
