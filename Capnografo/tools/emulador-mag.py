#!/usr/bin/env python3
"""
Emulador do MAG (protocolo B01.40) no PC, para a bancada SEM o analisador.

    python tools/emulador-mag.py --porta COM7            # fala pelo adaptador
    python tools/emulador-mag.py --porta COM7 --fr 6     # respiracao lenta
    python tools/emulador-mag.py --teste                 # confere contra o nosso leitor

DUAS LIGACOES, o emulador e o mesmo nas duas:

1) SEM FIO NENHUM, pela CN2 (desde 27/11/2026): gravar o firmware de bancada
   `make clean && make DEMO=0 MAG_USB=1`, ligar o cabo USB na CN2 e passar a
   porta COM que ela cria em --porta. A CN2 vira o fio do MAG; a UART4 fica
   desligada. Prova o fluxo e a tela; NAO prova a UART4 nem os pinos do CN1.

2) PELO FIO, o caminho do produto: adaptador USB-serial de 3,3 V no CN1 do kit. TX do adaptador no pino
18 (PC11, RX do kit), RX do adaptador no pino 16 (PC10, TX do kit), terra em
qualquer pino IMPAR. 115200 8N1. O firmware tem de ser o DEMO=0 (no DEMO=1 o
sensor e a cenografia, e os quadros sao lidos e ignorados).

O QUE ELE FAZ, pelo documento B01.40 (D:\\arquivo-capnografo\\mag4\\):
  0xA0 estado     -> 0xB0 + estado      0xAE -> 0xBE "C0140"   0xAF -> 0xBF serie
  0xC0 aquece     -> 0xD0 "0"; ~20 s depois 0xF1 "0"
  0xC1 Autocal    -> 0xD1 "0", linhas de texto, e 0xF1 "0" ao fim (--autocal s)
  0xC4/0xC5       -> nada (o documento diz que nao respondem)
  0xCB exame      -> quadros 0x03, um por respiracao (60/FR s)
  0xCF encerra    -> zeramento (--zeramento s) e 0xF1 "0"; sem exame, 0xF1 "1"
  comando que exige repouso fora dele -> eco + "1" (ocupado)
  CR isolado      -> ignorado          desconhecido -> 0xE0
  'a'..'f', 's'   -> AVISO na tela (comando de fabrica)
  'X'             -> AVISO e para de responder (o MAG iria ao bootloader)

O QUE ELE NAO E: o MAG. Tempos, valores e a forma da recusa do 0xCB/0xCF sao
os do documento ou suposicoes marcadas (ver ESPEC_INTERFACE_MAG4.md, perguntas
ao fornecedor). Serve para ver o fluxo e a tela, nao para validar medida.

--teste: roda uma sessao inteira em tempo virtual (0xAE, 0xA0, 0xC0, 0xC1,
0xC5, 0xCB, 2 min de exame, 0xCF), grava os bytes que o emulador mandou e os
passa pelo leitor do firmware (magRx.c, magProto.c, magSensor.c compilados
com o gcc num programa de 40 linhas, tools/mag-interop.c). Confere quadros,
respostas e valores. Sai com 0 se bate.
"""
import argparse
import math
import os
import subprocess
import sys
import tempfile
import time

IDLE, HEATING, AUTOCAL, DATA_SAMPLE, ZERO_CHAMBER = 0, 1, 2, 5, 16
CR, LF = b'\r', b'\n'


