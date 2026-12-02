#!/usr/bin/env python3
"""
O emulador do MAG (emulador-mag.py) falando com o kit SO pelo cabo do ST-LINK.

    python tools/mag-por-swd.py --elf CAMINHO/HM_BL.elf [--fr 12] [--dura 600]

Para quando nao ha cabo na CN2 nem adaptador no CN1. Nao muda o firmware: o PC
le e escreve a RAM com o programa rodando (OpenOCD do CubeIDE, sem parar o
nucleo).

  MAG -> kit   os bytes do emulador sao gravados em s_fila (magRx.c) e depois o
               s_escreve anda, na mesma ordem do produtor do firmware.
  kit -> MAG   os bytes NAO sao vistos: o comando e DEDUZIDO do s_estado e do
               s_falhasEnvio (mag.c), ja que sem CN2 todo envio conta como falha.

NAO PROVA: UART4, CN1, USB, e que bytes o kit transmite. Prova do magRx para
dentro: drenagem no laco, leitor, sensor, tela e gravacao do exame.

EXIGE o build DEMO=0 MAG_USB=1 (o simbolo s_magLigado): nele a UART4 nao sobe e
a fila nao tem outro produtor. A CN2 tem de estar DESLIGADA, senao ela tambem
escreve na fila. Antes de escrever, confere que a flash do kit e a deste ELF:
endereco de outro build gravaria por cima de outra variavel.
"""
import argparse
import glob
import importlib.util
import os
import re
import socket
import struct
import subprocess
import sys
import tempfile
import time

AQUI = os.path.dirname(os.path.abspath(__file__))
TAM_FILA = 1024                       # MAG_RX_TAM
OCIOSO, CALIBRANDO, PRONTO, EM_EXAME = 0, 1, 2, 3   # magEstado_t


def acha(padrao):
    r = sorted(glob.glob(padrao))
    if not r:
        sys.exit('nao achei ' + padrao)
    return r[-1]


PLUG = 'C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/'
GNU = PLUG + 'com.st.stm32cube.ide.mcu.externaltools.gnu-tools*/tools/bin/arm-none-eabi-'


def simbolos(elf):
    """Endereco por (nome, arquivo), com o arquivo tirado do -l."""
    s = subprocess.run([acha(GNU + 'nm.exe'), '-l', elf], capture_output=True, text=True).stdout
    d = {}
    for lin in s.splitlines():
        m = re.match(r'([0-9a-f]{8}) \w (\S+)(?:\t.*?([^/\\]+):\d+)?$', lin.strip())
        if m:
            d[(m.group(2), m.group(3))] = int(m.group(1), 16)
    return d


