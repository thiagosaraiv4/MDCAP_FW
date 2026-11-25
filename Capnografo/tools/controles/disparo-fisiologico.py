# Controles negativos de C-B3 (revisao de 24/11/2026): o disparo
# fisiologico no maximo, no limite exato e o RQ em centesimos.
# Uso: python tools/controle-negativo.py tools/controles/disparo-fisiologico.py
ALA = 'HM_BL/Application/App/alarms.c'

SABOTAGENS = [
    {'id': 'X1', 'o_que': 'o maximo vira >= (alarma no limite exato)',
     'arquivo': ALA, 'espera': 'C-B3: VO2 acima do maximo',
     'de': '           v > (float)hmbl.settings.Alarms[r->var].max) {\n',
     'para': '           v >= (float)hmbl.settings.Alarms[r->var].max) {\n'},
    {'id': 'X2', 'o_que': 'o minimo vira <= (alarma no limite exato)',
     'arquivo': ALA, 'espera': 'C-B3: VO2 igual ao minimo',
     'de': '           v < (float)hmbl.settings.Alarms[r->var].min) {\n',
     'para': '           v <= (float)hmbl.settings.Alarms[r->var].min) {\n'},
    {'id': 'X3', 'o_que': 'o RQ deixa de ser julgado em centesimos',
     'arquivo': ALA, 'espera': 'C-B3: o limite do RQ',
     'de': '    case RQ:    return hmbl.sensorData.RQ * 100.0f;\n',
     'para': '    case RQ:    return hmbl.sensorData.RQ;\n'},
    {'id': 'X4', 'o_que': 'o maximo mostra a mensagem do minimo',
     'arquivo': ALA, 'espera': 'C-B3: VO2 acima do maximo',
     'de': '            if(r->prio > best) { best = r->prio; msg = r->highMsg; valid = true; }\n',
     'para': '            if(r->prio > best) { best = r->prio; msg = r->lowMsg; valid = true; }\n'},
]
