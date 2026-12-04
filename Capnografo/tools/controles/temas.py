# Controles negativos da auditoria de temas, A-07 e A-11 (14/10/2026).
# Uso: python tools/controle-negativo.py tools/controles/temas.py
#
# SEM SABOTAGEM, de proposito:
#  - A-09 (lv_style_init uma vez so): ha uma chamada de themeInstallLvgl(), no
#    main_app(), e a bateria nao tem como chamar a segunda sem refazer o tema da
#    tela inteira; o defeito e latente.
#  - A-10 (tema ativo conferido em themeCol): so se alcanca com .bss corrompido.
#  - A-13: comentarios.
APP = 'HM_BL/Application/App/'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'a secundaria do tema volta a ser o vermelho de alarme',
     'arquivo': APP + 'gui/mdiTheme.c', 'espera': 'A-07:',
     'de': '                                              themeCol(T_ACCENT_2),',
     'para': '                                              themeCol(T_ALARM),'},
    {'id': 'S2', 'o_que': 'as opcoes em portugues mudam de ordem, e o THEME_LIST nao',
     'arquivo': APP + 'i18n.c', 'espera': 'A-11:',
     'de': '    [STR_GEN_THEME_OPTS] = {"Ardósia\\nClaro\\nAlto contraste",',
     'para': '    [STR_GEN_THEME_OPTS] = {"Claro\\nArdósia\\nAlto contraste",'},
    {'id': 'S3', 'o_que': 'o THEME_LIST muda de ordem, e as opcoes nao',
     'arquivo': APP + 'gui/mdiTheme.h', 'espera': 'A-11:',
     'de': '    X(ARDOSIA,   "ardosia")   \\\n    X(CLARO,     "claro")     \\',
     'para': '    X(CLARO,     "claro")     \\\n    X(ARDOSIA,   "ardosia")   \\'},
    {'id': 'S4', 'o_que': 'so o espanhol muda de ordem',
     'arquivo': APP + 'i18n.c', 'espera': 'A-11:',
     'de': '                            "Pizarra\\nClaro\\nAlto contraste"},',
     'para': '                            "Claro\\nPizarra\\nAlto contraste"},'},
]
