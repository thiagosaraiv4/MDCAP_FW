#!/usr/bin/env python3
"""
Mede o desempenho grafico do firmware NA PLACA, pelo cabo do CN8 (SWD), sem
parar o processador e sem desenhar nada na tela.

    python tools/bancada-desempenho.py                     # mede 10 s e imprime
    python tools/bancada-desempenho.py --rotulo "B0 C3" --segundos 20
    python tools/bancada-desempenho.py --zera              # zera os maximos e mede
    python tools/bancada-desempenho.py --estresse 1        # liga o estresse e sai
    python tools/bancada-desempenho.py --estado            # arranque, falta, clock
    python tools/bancada-desempenho.py --tela tela.png     # baixa a tela no ar
    python tools/bancada-desempenho.py --confere           # sem placa: .elf e contas

Faz parte do roteiro HM_BL/Docs/ROTEIRO-BANCADA-1-DEVKIT.md (24/10/2026).

O QUE LE. O `g_perf` (Application/Commons/perf_measure.h) inteiro, duas vezes,
com N segundos entre as leituras. Ele traz o proprio relogio (`tick_ms`, o
HAL_GetTick da ultima volta do laco), entao as taxas saem do tempo DA PLACA, e
nao do tempo de conexao do gravador. E o `last_cl_id` da NemaGFX, de onde sai a
taxa de submissoes da GPU e quanto falta para a numeracao de 24 bits voltar
(R16-05); esse usa o relogio do PC, e a conta diz isso.

DE ONDE SAEM OS ENDERECOS. Do `.elf`, pelo `arm-none-eabi-gdb` (`ptype /o` e
`print &simbolo`), nunca de soma a mao: buraco de alinhamento da resultado
plausivel e errado. O `.elf` tem de ser o do binario gravado. Para pegar o
engano, toda medida le antes o `SystemCoreClock` e para se ele nao der 160 MHz.

BANCADA 2 (11/11/2026). O firmware ganhou contadores no fim do `g_perf`: o
tempo ate o desenho comecar (leiaute e copia entre os buffers), as areas
invalidadas por quadro e os estouros para tela inteira, a espera da GPU e a
duracao das tarefas pesadas das telas. O script os mostra quando o `.elf` os
tem, e segue lendo um `.elf` de antes deles (a base A0, que e a B13). Le tambem
os tres contadores do cache de glifo (`g_ttCacheHits` e companhia), que ja
existiam no binario e nao eram lidos.

COMO LE. `STM32_Programmer_CLI -c port=SWD mode=hotplug -u <end> <bytes> <arq>`:
hotplug, para o processador NAO parar (com `under reset` os contadores
congelam); e o despejo em arquivo binario, e nao o texto do `-r32`, que teria de
ser interpretado.

Nao precisa de nada instalado alem do STM32CubeIDE (gravador e gdb vem nos
plugins dele) e do Pillow, so para o --tela.
"""
import argparse
import csv
import datetime
import glob
import hashlib
import os
import re
import struct
import subprocess
import sys
import tempfile
import time

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ELF_PADRAO = os.path.join(RAIZ, 'HM_BL', 'build', 'HM_BL.elf')
CSV_PADRAO = 'D:/arquivo-capnografo/bancada-2/medidas.csv'

LTDC_L1CFBAR = 0x400168AC        # endereco do framebuffer que o LTDC esta varrendo
LARGURA, ALTURA = 800, 480
CLOCK_ESPERADO = 160000000
ID_GPU_MODULO = 1 << 24          # SUBMISSION_ID_MASK 0xffffff (R16-05)

# Os campos que o script usa. A ordem e os deslocamentos vem do .elf; esta
# lista so diz quais tem de existir.
CAMPOS = ['render_us', 'max_render_us', 'frame_count', 'tick_ms', 'frames',
          'draw_us', 'draw_max_us', 'refr_us', 'refr_max_us', 'glyphs',
          'font_us_sum', 'touch_us', 'touch_max_us', 'stress']
MAXIMOS = ['max_render_us', 'draw_max_us', 'refr_max_us', 'touch_max_us']

# Os da bancada 2. Opcionais: um .elf de antes deles (a base A0) continua
# servindo, e a medida sai sem estas linhas.
CAMPOS_B2 = ['layout_us', 'layout_max_us', 'pre_us', 'pre_max_us', 'sync_px',
             'sync_px_max', 'inv_calls', 'inv_areas', 'inv_areas_max',
             'inv_overflow', 'full_frames', 'draw_px_sum', 'gpu_waits',
             'gpu_wait_us_sum', 'gpu_wait_max_us', 'charts_us', 'charts_max_us',
             'cal_us', 'cal_max_us', 'best_us', 'best_max_us']
