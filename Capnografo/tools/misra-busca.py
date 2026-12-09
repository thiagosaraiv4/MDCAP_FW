# Camada "busca" do MISRA C:2025 (DOC-SW-16, portão 2).
#
# Duas espécies de checagem:
#   AUSENTE    a regra se cumpre porque a construção NÃO aparece no código
#              próprio. Se aparecer, o script sai com código 1.
#   INVENTARIO a construção aparece e é desvio ou revisão: o script lista onde
#              está, para a revisão ter por onde começar. Não falha.
#
# Uso (da raiz Capnografo/):  python tools/misra-busca.py [raiz do HM_BL] [HM_BL.map]
#   Raiz vazia ou "-" quer dizer a padrão, ../HM_BL ao lado deste script.
#   O .map é opcional. O do make (HM_BL/build/HM_BL.map) sai com --cref, e
#   então o script confere QUEM referencia cada símbolo de alocação. O do
#   CubeIDE (HM_BL/Debug/HM_BL.map) não tem --cref: aí só a lista de símbolos.
#   Sai 0 = ok, 1 = falhou, 2 = erro de uso.
#
# Escopo: os .c e .h de Application/App, Application/Commons, Core/Src e
# Core/Inc. O C++ (.cpp e .hpp) fica fora, porque o MISRA C não o cobre;
# mas a alocação dele aparece pelo .map.
#
# Comentários e literais são apagados numa passada só antes da busca, sem mudar
# o número de linhas. Assim "Sem `noreturn`" num comentário, ou "http://" numa
# string, não contam.
#
# Histórico:
#  - 07/12/2026: primeira versão; três revisores a derrubaram (a Dir 4.12 dada
#    como cumprida apesar do LVGL e do malloc no .map; Dir 4.2/4.3 sem ver os
#    intrínsecos do CMSIS).
#  - 08/12/2026: a revisão da adoção pediu mais quatro coisas, todas feitas:
#    - guarda de inclusão estrita: nada fora dela, e o #endif dela é o último;
#    - malloc também sem parênteses;
#    - o .map lido pela tabela de referência cruzada;
#    - literal sem fechamento não come mais a quebra de linha.
import os, re, sys

AQUI = os.path.dirname(os.path.abspath(__file__))
args = sys.argv[1:]
RAIZ = args[0] if args and args[0] not in ('', '-') else os.path.join(AQUI, '..', 'HM_BL')
MAPA = args[1] if len(args) > 1 else None
if MAPA and not os.path.isfile(MAPA):
    print('ERRO: .map nao existe: %s' % MAPA); sys.exit(2)
PASTAS = ['Application/App', 'Application/Commons', 'Core/Src', 'Core/Inc']

# Objetos fora da newlib que podem referenciar alocação, e por quê.
#  - String.o: Application/Library/String, C++, terceiro. O _sbrk recusa
#    (HmblSbrkRecusado). Desvio D-1 do DOC-SW-16.
#  - syscalls.o: define o _sbrk, que recusa todo pedido.
# Os membros da libc_nano.a (snprintf, mktime e afins) entram pelo D-1.
REFERENCIA_CONHECIDA = {'String.o', 'syscalls.o'}
ALOCACAO = ['malloc', '_malloc_r', 'calloc', '_calloc_r', 'realloc', '_realloc_r',
            'free', '_free_r', 'aligned_alloc', 'memalign', '_memalign_r', '_sbrk', '_sbrk_r']
# Sem --cref: símbolos que já se sabe que entram (conferido em 08/12/2026).
MAPA_CONHECIDOS = {'malloc', '_malloc_r', '_sbrk_r', 'free', '_free_r', 'realloc', '_realloc_r', '_calloc_r'}

