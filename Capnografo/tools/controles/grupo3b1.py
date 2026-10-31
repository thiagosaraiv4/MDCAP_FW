# Controles negativos de R16-20, R16-21, R16-23, R16-24 e R16-25 (17/10/2026):
# o fechamento no teto tentado uma vez por segundo; a cor do RQ pelo numero
# mostrado e os tempos pelo instante gravado; a segunda nota junta a primeira;
# os graficos com o intervalo do exame mostrado; e o CSV sem formula nem
# coluna partida no nome e nas notas.
# Uso: python tools/controle-negativo.py tools/controles/grupo3b1.py
FLO = 'HM_BL/Application/App/examFlow.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
RES = 'HM_BL/Application/App/examResults.c'
TEL = 'HM_BL/Application/App/gui/calResults.c'
GRA = 'HM_BL/Application/App/gui/calCharts.c'
STO = 'HM_BL/Application/App/examStore.c'

SABOTAGENS = [
    # ----- R16-20 -----
    {'id': 'B1', 'o_que': 'no teto, o fechamento volta a ser tentado a cada volta do laco',
     'arquivo': FLO, 'espera': 'R16-20:',
     'de': '        if(capTentou) {\n'
           '            capDesdeMs += dtMs;\n'
           '            if(capDesdeMs < EXAM_CAP_RETRY_MS) return;\n'
           '        }\n',
     'para': ''},
    # ----- R16-21 -----
    {'id': 'B2', 'o_que': 'a cor do RQ volta a julgar o valor sem arredondar',
     'arquivo': CAL, 'espera': 'R16-21:',
     'de': '        lv_color_t c = (rq100 >= 70u && rq100 <= 100u) ? COL_TEXT : COL_WARN;',
     'para': '        lv_color_t c = (rq >= 0.70f && rq <= 1.00f) ? COL_TEXT : COL_WARN; (void)rq100;'},
    {'id': 'B3', 'o_que': 'o tempo da amostra volta a ser indice vezes intervalo',
     'arquivo': RES, 'espera': 'R16-21:',
     'de': '    if(i < nSamples && sampleAt(i, &s)) return s.t_s;\n',
     'para': '    (void)s;\n'},
    {'id': 'B4', 'o_que': 'o fim do intervalo de media do CSV volta ao indice',
     'arquivo': RES, 'espera': 'R16-21:',
     'de': '    sum.endSec   = examResultsSampleSec(winEnd);',
     'para': '    sum.endSec   = winEnd * intervalSec;'},
    {'id': 'B5', 'o_que': 'a janela da tela de resultado volta ao indice',
     'arquivo': TEL, 'espera': 'R16-21:',
     'de': '    uint32_t sec = examResultsSampleSec(idx);',
     'para': '    uint32_t sec = idx * examResultsIntervalSec();'},
    # ----- R16-23 -----
    {'id': 'B6', 'o_que': 'a segunda nota volta a apagar a primeira',
     'arquivo': FLO, 'espera': 'R16-23:',
     'de': '        if(pendingNote[0] != 0) {\n'
           '            const size_t usado = strlen(pendingNote);\n'
           '            /* Nao coube nada: diz que nao gravou (AUD-CORE-APP-006), para a tela\n'
           '             * nao escrever "Nota registrada" sobre um texto que foi fora. */\n'
           '            if(usado + 3u >= (size_t)EXAM_NOTE_LEN - 1u) return false;\n'
           '            strncat(pendingNote, " / ", (size_t)EXAM_NOTE_LEN - 1u - usado);\n'
           '            strncat(pendingNote, text, (size_t)EXAM_NOTE_LEN - 1u - strlen(pendingNote));\n'
           '            return true;\n'
           '        }\n',
     'para': ''},
    # ----- R16-24 -----
    {'id': 'B7', 'o_que': 'os graficos voltam a contar o tempo com o ajuste corrente',
     'arquivo': GRA, 'espera': 'R16-24:',
     'de': '    uint32_t seg = viewBack * viewIntervalSec();   /* R16-24 */',
     'para': '    uint32_t seg = viewBack * (examFlowSampleIntervalMs() / 1000u);'},
    # ----- R16-25 -----
    {'id': 'B8', 'o_que': 'o nome volta cru ao CSV',
     'arquivo': STO, 'espera': 'R16-25:',
     'de': '    csvTexto(nomeCsv, sizeof(nomeCsv), h.patientName);',
     'para': '    snprintf(nomeCsv, sizeof(nomeCsv), "%s", h.patientName);'},
    {'id': 'B9', 'o_que': 'o comeco de formula fica sem o apostrofo',
     'arquivo': STO, 'espera': 'R16-25:',
     'de': "    if((in[0] == '=' || in[0] == '+' || in[0] == '-' || in[0] == '@' || in[0] == '\\t') &&\n"
           "       o + 1u < n)\n"
           "        out[o++] = '\\'';\n",
     'para': ''},
    {'id': 'B10', 'o_que': 'as aspas de dentro deixam de ser dobradas',
     'arquivo': STO, 'espera': 'R16-25:',
     'de': "        if(c == '\"') {\n"
           "            if(o + 2u >= n) break;      /* sem meia aspa no fim */\n"
           "            out[o++] = '\"';\n"
           "        }\n",
     'para': ''},
    {'id': 'B11', 'o_que': 'a nota volta crua na linha da amostra',
     'arquivo': STO, 'espera': 'R16-25:',
     'de': '            csvTexto(notaRowCsv, sizeof(notaRowCsv), ntrow.text);   /* R16-25 */',
     'para': '            snprintf(notaRowCsv, sizeof(notaRowCsv), "%s", ntrow.text);'},
    {'id': 'B12', 'o_que': 'a nota volta crua na tabela de eventos',
     'arquivo': STO, 'espera': 'R16-25:',
     'de': '                csvTexto(notaCsv, sizeof(notaCsv), nt.text);   /* R16-25 */',
     'para': '                snprintf(notaCsv, sizeof(notaCsv), "%s", nt.text);'},
]
