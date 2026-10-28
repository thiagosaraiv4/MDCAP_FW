# Controles negativos de P-12, a parte da monitoracao (14/10/2026): sem RQ, os
# arcos de substrato e o cartao do RQ mostram "--" em cor neutra.
# Uso: python tools/controle-negativo.py tools/controles/substratos.py
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
# Desde a D-20 (27/10/2026) a conta mora em substrates.c, e a pintura dos
# tres arcos em setSubstrato(): S1, S3 e S5 sao as mesmas sabotagens, no
# lugar novo.
SUB = 'HM_BL/Application/App/substrates.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'os arcos voltam a dizer GORD 100 % sem RQ, como era',
     'arquivo': SUB, 'espera': 'P-12:',
     'de': '        if(!(rq > 0.0f)) return s;\n',
     'para': ''},
    {'id': 'S2', 'o_que': 'o cartao do RQ volta a mostrar 0,00 sem RQ',
     'arquivo': CAL, 'espera': 'P-12:',
     'de': '        if(!(rq > 0.0f)) {\n            lv_label_set_text(cell[CELL_RQ].lb_value, "--");',
     'para': '        if(0) {\n            lv_label_set_text(cell[CELL_RQ].lb_value, "--");'},
    {'id': 'S3', 'o_que': 'com o RQ de volta, os rotulos dos arcos ficam na cor neutra',
     'arquivo': CAL, 'espera': 'P-12:',
     'de': '    lv_obj_set_style_text_color(v->lb_value, ok ? COL_TEXT : COL_TEXT_SEC, 0);',
     'para': '    lv_obj_set_style_text_color(v->lb_value, COL_TEXT_SEC, 0);'},
    {'id': 'S4', 'o_que': 'o "--" do RQ sai em ambar',
     'arquivo': CAL, 'espera': 'P-12:',
     'de': '            c = COL_TEXT_SEC;',
     'para': '            c = COL_WARN;'},
    {'id': 'S5', 'o_que': 'o rotulo diz "--" mas o arco continua cheio',
     'arquivo': CAL, 'espera': 'P-12:',
     'de': '    lv_arc_set_value(v->arc, ok ? pct : 0);',
     'para': '    if(ok) lv_arc_set_value(v->arc, pct);'},
    {'id': 'S6', 'o_que': 'RQ fora de 0,70-1,00 deixa de ficar em ambar',
     'arquivo': CAL, 'espera': 'P-12:',
     # A cor passou a julgar o RQ arredondado em 17/10/2026 (R16-21); a sabotagem
     # e a mesma.
     'de': '        lv_color_t c = (rq100 >= 70u && rq100 <= 100u) ? COL_TEXT : COL_WARN;',
     'para': '        lv_color_t c = COL_TEXT; (void)rq100;'},
]
