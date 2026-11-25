# Controles negativos da bancada 9 (24/11/2026): os botoes do painel
# Manutencao no Servico, a pergunta do Restaurar e o idioma depois de
# restaurar.
# Uso: python tools/controle-negativo.py tools/controles/servico-bancada9.py
SVC = 'HM_BL/Application/App/gui/calService.c'
I18N = 'HM_BL/Application/App/i18n.c'

SABOTAGENS = [
    {'id': 'V1', 'o_que': 'o painel Manutencao volta a 108 px e corta os botoes',
     'arquivo': SVC, 'espera': 'todo comando tem alvo de',
     'de': '    lv_obj_t * pMaint = panel(COL_L, 232, 126, &lb_pMaint);\n',
     'para': '    lv_obj_t * pMaint = panel(COL_L, 232, 108, &lb_pMaint);\n'},
    # V2 era "o Restaurar volta a y 84" e passou verde: o texto de tres linhas
    # termina antes de 84. A folga de 104 nao e o que o caso guarda; o que ele
    # guarda e texto que cresce, para baixo (V2) ou para o lado (V5).
    {'id': 'V2', 'o_que': 'o texto em portugues ganha tres linhas e desce sobre os botoes',
     'arquivo': I18N, 'espera': 'RS-IHM-11: a pergunta do restaurar cabe',
     'de': '"gravados não são apagados.",\n',
     'para': '"gravados não são apagados.\\nlinha a mais\\nlinha a mais\\nlinha a mais",\n'},
    {'id': 'V5', 'o_que': 'uma linha do texto em espanhol larga demais para a caixa',
     'arquivo': I18N, 'espera': 'RS-IHM-11: a pergunta do restaurar cabe',
     'de': '"y los exámenes no se borran."},\n',
     'para': '"y los exámenes no se borran, y esta frase sigue y sigue mucho mas alla del borde."},\n'},
    {'id': 'V3', 'o_que': 'a pergunta volta a falar so dos limiares',
     'arquivo': I18N, 'espera': 'RS-IHM-11: a pergunta do restaurar diz',
     'de': '"Limiares de alarme, brilho, volume, idioma e demais\\n"\n',
     'para': '"Limiares de alarme e demais\\n"\n'},
    {'id': 'V4', 'o_que': 'restaurar nao retraduz as telas',
     'arquivo': SVC, 'espera': 'RS-IHM-11: restaurar em espanhol',
     'de': '    if(hmbl.settings.general.idiom != idiomaAntes) i18nRetranslateAll();\n',
     'para': '    (void)idiomaAntes;\n'},
]