class MagEmulado:
    def __init__(self, fr=12.0, vo2=0.25, rq=0.85, autocal_s=30.0, aquece_s=20.0,
                 zeramento_s=5.0, co2_frio_s=0.0, serie='KK0123', aviso=print):
        self.fr, self.vo2, self.rq = fr, vo2, rq
        self.autocal_s, self.aquece_s, self.zeramento_s = autocal_s, aquece_s, zeramento_s
        self.co2_frio_s, self.serie, self.aviso = co2_frio_s, serie, aviso
        self.estado = IDLE
        self.fim_tarefa = None      # instante em que a tarefa atual termina
        self.inicio_exame = 0.0
        self.prox_quadro = None
        self.k = 0
        self.morto = False          # foi ao "bootloader"
        self.espera_arg = None      # comando com argumento esperando o byte

    # ---- o que chega do host -------------------------------------------------
    def recebe(self, b, agora):
        """Um byte do host. Devolve os bytes de resposta imediata."""
        if self.morto:
            return b''
        if self.espera_arg is not None:
            cmd, self.espera_arg = self.espera_arg, None
            return self._com_argumento(cmd, b, agora)
        if b == 0x0D:
            return b''
        if b == ord('X'):
            self.aviso('!!! recebeu "X": o MAG de verdade iria ao BOOTLOADER. Parando de responder.')
            self.morto = True
            return b''
        if b in b'abcdefs':
            self.aviso('!!! recebeu %r: comando de FABRICA. O host nunca deveria mandar isso.' % chr(b))
            return b''
        if b in (0xAB, 0xC2, 0xC6, 0xC7):
            self.espera_arg = b       # o MAG trava esperando o argumento (secao 3)
            return b''
        return self._comando(b, agora)

    def _eco(self, cmd, texto):
        return bytes([cmd + 0x10]) + texto.encode('ascii') + CR

    def _comando(self, c, agora):
        if c == 0xA0:
            return self._eco(c, str(self.estado))
        if c == 0xA1:
            return self._eco(c, '1' if self.estado == HEATING else '0')
        if c == 0xAE:
            return self._eco(c, 'C0140')
        if c == 0xAF:
            return self._eco(c, self.serie)
        if c in (0xA8, 0xA9):
            return self._eco(c, '243')
        if c == 0xC8:
            return self._eco(c, '0' if self.estado == IDLE else '1')
        if c in (0xC4, 0xC5):
            return b''
        if c in (0xC0, 0xC1, 0xCB, 0xCD):
            if self.estado != IDLE:
                return self._eco(c, '1')
            if c == 0xC0:
                self.estado, self.fim_tarefa = HEATING, agora + self.aquece_s
                return self._eco(c, '0')
            if c == 0xC1:
                self.estado, self.fim_tarefa = AUTOCAL, agora + self.autocal_s
                return self._eco(c, '0') + b'Rep: 3\r\nCounts: 12345.678\r\n'
            self.estado = DATA_SAMPLE
            self.inicio_exame, self.k = agora, 0
            self.prox_quadro = agora + 60.0 / self.fr
            return b''
        if c == 0xCF:
            if self.estado != DATA_SAMPLE:
                return bytes([0xF1]) + b'1' + CR
            self.estado, self.fim_tarefa, self.prox_quadro = ZERO_CHAMBER, agora + self.zeramento_s, None
            return b''
        if c == 0xCE:
            return b''
        return bytes([0xE0]) + CR

    def _com_argumento(self, c, arg, agora):
        if c == 0xAB:
            if arg == ord('1'):
                return b'1G56.38Z-87.01' + CR          # sem eco, como no documento
            return self._eco(c, '$G327.27Z81.33,@G56.38Z87.01') + b' '
        if c == 0xC2:
            return self._eco(c, '0' if arg == ord('0') else '2')
        return self._eco(c, '')

    # ---- o que ele manda sozinho --------------------------------------------
    def tique(self, agora):
        if self.morto:
            return b''
        out = b''
        if self.fim_tarefa is not None and agora >= self.fim_tarefa:
            if self.estado == AUTOCAL:
                out += b'Gain: 1.0021\r\nOffset: -0.013\r\n'
            self.estado, self.fim_tarefa = IDLE, None
            out += bytes([0xF1]) + b'0' + CR
        if self.estado == DATA_SAMPLE and self.prox_quadro is not None and agora >= self.prox_quadro:
            out += self._quadro(agora)
            self.prox_quadro += 60.0 / self.fr
        return out

    def _quadro(self, agora):
        self.k += 1
        t = int(agora - self.inicio_exame)
        osc = math.sin(self.k / 5.0)
        vo2 = self.vo2 * (1.0 + 0.04 * osc)
        vco2 = vo2 * self.rq
        vt = 0.55 + 0.03 * osc
        ve = vt * self.fr
        o2, co2 = 16.84 + 0.1 * osc, 4.82 + 0.05 * osc
        if t < self.co2_frio_s:
            co2 = 0.0
        campos = '%04d;%03d;%.2f;%.2f;%.2f;%.2f;%.2f;%.2f;%03d' % (
            t, 72, vt, vo2, vco2, ve, o2, co2, int(round(self.fr)))
        return b'\x03' + campos.encode('ascii') + CR + LF


# ---------------------------------------------------------------------------
def porta(args):
    import serial
    mag = MagEmulado(fr=args.fr, autocal_s=args.autocal, zeramento_s=args.zeramento,
                     co2_frio_s=args.co2_frio)
    s = serial.Serial(args.porta, 115200, bytesize=8, parity='N', stopbits=1, timeout=0.02)
    print('emulador do MAG B01.40 em %s, 115200 8N1. Ctrl+C para sair.' % args.porta)
    t0 = time.monotonic()
    try:
        while True:
            agora = time.monotonic() - t0
            for b in s.read(64):
                r = mag.recebe(b, agora)
                print('%8.2f  <- %02X   -> %s' % (agora, b, r.hex(' ') if r else '-'))
                if r:
                    s.write(r)
            r = mag.tique(agora)
            if r:
                print('%8.2f  sozinho -> %s' % (agora, r[:24].hex(' ') + (' ...' if len(r) > 24 else '')))
                s.write(r)
    except KeyboardInterrupt:
        pass