AUSENTE = [
    ('Rule 21.3 (e parte de 22.1, 22.2)', 'malloc da biblioteca', r'\b(malloc|calloc|realloc|free|aligned_alloc)\b'),
    ('Dir 5.1-5.3, Rule 21.26, 22.11-22.20', 'threads C11 ou RTOS', r'<threads\.h>|\b(thrd_\w+|mtx_\w+|cnd_\w+|tss_\w+|call_once|osThread\w*|xTaskCreate\w*|tx_thread\w*)\b'),
    ('Rule 6.3', 'union declarada', r'\bunion\b'),
    ('Rule 7.5, 7.6', 'macros INTn_C', r'\b(U?INT(8|16|32|64|MAX)_C)\s*\('),
    ('Rule 8.15-8.17', '_Alignas', r'\b(_Alignas|alignas|_Alignof|alignof)\b'),
    ('Rule 9.7, 11.10, 12.6, 21.25', 'atomicos', r'\b_Atomic\b|<stdatomic\.h>|\batomic_\w+'),
    ('Rule 17.9, 17.10', '_Noreturn', r'\b_Noreturn\b|\bnoreturn\b|__noreturn__|__NO_RETURN'),
    ('Rule 21.13', 'ctype.h', r'<ctype\.h>|\bis(alnum|alpha|blank|cntrl|digit|graph|lower|print|punct|space|upper|xdigit)\s*\(|\bto(upper|lower)\s*\('),
    ('Rule 21.22, 21.23', 'tgmath.h', r'<tgmath\.h>'),
    ('Rule 21.24', 'rand/srand', r'\b(rand|srand)\s*\('),
    ('Rule 22.3, 22.4, 22.6', 'arquivos (FILE)', r'\bFILE\b|\b(fopen|freopen|fclose|tmpfile)\s*\('),
    ('Rule 23.1-23.8', '_Generic', r'\b_Generic\b'),
    ('Rule 21.4, 21.5', 'setjmp/signal', r'<setjmp\.h>|<signal\.h>|\b(setjmp|longjmp|signal|raise)\s*\('),
    ('Rule 21.8', 'termino do programa', r'\b(abort|exit|_Exit|quick_exit|at_quick_exit|atexit)\s*\('),
    ('Dir 4.3', 'asm escrito a mao', r'\b(__asm__|__asm|asm|__ASM)\b'),
]

INVENTARIO = [
    ('Dir 4.2, 4.3', 'intrinsecos CMSIS (asm encapsulado)', r'\b(__NOP|__WFI|__WFE|__SEV|__DSB|__ISB|__DMB|__disable_irq|__enable_irq|__get_\w+|__set_\w+|__BKPT|__CLZ|__REV\w*|__LDREX\w*|__STREX\w*)\s*\('),
    ('Dir 1.2', 'extensoes GNU (escrita literal)', r'__attribute__|__builtin_\w+|\btypeof\b|__typeof__|\b0[bB][01]+|\.\.\.\s*\w+\s*:|__extension__'),
    ('Dir 1.2', 'extensoes GNU por macro da ST', r'\b__ALIGN_BEGIN\b|\b__ALIGN_END\b|\b__weak\b|\b__PACKED\b|\b__packed\b'),
    ('Dir 4.12', 'alocacao pelo LVGL', r'\blv_\w+_create\s*\(|\blv_timer_create\s*\(|\blv_malloc\w*\s*\(|\blv_label_set_text\s*\('),
    ('Rule 8.19', 'extern em .c', r'^\s*extern\b'),
    ('Rule 5.10, 20.15', 'identificador reservado declarado', r'^\s*#\s*(define|undef)\s+_[A-Z_]\w*|^(?:static\s+)?\w[\w\s\*]*?\b(_[A-Za-z_]\w*)\s*\([^;]*\)\s*(\{.*)?$|\b(struct|enum|union)\s+_[A-Za-z_]\w*'),
    ('Rule 19.3', 'membro de union de terceiros lido', r'\blv_style_value_t\b'),
]

def limpa(t):
    """Apaga comentarios e literais numa passada, preservando as quebras de linha."""
    out, i, n = [], 0, len(t)
    while i < n:
        c = t[i]
        if t.startswith('/*', i):
            j = t.find('*/', i + 2); j = n if j < 0 else j + 2
            out.append('\n' * t.count('\n', i, j)); i = j
        elif t.startswith('//', i):
            j = t.find('\n', i); i = n if j < 0 else j
        elif c in '"\'':
            j, quebras = i + 1, 0
            while j < n and t[j] != c and t[j] != '\n':
                if t[j] == '\\':
                    if j + 1 < n and t[j + 1] == '\n':
                        quebras += 1
                    j += 2
                else:
                    j += 1
            out.append(c + c + '\n' * quebras)
            # literal sem fechamento na linha: para no \n sem consumi-lo
            i = j + 1 if (j < n and t[j] == c) else j
        else:
            out.append(c); i += 1
    return ''.join(out)

arquivos = []
for p in PASTAS:
    for d, _, fs in os.walk(os.path.join(RAIZ, p)):
        arquivos += [os.path.join(d, f) for f in fs if f.endswith(('.c', '.h'))]
arquivos.sort()
if len(arquivos) < 50:
    print('ERRO: so %d arquivos achados em %s; caminho errado?' % (len(arquivos), RAIZ)); sys.exit(2)
originais = {a: open(a, encoding='utf-8', errors='replace').read() for a in arquivos}
textos = {a: limpa(t) for a, t in originais.items()}
for a in arquivos:
    if textos[a].count('\n') != originais[a].count('\n'):
        print('ERRO interno: limpa() mudou o numero de linhas de %s' % a); sys.exit(2)

