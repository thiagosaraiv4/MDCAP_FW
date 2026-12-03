# Controles negativos das pendencias de 03/12/2026, feitas sem o kit
# ("vou sair e tirar o kit, pode seguir trabalhando"): o ultimo exame da busca
# de paciente (PEN-123), o RQ arredondado do grafico afastado (PEN-124), o eixo
# da energia que desce no exame novo (PEN-118) e a pausa do som pelo tempo
# real (PEN-088), com o vizinho do teto do pisca.
# Uso: python tools/controle-negativo.py tools/controles/pendencias-0312.py
APP = 'HM_BL/Application/App/'
PAR = APP + 'patientArchive.c'
CCH = APP + 'gui/calCharts.c'
APC = APP + 'app.cpp'
ALA = APP + 'alarms.c'

SABOTAGENS = [
    {'id': 'P1', 'o_que': 'a busca volta a pegar o maior epoch: o ultimo exame sem hora some atras do antigo',
     'arquivo': PAR, 'espera': 'PEN-123:',
     'de': 'list[k].exams++;',
     'para': 'list[k].exams++; if(h.startEpoch > list[k].lastEpoch) list[k].lastEpoch = h.startEpoch;'},
    {'id': 'P2', 'o_que': 'o RQ do grafico afastado volta a ser truncado',
     'arquivo': CCH, 'espera': 'PEN-124:',
     'de': '(int32_t)((sC[i] / sV[i]) * 100.0 + 0.5)',
     'para': '(int32_t)((sC[i] / sV[i]) * 100.0)'},
    {'id': 'P3', 'o_que': 'o topo do eixo da energia volta a so subir',
     'arquivo': CCH, 'espera': 'PEN-118:',
     'de': 'if(topo != energyTop) {',
     'para': 'if(topo > energyTop) {'},
    {'id': 'P4', 'o_que': 'a tarefa do alarme volta a passar 100 ms fixos ao motor',
     'arquivo': APC, 'espera': 'PEN-088:',
     'de': 'alarmPasso(dt);',
     'para': '(void)dt; alarmPasso(ALARM_TICK_MS);'},
    {'id': 'P5', 'o_que': 'sem o teto do pisca: o atraso inteiro sai numa rajada de trocas',
     'arquivo': ALA, 'espera': 'PEN-088:',
     'de': 'if(dtMs > ALARM_TICK_MS) dtMs = ALARM_TICK_MS;',
     'para': ';'},
    # Da revisao de 03/12: o RQ ao vivo e o afastado sem arquivo.
    {'id': 'P6', 'o_que': 'o RQ do grafico de 10 min volta a ser truncado',
     'arquivo': APP + 'gui/calorimeter.c', 'espera': 'PEN-124:',
     'de': '(int32_t)(hmbl.sensorData.RQ * 100.0f + 0.5f)',
     'para': '(int32_t)(hmbl.sensorData.RQ * 100.0f)'},
    # Sem P7 de proposito: o arredondamento da MEDIA no afastado sem arquivo
    # (fillFromLive) so aparece com pontos de RQ diferentes no mesmo grupo. Com
    # o vivo ja arredondado, pontos iguais dao media inteira, e a sabotagem
    # passaria verde. Lacuna registrada na PEN-124.
]