MAXIMOS_B2 = ['layout_max_us', 'pre_max_us', 'sync_px_max', 'inv_areas_max',
              'gpu_wait_max_us', 'charts_max_us', 'cal_max_us', 'best_max_us']
CACHE_GLIFO = ['g_ttCacheHits', 'g_ttCacheMisses', 'g_ttCacheFlushes']

# Criterio do roteiro: em movimento, pelo menos 55 quadros por segundo, e
# nenhum quadro acima de 33 ms.
CRITERIO_FPS = 55.0
CRITERIO_PIOR_MS = 33.0


def falha(msg):
    sys.exit('bancada-desempenho: ' + msg)


# ----------------------------------------------------------------- ferramentas
def acha(nome, padrao):
    """O caminho do plugin traz a versao no nome e muda a cada instalacao. Com
    duas versoes, a ordenacao fica com a maior, como nos GRAVAR-*.bat."""
    achados = sorted(glob.glob(padrao, recursive=True))
    if not achados:
        falha('nao achei o %s em %s' % (nome, padrao))
    return achados[-1]


def gravador(arg):
    if arg:
        return arg
    if os.environ.get('HM_BL_PROG'):
        return os.environ['HM_BL_PROG']
    return acha('STM32_Programmer_CLI.exe', 'C:/ST/**/STM32_Programmer_CLI.exe')


def gdb():
    return acha('arm-none-eabi-gdb.exe', 'C:/ST/**/*gnu-tools-for-stm32*/tools/bin/arm-none-eabi-gdb.exe')


# ------------------------------------------------------------------- o .elf
def layout(elf):
    """Deslocamentos do perf_metrics_t e enderecos dos simbolos, do .elf."""
    if not os.path.isfile(elf):
        falha('nao achei o .elf: ' + elf)
    simbolos = ['g_perf', 'last_cl_id', 'SystemCoreClock', 'g_bootStep',
                'g_falta', 'g_gpu2dErro', 'FB1', 'FB2'] + CACHE_GLIFO
    cmd = [gdb(), '-batch', '-nx', '-ex', 'ptype /o perf_metrics_t',
           '-ex', 'print sizeof(perf_metrics_t)']
    for s in simbolos:
        cmd += ['-ex', 'print &' + s]
    r = subprocess.run(cmd + [elf], capture_output=True, text=True)
    saida = r.stdout + r.stderr

    campos = {}
    for m in re.finditer(r'/\*\s*(\d+)\s*\|\s*(\d+)\s*\*/\s*(?:volatile\s+)?uint32_t\s+(\w+);', saida):
        desl, tam, nome = int(m.group(1)), int(m.group(2)), m.group(3)
        if tam != 4:
            falha('campo %s com %d bytes: o script le de 4 em 4' % (nome, tam))
        campos[nome] = desl
    faltam = [c for c in CAMPOS if c not in campos]
    if faltam:
        falha('o .elf nao tem os campos %s no perf_metrics_t: e um binario de antes '
              'da instrumentacao de 24/10/2026?' % ', '.join(faltam))
    m = re.search(r'\$1 = (\d+)', saida)
    tamanho = int(m.group(1)) if m else 0
    if tamanho != 4 * len(campos) or sorted(campos.values()) != list(range(0, tamanho, 4)):
        falha('perf_metrics_t com %d bytes e %d campos: nao e so de uint32_t sem buraco'
              % (tamanho, len(campos)))

    enderecos = {}
    for s in simbolos:
        m = re.search(r'\(.*?\)\s*(0x[0-9a-fA-F]+)\s*<' + re.escape(s) + r'>', saida)
        if m:
            enderecos[s] = int(m.group(1), 16)
    if 'g_perf' not in enderecos:
        falha('o gdb nao achou o g_perf no .elf:\n' + saida[-800:])
    return campos, tamanho, enderecos


def sha1_curto(caminho):
    return hashlib.sha1(open(caminho, 'rb').read()).hexdigest()[:8]


