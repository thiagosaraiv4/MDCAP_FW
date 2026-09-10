# -*- coding: utf-8 -*-
"""
Forja um settings.bin VALIDO, com o tema que se quiser.

Existe para reproduzir o achado A-01 da auditoria de 10/09/2026 pelo caminho de
PRODUCAO -- o settingsStoreLoad() lendo do disco --, e nao pelo HM_BL_THEME, que
chama themeSet() antes do main_app() e por isso esconde o defeito.

O registro e o settingsRecord_t de 24 bytes do settingsStore.c, com o CRC-32
refletido (0xEDB88320, inicio 0xFFFFFFFF, xor final) -- o mesmo do crc32.c,
que e o do zlib. Conferido byte a byte contra um settings.bin gravado pelo
proprio simulador.

Uso:
    python forja-settings.py <pasta> <tema>      tema: 0 ardosia, 1 claro, 2 contraste

Depois, rodar o simulador em modo NORMAL (sem HM_BL_NAVTEST, HM_BL_SHOTS,
HM_BL_LANG nem HM_BL_THEME, que desligam a persistencia) com HM_BL_EXAMS=<pasta>.
Assim o settings.bin do AppData do desenvolvedor nao e tocado.
"""
import os
import struct
import sys
import zlib

if len(sys.argv) != 3:
    sys.exit(__doc__)

pasta, tema = sys.argv[1], int(sys.argv[2])
os.makedirs(pasta, exist_ok=True)

#                         magic       ver size idiom data hora vol brilho tema amostra media pad
corpo = struct.pack('<IHHBBBBBBHHH', 0x4D444353, 1, 24, 0, 0, 1, 50, 70, tema, 10, 5, 0)
registro = corpo + struct.pack('<I', zlib.crc32(corpo) & 0xFFFFFFFF)
assert len(registro) == 24

caminho = os.path.join(pasta, 'settings.bin')
with open(caminho, 'wb') as f:
    f.write(registro)
print('%s  tema=%d  crc=%08x' % (caminho, tema, zlib.crc32(corpo) & 0xFFFFFFFF))
