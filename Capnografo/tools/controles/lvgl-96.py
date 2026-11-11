# Controle negativo do caso de versao do LVGL (11/11/2026, troca para a 9.6).
# Uso: python tools/controle-negativo.py tools/controles/lvgl-96.py
TA = 'HM_BL/Application/Library/lvgl/src/widgets/textarea/lv_textarea.c'

SABOTAGENS = [
    {'id': 'V1', 'o_que': 'o cursor do campo para de piscar e fica sempre aceso',
     'arquivo': TA, 'espera': 'LVGL: com foco, o cursor',
     'de': '        ta->cursor.show = show ? 1U : 0U;',
     'para': '        ta->cursor.show = 1U;'},
]