# ------------------------------------------------------------------- a placa
class Placa:
    def __init__(self, prog):
        self.prog = prog
        self.tmp = tempfile.mkdtemp(prefix='hmbl-bancada-')

    def _roda(self, args):
        r = subprocess.run([self.prog, '-c', 'port=SWD', 'mode=hotplug'] + args,
                           capture_output=True, text=True)
        if r.returncode != 0:
            falha('o gravador falhou (codigo %d). Cabo no CN8? SW1 em "Internal '
                  'Flash"?\n%s' % (r.returncode, (r.stdout + r.stderr)[-1200:]))
        return r.stdout

    def le(self, endereco, tamanho):
        arq = os.path.join(self.tmp, 'le-%08x.bin' % endereco)
        if os.path.exists(arq):
            os.remove(arq)
        self._roda(['-u', '0x%08X' % endereco, str(tamanho), arq])
        if not os.path.isfile(arq) or os.path.getsize(arq) != tamanho:
            falha('a leitura de %d bytes em 0x%08X nao veio inteira' % (tamanho, endereco))
        return open(arq, 'rb').read()

    def le32(self, endereco):
        return struct.unpack('<I', self.le(endereco, 4))[0]

    def escreve32(self, endereco, valor):
        self._roda(['-w32', '0x%08X' % endereco, '0x%08X' % (valor & 0xFFFFFFFF)])


def amostra(placa, campos, tamanho, enderecos):
    """Uma leitura do g_perf inteiro (traz o tick da placa) e do last_cl_id."""
    bruto = placa.le(enderecos['g_perf'], tamanho)
    a = {nome: struct.unpack_from('<I', bruto, desl)[0] for nome, desl in campos.items()}
    if 'last_cl_id' in enderecos:
        a['cl_id'] = struct.unpack('<i', placa.le(enderecos['last_cl_id'], 4))[0]
        a['pc_s'] = time.time()
    for s in CACHE_GLIFO:
        if s in enderecos:
            a[s] = placa.le32(enderecos[s])
    return a


# ------------------------------------------------------------------- as contas
def contas(a0, a1):
    """Taxas entre duas amostras. Separada da leitura para o --confere testar."""
    r = {}
    dt_ms = (a1['tick_ms'] - a0['tick_ms']) & 0xFFFFFFFF
    if dt_ms == 0:
        falha('o tick_ms nao andou entre as leituras: o processador esta parado, '
              'ou o .elf nao e o gravado')
    d = lambda c: (a1[c] - a0[c]) & 0xFFFFFFFF
    r['intervalo_s'] = dt_ms / 1000.0
    r['quadros_s'] = d('frames') * 1000.0 / dt_ms
    r['voltas_s'] = d('frame_count') * 1000.0 / dt_ms
    r['letras_s'] = d('glyphs') * 1000.0 / dt_ms
    r['fonte_pct'] = d('font_us_sum') / (dt_ms * 1000.0) * 100.0
    r['desenho_ms'] = a1['draw_us'] / 1000.0
    r['desenho_pior_ms'] = a1['draw_max_us'] / 1000.0
    r['quadro_ms'] = a1['refr_us'] / 1000.0
    r['quadro_pior_ms'] = a1['refr_max_us'] / 1000.0
    r['toque_pior_ms'] = a1['touch_max_us'] / 1000.0
    r['laco_pior_ms'] = a1['max_render_us'] / 1000.0
    r['estresse'] = a1['stress']
    if 'cl_id' in a0 and 'cl_id' in a1:
        dcl = (a1['cl_id'] - a0['cl_id']) % ID_GPU_MODULO
        dpc = a1['pc_s'] - a0['pc_s']
        r['gpu_s'] = dcl / dpc if dpc > 0 else 0.0
        r['gpu_volta_h'] = (ID_GPU_MODULO / r['gpu_s'] / 3600.0) if r['gpu_s'] > 0 else None

    # --- bancada 2: so com o .elf que tem os campos ---
    quadros = d('frames')
    if all(c in a1 for c in CAMPOS_B2):
        r['pre_ms'] = a1['pre_us'] / 1000.0
        r['pre_pior_ms'] = a1['pre_max_us'] / 1000.0
        r['leiaute_ms'] = a1['layout_us'] / 1000.0
        r['leiaute_pior_ms'] = a1['layout_max_us'] / 1000.0
        r['copia_px'] = a1['sync_px']
        r['copia_px_pior'] = a1['sync_px_max']
        r['inval_s'] = d('inv_calls') * 1000.0 / dt_ms
        r['areas'] = a1['inv_areas']
        r['areas_pior'] = a1['inv_areas_max']
        r['estouros'] = d('inv_overflow')
        r['tela_inteira'] = d('full_frames')
        # A soma de pixels da a volta em minutos a 60 quadros de tela cheia; a
        # diferenca sem sinal aguenta UMA volta, e o intervalo de medida e curto.
        r['px_quadro'] = (d('draw_px_sum') / quadros) if quadros else 0.0
        r['tela_pct'] = r['px_quadro'] / float(LARGURA * ALTURA) * 100.0
        esperas = d('gpu_waits')
        r['gpu_esperas_s'] = esperas * 1000.0 / dt_ms
        r['gpu_espera_pct'] = d('gpu_wait_us_sum') / (dt_ms * 1000.0) * 100.0
        r['gpu_espera_us'] = (d('gpu_wait_us_sum') / esperas) if esperas else 0.0
        r['gpu_espera_pior_ms'] = a1['gpu_wait_max_us'] / 1000.0
        r['gpu_esperas_quadro'] = (esperas / quadros) if quadros else 0.0
        r['graficos_ms'] = a1['charts_us'] / 1000.0
        r['graficos_pior_ms'] = a1['charts_max_us'] / 1000.0
        r['monit_ms'] = a1['cal_us'] / 1000.0
        r['monit_pior_ms'] = a1['cal_max_us'] / 1000.0
        r['melhores_ms'] = a1['best_us'] / 1000.0
        r['melhores_pior_ms'] = a1['best_max_us'] / 1000.0
    if all(s in a0 and s in a1 for s in CACHE_GLIFO):
        dg = lambda s: (a1[s] - a0[s]) & 0xFFFFFFFF
        pedidas = dg('g_ttCacheHits') + dg('g_ttCacheMisses')
        r['letras_pedidas_s'] = pedidas * 1000.0 / dt_ms
        r['letras_quadro'] = (pedidas / quadros) if quadros else 0.0
        r['cache_acerto_pct'] = (dg('g_ttCacheHits') * 100.0 / pedidas) if pedidas else 0.0
        r['cache_esvaziou'] = dg('g_ttCacheFlushes')
    return r


