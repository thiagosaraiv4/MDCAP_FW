# Controles negativos dos testes de unidade (PEN-065, 03/12/2026): uma
# sabotagem por vez no modulo, tools/unit.sh, e a suite tem de sair FALHOU.
# Restaura o arquivo byte a byte depois de cada uma.
# Uso, da raiz do projeto: python tools/unit-controle-negativo.py
# Fica fora de tools/controles/: la o --ancoras importa todo .py, e este roda
# as sabotagens ao ser importado (aconteceu em 03/12/2026; todas restauradas).
import io, os, subprocess
R = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
APP = os.path.join(R, 'HM_BL', 'Application', 'App')
SAB = [
    ('U1 Weir 1,106 -> 1,107', os.path.join(APP, r'sensors.c'), '1.106f * vco2', '1.107f * vco2', 'sensors'),
    ('U2 sem arredondar o carboidrato', os.path.join(APP, r'substrates.c'), 's.cho = (int)((eCho / (eCho + eFat)) * 100.0f + 0.5f);', 's.cho = (int)((eCho / (eCho + eFat)) * 100.0f);', 'substrates'),
    ('U3 aceita quatro casas', os.path.join(APP, r'magProto.c'), 'if(++dFrac > 3u) return false;', 'if(++dFrac > 4u) return false;', 'magproto'),
    ('U4 repetido volta a ser quadro', os.path.join(APP, r'sensors.c'), 'if(haveSeq && r.seq == lastSeq) {', 'if(false) {', 'sensors'),
    # U5 antiga (campos < 8u) passou verde: com 8 campos o nono indice fica sem
    # inicializar e o lixo derruba o quadro por outro caminho. Trocada por esta.
    ('U5 aceita dez campos, lendo os nove primeiros', os.path.join(APP, r'magProto.c'), 'if(campos >= 9u) return false;', 'if(campos >= 9u) break;', 'magproto'),
    ('U6 proteina sem o fator calorico', os.path.join(APP, r'substrates.c'), 'const float eProt = nG * SUBST_PROT_O2_L_PER_GN * SUBST_PROT_KCAL_PER_L_O2;', 'const float eProt = nG * SUBST_PROT_O2_L_PER_GN * 4.0f;', 'substrates'),
    ('U7 fault volta a ser aplicado', os.path.join(APP, r'sensors.c'), 'ultimaLeituraAceita = ultimaLeituraFinita && !r.fault;', 'ultimaLeituraAceita = ultimaLeituraFinita;', 'sensors'),
]
for nome, arq, de, para, suite in SAB:
    orig = io.open(arq, 'rb').read()
    assert orig.count(de.encode()) == 1, (nome, orig.count(de.encode()))
    try:
        io.open(arq, 'wb').write(orig.replace(de.encode(), para.encode()))
        r = subprocess.run(['sh', 'tools/unit.sh'], cwd=R, capture_output=True, text=True)
        linha = [l for l in r.stdout.splitlines() if (' ' + suite + ':') in l]
        pego = bool(linha) and linha[0].startswith('FALHOU')
        print(('PEGO     ' if pego else 'PASSOU VERDE ') + nome + ' | ' + (linha[0] if linha else r.stdout[-200:]))
    finally:
        io.open(arq, 'wb').write(orig)
    assert io.open(arq, 'rb').read() == orig
print('restaurado')
