# Controles negativos dos achados medios da auditoria de 30/10/2026 que nao
# dependem de decisao: de quem e a curva (o resto do AUD-002), a nota no teto (o
# resto do AUD-006), o exame que comeca inteiro (AUD-017 e N-3), a volta da busca
# (AUD-018), a equacao persistida (AUD-012) e a guarda de vazamento do heap.
# Uso: python tools/controle-negativo.py tools/controles/auditoria-medios.py
FLW = 'HM_BL/Application/App/examFlow.c'
GRA = 'HM_BL/Application/App/gui/calCharts.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
PAC = 'HM_BL/Application/App/gui/calPatients.c'
TST = 'HM_BL/Application/App/gui/testFlow.c'
SET = 'HM_BL/Application/App/settingsStore.c'
DEF = 'HM_BL/Application/App/appDefaults.c'
AJU = 'HM_BL/Application/App/gui/calSettings.c'
NIT = 'HM_BL/Application/App/gui/nitroPanel.c'

SABOTAGENS = [
    # ----- AUD-002 -----
    {'id': 'M1', 'o_que': 'o grafico volta a dizer so o paciente da monitoracao',
     'arquivo': GRA, 'espera': 'AUD-002: exame salvo de outro paciente',
     'de': '    if(calResultsWhoText(viewExam(), buf, sizeof(buf))) lv_label_set_text(lb_who, buf);\n    else lv_label_set_text',
     'para': '    (void)buf;\n    lv_label_set_text'},
    # ----- AUD-006 -----
    {'id': 'M2', 'o_que': 'o painel da nota fica aberto depois do fim do exame',
     'arquivo': CAL, 'espera': 'AUD-006: o exame acabou com a nota aberta',
     'de': '            noteClose();\n            if(perdeu) headerMsg(STR_NOTE_FAILED, COL_WARN, FAIL_MSG_MS);\n',
     'para': '            if(perdeu) headerMsg(STR_NOTE_FAILED, COL_WARN, FAIL_MSG_MS);\n'},
    {'id': 'M3', 'o_que': 'o texto digitado some sem aviso no fim do exame',
     'arquivo': CAL, 'espera': 'AUD-006: e diz que o texto digitado',
     'de': '            if(perdeu) headerMsg(STR_NOTE_FAILED, COL_WARN, FAIL_MSG_MS);\n',
     'para': '            (void)perdeu;\n'},
    # ----- AUD-017 e N-3 -----
    {'id': 'M4', 'o_que': 'o MAG volta a entrar em exame antes do arquivo',
     'arquivo': FLW, 'espera': 'AUD-017: o arquivo recusou',
     'de': '    const uint32_t inicio = appNowEpoch();\n',
     'para': '    (void)magIniciaExame();\n    const uint32_t inicio = appNowEpoch();\n'},
    {'id': 'M5', 'o_que': 'a recusa do arquivo nao devolve o nitrogenio',
     'arquivo': FLW, 'espera': 'AUD-017: e o nitrogenio',
     'de': '        hmbl.monitor.urineN_dg = nitrogenioAntes;\n',
     'para': '        (void)nitrogenioAntes;\n'},
    {'id': 'M7', 'o_que': 'cadastro novo volta a deixar o MAG em exame',
     'arquivo': FLW, 'espera': 'N-3:',
     'de': '        (void)magEncerraExame();\n        descartaGravacao();\n    }\n\n    forgetPreviousExam();\n    examFlowInit();\n',
     'para': '        descartaGravacao();\n    }\n\n    forgetPreviousExam();\n    examFlowInit();\n'},
    # ----- AUD-018 -----
    {'id': 'M8', 'o_que': 'voltar da busca volta a cair na tela inicial',
     'arquivo': PAC, 'espera': 'AUD-018: voltar da busca',
     'de': '    if(examFlowState() == EXAM_SETUP) patientSetupResume();\n    else if(guiCanGoBack())           guiBack();\n',
     'para': '    if(guiCanGoBack())           guiBack();\n'},
    {'id': 'M9', 'o_que': 'voltar da busca volta a repreencher do modelo',
     'arquivo': PAC, 'espera': 'AUD-018: com tudo o que foi digitado',
     'de': '    if(examFlowState() == EXAM_SETUP) patientSetupResume();\n',
     'para': '    if(examFlowState() == EXAM_SETUP) examFlowEnterSetup();\n'},
    # ----- AUD-012 -----
    {'id': 'M10', 'o_que': 'a equacao deixa de ir ao disco',
     'arquivo': SET, 'espera': 'AUD-012: a equacao escolhida volta',
     'de': '    r->equation           = (uint8_t)predictedSelected();\n',
     'para': ''},
    {'id': 'M11', 'o_que': 'o arranque deixa de aplicar a equacao gravada',
     'arquivo': SET, 'espera': 'AUD-012: a equacao escolhida volta',
     'de': '    predictedSelect((predictedEq_t)r.equation);\n',
     'para': ''},
    {'id': 'M12', 'o_que': 'a tela de ajustes deixa de mostrar a equacao que vale',
     'arquivo': AJU, 'espera': 'AUD-012: e a tela de ajustes',
     'de': '    lv_dropdown_set_selected(dd_pred, (uint32_t)predictedSelected());\n',
     'para': ''},
    {'id': 'M13', 'o_que': 'restaurar a fabrica deixa a equacao como estava',
     'arquivo': DEF, 'espera': 'AUD-012: restaurar a fabrica',
     'de': '    predictedSelect(PRED_HARRIS_BENEDICT);\n',
     'para': ''},
    # ----- heap -----
    # Vazamento pequeno de proposito. Tirar o lv_obj_delete_async(kb) do painel do
    # nitrogenio esgota o heap antes de a bateria chegar aqui e ela cai sem
    # registro: o caso so fala de vazamento que deixa a bateria viver. A busca abre
    # poucas vezes fora do ciclo, e 400 B por ciclo passam da tolerancia de 1.500 B.
    {'id': 'M15', 'o_que': 'a busca perde memoria cada vez que abre (vazamento)',
     'arquivo': PAC, 'espera': 'heap: sete ciclos',
     'de': '    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);\n    refreshList();\n',
     'para': '    (void)lv_malloc(400);\n    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);\n    refreshList();\n'},
    # A folga: 12 KB presos so na hora de medir. Antes disso a bateria nao aguenta,
    # porque o pico ja deixa so 17 KB livres.
    {'id': 'M16', 'o_que': 'sobra menos heap do que o piso',
     'arquivo': 'Simulador/lvglsimulator.cpp', 'espera': 'heap: com todas as telas',
     # PEN-135 (03/12/2026): a medida entrou no laco; a sabotagem mede de novo depois dele.
     'de': '    navLog << QString("      heap: ciclo:blocos/B livres %1")',
     # 03/12/2026: tomar 12 KB fixos deixou de bastar quando a folga passou de ~40 KB a ~96 KB
     # (rodada 1547); a sabotagem passou verde. Agora toma o que falta para ficar 1 KB abaixo do piso.
     'para': '    (void)lv_malloc(b.free_size > 31u * 1024u ? b.free_size - 31u * 1024u : 1u);\n    lv_mem_monitor(&b);\n    navLog << QString("      heap: ciclo:blocos/B livres %1")'},
]