def rel(a):
    return os.path.relpath(a, RAIZ).replace('\\', '/')

def procura(rx, so_c=False):
    hits = []
    for a, t in textos.items():
        if so_c and not a.endswith('.c'):
            continue
        for k, linha in enumerate(t.split('\n'), 1):
            if re.search(rx, linha):
                hits.append('%s:%d' % (rel(a), k))
    return hits

falhou = False
print('== AUSENTE (falha se aparecer)')
for regras, desc, rx in AUSENTE:
    h = procura(rx)
    print('  %-40s %-28s %s' % (regras, desc, 'OK (0)' if not h else 'ACHOU %d' % len(h)))
    for x in h[:5]: print('      ' + x)
    falhou |= bool(h)

# Dir 4.10, estrita: tirados comentarios e linhas vazias, o arquivo comeca com
# #ifndef X / #define X (sem valor), o #endif que fecha esse #ifndef e a ultima
# linha, e nada fica fora. #pragma once nao vale (e extensao, Dir 1.2).
def guarda_ok(t):
    linhas = [l.strip() for l in t.split('\n') if l.strip()]
    if len(linhas) < 3:
        return None
    m1 = re.match(r'#\s*ifndef\s+(\w+)$', linhas[0]); m2 = re.match(r'#\s*define\s+(\w+)$', linhas[1])
    if not (m1 and m2 and m1.group(1) == m2.group(1)):
        return None
    prof = 0
    for k, l in enumerate(linhas):
        if re.match(r'#\s*if(n?def)?\b', l):
            prof += 1
        elif re.match(r'#\s*endif\b', l):
            prof -= 1
            if prof == 0:
                return m1.group(1) if k == len(linhas) - 1 else None
    return None
guardas, ruins = {}, []
for a, t in textos.items():
    if a.endswith('.h'):
        g = guarda_ok(t)
        if g: guardas.setdefault(g, []).append(a)
        else: ruins.append(rel(a))
rep = {g: v for g, v in guardas.items() if len(v) > 1}
nh = sum(1 for a in textos if a.endswith('.h'))
print('  %-40s %-28s %s' % ('Dir 4.10', 'guarda de inclusao (estrita)', 'OK (%d .h)' % nh if not (ruins or rep) else 'FALHA'))
for r in ruins[:10]: print('      sem guarda valida: ' + r)
for g, v in rep.items(): print('      guarda repetida %s: %s' % (g, ', '.join(rel(x) for x in v)))
falhou |= bool(ruins or rep)

print('\n== INVENTARIO (desvio ou revisao; nao falha)')
for regras, desc, rx in INVENTARIO:
    h = procura(rx, so_c=(regras == 'Rule 8.19'))
    print('  %-40s %-36s %d' % (regras, desc, len(h)))
    for x in h[:6]: print('      ' + x)
    if len(h) > 6: print('      ...')

if MAPA:
    m = open(MAPA, encoding='utf-8', errors='replace').read()
    print('\n== .map (Dir 4.12)')
    i = m.find('Cross Reference Table')
    if i >= 0:
        c = m[i:]
        estranhos = []
        for s in ALOCACAO:
            mm = re.search(r'^' + re.escape(s) + r'[ \t]+(\S+)\n((?:[ \t]{20,}\S+\n)*)', c, re.M)
            if not mm:
                continue
            refs = [x.strip() for x in mm.group(2).splitlines()]
            for r in refs:
                nome = re.split(r'[\\/]', r)[-1]
                if 'libc_nano.a(' in r or 'libc.a(' in r or nome in REFERENCIA_CONHECIDA:
                    continue
                estranhos.append('%s <- %s' % (s, nome))
        print('  referencia cruzada: quem chama alocacao fora da newlib e de %s: %s'
              % ('/'.join(sorted(REFERENCIA_CONHECIDA)), ', '.join(estranhos) or 'ninguem'))
        falhou |= bool(estranhos)
    else:
        puxa = set(re.findall(r'\((' + '|'.join(re.escape(s) for s in ALOCACAO) + r')\)', m))
        novos = puxa - MAPA_CONHECIDOS
        print('  sem --cref (map do CubeIDE): so os simbolos, nao quem chama')
        print('  puxados: %s' % (', '.join(sorted(puxa)) or 'nenhum'))
        print('  fora da lista conhecida: %s' % (', '.join(sorted(novos)) or 'nenhum'))
        falhou |= bool(novos)

print('\n%d arquivos verificados; %s' % (len(arquivos), 'FALHOU' if falhou else 'ok'))
sys.exit(1 if falhou else 0)
