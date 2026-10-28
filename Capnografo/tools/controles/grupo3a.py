# Controles negativos de R16-19 (D-16), R16-22 (D-17), R16-26 (D-18) e R16-27
# (D-19), 16/10/2026: "+N" ao lado do alarme mais grave; o botao de gravar
# ignora o primeiro segundo depois de trocar de funcao; predito so de adulto e
# percentual absurdo como "--"; os arcos GORD/CARB na fracao da energia.
# Uso: python tools/controle-negativo.py tools/controles/grupo3a.py
APP = 'HM_BL/Application/App/app.cpp'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
PRE = 'HM_BL/Application/App/predicted.c'

SABOTAGENS = [
    # ----- R16-19, D-16 -----
    {'id': 'A1', 'o_que': 'a faixa volta a nao dizer que ha outros alarmes ativos',
     'arquivo': APP, 'espera': 'R16-19:',
     'de': '        const uint32_t outras = (ativos > 1u) ? ativos - 1u : 0u;',
     'para': '        const uint32_t outras = 0u; (void)ativos;'},
    {'id': 'A2', 'o_que': 'com "+N", a faixa sem altura de uma linha quebra em duas',
     'arquivo': APP, 'espera': 'D-16:',
     'de': '                lv_obj_set_size(lb_alarm, (tam.x < limite) ? tam.x : limite,\n'
           '                                lv_font_get_line_height(&lv_font_tt_20));',
     'para': '                lv_obj_set_size(lb_alarm, (tam.x < limite) ? tam.x : limite, LV_SIZE_CONTENT);'},
    {'id': 'A3', 'o_que': 'com "+N", a mensagem longa empurra a contagem para baixo do sino',
     'arquivo': APP, 'espera': 'D-16:',
     'de': '                lv_obj_set_size(lb_alarm, (tam.x < limite) ? tam.x : limite,\n'
           '                                lv_font_get_line_height(&lv_font_tt_20));',
     'para': '                lv_obj_set_size(lb_alarm, tam.x, lv_font_get_line_height(&lv_font_tt_20));'},
    {'id': 'A4', 'o_que': 'a faixa vazia nao esquece o leiaute, e o "+N" nao volta',
     'arquivo': APP, 'espera': 'D-16:',
     'de': '        alarmUltimaMsg     = NULL;            /* o proximo alarme refaz o leiaute */\n'
           '        alarmUltimasOutras = UINT32_MAX;\n',
     'para': ''},
    # ----- R16-22, D-17 -----
    {'id': 'A5', 'o_que': 'o segundo toque do duplo volta a cair na funcao nova',
     'arquivo': CAL, 'espera': 'R16-22:',
     'de': '    if(recordTravado && lv_tick_elaps(recordMudouEm) < RECORD_LOCK_MS) return;\n',
     'para': ''},
    {'id': 'A6', 'o_que': 'abrir a tela conta como troca de funcao e trava o primeiro toque',
     'arquivo': CAL, 'espera': 'D-17:',
     'de': '    recordFuncao  = -1;\n    recordTravado = false;\n',
     'para': ''},
    {'id': 'A7', 'o_que': 'a trava dura 5 s, e nao 1 s',
     'arquivo': CAL, 'espera': 'D-17:',
     'de': '#define RECORD_LOCK_MS 1000u',
     'para': '#define RECORD_LOCK_MS 5000u'},
    # ----- R16-26, D-18 -----
    {'id': 'A8', 'o_que': 'crianca volta a ter predito',
     'arquivo': PRE, 'espera': 'R16-26:',
     'de': '    if(s->ageYears > 0u && s->ageYears < PRED_AGE_MIN) return 0.0f;\n',
     'para': ''},
    {'id': 'A9', 'o_que': 'quem tem 18 anos fica sem predito',
     'arquivo': PRE, 'espera': 'D-18:',
     'de': 's->ageYears < PRED_AGE_MIN) return 0.0f;',
     'para': 's->ageYears <= PRED_AGE_MIN) return 0.0f;'},
    {'id': 'A10', 'o_que': 'o percentual absurdo volta a aparecer',
     'arquivo': PRE, 'espera': 'D-18:',
     'de': '    if(!(p < (float)PRED_PCT_MAX + 0.5f)) return -1;\n',
     'para': ''},
    # ----- R16-27, D-19 -----
    {'id': 'A11', 'o_que': 'os arcos voltam a fracao do O2 (a reta)',
     # Em substrates.c desde a D-20 (27/10/2026): a mesma conta, no lugar novo.
     'arquivo': 'HM_BL/Application/App/substrates.c', 'espera': 'R16-27:',
     'de': '        s.cho = (int)((eCho / (eCho + eFat)) * 100.0f + 0.5f);',
     'para': '        s.cho = (int)(o2Cho * 100.0f + 0.5f); (void)eCho; (void)eFat;'},
]
