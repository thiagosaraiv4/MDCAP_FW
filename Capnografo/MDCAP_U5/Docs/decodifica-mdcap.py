"""Decodifica a struct 'mdcap' baixada do alvo.

Os deslocamentos NAO foram calculados a mao: saíram do `ptype /o system_t` do
gdb sobre o proprio .elf, ou seja, do layout que o compilador realmente gerou.
Somar campo a campo aqui daria errado nos buracos de alinhamento -- e o
resultado sairia plausivel, que e o pior tipo de erro.
"""
import struct

D = open('C:/Users/thiag/OneDrive/Documentos/mdcap.bin', 'rb').read()
print('lidos %d bytes' % len(D))
print()

LANG = {0: 'pt', 1: 'en', 2: 'es'}
DATEF = {0: 'dd/mm/aaaa', 1: 'mm/dd/aaaa', 2: 'aaaa-mm-dd'}
HOURF = {0: '24 h', 1: '12 h'}
SEXO = {0: 'nao informado', 1: 'masculino', 2: 'feminino'}


def u8(o):  return D[o]
def u16(o): return struct.unpack_from('<H', D, o)[0]
def u32(o): return struct.unpack_from('<I', D, o)[0]
def f32(o): return struct.unpack_from('<f', D, o)[0]
def txt(o, n): return D[o:o+n].split(b'\x00')[0].decode('latin1')


print('=== AJUSTES GERAIS (offset 118) ===')
print('  idioma            :', LANG.get(u8(118), u8(118)))
print('  formato de data   :', DATEF.get(u8(119), u8(119)))
print('  formato de hora   :', HOURF.get(u8(120), u8(120)))
print('  volume            :', u8(121))
print('  brilho            :', u8(122))
print('  intervalo amostra : %d s' % u16(124))
print('  intervalo media   : %d min' % u16(126))

print()
print('=== MONITORACAO (offset 144) ===')
print('  gravando          :', bool(u8(159)))
print('  tempo decorrido   : %d s' % u32(160))
print('  silenciado        :', bool(u8(164)))
print('  modo de teste     :', u8(156))
print('  tipo de exame     :', u8(157))

print()
print('=== PACIENTE (offset 168) ===')
nome = txt(168, 50)
print('  nome              : %s' % (repr(nome) if nome else '(vazio)'))
print('  nascimento        : %s' % (repr(txt(218, 20)) or '(vazio)'))
print('  sexo              :', SEXO.get(u8(238), u8(238)))
print('  peso / altura     : %d kg / %d cm' % (u16(240), u16(242)))

print()
print('=== SENSORES, valores correntes (offset 0) ===')
print('  EtCO2 %d   SpO2 %d   FR %d   PR %d' % (u16(0), u16(2), u16(8), u16(10)))
print('  REE %.1f   RQ %.2f   VO2 %.1f   VCO2 %.1f'
      % (f32(12), f32(16), f32(20), f32(24)))

print()
print('=== BATERIA (offset 244) e sistema ===')
print('  soc %d%%   volts %d   valido %s'
      % (u32(244), u32(248), bool(u8(244 + 28))))
