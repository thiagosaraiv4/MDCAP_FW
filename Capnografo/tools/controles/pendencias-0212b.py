# Controles negativos da segunda leva de 02/12/2026, autorizada pelo Thiago
# ("pode fazer o commit e as alteracoes que precisa do meu ok"): o RTC que
# recusa com o relogio ja com hora (AUD-CORE-APP-036) e o toque no sino da
# barra de status (silenceEvent), que a bateria nunca tinha disparado.
# Uso: python tools/controle-negativo.py tools/controles/pendencias-0212b.py
APP = 'HM_BL/Application/App/'
GEN = APP + 'gui/general.c'
APC = APP + 'app.cpp'

SABOTAGENS = [
    {'id': 'Q1', 'o_que': 'a recusa do RTC volta a ser ignorada: a tela fica com a hora pedida',
     'arquivo': GEN, 'espera': 'relogio: com hora, se o RTC recusa',
     'de': 'if(s_semHora || !gravou) syncRollersToClock();',
     'para': '(void)gravou; if(s_semHora) syncRollersToClock();'},
    {'id': 'Q2', 'o_que': 'o toque no sino nao chama nada (callback desligado)',
     'arquivo': APC, 'espera': 'sino da barra:',
     'de': 'lv_obj_add_event_cb(ic_silent, silenceEvent, LV_EVENT_CLICKED, NULL);',
     'para': '(void)silenceEvent;'},
    {'id': 'Q3', 'o_que': 'o toque no sino chama a coisa errada (alarmsInit no lugar de alarmsSilence)',
     'arquivo': APC, 'espera': 'sino da barra:',
     'de': '    alarmsSilence();\r\n}',
     'para': '    alarmsInit();\r\n}'},
    {'id': 'Q4', 'o_que': 'o sino deixa de ser clicavel: o dedo nao chega ao callback',
     'arquivo': APC, 'espera': 'sino da barra:',
     'de': 'lv_obj_add_flag(ic_silent, LV_OBJ_FLAG_CLICKABLE);',
     'para': ';'},
]
