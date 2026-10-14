# Controles negativos de RS-IHM-06 nas telas modais (14/10/2026): as teclas dos
# dois teclados, o painel da nota e o campo do cadastro com o teclado aberto.
# Uso: python tools/controle-negativo.py tools/controles/teclados.py
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
TF = 'HM_BL/Application/App/gui/testFlow.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'o teclado da nota encolhe e as teclas ficam abaixo de 44 px',
     'arquivo': CAL, 'espera': 'RS-IHM-06:',
     'de': '#define NOTE_KB_H        232',
     'para': '#define NOTE_KB_H        150'},
    {'id': 'S2', 'o_que': 'o teclado do cadastro encolhe e as teclas ficam abaixo de 44 px',
     'arquivo': TF, 'espera': 'RS-IHM-06:',
     'de': '    lv_obj_set_size(kb, 800, 232);',
     'para': '    lv_obj_set_size(kb, 800, 150);'},
    {'id': 'S3', 'o_que': 'o teclado do cadastro abre com a borda de baixo fora da tela',
     'arquivo': TF, 'espera': 'RS-IHM-06:',
     'de': '    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);',
     'para': '    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 40);'},
    {'id': 'S4', 'o_que': 'o botao Anotar do painel da nota fica com 40 px de altura',
     'arquivo': CAL, 'espera': 'RS-IHM-06:',
     'de': '    lv_obj_set_size(bt, 266, 48);',
     'para': '    lv_obj_set_size(bt, 266, 40);'},
    {'id': 'S5', 'o_que': 'a tela do cadastro nao sobe, e o campo fica debaixo do teclado',
     'arquivo': TF, 'espera': 'RS-IHM-06:',
     'de': '        lv_obj_scroll_to_y(wd_patientSetupPage, falta > 0 ? falta : 0, LV_ANIM_ON);',
     'para': '        lv_obj_scroll_to_y(wd_patientSetupPage, 0, LV_ANIM_ON);'},
]
