#!/usr/bin/env python3
"""
Autoteste das ferramentas de controle negativo, SEM simulador e sem compilar.

    python tools/autoteste-controles.py

Confere:
  1. aplica() (a troca comum ao controle-negativo.py e ao
     controle-negativo-toque.py): para TODA sabotagem de tools/controles/,
     inclusive as do toque real, a troca muda os bytes com o arquivo em LF e
     em CRLF, e devolve o arquivo na mesma quebra de linha; e uma ancora de
     duas linhas casa num arquivo CRLF (o defeito de 08/10/2026).
  2. a linha de base do controle-negativo.py: com uma bateria falsa que
     devolve uma falha ('R-5: x'), main() sai com 1 ANTES de gravar qualquer
     sabotagem; sem registro, idem; com a bateria limpa, segue adiante.
  3. o controle-negativo-toque.py aborta com id inexistente sem gravar nada.

Nada e gravado na arvore: grava() e substituida por uma que acusa a chamada.
Sai com 0 se tudo passou; 1 se algo falhou.
"""
import contextlib
import glob
import importlib.util
import io
import os
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(AQUI)


def carrega(nome, caminho):
    spec = importlib.util.spec_from_file_location(nome, caminho)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


cn = carrega('controle_negativo', os.path.join(AQUI, 'controle-negativo.py'))
ct = carrega('controle_negativo_toque', os.path.join(AQUI, 'controle-negativo-toque.py'))

erros = []


def confere(cond, msg):
    if not cond:
        erros.append(msg)
        print('  ERRO: ' + msg)


# ---------------------------------------------------------------- 1. aplica()
print('1. aplica() em LF e CRLF')
# o defeito de 08/10: ancora de duas linhas em arquivo CRLF
crlf = b'int a;\r\nint b;\r\nint c;\r\n'
r = cn.aplica(crlf, 'int a;\nint b;', 'int a;\nint z;')
confere(r == b'int a;\r\nint z;\r\nint c;\r\n', 'ancora de duas linhas em CRLF: %r' % (r,))
confere(cn.aplica(crlf, 'nao existe', 'x') is None, 'ancora ausente devia dar None')
confere(cn.aplica(crlf, 'int a;', 'int a;') is None, 'troca identica devia dar None')

n_toque = n_total = 0
for f in sorted(glob.glob(os.path.join(AQUI, 'controles', '*.py'))):
    mod = carrega('controles', f)
    toque = hasattr(mod, 'MODO')
    for s in getattr(mod, 'SABOTAGENS', []):
        n_total += 1
        n_toque += toque
        nome = '%s %s' % (os.path.basename(f), s['id'])
        dados = open(os.path.join(RAIZ, s['arquivo']), 'rb').read()
        lf = cn.normaliza(dados)[0].encode('utf-8')
        versoes = {'LF': lf, 'CRLF': lf.replace(b'\n', b'\r\n')}
        for eol, d in versoes.items():
            novo = cn.aplica(d, s['de'], s['para'])
            if novo is None or novo == d:
                confere(False, '%s: a troca nao muda os bytes em %s' % (nome, eol))
                continue
            if eol == 'CRLF':
                confere(novo.count(b'\n') == novo.count(b'\r\n'),
                        '%s: o resultado em CRLF tem LF solto' % nome)
            else:
                confere(b'\r\n' not in novo, '%s: o resultado em LF ganhou CRLF' % nome)
confere(n_toque > 0, 'nenhuma sabotagem de toque (arquivo com MODO) foi achada')
print('   %d sabotagem(ns), %d do toque real, cada uma em LF e em CRLF' % (n_total, n_toque))


# ------------------------------------------------- 2. linha de base da bateria
print('2. linha de base do controle-negativo.py')


class Gravou(Exception):
    pass


def grava_proibido(p, dados):
    raise Gravou(p)


def roda_main(mod, argv, falsos):
    """Roda mod.main() com funcoes trocadas; devolve (codigo, saida, gravou)."""
    guardado = {k: getattr(mod, k) for k in falsos}
    argv_antes = sys.argv
    buf = io.StringIO()
    codigo, gravou = None, False
    try:
        for k, v in falsos.items():
            setattr(mod, k, v)
        sys.argv = argv
        with contextlib.redirect_stdout(buf):
            try:
                mod.main()
                codigo = 0
            except SystemExit as e:
                codigo = e.code if isinstance(e.code, int) else 1
                if not isinstance(e.code, int) and e.code is not None:
                    buf.write(str(e.code) + '\n')
            except Gravou:
                gravou = True
    finally:
        for k, v in guardado.items():
            setattr(mod, k, v)
        sys.argv = argv_antes
    return codigo, buf.getvalue(), gravou


ctrl = os.path.join(AQUI, 'controles', 'r5.py')
argv = ['controle-negativo.py', ctrl]
constroi_ok = lambda: (True, 'ligado: falso')

cod, saida, gravou = roda_main(cn, argv, {'constroi': constroi_ok, 'grava': grava_proibido,
                                          'bateria': lambda: (10, ['R-5: x'])})
confere(cod == 1, 'bateria com falha: saida %r, esperava 1' % cod)
confere(not gravou, 'bateria com falha: gravou sabotagem antes de sair')
confere('R-5: x' in saida, 'bateria com falha: a falha nao foi listada')

cod, saida, gravou = roda_main(cn, argv, {'constroi': constroi_ok, 'grava': grava_proibido,
                                          'bateria': lambda: (None, [])})
confere(cod == 1, 'bateria sem registro: saida %r, esperava 1' % cod)
confere(not gravou, 'bateria sem registro: gravou sabotagem antes de sair')

cod, saida, gravou = roda_main(cn, argv, {'constroi': lambda: (False, 'erro falso'), 'grava': grava_proibido,
                                          'bateria': lambda: (10, [])})
confere(cod == 1 and not gravou, 'build limpo sem compilar: saida %r, gravou %r' % (cod, gravou))

# controle positivo: com a bateria limpa ele passa da linha de base e tenta sabotar
cod, saida, gravou = roda_main(cn, argv, {'constroi': constroi_ok, 'grava': grava_proibido,
                                          'bateria': lambda: (10, [])})
confere(gravou, 'bateria limpa: nao chegou a sabotar (saida %r)\n%s' % (cod, saida))


# --------------------------------------------------- 3. id inexistente no toque
print('3. id inexistente no controle-negativo-toque.py')
cg = ct.cn
guardado = cg.grava
try:
    cg.grava = grava_proibido
    cod, saida, gravou = roda_main(ct, ['controle-negativo-toque.py',
                                        os.path.join(AQUI, 'controles', 'nota-toque.py'), 'N99'], {})
finally:
    cg.grava = guardado
confere(cod == 1 and not gravou and 'N99' in saida,
        'id inexistente: saida %r, gravou %r, texto %r' % (cod, gravou, saida.strip()))

print('autoteste: %s' % ('OK' if not erros else '%d erro(s)' % len(erros)))
sys.exit(1 if erros else 0)
