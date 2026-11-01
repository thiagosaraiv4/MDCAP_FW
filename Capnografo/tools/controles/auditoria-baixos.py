# Controles negativos dos achados baixos da auditoria de 30/10/2026 que nao
# dependem de decisao, de placa nem de arquivo protegido: AUD-030 a AUD-034,
# AUD-037 a AUD-041 e AUD-043.
# Uso: python tools/controle-negativo.py tools/controles/auditoria-baixos.py
FLW = 'HM_BL/Application/App/examFlow.c'
STO = 'HM_BL/Application/App/examStore.c'
LIS = 'HM_BL/Application/App/gui/examList.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
PRE = 'HM_BL/Application/App/predicted.c'
RES = 'HM_BL/Application/App/gui/calResults.c'
HOM = 'HM_BL/Application/App/gui/calHome.c'
CFT = 'HM_BL/Application/App/gui/calCalib.c'
NIT = 'HM_BL/Application/App/gui/nitroPanel.c'
APP = 'HM_BL/Application/App/app.cpp'

SABOTAGENS = [
    # ----- AUD-030 -----
    {'id': 'B1', 'o_que': 'o cursor das notas volta a parar na nota sem amostra',
     'arquivo': STO, 'espera': 'AUD-030: nota cuja amostra',
     'de': '    while(tem && nt->t_s < t_s) {',
     'para': '    while(false && tem && nt->t_s < t_s) {'},
    {'id': 'B2', 'o_que': 'a amostra recusada leva a marca e a nota embora',
     'arquivo': FLW, 'espera': 'AUD-030: escrita recusada',
     'de': '    if(!examStoreAppend(&s)) {\n        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);\n        return;\n    }',
     'para': '    if(!examStoreAppend(&s)) {\n        alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, true);\n        markerPending = false;\n        pendingNote[0] = 0;\n        return;\n    }'},
    # ----- AUD-031 -----
    {'id': 'B3', 'o_que': 'a leitura de nota que falha volta a parecer o fim das notas',
     'arquivo': STO, 'espera': 'AUD-031',
     'de': '    if(!readNote(id, h, i, out)) exportOk = false;\n    return exportOk;',
     'para': '    return readNote(id, h, i, out);'},
    # ----- AUD-032 -----
    {'id': 'B4', 'o_que': 'o id do exame fechado volta a vir da lista',
     'arquivo': FLW, 'espera': 'AUD-032: exame salvo',
     'de': '    lastExamId = id;\n    state = EXAM_FINISHED;',
     'para': '    examInfo_t info[1];\n    (void)id;\n    lastExamId = (examStoreList(info, 1, 0) > 0) ? info[0].id : 0;\n    state = EXAM_FINISHED;'},
    # ----- AUD-033 -----
    {'id': 'B5', 'o_que': 'apagar pela lista nao avisa o fluxo do exame',
     'arquivo': LIS, 'espera': 'AUD-033: encerrado pelo operador',
     'de': '    examFlowNotifyDeleted(id);\n',
     'para': ''},
    {'id': 'B6', 'o_que': 'apagar o exame do teto tira a D-10 do paciente ligado',
     'arquivo': FLW, 'espera': 'AUD-033: encerrado pelo teto',
     'de': '    if(state != EXAM_FINISHED || autoFinished) return;',
     'para': '    if(state != EXAM_FINISHED) return;'},
    {'id': 'B7', 'o_que': 'o aviso de interrompido segue apontando o exame apagado',
     'arquivo': FLW, 'espera': 'AUD-033: apagado o exame interrompido',
     'de': '    if(id == interruptedId) interruptedId = 0;\n',
     'para': ''},
    {'id': 'B8', 'o_que': 'o nitrogenio finge gravar em exame apagado',
     'arquivo': FLW, 'espera': 'AUD-033: e o nitrogenio',
     'de': '    if(id == 0u && state == EXAM_FINISHED) return false;\n',
     'para': ''},
    # ----- AUD-034 -----
    {'id': 'B9', 'o_que': 'o painel Info para de acompanhar a medida',
     'arquivo': CAL, 'espera': 'AUD-034: o enlace caiu',
     'de': '    if(tela && !lv_obj_has_flag(wd_info, LV_OBJ_FLAG_HIDDEN))\n        dailyShow(lv_dropdown_get_selected(dd_infoDay));\n',
     'para': ''},
    # ----- AUD-037 -----
    {'id': 'B10', 'o_que': 'menor de um ano volta a ter predito',
     'arquivo': PRE, 'espera': 'AUD-037: nascido',
     'de': '    if(s->ageYears == PRED_AGE_INFANT) return 0.0f;\n',
     'para': ''},
    {'id': 'B11', 'o_que': 'o resultado volta a confundir menor de um ano com idade desconhecida',
     'arquivo': RES, 'espera': 'AUD-037: e o resultado',
     'de': '? predictedSubjectAgeAt(dob, &quando) : 0u;',
     'para': '? predictedAgeAt(dob, &quando) : 0u;'},
    {'id': 'B12', 'o_que': 'nascimento no futuro passa por menor de um ano',
     'arquivo': PRE, 'espera': 'AUD-037: nascimento no futuro',
     'de': '    if(age < 0 || age > 130) return false;',
     'para': '    if(age < 0) age = 0;\n    if(age > 130) return false;'},
    # ----- AUD-038 -----
    {'id': 'B13', 'o_que': 'a tela inicial volta a perguntar so pelo enlace',
     'arquivo': HOM, 'espera': 'AUD-038: a tela inicial',
     'de': '    bool up = sensorsReadingCurrent();',
     'para': '    bool up = sensorsLinkUp();'},
    # ----- AUD-039 (calCalib.c e CRLF) -----
    {'id': 'B14', 'o_que': 'um toque volta a apagar a calibracao',
     'arquivo': CFT, 'espera': 'AUD-039: um toque',
     'de': 'lv_obj_add_event_cb(bt_defaults, defaultsAskEvent, LV_EVENT_CLICKED, NULL);',
     'para': 'lv_obj_add_event_cb(bt_defaults, defaultsEvent, LV_EVENT_CLICKED, NULL);'},
    {'id': 'B15', 'o_que': 'Cancelar tambem apaga',
     'arquivo': CFT, 'espera': 'AUD-039: Cancelar nao apaga',
     'de': 'confirmButton(0, COL_BORDER, COL_TEXT, confirmCloseEvent, &lb_cNo);',
     'para': 'confirmButton(0, COL_BORDER, COL_TEXT, defaultsEvent, &lb_cNo);'},
    {'id': 'B16', 'o_que': 'confirmado, o painel fica aberto',
     'arquivo': CFT, 'espera': 'AUD-039: confirmado',
     'de': '     * pior que perder a calibracao. */',
     'para': '     * pior que perder a calibracao. */\r\n    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);'},
    # ----- AUD-040 -----
    {'id': 'B17', 'o_que': 'o Info volta a fazer a conta crua do percentual',
     'arquivo': CAL, 'espera': 'AUD-040',
     'de': '        const int pct = temMed ? predictedPercent(med, pred) : -1;',
     'para': '        const int pct = temMed ? (int)(med / pred * 100.0f + 0.5f) : -1;'},
    # ----- AUD-041 -----
    {'id': 'B18', 'o_que': 'o painel do nitrogenio volta ao modo do teclado da data',
     'arquivo': NIT, 'espera': 'AUD-041: depois do painel',
     'de': '    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_2, nitroKbMap, nitroKbCtrl);\n    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_2);',
     'para': '    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_1, nitroKbMap, nitroKbCtrl);\n    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_1);'},
    # ----- AUD-043 -----
    {'id': 'B19', 'o_que': 'o alarmsInit volta a apagar o enlace levantado antes dele',
     'arquivo': APP, 'espera': 'AUD-043',
     'de': '    alarmsSetCondition(ALARM_TECH_SENSOR_LINK, !sensorsLinkUp());\n',
     'para': ''},
]