class OpenOcd:
    def __init__(self):
        exe = acha(PLUG + '*externaltools.openocd.win32*/tools/bin/openocd.exe')
        scr = acha(PLUG + '*mcu.debug.openocd_*/resources/openocd/st_scripts')
        self.log = os.path.join(tempfile.gettempdir(), 'mag-por-swd-openocd.log')
        self.p = subprocess.Popen(
            [exe, '-s', scr, '-f', 'interface/stlink-dap.cfg', '-c', 'transport select dapdirect_swd',
             '-f', 'target/stm32u5x.cfg', '-c', 'gdb_port disabled; telnet_port disabled; tcl_port 6666'],
            stdout=open(self.log, 'w'), stderr=subprocess.STDOUT)
        for _ in range(60):
            if self.p.poll() is not None:
                break
            try:
                self.s = socket.create_connection(('127.0.0.1', 6666), 1)
                self.s.settimeout(10)
                return
            except OSError:
                time.sleep(0.25)
        self.p.kill()
        sys.exit('o OpenOCD nao subiu:\n' + open(self.log).read()[-1500:])

    def cmd(self, t):
        """Com nova tentativa: em 01/12/2026 uma leitura falhou no meio de um exame
        ("Fail reading CTRL/STAT") e derrubou o emulador. Ler de novo e gravar o
        mesmo valor no mesmo endereco nao mudam nada."""
        for i in range(5):
            try:
                return self._cmd(t)
            except RuntimeError:
                if i == 4 or 'memory' not in t:
                    raise
                time.sleep(0.2)

    def _cmd(self, t):
        self.s.sendall(t.encode() + b'\x1a')
        b = b''
        while not b.endswith(b'\x1a'):
            x = self.s.recv(65536)
            if not x:
                raise RuntimeError('o OpenOCD fechou a conexao')
            b += x
        r = b[:-1].decode(errors='replace')
        if 'rror' in r or 'ailed' in r:
            raise RuntimeError('%s -> %s' % (t[:80], r))
        return r

    def le(self, end, bits, n=1):
        v = [int(x, 16) for x in self.cmd('read_memory 0x%x %d %d' % (end, bits, n)).split()]
        if len(v) != n:
            raise RuntimeError('leitura curta em 0x%x' % end)
        return v

    def grava(self, end, bits, vals):
        self.cmd('write_memory 0x%x %d {%s}' % (end, bits, ' '.join(hex(v) for v in vals)))

    def fecha(self):
        try:
            self.s.sendall(b'shutdown\x1a')
            self.p.wait(5)
        except Exception:
            self.p.kill()


