# Controles negativos de "ajustes gerais gravam ao escolher" (25/11/2026).
# Uso: python tools/controle-negativo.py tools/controles/grava-ao-escolher.py
#
# SEM CASO: o formato de DATA. Ele esta na mesma condicao dos outros tres, mas
# a tela nao tem acessor para o seletor dele; tirar so ele da condicao passaria
# verde.
APP = 'HM_BL/Application/App/'
COND = '    if(obj == cb_idiom || obj == cb_dateFormat || obj == cb_HourFormat || obj == cb_theme)'

SABOTAGENS = [
    {'id': 'G1', 'o_que': 'nenhum seletor grava ao escolher (o comportamento antigo)',
     'arquivo': APP + 'gui/general.c', 'espera': 'ajustes gerais:',
     'de': COND, 'para': '    if(0)'},
    {'id': 'G2', 'o_que': 'o tema deixa de gravar ao escolher',
     'arquivo': APP + 'gui/general.c', 'espera': 'ajustes gerais:',
     'de': COND,
     'para': '    if(obj == cb_idiom || obj == cb_dateFormat || obj == cb_HourFormat)'},
    {'id': 'G3', 'o_que': 'o idioma deixa de gravar ao escolher',
     'arquivo': APP + 'gui/general.c', 'espera': 'ajustes gerais:',
     'de': COND,
     'para': '    if(obj == cb_dateFormat || obj == cb_HourFormat || obj == cb_theme)'},
    {'id': 'G4', 'o_que': 'o formato de hora deixa de gravar ao escolher',
     'arquivo': APP + 'gui/general.c', 'espera': 'ajustes gerais:',
     'de': COND,
     'para': '    if(obj == cb_idiom || obj == cb_dateFormat || obj == cb_theme)'},
    {'id': 'G5', 'o_que': 'o tema escolhido passa a valer na hora (tela com dois temas)',
     'arquivo': APP + 'gui/general.c', 'espera': 'ajustes gerais:',
     'de': '        themeSetPending((themeId_t)lv_dropdown_get_selected(cb_theme));',
     'para': '        themeSet((themeId_t)lv_dropdown_get_selected(cb_theme));'},
]
