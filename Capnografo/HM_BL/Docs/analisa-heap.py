"""Ate onde o alocador do LVGL chegou, medido no alvo.

O pool vive em .bss, entao nasce ZERADO. Tudo que nao for zero foi tocado.
Mas cuidado com duas armadilhas:

  o TLSF poe um bloco SENTINELA no fim do pool -- entao "ultimo byte nao-zero"
  daria o fim do pool sempre, e nao mediria nada;

  memoria liberada continua suja, entao o que se mede e a marca d'agua do que
  JA FOI usado, e nao o uso corrente. Para dimensionar pool, a marca d'agua e
  justamente o numero certo.

Por isso a analise e por DENSIDADE em blocos, e nao por ultimo byte.
"""
import io

P = 'C:/Users/thiag/OneDrive/Documentos/heap.bin'
d = open(P, 'rb').read()
TOT = len(d)
print('pool lido: %d bytes (%d KB)' % (TOT, TOT // 1024))
assert TOT == 0x80000

BLOCO = 8 * 1024
print()
print('densidade de bytes nao-zero, por bloco de 8 KB:')
print('   offset      KB    nao-zero')
ultimo_cheio = -1
linhas = []
for i in range(0, TOT, BLOCO):
    b = d[i:i + BLOCO]
    nz = sum(1 for x in b if x)
    pct = nz * 100.0 / len(b)
    linhas.append((i, pct, nz))
    if pct > 1.0:
        ultimo_cheio = i

for i, pct, nz in linhas:
    if pct > 0.01 or (ultimo_cheio >= 0 and i <= ultimo_cheio + BLOCO * 2):
        barra = '#' * int(pct / 4)
        print('   0x%06X %6d  %5.1f%% %s' % (i, i // 1024, pct, barra))

print()
ate = ultimo_cheio + BLOCO if ultimo_cheio >= 0 else 0
print('=== leitura ===')
print('  ultimo bloco com uso real  : offset 0x%06X (%d KB)' % (ultimo_cheio, ultimo_cheio // 1024))
print('  marca d agua aproximada    : %d KB de %d KB' % (ate // 1024, TOT // 1024))
print('  folga                      : %d KB (%.0f%% do pool livre)'
      % ((TOT - ate) // 1024, (TOT - ate) * 100.0 / TOT))
print()
prim = next((i for i, x in enumerate(d) if x), None)
ult = next((i for i in range(TOT - 1, -1, -1) if d[i]), None)
print('  primeiro byte nao-zero : 0x%06X' % prim)
print('  ultimo byte nao-zero   : 0x%06X  (%d KB)' % (ult, ult // 1024))
print('  -> se o ultimo estiver colado no fim do pool, e o bloco SENTINELA do')
print('     TLSF, e nao uso real. Por isso a densidade importa mais.')
