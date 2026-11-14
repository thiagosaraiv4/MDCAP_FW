# Controles negativos do brilho aplicado ao painel (13/11/2026).
# Uso: python tools/controle-negativo.py tools/controles/brilho.py
#
# O QUE NAO TEM CONTROLE AQUI: o caminho do hardware. O simulador nao tem painel;
# no kit (BSP_LCD_SetBrightness) o Thiago conferiu olhando, e na placa do produto
# (TIM15->CCR1) nao ha como conferir ate ela existir.
SET = 'HM_BL/Application/App/gui/calSettings.c'
SPL = 'HM_BL/Application/App/gui/splash.c'
APP = 'HM_BL/Application/App/app.cpp'
SVC = 'HM_BL/Application/App/gui/calService.c'

SABOTAGENS = [
    {'id': 'L1', 'o_que': 'o slider volta a so guardar o numero',
     'arquivo': SET, 'espera': 'brilho: mexer no slider',
     'de': '    backlightApply((uint8_t)v);\n',
     'para': '\n'},
    {'id': 'L2', 'o_que': 'o arranque nao aplica o brilho gravado',
     'arquivo': SPL, 'espera': 'brilho: o arranque',
     'de': '    backlightApply(hmbl.settings.general.backLigth);\n',
     'para': '\n'},
    {'id': 'L3', 'o_que': 'sem piso: brilho 0 apagaria o painel',
     'arquivo': APP, 'espera': 'brilho: abaixo do minimo',
     'de': '    if(pct < BACKLIGHT_MIN) pct = BACKLIGHT_MIN;\n',
     'para': '\n'},
    {'id': 'L4', 'o_que': 'restaurar a fabrica so aplica o brilho no proximo arranque',
     'arquivo': SVC, 'espera': 'brilho: restaurar a fabrica',
     'de': '    resetSettings();\n    /* O brilho de fabrica vai ao painel na hora, e nao so no proximo arranque. */\n    backlightApply(hmbl.settings.general.backLigth);\n',
     'para': '    resetSettings();\n'},
]
