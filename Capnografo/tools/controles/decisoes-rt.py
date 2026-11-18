# Controles negativos das decisoes 1 a 7 do DOC-SW-15, aceitas pelo RT em
# 18/11/2026. Uso: python tools/controle-negativo.py tools/controles/decisoes-rt.py
#
# O QUE NAO TEM CONTROLE AQUI: a largura do botao "Limites" (so a captura
# mostra se cabe) e o texto do aviso ambar da pergunta de repetir. A largura da
# linha do predito tem (R5c), desde que o caso a mediu invadindo em en e es.
FLUXO = 'HM_BL/Application/App/examFlow.c'
MONIT = 'HM_BL/Application/App/gui/calorimeter.c'
RESULT = 'HM_BL/Application/App/gui/calResults.c'
SENSOR = 'HM_BL/Application/App/sensors.c'
ALARMES = 'HM_BL/Application/App/alarms.c'

SABOTAGENS = [
    {'id': 'R1', 'o_que': 'o cadastro novo volta a herdar o paciente anterior',
     'arquivo': FLUXO, 'espera': "decisao 1: 'Novo exame' abre",
     'de': '    memset(&hmbl.patient, 0, sizeof(hmbl.patient));\n',
     'para': '\n'},
    {'id': 'R2', 'o_que': 'os limites do anterior passam ao paciente novo',
     'arquivo': FLUXO, 'espera': 'decisao 2: o cadastro novo volta',
     'de': '    resetAlarmLimits();\n    (void)alarmStoreSaveIfChanged();\n',
     'para': '    (void)alarmStoreSaveIfChanged();\n'},
    {'id': 'R2b', 'o_que': 'os limites de fabrica voltam so na RAM, sem gravar',
     'arquivo': FLUXO, 'espera': 'decisao 2: e ja gravados',
     'de': '    resetAlarmLimits();\n    (void)alarmStoreSaveIfChanged();\n',
     'para': '    resetAlarmLimits();\n'},
    {'id': 'R3', 'o_que': 'do encerrado, o toque volta a gravar sem perguntar',
     'arquivo': MONIT, 'espera': 'decisao 3: o primeiro toque so pergunta',
     'de': '    if(examFlowState() == EXAM_FINISHED) {\n        repeatDlgOpen();\n        return;\n    }\n',
     'para': ''},
    {'id': 'R3b', 'o_que': 'a confirmacao do Repetir nao grava',
     'arquivo': MONIT, 'espera': 'decisao 3: confirmado',
     'de': '        if(!examFlowStartRecording()) headerMsg(STR_REC_FAIL, COL_ALARM, FAIL_MSG_MS);\n        calorimeterTranslateWidgets();\n        return;\n    }\n',
     'para': '        calorimeterTranslateWidgets();\n        return;\n    }\n'},
    {'id': 'R3c', 'o_que': 'a pergunta de descartar fica com os textos do Repetir',
     'arquivo': MONIT, 'espera': "decisao 3: gravando, o abortar continua",
     'de': 'static void abortDlgOpen(void)\n{\n    dlgRepetir = false;\n',
     'para': 'static void abortDlgOpen(void)\n{\n    dlgRepetir = true;\n'},
    {'id': 'R3d', 'o_que': 'a pergunta do Repetir volta a crescer em altura e o nome longo cai sob a faixa ambar (achado E-M2 da revisao de 18/11)',
     'arquivo': MONIT, 'espera': 'decisao 3: com nome longo, a pergunta fica numa linha',
     'de': '    lv_obj_set_size(lb_abortAsk, 500, lv_font_get_line_height(&lv_font_tt_20));\n',
     'para': '    lv_obj_set_width(lb_abortAsk, 500);\n'},
    {'id': 'R3e', 'o_que': 'o temporizador volta a fechar a pergunta do Repetir no tique seguinte',
     'arquivo': MONIT, 'espera': 'decisao 3: a pergunta do Repetir continua aberta',
     'de': '        const examState_t estadoDaPergunta = dlgRepetir ? EXAM_FINISHED : EXAM_RECORDING;\n',
     'para': '        const examState_t estadoDaPergunta = EXAM_RECORDING;\n'},
    {'id': 'R4', 'o_que': 'o botao Limites nao abre a tela de limites',
     'arquivo': MONIT, 'espera': "decisao 4: gravando, 'Limites'",
     'de': '    nitroPanelClose();\n    loadCalAlarmsScreen();\n',
     'para': '    nitroPanelClose();\n'},
    {'id': 'R5', 'o_que': 'o resultado volta a nao dizer a equacao',
     'arquivo': RESULT, 'espera': 'decisao 5:',
     'de': '        lv_snprintf(buf, sizeof(buf), "%d%% %s (%s)", pct, TXT(STR_PRED_PCT_RES), eq);\n',
     'para': '        lv_snprintf(buf, sizeof(buf), "%d%% %s", pct, TXT(STR_PRED_PCT_RES)); (void)eq;\n'},
    {'id': 'R5c', 'o_que': 'a linha do predito volta ao texto por extenso em ingles e invade a composicao do RQ',
     'arquivo': 'HM_BL/Application/App/i18n.c', 'espera': 'decisao 5: a linha do predito',
     'de': '    [STR_PRED_PCT_RES] = {"do predito", "of pred.", "del pred."},\n',
     'para': '    [STR_PRED_PCT_RES] = {"do predito", "of predicted", "del pred."},\n'},
    {'id': 'R6', 'o_que': 'quadro com fault volta a contar como medida',
     'arquivo': SENSOR, 'espera': 'decisao 6: quadro com fault',
     'de': '        ultimaLeituraAceita = ultimaLeituraFinita && !r.fault;\n',
     'para': '        ultimaLeituraAceita = ultimaLeituraFinita;\n'},
    {'id': 'R6b', 'o_que': 'o quadro com fault volta a contar como sinal ruim (achado M1 da revisao de 18/11)',
     'arquivo': SENSOR, 'espera': 'decisao 6: e o alarme e o de falha do sensor',
     'de': 'bool     sensorsFrameRejected(void)  { return linkUp && !ultimaLeituraFinita; }\n',
     'para': 'bool     sensorsFrameRejected(void)  { return linkUp && !ultimaLeituraAceita; }\n'},
    {'id': 'R7', 'o_que': 'sem medida, a faixa volta a mostrar o fisiologico',
     'arquivo': ALARMES, 'espera': 'decisao 7: sem medida',
     'de': '    if(!sensorsReadingCurrent()) {\n        static const uint8_t semMedida[] = {\n',
     'para': '    if(false) {\n        static const uint8_t semMedida[] = {\n'},
]
