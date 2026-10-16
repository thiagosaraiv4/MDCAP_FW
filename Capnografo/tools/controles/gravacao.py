# Controles negativos de R16-13 (D-13), R16-15 e R16-07 (D-14), 16/10/2026:
# a gravacao de ajustes que falha vira alarme; o espelho dos graficos para ao
# sair da tela; o exame que o reinicio interrompeu e marcado e avisado.
# Uso: python tools/controle-negativo.py tools/controles/gravacao.py
ALS = 'HM_BL/Application/App/alarmStore.c'
ALA = 'HM_BL/Application/App/alarms.c'
SET = 'HM_BL/Application/App/settingsStore.c'
CST = 'HM_BL/Application/App/calStore.c'
TLA = 'HM_BL/Application/App/gui/calAlarms.c'
GRA = 'HM_BL/Application/App/gui/calCharts.c'
STO = 'HM_BL/Application/App/examStore.c'
FLO = 'HM_BL/Application/App/examFlow.c'
SPL = 'HM_BL/Application/App/gui/splash.c'
HOM = 'HM_BL/Application/App/gui/calHome.c'
LIS = 'HM_BL/Application/App/gui/examList.c'

SABOTAGENS = [
    # ----- R16-13, D-13 -----
    {'id': 'G1', 'o_que': 'limite que nao grava volta a passar calado',
     'arquivo': ALS, 'espera': 'D-13:',
     'de': '        lastSave = ALARM_SAVE_FAILED;\n        alarmsReportConfigSave(ALARM_CFG_LIMITS, true);',
     'para': '        lastSave = ALARM_SAVE_FAILED;'},
    {'id': 'G2', 'o_que': 'a tela de limites volta a apagar o aviso de limites perdidos mesmo sem gravar',
     'arquivo': TLA, 'espera': 'R16-13:',
     'de': '    if(alarmStoreLastSaveResult() != ALARM_SAVE_FAILED)\n'
           '        alarmsSetCondition(ALARM_TECH_LIMITS_LOST, false);',
     'para': '    alarmsSetCondition(ALARM_TECH_LIMITS_LOST, false);'},
    {'id': 'G3', 'o_que': 'um bloco que grava apaga a falha de outro (sem um bit por bloco)',
     'arquivo': ALA, 'espera': 'D-13:',
     'de': '    if(failed) cfgSaveFailed = (uint8_t)(cfgSaveFailed | bit);\n'
           '    else       cfgSaveFailed = (uint8_t)(cfgSaveFailed & (uint8_t)~bit);',
     'para': '    (void)bit;\n    cfgSaveFailed = failed ? 1u : 0u;'},
    {'id': 'G4', 'o_que': 'ajustes que nao gravam voltam a passar calados',
     'arquivo': SET, 'espera': 'D-13:',
     'de': '    if(!be->save(&r, sizeof(r))) {\n'
           '        alarmsReportConfigSave(ALARM_CFG_SETTINGS, true);\n'
           '        return false;\n'
           '    }',
     'para': '    if(!be->save(&r, sizeof(r))) {\n'
             '        return false;\n'
             '    }'},
    {'id': 'G5', 'o_que': 'calibracao que nao grava volta a passar calada',
     'arquivo': CST, 'espera': 'D-13:',
     'de': '        lastSave = CAL_SAVE_FAILED;\n        alarmsReportConfigSave(ALARM_CFG_CALIB, true);',
     'para': '        lastSave = CAL_SAVE_FAILED;'},
    {'id': 'G6', 'o_que': 'voltar ao valor gravado deixa o alarme aceso',
     'arquivo': SET, 'espera': 'D-13:',
     'de': '    if(haveLast && lastSaved.crc == r.crc) {\n'
           '        alarmsReportConfigSave(ALARM_CFG_SETTINGS, false);\n'
           '        return false;\n'
           '    }',
     'para': '    if(haveLast && lastSaved.crc == r.crc) {\n'
             '        return false;\n'
             '    }'},
    # ----- R16-15 -----
    {'id': 'G7', 'o_que': 'o espelho dos graficos volta a rodar para sempre depois de sair da tela',
     'arquivo': GRA, 'espera': 'R16-15:',
     'de': '    if(t != NULL && lv_obj_has_flag(wd_calChartsPage, LV_OBJ_FLAG_HIDDEN)) {',
     'para': '    if(0) {'},
    # ----- R16-07, D-14 -----
    {'id': 'G8', 'o_que': 'a gravacao volta a comecar sem a marca de aberta',
     'arquivo': STO, 'espera': 'R16-07:',
     'de': '    curHeader.formatVersion    = (uint16_t)(EXAM_FORMAT_VERSION | EXAM_VERSION_OPEN);',
     'para': '    curHeader.formatVersion    = (uint16_t)EXAM_FORMAT_VERSION;'},
    {'id': 'G9', 'o_que': 'o fechamento deixa a marca de aberta (todo exame vira interrompido)',
     'arquivo': STO, 'espera': 'R16-07:',
     'de': '    fim.formatVersion = (uint16_t)EXAM_FORMAT_VERSION;',
     'para': '    fim.formatVersion = curHeader.formatVersion;'},
    {'id': 'G10', 'o_que': 'a leitura volta a comparar a versao com o bit de aberta (o exame aberto fica ilegivel)',
     'arquivo': STO, 'espera': 'R16-07:',
     'de': '    if(EXAM_VERSION_OF(h->formatVersion) > EXAM_FORMAT_VERSION) return false;',
     'para': '    if(h->formatVersion > EXAM_FORMAT_VERSION) return false;'},
    {'id': 'G11', 'o_que': 'o arranque volta a nao procurar exame aberto',
     'arquivo': SPL, 'espera': 'R16-07:',
     'de': '    examFlowCheckInterrupted();\n}',
     'para': '}'},
    {'id': 'G12', 'o_que': 'a tela inicial volta a dizer "Pronto" depois do reinicio',
     'arquivo': HOM, 'espera': 'R16-07:',
     'de': '    else if(examFlowInterruptedId() != 0u) {',
     'para': '    else if(0) {'},
    {'id': 'G13', 'o_que': 'o aviso nao some ao comecar outro exame',
     'arquivo': FLO, 'espera': 'R16-07:',
     'de': '    interruptedId = 0;           /* o aviso do exame interrompido vale ate aqui (R16-07) */\n',
     'para': ''},
    {'id': 'G14', 'o_que': 'a lista volta a nao dizer que o exame foi interrompido',
     'arquivo': LIS, 'espera': 'R16-07:',
     'de': 'dur, r->interrupted ? "   " : "", r->interrupted ? TXT(STR_INTERRUPTED) : "");',
     'para': 'dur, "", "");'},
    {'id': 'G15', 'o_que': 'o CSV volta a dar o interrompido por encerrado',
     'arquivo': STO, 'espera': 'R16-07:',
     'de': 'emCurso ? "em curso" : aberto ? "interrompida por reinicio" : "encerrada");',
     'para': 'emCurso ? "em curso" : "encerrada");'},
]
