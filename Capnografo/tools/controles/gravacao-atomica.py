# Controle negativo de B-4 (revisao de 24/11/2026): a troca do bloco de
# limites no disco do simulador e um passo so. A sabotagem volta o
# "apaga e renomeia" antigo, com a falha entre os dois passos.
# Uso: python tools/controle-negativo.py tools/controles/gravacao-atomica.py
ALS = 'Simulador/alarmStore_sim.cpp'

SABOTAGENS = [
    {'id': 'A1', 'o_que': 'a gravacao dos limites volta a apagar o bloco antes de renomear',
     'arquivo': ALS, 'espera': 'B-4: a troca do bloco de limites que falha',
     'de': '    /* TROCA NUM PASSO SO (revisao de 24/11/2026, B-4). Ate esta data: escrevia\n     * um .tmp, APAGAVA o bloco e so entao renomeava. Uma queda entre os dois\n     * passos, ou o renomear que falha, deixava bloco nenhum, e o arranque\n     * seguinte lia "nunca gravado" em vez de "perdido". O QSaveFile escreve\n     * ao lado e, no commit(), substitui o arquivo de uma vez (MoveFileEx no\n     * Windows): ou fica o bloco velho inteiro, ou o novo. */\n    QSaveFile f(path);\n    if(!f.open(QIODevice::WriteOnly)) return false;\n    if(f.write(reinterpret_cast<const char *>(buf), size) != (qint64)size) {\n        f.cancelWriting();\n        return false;\n    }\n    if(g_falhaTroca) {\n        f.cancelWriting();\n        return false;\n    }\n    return f.commit();\n',
     'para': '    const QString tmp = path + ".tmp";\n    {\n        QFile g(tmp);\n        if(!g.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;\n        if(g.write(reinterpret_cast<const char *>(buf), size) != (qint64)size) return false;\n    }\n    QFile::remove(path);\n    if(g_falhaTroca) return false;\n    return QFile::rename(tmp, path);\n'},
]