def teste():
    aqui = os.path.dirname(os.path.abspath(__file__))
    app = os.path.join(aqui, '..', 'HM_BL', 'Application', 'App')
    avisos = []
    mag = MagEmulado(fr=12.0, autocal_s=30.0, aviso=avisos.append)
    saida = bytearray()
    t = 0.0
    roteiro = [(0.0, 0xAE), (0.5, 0xA0), (1.0, 0xC0), (1.0, 0x0D), (25.0, 0xC1), (26.0, 0xC1),
               (60.0, 0xC5), (60.5, 0xCB), (61.0, 0xA0), (90.0, 0xC1), (180.5, 0xCF), (182.0, 0xA0),
               (200.0, 0xA0), (201.0, 0x77)]
    i = 0
    while t <= 210.0:
        while i < len(roteiro) and roteiro[i][0] <= t:
            saida += mag.recebe(roteiro[i][1], t)
            i += 1
        saida += mag.tique(t)
        t = round(t + 0.05, 2)

    d = tempfile.mkdtemp(prefix='mag-interop-')
    binf = os.path.join(d, 'fluxo.bin')
    open(binf, 'wb').write(bytes(saida))
    exe = os.path.join(d, 'interop.exe')
    gcc = r'C:\Qt\Tools\mingw1310_64\bin\gcc.exe'
    fontes = [os.path.join(aqui, 'mag-interop.c')] + [os.path.join(app, f) for f in ('magRx.c', 'magProto.c', 'magSensor.c')]
    env = dict(os.environ, PATH=os.path.dirname(gcc) + os.pathsep + os.environ.get('PATH', ''))
    r = subprocess.run([gcc, '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', app, '-o', exe] + fontes,
                       capture_output=True, text=True, env=env)
    if r.returncode != 0:
        print('NAO COMPILOU:\n' + r.stdout + r.stderr)
        return 2
    r = subprocess.run([exe, binf], capture_output=True, text=True, env=env)
    print(r.stdout.strip())

    linhas = dict(l.split('=', 1) for l in r.stdout.split() if '=' in l)
    quadros_esperados = 23   # um a cada 5 s, de 65,5 a 175,5 (o 0xCF em 180,5)
    falhas = []
    def confere(cond, o_que):
        print(('  ok   ' if cond else 'FALHA  ') + o_que)
        if not cond:
            falhas.append(o_que)
    confere(int(linhas.get('quadros', -1)) == quadros_esperados,
            'quadros de exame lidos: %s, esperados %d' % (linhas.get('quadros'), quadros_esperados))
    confere(linhas.get('recusados') == '0' and linhas.get('cortados') == '0', 'nenhum quadro recusado nem cortado')
    confere(linhas.get('respostas_seq') == 'BE:C0140,B0:0,D0:0,F1:0,D1:0,D1:1,F1:0,B0:5,D1:1,B0:16,F1:0,B0:0,E0:',
            'respostas e textos na ordem do roteiro: ' + linhas.get('respostas_seq', '?'))
    confere(linhas.get('vo2_ultimo') is not None and 230 <= int(linhas['vo2_ultimo']) <= 270,
            'VO2 do ultimo quadro em mL/min plausivel: %s' % linhas.get('vo2_ultimo'))
    confere(linhas.get('fault') == '0', 'nenhum quadro com fault')
    confere(int(linhas.get('descartados', 0)) > 0, 'o texto da calibracao foi descartado')
    confere(not avisos, 'nenhum aviso de comando de fabrica')
    print('\n%s: %d de 7' % ('BATE' if not falhas else 'NAO BATE', 7 - len(falhas)))
    return 0 if not falhas else 1


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__.split('\n')[1])
    p.add_argument('--porta')
    p.add_argument('--teste', action='store_true')
    p.add_argument('--fr', type=float, default=12.0)
    p.add_argument('--autocal', type=float, default=30.0)
    p.add_argument('--zeramento', type=float, default=5.0)
    p.add_argument('--co2-frio', type=float, default=0.0, dest='co2_frio')
    a = p.parse_args()
    if a.teste:
        sys.exit(teste())
    if not a.porta:
        p.error('diga --porta COMx ou --teste')
    porta(a)