def confere_flash(o, elf, sim):
    """A flash do kit e a do ELF? Compara o vetor e o codigo da fila."""
    with tempfile.TemporaryDirectory() as d:
        b = os.path.join(d, 'f.bin')
        subprocess.run([acha(GNU + 'objcopy.exe'), '-O', 'binary', '-j', '.isr_vector', '-j', '.text', elf, b],
                       check=True)
        dados = open(b, 'rb').read()
    for off in (0, (sim[('magRxPoe', 'magRx.c')] & ~3) - 0x08000000,
                (sim[('magUartDrena', 'mag_uart.c')] & ~3) - 0x08000000, len(dados) // 2 & ~3):
        esp = list(struct.unpack_from('<64I', dados, off))
        if o.le(0x08000000 + off, 32, 64) != esp:
            o.fecha()
            sys.exit('a flash do kit NAO e a deste ELF (0x%x). Nada foi escrito.' % (0x08000000 + off))


class Kit:
    def __init__(self, o, sim):
        self.o = o
        def e(nome, arq):
            if (nome, arq) not in sim:
                o.fecha(); sys.exit('%s (%s) nao esta no ELF' % (nome, arq))
            return sim[(nome, arq)]
        self.fila, self.esc, self.ler = (e(n, 'magRx.c') for n in ('s_fila', 's_escreve', 's_le'))
        self.est, self.falhas, self.livres, self.recusas = (
            e(n, 'mag.c') for n in ('s_estado', 's_falhasEnvio', 's_livres', 's_recusas'))
        self.cont = e('s_cont', 'magProto.c')

    def poe(self, bs):
        """Mesma ordem do firmware: posicoes primeiro, indice depois. Se nao
        couber inteiro, nada entra (meio quadro sem marca de corte viraria
        outro quadro)."""
        esc, ler = self.o.le(self.esc, 16)[0], self.o.le(self.ler, 16)[0]
        livre = (ler - esc - 1) % TAM_FILA
        if len(bs) > livre:
            return False
        pos = esc
        resto = list(bs)
        while resto:
            k = min(len(resto), TAM_FILA - pos)
            self.o.grava(self.fila + 2 * pos, 16, resto[:k])
            resto, pos = resto[k:], (pos + k) % TAM_FILA
        self.o.grava(self.esc, 16, [pos])
        return True

    def estado(self):
        # duas leituras com o nucleo rodando: o kit pode mudar no meio, e o par
        # torto vira comando perdido ou inventado. So vale o par repetido.
        ant = None
        while True:
            par = (self.o.le(self.est, 8)[0], self.o.le(self.falhas, 32)[0])
            if par == ant:
                return par
            ant = par

    def contagem(self):
        return self.o.le(self.cont, 32, 6)


def deduz(ea, fa, e, f):
    """Comandos que o kit mandou entre duas leituras, pela ordem possivel."""
    if f == fa and e == ea:
        return []
    if ea == EM_EXAME and e == EM_EXAME and f > fa:
        return [0xCF, 0xCB]           # encerrou e recomecou entre duas leituras
    c = []
    # sem envio novo, sair do exame e o kit obedecendo a recusa, e nao um 0xCF
    if ea == EM_EXAME and e != EM_EXAME and f > fa:
        c.append(0xCF)
    if e == CALIBRANDO and f > fa:
        c.append(0xC1)
    if e == EM_EXAME and ea != EM_EXAME and f > fa:
        c.append(0xCB)
    return c


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--elf', required=True)
    ap.add_argument('--fr', type=float, default=12.0)
    ap.add_argument('--autocal', type=float, default=30.0)
    ap.add_argument('--zeramento', type=float, default=5.0)
    ap.add_argument('--co2-frio', type=float, default=0.0)
    ap.add_argument('--dura', type=float, default=0.0, help='segundos; 0 = ate Ctrl+C')
    ap.add_argument('--so-um-quadro', action='store_true',
                    help='manda um quadro de exame, confere os contadores e sai')
    a = ap.parse_args()

    spec = importlib.util.spec_from_file_location('emulador', os.path.join(AQUI, 'emulador-mag.py'))
    emu = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(emu)

    sim = simbolos(a.elf)
    if not any(n == 's_magLigado' for n, _ in sim):
        sys.exit('este ELF nao e do build MAG_USB=1 (falta s_magLigado)')
    o = OpenOcd()
    try:
        confere_flash(o, a.elf, sim)
        k = Kit(o, sim)
        mag = emu.MagEmulado(fr=a.fr, autocal_s=a.autocal, zeramento_s=a.zeramento, co2_frio_s=a.co2_frio)
        t0 = time.monotonic()
        agora = lambda: time.monotonic() - t0

        def diz(t):
            print('%s %8.2f  %s' % (time.strftime('%H:%M:%S'), agora(), t), flush=True)

        if a.so_um_quadro:
            antes = k.contagem()
            ok = k.poe(mag._quadro(0.0))
            time.sleep(0.5)
            depois = k.contagem()
            print('entrou na fila:', ok, ' quadros/vvm/recusados/cortados/respostas/descartados:',
                  antes, '->', depois)
            return

        ea, fa = k.estado()
        diz('ligado. estado do kit %d, envios %d, contagem %s' % (ea, fa, k.contagem()))
        if ea == 3:            # EM_EXAME: religado no meio de um exame
            mag.recebe(0xCB, agora())
            diz('kit ja em exame: o emulador continua o exame')
        while a.dura == 0.0 or agora() < a.dura:
            e, f = k.estado()
            for c in deduz(ea, fa, e, f):
                diz('kit -> %02X (estado %d->%d, envios %d->%d)' % (c, ea, e, fa, f))
                r = mag.recebe(c, agora())
                if r:
                    diz('MAG -> %s  %s' % (r.hex(' '), 'ok' if k.poe(r) else 'FILA CHEIA'))
            ea, fa = e, f
            r = mag.tique(agora())
            if r:
                ok = k.poe(r)
                txt = r[1:-2].decode('ascii', 'replace') if r[0] == 3 else r[-12:].hex(' ')
                diz('MAG => %s  %s  contagem %s' % (txt, 'ok' if ok else 'FILA CHEIA', k.contagem()))
            time.sleep(0.05)
    except KeyboardInterrupt:
        pass
    finally:
        o.fecha()


if __name__ == '__main__':
    main()
