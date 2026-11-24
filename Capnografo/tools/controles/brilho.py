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
    # Revisao de 24/11/2026, D-05: a pergunta antes de apagar os limites.
    {'id': 'L5', 'o_que': 'o botao do rodape restaura direto, sem perguntar (RS-IHM-11)',
     'arquivo': SVC, 'espera': 'RS-IHM-11: restaurar a fabrica pergunta antes',
     'de': '           SCR_H - 68, 364, COL_ALARM, COL_ALARM, askResetEvent), 0);\n',
     'para': '           SCR_H - 68, 364, COL_ALARM, COL_ALARM, confirmResetEvent), 0);\n'},
    {'id': 'L7', 'o_que': 'o primeiro toque muda um limite de alarme e ainda assim pergunta',
     'arquivo': SVC, 'espera': 'RS-IHM-11: restaurar a fabrica pergunta antes',
     'de': '     * destrutiva da tela. */\n    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);\n',
     'para': '     * destrutiva da tela. */\n    hmbl.settings.Alarms[0].maxEnable = !hmbl.settings.Alarms[0].maxEnable;\n    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);\n'},
    {'id': 'L6', 'o_que': 'o cancelar da pergunta restaura em vez de fechar',
     'arquivo': SVC, 'espera': 'RS-IHM-11: cancelar fecha a pergunta',
     'de': '    lb_btCancel = lv_obj_get_child(button(wd_confirm, "", 0, 84, 180, COL_BORDER, COL_TEXT, confirmCloseEvent), 0);\n',
     'para': '    lb_btCancel = lv_obj_get_child(button(wd_confirm, "", 0, 84, 180, COL_BORDER, COL_TEXT, confirmResetEvent), 0);\n'},
]
