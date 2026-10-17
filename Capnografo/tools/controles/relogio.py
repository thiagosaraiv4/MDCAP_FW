# Controles negativos de R16-11 (decisao D-15), 16/10/2026: relogio antes de
# 2026 e relogio sem hora. O exame fica sem data, a idade do paciente fica
# indisponivel, um alarme tecnico baixo pede para acertar, e o seletor de ano
# comeca em 2026.
# Uso: python tools/controle-negativo.py tools/controles/relogio.py
APP = 'HM_BL/Application/App/app.cpp'
ALA = 'HM_BL/Application/App/alarms.c'
PRE = 'HM_BL/Application/App/predicted.c'
LIS = 'HM_BL/Application/App/gui/examList.c'
RES = 'HM_BL/Application/App/gui/calResults.c'
GER = 'HM_BL/Application/App/gui/general.c'

SABOTAGENS = [
    {'id': 'C1', 'o_que': 'o relogio em 01/01/2000 volta a passar por hora certa',
     'arquivo': APP, 'espera': 'R16-11:',
     'de': '    if(t.tm_year + 1900 < APP_CLOCK_YEAR_MIN) return 0;\n',
     'para': ''},
    {'id': 'C2', 'o_que': 'relogio sem hora nao acende alarme nenhum',
     'arquivo': ALA, 'espera': 'D-15:',
     'de': '    alarmsSetCondition(ALARM_TECH_CLOCK_UNSET, appNowEpoch() == 0u);',
     'para': '    alarmsSetCondition(ALARM_TECH_CLOCK_UNSET, false);'},
    {'id': 'C3', 'o_que': 'o alarme do relogio sobe para prioridade alta',
     'arquivo': ALA, 'espera': 'D-15:',
     'de': '    [ALARM_TECH_CLOCK_UNSET]   = { ALARM_PRIO_LOW,    STR_AL_CLOCK_UNSET },',
     'para': '    [ALARM_TECH_CLOCK_UNSET]   = { ALARM_PRIO_HIGH,   STR_AL_CLOCK_UNSET },'},
    {'id': 'C4', 'o_que': 'acertar o relogio nao apaga o alarme',
     'arquivo': ALA, 'espera': 'D-15:',
     'de': '    alarmsSetCondition(ALARM_TECH_CLOCK_UNSET, appNowEpoch() == 0u);',
     'para': '    if(appNowEpoch() == 0u) alarmsSetCondition(ALARM_TECH_CLOCK_UNSET, true);'},
    {'id': 'C5', 'o_que': 'a idade do paciente volta a ser contada contra o ano 2000',
     'arquivo': PRE, 'espera': 'D-15:',
     'de': '    if(tmv.tm_year + 1900 < APP_CLOCK_YEAR_MIN) return 0;\n',
     'para': ''},
    {'id': 'C6', 'o_que': 'a lista volta a escrever 00/01/1900 no exame sem data',
     'arquivo': LIS, 'espera': 'D-15:',
     'de': '    if(!appLocalTimeFromEpoch(r->startEpoch, &tmv)) {\n'
           '        lv_snprintf(buf, len, "%s   %s", TXT(STR_NO_DATE), nome);\n'
           '        return;\n'
           '    }\n',
     'para': '    appLocalTimeFromEpoch(r->startEpoch, &tmv);\n'},
    {'id': 'C7', 'o_que': 'a confirmacao de apagar volta a escrever 00/01/1900',
     'arquivo': LIS, 'espera': 'D-15:',
     'de': '        lv_label_set_text(lb_cfVal[CF_WHEN], TXT(STR_NO_DATE));   /* D-15, como a linha */',
     'para': '        lv_label_set_text(lb_cfVal[CF_WHEN], "00/01/1900  00:00");'},
    {'id': 'C8', 'o_que': 'o resultado volta a calar a data em vez de dizer que nao ha',
     'arquivo': RES, 'espera': 'D-15:',
     'de': '        lv_label_set_text_fmt(lb_who, "%s \\xC2\\xB7 %s",\n'
           '                              nome[0] ? nome : TXT(STR_UNIDENTIFIED), TXT(STR_NO_DATE));',
     'para': '        lv_label_set_text(lb_who, nome[0] ? nome : TXT(STR_UNIDENTIFIED));'},
    {'id': 'C9', 'o_que': 'o seletor de ano volta a comecar em 2024',
     'arquivo': GER, 'espera': 'D-15:',
     'de': '#define ROLLER_YEAR0 APP_CLOCK_YEAR_MIN\nconst char * cstr_year= "2026\\n2027',
     'para': '#define ROLLER_YEAR0 2024\nconst char * cstr_year= "2024\\n2025\\n2026\\n2027'},
]
