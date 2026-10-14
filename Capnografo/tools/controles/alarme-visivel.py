# Controles negativos do RS-ALM-07 (a faixa de alarme aparece em todas as telas).
# Uso: python tools/controle-negativo.py tools/controles/alarme-visivel.py
APP = 'HM_BL/Application/App/app.cpp'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'com alarme ativo a faixa continua escondida',
     'arquivo': APP, 'espera': 'RS-ALM-07:',
     'de': '    lv_obj_remove_flag(lb_alarm, LV_OBJ_FLAG_HIDDEN);\n',
     'para': ''},
    {'id': 'S2', 'o_que': 'a faixa aparece sem a mensagem do alarme',
     'arquivo': APP, 'espera': 'RS-ALM-07:',
     'de': '    lv_label_set_text(lb_alarm, am ? am : "");',
     'para': '    lv_label_set_text(lb_alarm, "");'},
    {'id': 'S3', 'o_que': 'o veu da pergunta de abortar cobre tambem a barra de status',
     'arquivo': CAL, 'espera': 'RS-ALM-07:',
     'de': '    wd_abortScrim = lv_obj_create(wd_calorimeterPage);',
     'para': '    wd_abortScrim = lv_obj_create(lv_screen_active());'},
]