def relatorio(r, rotulo):
    print()
    print('%s  (%.1f s pelo relogio da placa)' % (rotulo or 'medida', r['intervalo_s']))
    print('  quadros por segundo     %6.1f' % r['quadros_s'])
    print('  quadro: ultimo / pior   %6.1f / %.1f ms   (desenho, copia e entrega)' % (r['quadro_ms'], r['quadro_pior_ms']))
    print('  desenho: ultimo / pior  %6.1f / %.1f ms' % (r['desenho_ms'], r['desenho_pior_ms']))
    print('  letras por segundo      %6.0f   (fonte: %.1f %% do tempo)' % (r['letras_s'], r['fonte_pct']))
    print('  toque, pior leitura     %6.1f ms' % r['toque_pior_ms'])
    print('  laco: voltas por s      %6.0f   (pior lv_timer_handler: %.1f ms)' % (r['voltas_s'], r['laco_pior_ms']))
    if 'gpu_s' in r:
        volta = ('%.1f h' % r['gpu_volta_h']) if r['gpu_volta_h'] else 'nunca, nesta taxa'
        print('  GPU: submissoes por s   %6.0f   (a numeracao de 24 bits volta em %s;'
              ' relogio do PC)' % (r['gpu_s'], volta))
    if 'letras_pedidas_s' in r:
        print('  letras pedidas por s    %6.0f   (%.0f por quadro; %.1f %% vieram do cache; o cache esvaziou %d vez(es))'
              % (r['letras_pedidas_s'], r['letras_quadro'], r['cache_acerto_pct'], r['cache_esvaziou']))
    if 'pre_ms' in r:
        print('  antes do desenho        %6.1f / %.1f ms   (ultimo / pior: leiaute, juncao e copia)' % (r['pre_ms'], r['pre_pior_ms']))
        print('    so o leiaute          %6.1f / %.1f ms' % (r['leiaute_ms'], r['leiaute_pior_ms']))
        print('    pixels a copiar       %6d / %d' % (r['copia_px'], r['copia_px_pior']))
        print('  invalidacoes por s      %6.0f   (areas no quadro: ultimo %d, maior %d)'
              % (r['inval_s'], r['areas'], r['areas_pior']))
        print('  estouros de areas       %6d   (quadros de tela inteira: %d; media desenhada: %.0f px, %.1f %% da tela)'
              % (r['estouros'], r['tela_inteira'], r['px_quadro'], r['tela_pct']))
        print('  GPU: esperas por s      %6.0f   (%.0f por quadro; %.1f %% do tempo parado nelas; media %.0f us, pior %.1f ms)'
              % (r['gpu_esperas_s'], r['gpu_esperas_quadro'], r['gpu_espera_pct'],
                 r['gpu_espera_us'], r['gpu_espera_pior_ms']))
        print('  tarefas: ultimo / pior  graficos %.1f / %.1f ms; monitoracao %.1f / %.1f ms; melhores minutos %.1f / %.1f ms'
              % (r['graficos_ms'], r['graficos_pior_ms'], r['monit_ms'], r['monit_pior_ms'],
                 r['melhores_ms'], r['melhores_pior_ms']))
    else:
        print('  (.elf de antes da bancada 2: sem leiaute, areas, espera da GPU e tarefas)')
    if r['estresse']:
        print('  ESTRESSE LIGADO: os quadros por segundo medem a capacidade da tela aberta.')
    if r['quadros_s'] < 1.0 and not r['estresse']:
        print('  Quase nada foi desenhado: com a tela parada isto mede a mudanca, e nao a')
        print('  capacidade. Para o teto, --estresse 1 e medir de novo.')
    elif r['quadros_s'] >= 1.0:
        dentro = r['quadros_s'] >= CRITERIO_FPS and r['quadro_pior_ms'] <= CRITERIO_PIOR_MS
        print('  criterio (>= %.0f quadros/s e nenhum quadro acima de %.0f ms): %s'
              % (CRITERIO_FPS, CRITERIO_PIOR_MS, 'DENTRO' if dentro else 'FORA'))


