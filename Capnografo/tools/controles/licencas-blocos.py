# Controles negativos do texto das licencas em blocos (13/11/2026).
# Uso: python tools/controle-negativo.py tools/controles/licencas-blocos.py
#
# Desde 14/11/2026 o vao de uma linha entre os blocos tem caso e controle (B6): a
# revisao independente de 13/11 mostrou que as capturas 21 e 33 nao mostram
# nenhuma juncao de blocos (a caixa tem umas 16 linhas, e os blocos, de 22 a 35).
LIC = 'HM_BL/Application/App/gui/calLicenses.c'

SABOTAGENS = [
    {'id': 'B1', 'o_que': 'o texto volta a ser um rotulo so (o bloco nunca fecha)',
     'arquivo': LIC, 'espera': 'licencas: o texto e dividido em blocos',
     'de': '#define LIC_LINHAS 30',
     'para': '#define LIC_LINHAS 100000'},
    {'id': 'B2', 'o_que': 'o corte do bloco perde o primeiro caractere do bloco seguinte',
     'arquivo': LIC, 'espera': 'RS-IHM-10: os blocos das licencas, juntados',
     'de': '            p += 2;\n            ini = p;',
     'para': '            p += 3;\n            ini = p;'},
    # 14/11/2026: o caso da TELA (revisao independente de 13/11). As tres passavam
    # verdes no caso que junta o texto, porque o texto continua inteiro no modelo.
    {'id': 'B3', 'o_que': 'um bloco do meio fica escondido',
     'arquivo': LIC, 'espera': 'RS-IHM-10: na tela, cada bloco',
     'de': '            lv_label_set_text_static(lb, ini);\n            p += 2;',
     'para': '            lv_label_set_text_static(lb, ini);\n            { static int n = 0; if(++n == 2) lv_obj_add_flag(lb, LV_OBJ_FLAG_HIDDEN); }\n            p += 2;'},
    {'id': 'B4', 'o_que': 'os blocos do meio ficam com 40 px de altura (texto cortado)',
     'arquivo': LIC, 'espera': 'RS-IHM-10: na tela, cada bloco',
     'de': '            lv_label_set_text_static(lb, ini);\n            p += 2;',
     'para': '            lv_label_set_text_static(lb, ini);\n            lv_obj_set_height(lb, 40);\n            p += 2;'},
    {'id': 'B5', 'o_que': 'a coluna dos blocos fica de baixo para cima',
     'arquivo': LIC, 'espera': 'RS-IHM-10: na tela, cada bloco',
     'de': '    lv_obj_set_flex_flow(wd_body, LV_FLEX_FLOW_COLUMN);',
     'para': '    lv_obj_set_flex_flow(wd_body, LV_FLEX_FLOW_COLUMN_REVERSE);'},
    {'id': 'B6', 'o_que': 'os blocos ficam colados, sem a linha em branco entre eles',
     'arquivo': LIC, 'espera': 'RS-IHM-10: na tela, cada bloco',
     'de': '    lv_obj_set_style_pad_row(wd_body, lv_font_get_line_height(&lv_font_tt_16), 0);',
     'para': '    lv_obj_set_style_pad_row(wd_body, 0, 0);'},
]
