# Controles negativos do protocolo B01.40 do MAG (26/11/2026): fila (magRx.c),
# leitor (magProto.c), backend (magSensor.c) e respostas (mag.c).
# Uso: python tools/controle-negativo.py tools/controles/mag-b0140.py
#
# SEM CASO: a interrupcao da UART4 (mag_uart.c), que descarta byte com erro e
# poe o corte. O simulador nao compila mag_uart.c; isso so a bancada mostra.
APP = 'HM_BL/Application/App/'
ESP = 'MAG B01.40:'

SABOTAGENS = [
    {'id': 'M1', 'o_que': 'campo inteiro (t, FC, FR) aceita qualquer caractere',
     'arquivo': APP + 'magProto.c', 'espera': ESP,
     'de': "        if(s[i] < '0' || s[i] > '9') return false;\n        v = v * 10u",
     'para': "        v = v * 10u"},
    {'id': 'M2', 'o_que': 'numero com quatro casas e aceito',
     'arquivo': APP + 'magProto.c', 'espera': ESP,
     'de': 'if(++dFrac > 3u) return false;',
     'para': 'if(++dFrac > 4u) return false;'},
    {'id': 'M3', 'o_que': 'o corte nao descarta o quadro em curso',
     'arquivo': APP + 'magProto.c', 'espera': ESP,
     'de': '        s_estado = ESPERA;\n        s_n = 0u;\n        return;\n    }\n\n    if(ehInicio(c))',
     'para': '        return;\n    }\n\n    if(ehInicio(c))'},
    {'id': 'M4', 'o_que': 'o backend entrega VO2 em L/min, sem converter',
     'arquivo': APP + 'magSensor.c', 'espera': ESP,
     'de': '    r->VO2   = (float)q->vo2_mLmin;',
     'para': '    r->VO2   = (float)q->vo2_mLmin / 1000.0f;'},
    {'id': 'M5', 'o_que': 'CO2 0.00 passa como medida',
     'arquivo': APP + 'magSensor.c', 'espera': ESP,
     'de': '    r->fault = (q->co2_mpct <= 0)   ||',
     'para': '    r->fault = (0)   ||'},
    {'id': 'M6', 'o_que': 'fila cheia nao marca o buraco',
     'arquivo': APP + 'magRx.c', 'espera': ESP,
     'de': '        if(s_perdidos != UINT32_MAX) s_perdidos++;\n        s_corteDevido = 1u;\n    }\n}',
     'para': '        if(s_perdidos != UINT32_MAX) s_perdidos++;\n    }\n}'},
    {'id': 'M7', 'o_que': 'Gascal fase 1 concluida (0xD2 "1") conta como recusa',
     'arquivo': APP + 'mag.c', 'espera': ESP,
     'de': '    return codigo == MAG_ECO(MAG_CMD_AQUECE)     ||',
     'para': '    return codigo == 0xD2u || codigo == MAG_ECO(MAG_CMD_AQUECE)     ||'},
    {'id': 'M8', 'o_que': 'inicio novo no meio de um quadro nao recomeca',
     'arquivo': APP + 'magProto.c', 'espera': ESP,
     'de': '    if(ehInicio(c)) {',
     'para': '    if(ehInicio(c) && s_estado == ESPERA) {'},
    {'id': 'M9', 'o_que': 'casas que faltam nao sao completadas ("0.5" vira 5)',
     'arquivo': APP + 'magProto.c', 'espera': ESP,
     'de': '    while(dFrac < 3u) { frac *= 10; dFrac++; }',
     'para': ''},
]
