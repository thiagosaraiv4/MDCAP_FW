# Controles negativos do R-8 (abortar pede confirmacao, decisao D-5) e do P-24
# (cadastro e calibracao nao se alcancam gravando).
# Uso: python tools/controle-negativo.py tools/controles/r8.py
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
FLOW = 'HM_BL/Application/App/examFlow.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'o primeiro toque ja descarta, como era ate 07/10',
     'arquivo': CAL, 'espera': 'R-8:',
     'de': '    if(examFlowState() == EXAM_RECORDING) {\n        abortDlgOpen();\n        return;\n    }\n',
     'para': '    if(examFlowState() == EXAM_RECORDING) examFlowAbort();\n'},
    {'id': 'S2', 'o_que': '"Manter Exame" descarta',
     'arquivo': CAL, 'espera': 'R-8:',
     'de': '    lv_obj_add_event_cb(bt_abortKeep, abortKeepEvent, LV_EVENT_CLICKED, NULL);',
     'para': '    lv_obj_add_event_cb(bt_abortKeep, abortDiscardEvent, LV_EVENT_CLICKED, NULL);\n    (void)abortKeepEvent;'},
    {'id': 'S3', 'o_que': '"Descartar Exame" so fecha a pergunta',
     'arquivo': CAL, 'espera': 'R-8:',
     'de': '    if(examFlowState() != EXAM_RECORDING) return;\n    examFlowAbort();',
     'para': '    if(examFlowState() == EXAM_RECORDING) return;\n    examFlowAbort();'},
    {'id': 'S4', 'o_que': '"Descartar" com o exame ja salvo sai da tela como se descartasse',
     'arquivo': CAL, 'espera': 'R-8:',
     'de': '    if(examFlowState() != EXAM_RECORDING) return;\n    examFlowAbort();',
     'para': '    examFlowAbort();'},
    {'id': 'S5', 'o_que': 'o veu nao engole o toque: o painel parece modal e nao e',
     'arquivo': CAL, 'espera': 'R-8:',
     'de': '    lv_obj_add_flag(wd_abortScrim, LV_OBJ_FLAG_CLICKABLE);',
     'para': '    lv_obj_remove_flag(wd_abortScrim, LV_OBJ_FLAG_CLICKABLE);'},
    {'id': 'S6', 'o_que': 'a pergunta nao fecha quando o exame acaba',
     'arquivo': CAL, 'espera': 'R-8:',
     'de': '           !lv_obj_has_flag(wd_abort, LV_OBJ_FLAG_HIDDEN)) abortDlgClose();',
     'para': '           !lv_obj_has_flag(wd_abort, LV_OBJ_FLAG_HIDDEN)) { }'},
    {'id': 'S7', 'o_que': 'sair da tela e voltar reencontra a pergunta aberta',
     'arquivo': CAL, 'espera': 'R-8:',
     'de': '    if(wd_abort) abortDlgClose();\n    /* E o painel do nitrogenio',
     'para': '    /* E o painel do nitrogenio'},
    {'id': 'S8', 'o_que': 'fora da gravacao o botao tambem pergunta, em vez de sair',
     'arquivo': CAL, 'espera': 'R-8:',
     'de': '    if(examFlowState() == EXAM_RECORDING) {\n        abortDlgOpen();\n        return;\n    }\n',
     'para': '    {\n        abortDlgOpen();\n        return;\n    }\n'},
    {'id': 'S9', 'o_que': 'P-24: o cadastro se alcanca gravando',
     'arquivo': FLOW, 'espera': 'P-24:',
     # PEN-169 (03/12/2026): a guarda virou a tabela trocaEstadoDe[]; ancora refeita.
     'de': '    if(!entradaTrocaEstado(ENTRA_CADASTRO)) return;\n    state = EXAM_SETUP;',
     'para': '    state = EXAM_SETUP;'},
    {'id': 'S10', 'o_que': 'P-24: a calibracao se alcanca gravando',
     'arquivo': FLOW, 'espera': 'P-24:',
     # PEN-169 (03/12/2026): a guarda virou a tabela trocaEstadoDe[]; ancora refeita.
     'de': '    if(!entradaTrocaEstado(ENTRA_CALIBRACAO)) return;   /* P-24 e PEN-169: ver a tabela */\n',
     'para': ''},
]