def anota_csv(caminho, rotulo, elf, r):
    os.makedirs(os.path.dirname(caminho), exist_ok=True)
    novo = not os.path.exists(caminho)
    colunas = ['quando', 'rotulo', 'elf_sha1', 'intervalo_s', 'quadros_s', 'quadro_ms',
               'quadro_pior_ms', 'desenho_ms', 'desenho_pior_ms', 'letras_s', 'fonte_pct',
               'toque_pior_ms', 'voltas_s', 'laco_pior_ms', 'gpu_s', 'gpu_volta_h', 'estresse',
               # bancada 2 (vazias com o .elf de antes)
               'letras_pedidas_s', 'letras_quadro', 'cache_acerto_pct', 'cache_esvaziou',
               'pre_ms', 'pre_pior_ms', 'leiaute_ms', 'leiaute_pior_ms', 'copia_px',
               'copia_px_pior', 'inval_s', 'areas', 'areas_pior', 'estouros', 'tela_inteira',
               'px_quadro', 'tela_pct', 'gpu_esperas_s', 'gpu_esperas_quadro', 'gpu_espera_pct',
               'gpu_espera_us', 'gpu_espera_pior_ms', 'graficos_ms', 'graficos_pior_ms',
               'monit_ms', 'monit_pior_ms', 'melhores_ms', 'melhores_pior_ms']
    with open(caminho, 'a', newline='', encoding='utf-8') as f:
        w = csv.writer(f, delimiter=';')
        if novo:
            w.writerow(colunas)
        linha = {'quando': datetime.datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
                 'rotulo': rotulo, 'elf_sha1': sha1_curto(elf)}
        linha.update(r)
        w.writerow([('%.2f' % linha[c]) if isinstance(linha.get(c), float) else linha.get(c, '')
                    for c in colunas])
    print('  anotado em ' + caminho)


