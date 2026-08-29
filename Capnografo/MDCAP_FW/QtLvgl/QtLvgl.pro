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
INCLUDEPATH += $$PWD/Devices
INCLUDEPATH += $$PWD/../Core/Application/App
INCLUDEPATH += $$PWD/../Core/Application/Commons
INCLUDEPATH += $$PWD/../Core/Application/Fonts
INCLUDEPATH += $$PWD/../Core/Application/Library
INCLUDEPATH += $$PWD/../Core/Application/Library/lvgl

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
LVGL_DIR = $$PWD/../Core/Application/Library/lvgl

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
# duplicado). Move-lo para algo como C:\dev\MDCAP_FW elimina o problema de vez.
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
SOURCES += $$files($$PWD/../Core/Application/Fonts/*.c, true)
HEADERS += $$files($$PWD/../Core/Application/Fonts/*.h, true)

# Telas (compartilhadas com o firmware)
SOURCES += $$files($$PWD/../Core/Application/App/gui/*.c, true)

SOURCES += \
    ../Core/Application/App/app.cpp \
    ../Core/Application/App/appDefaults.c \
    ../Core/Application/App/alarms.c \
    ../Core/Application/App/calibration.c \
    ../Core/Application/App/predicted.c \
    ../Core/Application/App/examResults.c \
    ../Core/Application/App/patientArchive.c \
    ../Core/Application/App/audio.c \
    ../Core/Application/App/sensors.c \
    ../Core/Application/App/mag.c \
    ../Core/Application/App/i18n.c \
    ../Core/Application/App/examStore.c \
    ../Core/Application/App/examFlow.c \
    ../Core/Application/App/civilTime.c \
    ../Core/Application/App/crc32.c \
    ../Core/Application/App/settingsStore.c \
    ../Core/Application/App/calStore.c \
    ../Core/Application/App/alarmStore.c \
    ../Core/Application/Commons/perf_measure.c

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
    Devices/EtCO2/SensorEtCO2.cpp \
    Devices/Spo2/SensorSpo2.cpp \
    lvglsimulator.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    ../Core/Application/App/app.h \
    ../Core/Application/App/civilTime.h \
    ../Core/Application/App/crc32.h \
    ../Core/Application/App/settingsStore.h \
    ../Core/Application/App/calStore.h \
    ../Core/Application/App/alarmStore.h \
    ../Core/Application/App/gui/general.h \
    ../Core/Application/App/gui/calHome.h \
    ../Core/Application/App/gui/calCharts.h \
    ../Core/Application/App/gui/calService.h \
    ../Core/Application/App/gui/calAlarms.h \
    ../Core/Application/App/gui/screenTemplate.h \
    ../Core/Application/App/gui/splash.h \
    ../Core/Application/Commons/commons.hpp \
    ../Core/Application/Commons/perf_measure.h \
    ../Core/Application/Commons/types.hpp \
    ../Core/Application/Library/lv_conf.h \
    Drivers/DRV_BASE/drv_base.hpp \
    Drivers/DRV_PIT/drv_pit.hpp \
    Drivers/DRV_UART/drv_uart.hpp \
    Drivers/Rtc/Rtc.hpp \
    Drivers/drivers.hpp \
    Devices/Devices.hpp \
    Devices/EtCO2/SensorEtCO2.hpp \
    Devices/Spo2/SensorSpo2.hpp \
    lvglsimulator.h \
    main.h \
    mainwindow.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