# ------------------------------------------------------------------- a tela
def rgb565_para_rgb(dados):
    """RGB565 little-endian (Cortex-M) para RGB de 8 bits, com o bit alto
    repetido no fim, para o branco sair 255 e nao 248."""
    saida = bytearray(len(dados) // 2 * 3)
    j = 0
    for (v,) in struct.iter_unpack('<H', dados):
        r5, g6, b5 = (v >> 11) & 0x1F, (v >> 5) & 0x3F, v & 0x1F
        saida[j] = (r5 << 3) | (r5 >> 2)
        saida[j + 1] = (g6 << 2) | (g6 >> 4)
        saida[j + 2] = (b5 << 3) | (b5 >> 2)
        j += 3
    return bytes(saida)


def baixa_tela(placa, enderecos, destino):
    no_ar = placa.le32(LTDC_L1CFBAR)
    nomes = {enderecos.get('FB1'): 'FB1', enderecos.get('FB2'): 'FB2'}
    if no_ar not in nomes:
        print('  aviso: o LTDC varre 0x%08X, que nao e o FB1 nem o FB2 deste .elf' % no_ar)
    dados = placa.le(no_ar, LARGURA * ALTURA * 2)
    from PIL import Image
    Image.frombytes('RGB', (LARGURA, ALTURA), rgb565_para_rgb(dados)).save(destino)
    print('  tela (%s, 0x%08X) salva em %s' % (nomes.get(no_ar, '?'), no_ar, destino))


# ------------------------------------------------------------------- sem placa
def confere(elf):
    """O que da para conferir sem a placa: o .elf, as ferramentas e as contas."""
    campos, tamanho, enderecos = layout(elf)
    print('elf %s (sha1 %s): perf_metrics_t com %d bytes, %d campos' % (elf, sha1_curto(elf), tamanho, len(campos)))
    tem_b2 = [c for c in CAMPOS_B2 if c in campos]
    if len(tem_b2) == len(CAMPOS_B2):
        print('  contadores da bancada 2: todos')
    elif len(tem_b2) <= 1:        # o charts_us ja existia, sem ninguem escrever
        print('  contadores da bancada 2: nenhum (e um .elf de antes deles)')
    else:
        print('ERRO contadores da bancada 2 pela metade: faltam %s'
              % ', '.join(c for c in CAMPOS_B2 if c not in campos))
        return 1
    for s in sorted(enderecos):
        print('  %-16s 0x%08X' % (s, enderecos[s]))
    print('gravador: ' + gravador(None))

    base = {c: 0 for c in campos}
    a0 = dict(base, tick_ms=0xFFFFF000, frames=100, frame_count=1000, glyphs=0,
              font_us_sum=0, cl_id=ID_GPU_MODULO - 100, pc_s=0.0)
    a1 = dict(a0, tick_ms=(0xFFFFF000 + 10000) & 0xFFFFFFFF, frames=700, frame_count=2600,
              glyphs=3000, font_us_sum=2500000, draw_us=9000, draw_max_us=14000,
              refr_us=12000, refr_max_us=31000, cl_id=1900, pc_s=10.0)
    r = contas(a0, a1)
    esperado = {'quadros_s': 60.0, 'voltas_s': 160.0, 'letras_s': 300.0, 'fonte_pct': 25.0,
                'quadro_pior_ms': 31.0, 'gpu_s': 200.0}
    erros = ['%s: %r, esperado %r' % (k, r[k], v) for k, v in esperado.items() if abs(r[k] - v) > 1e-6]
    # Bancada 2, com as somas dando a volta.
    b0 = dict(a0, g_ttCacheHits=0xFFFFFF00, g_ttCacheMisses=10, g_ttCacheFlushes=3)
    b1 = dict(a1, g_ttCacheHits=(0xFFFFFF00 + 5400) & 0xFFFFFFFF, g_ttCacheMisses=610,
              g_ttCacheFlushes=4)
    for c in CAMPOS_B2:
        b0[c] = 0
        b1[c] = 0
    b0.update(inv_calls=0xFFFFFFF0, draw_px_sum=0xFFFF0000, gpu_waits=1000,
              gpu_wait_us_sum=0xFFFFF000, inv_overflow=7, full_frames=2)
    b1.update(inv_calls=(0xFFFFFFF0 + 12000) & 0xFFFFFFFF,
              draw_px_sum=(0xFFFF0000 + 600 * 38400) & 0xFFFFFFFF, gpu_waits=1000 + 60000,
              gpu_wait_us_sum=(0xFFFFF000 + 3000000) & 0xFFFFFFFF, inv_overflow=10,
              full_frames=8, pre_us=4000, pre_max_us=41000, layout_us=3000,
              layout_max_us=30000, inv_areas=20, inv_areas_max=33, charts_us=1500,
              charts_max_us=30000, cal_us=800, cal_max_us=2500, best_us=0, best_max_us=246000)
    rb = contas(b0, b1)
    esperado_b2 = {'inval_s': 1200.0, 'estouros': 3, 'tela_inteira': 6, 'px_quadro': 38400.0,
                   'tela_pct': 10.0, 'gpu_esperas_s': 6000.0, 'gpu_esperas_quadro': 100.0,
                   'gpu_espera_pct': 30.0, 'gpu_espera_us': 50.0, 'pre_pior_ms': 41.0,
                   'leiaute_pior_ms': 30.0, 'melhores_pior_ms': 246.0, 'areas_pior': 33,
                   'letras_pedidas_s': 600.0, 'letras_quadro': 10.0, 'cache_acerto_pct': 90.0,
                   'cache_esvaziou': 1}
    erros += ['%s: %r, esperado %r' % (k, rb.get(k), v) for k, v in esperado_b2.items()
              if rb.get(k) is None or abs(rb[k] - v) > 1e-6]
    # Um .elf de antes (so o charts_us dos novos): a medida sai, sem as linhas novas.
    velho = lambda x: {k: v for k, v in x.items() if k == 'charts_us' or k not in CAMPOS_B2}
    rv = contas(velho(a0), velho(a1))
    if 'pre_ms' in rv or abs(rv['quadros_s'] - 60.0) > 1e-6:
        erros.append('a medida de um .elf antigo: %r' % rv)
    volta_h = ID_GPU_MODULO / 200.0 / 3600.0
    if r.get('gpu_volta_h') is None or abs(r['gpu_volta_h'] - volta_h) > 1e-6:
        erros.append('gpu_volta_h: %r' % r['gpu_volta_h'])
    pix = rgb565_para_rgb(struct.pack('<4H', 0xF800, 0x07E0, 0x001F, 0xFFFF))
    if pix != bytes([255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255]):
        erros.append('RGB565: %r' % pix)
    for e in erros:
        print('ERRO ' + e)
    print('contas: ' + ('ok (tick e numeracao da GPU dando a volta, cores do RGB565)' if not erros else 'FALHOU'))
    return 1 if erros else 0


# ------------------------------------------------------------------- principal
def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--elf', default=ELF_PADRAO, help='o .elf do binario GRAVADO')
    ap.add_argument('--prog', help='caminho do STM32_Programmer_CLI.exe (ou HM_BL_PROG)')
    ap.add_argument('--segundos', type=float, default=10.0)
    ap.add_argument('--rotulo', default='', help='build e cenario, por exemplo "B0 C3"')
    ap.add_argument('--csv', default=CSV_PADRAO)
    ap.add_argument('--zera', action='store_true', help='zera os maximos antes de medir')
    ap.add_argument('--estresse', type=int, choices=[0, 1], help='escreve o g_perf.stress e sai')
    ap.add_argument('--estado', action='store_true', help='le arranque, falta, GPU e clock e sai')
    ap.add_argument('--tela', help='baixa o framebuffer no ar para este PNG e sai')
    ap.add_argument('--confere', action='store_true', help='sem placa: confere o .elf e as contas')
    a = ap.parse_args()

    if a.confere:
        sys.exit(confere(a.elf))

    campos, tamanho, enderecos = layout(a.elf)
    placa = Placa(gravador(a.prog))

    clock = placa.le32(enderecos['SystemCoreClock'])
    if clock != CLOCK_ESPERADO:
        falha('SystemCoreClock leu %d, e nao %d: o .elf (%s) nao e o binario gravado, '
              'ou a placa ainda nao arrancou' % (clock, CLOCK_ESPERADO, a.elf))

    if a.estado:
        for s in ('g_bootStep', 'g_falta', 'g_gpu2dErro'):
            if s in enderecos:
                print('  %-12s %d' % (s, placa.le32(enderecos[s])))
        print('  %-12s %d Hz' % ('clock', clock))
        return
    if a.estresse is not None:
        placa.escreve32(enderecos['g_perf'] + campos['stress'], a.estresse)
        print('  estresse = %d' % a.estresse)
        return
    if a.tela:
        baixa_tela(placa, enderecos, a.tela)
        return

    if a.zera:
        for c in MAXIMOS + [m for m in MAXIMOS_B2 if m in campos]:
            placa.escreve32(enderecos['g_perf'] + campos[c], 0)
    a0 = amostra(placa, campos, tamanho, enderecos)
    time.sleep(a.segundos)
    a1 = amostra(placa, campos, tamanho, enderecos)
    r = contas(a0, a1)
    relatorio(r, a.rotulo)
    if a.csv:
        anota_csv(a.csv, a.rotulo, a.elf, r)


if __name__ == '__main__':
    main()
