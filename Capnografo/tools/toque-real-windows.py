# -*- coding: utf-8 -*-
"""
Toca o simulador com TOQUE DE VERDADE do Windows e conta quantos toques viram
clique.

POR QUE EXISTE. Em 10/09/2026 o Ricardo, no painel de toque, relatou que era
preciso "tocar 2x" nos botoes do simulador. Dois dias antes eu tinha respondido
"nao precisa de duplo clique -- medido". A medida era com evento SINTETICO,
dentro do Qt, segurando o dedo 40 ms: nunca passava pelo caminho que o Windows
usa. Por esse caminho o toque virava mouse fabricado pelo Qt, e o
mousePressEvent chegava DEPOIS de o dedo sair.

Este script usa InjectTouchInput: o toque entra na pilha do Windows (WM_POINTER,
PT_TOUCH) como entraria de um painel, e percorre Windows -> Qt -> LVGL inteiro.

O QUE MEDE. Abre as Configuracoes (F7) e toca "Calibracao" -- um botao que
navega no LV_EVENT_CLICKED, o evento que exige apertar E soltar. Seis vezes por
modo: mouse, toque de 10/80/150 ms e toque duplo. Navegou = a tela mudou (uns 12%
dos pixels; sem clique, 0%).

O MOUSE E O CONTROLE POSITIVO. Se o mouse nao navega 6 de 6, o alvo esta errado
(geometria, tela, escala) e o resultado nao vale: o script diz INVALIDO e sai
com 3. Foi esse controle que mostrou, na primeira rodada, que o meu alvo estava
num botao que nao navegava -- e nao o toque.

Medido em 10/09/2026, monitor 1920x1080:
    antes da correcao   mouse 6/6   toque 10/80/150 ms 0/6 0/6 0/6   duplo 6/6
    depois              mouse 6/6   toque 10/80/150 ms 6/6 6/6 6/6   duplo 6/6
    correcao sabotada   igual ao antes -- o script ve o defeito

GUARDA. Toda entrada sintetica -- toque, clique, tecla, mover o mouse -- confere
ANTES que a janela da frente e a do simulador, e aborta se nao for. A conferencia
mora dentro das funcoes que injetam, e nao entre as checagens: a revisao de
14/09/2026 achou o clique de calibracao saindo antes de qualquer conferencia (ele
cai no canto superior direito da janela da frente, que numa janela maximizada e
o X de fechar) e o modo --widgets sem guarda nenhuma. E a janela vem para a
frente sem tecla: o truque antigo mandava um Alt para quem estivesse na frente.

Uso:
    python tools/toque-real-windows.py <QtLvgl.exe ou MetabolixM1.exe> [--widgets] [--saida] [--usb]
                                       [--arrasto] [--barra] [--nota] [--abortar]
                                       [--escala N] [--sem-qt-no-path] [--fotos PASTA]

    MODOS DE DOIS PERCURSOS: --abortar, --nota e --arrasto rodam o mesmo percurso
    DUAS vezes, cada uma num simulador novo e com dados novos: com o MOUSE, que e
    o controle, e com o DEDO. As linhas saem com [mouse] ou [dedo] na frente, e
    no fim os dois sao comparados checagem a checagem. Falhou com os dois: e a
    regra (ou o alvo). Falhou so com o dedo: e o caminho do toque. E o formato
    que o tools/controle-negativo-toque.py le.

    Os tres pedem binario de 24/09/2026 em diante: "esta gravando?" sai da
    recusa das teclas do tour (R8-02), que antes nao existia. O --arrasto pede o
    de 08/10/2026 em diante, por causa do HM_BL_TOUR. Num pacote mais antigo
    (o 1.0.13 e de 22/09) saem INVALIDOS, e nao FALHAM.

    --abortar          a PERGUNTA DE ABORTAR (R-8, 07/10/2026), pelo dedo.
                       Gravando, o botao vermelho da barra de status so PERGUNTA
                       ("Deseja realmente cancelar este exame?"). A bateria prova
                       isso com lv_obj_send_event, que nao passa pelo Windows nem
                       pelo lv_indev. Aqui o percurso e:
                        1. um toque no botao vermelho abre a pergunta e NAO
                           descarta: o exame segue gravando, no mesmo arquivo;
                        2. com ela aberta, um toque onde fica "Finalizar teste"
                           nao finaliza (o veu engole);
                        3. "Manter Exame" fecha a pergunta e o exame segue;
                        4. botao vermelho de novo e "Descartar Exame": tela
                           inicial, sem exame salvo.
                       Roda DUAS vezes, cada uma num simulador novo, com dados
                       novos: com o MOUSE (controle) e com o DEDO. Um simulador
                       por percurso porque um percurso que falha deixa o exame
                       num estado que o seguinte nao teria como desfazer --
                       gravando, as teclas do tour sao recusadas.

                       De onde sai cada resposta, sem gancho novo no simulador:
                        - "esta gravando?": uma tecla do tour (F1). Gravando, o
                          app a recusa e escreve "tour recusado: exame gravando"
                          no log, sem mexer em nada; fora da gravacao, abre a
                          tela inicial e escreve o nome dela;
                        - "ha exame salvo?": os arquivos exame-*.bin da pasta de
                          dados, que e uma pasta temporaria criada aqui;
                        - "a pergunta esta aberta?": o botao vermelho largo onde
                          fica o Descartar E a faixa ambar acima dele;
                        - "que tela e esta?": o botao "Finalizar teste" cheio de
                          acento (monitoracao gravando) ou o cartao "Novo exame"
                          (tela inicial).

                       Tres armadilhas, e por isso o modo e como e:
                        - o PONTO DE PARTIDA nao e a tela 39 do tour. Ela abre a
                          pergunta mandando um clique no mesmo botao: com a
                          regra desfeita o exame ja chegaria descartado, e a
                          contra-prova sairia INVALIDA em vez de FALHAR. O exame
                          comeca pelo F2 e por um clique em "Iniciar gravacao";
                        - "A TELA MUDOU" NAO E "A PERGUNTA ABRIU". No
                          comportamento antigo o botao levava a tela inicial, e
                          a tela muda do mesmo jeito. O que se cobra e a
                          assinatura da pergunta, e depois a da tela;
                        - A PREPARACAO E SEMPRE COM O MOUSE, tambem no percurso
                          do dedo. Um toque que nao chega tem de FALHAR no passo
                          1, e nao deixar o exame sem comecar (INVALIDO).

                       No fim confere pelo log que cada entrada chegou UMA vez e
                       pelo dispositivo certo: toque que vira tambem clique de
                       mouse fecharia a pergunta e tocaria no que esta atras.
                       Controle negativo: tools/controle-negativo-toque.py.
    --abortar-so D     um percurso so do --abortar, com D = mouse ou dedo (e o
                       que o --abortar chama duas vezes; serve para depurar).

    --nota             a NOTA DO EVENTO (desenho 05, 21/09/2026), pelo dedo: o
                       painel abre SEM teclado; tocar no campo sobe o teclado e
                       leva o painel para cima; "Anotar" fecha tudo, e a
                       monitoracao volta. Dois percursos, mouse e dedo.

                       CHEGA PELO FLUXO REAL, e nao pelo tour (08/10/2026): F2
                       abre a monitoracao, e dois cliques de MOUSE -- "Iniciar
                       gravacao" e "Marcar evento" -- deixam o exame gravando
                       com o painel aberto. Ate 22/09 o modo andava pelo tour
                       ate a tela 27, um PageDown por tela. A tela 14 do tour
                       deixa um exame gravando, e desde o R8-02 (24/09/2026) as
                       teclas do tour sao recusadas gravando: o modo parava na
                       14 e saia INVALIDO (visto em 07/10). Sao tres entradas
                       pelo caminho do produto, contra 26 teclas por um roteiro
                       que muda quando a CAPTURA precisa; e a regra que trancou
                       o tour nao tranca o botao.

                       A preparacao e com o MOUSE tambem no percurso do dedo, e
                       nao passa pelo que se mede: "Marcar evento" abre o
                       painel, e o que se cobra do dedo e o campo e o "Anotar".

                       Por este caminho o campo chega VAZIO (a tela 27 do tour
                       punha um texto), e "Anotar" com o campo vazio so fecha.
                       O que se cobra aqui e o toque: abrir, subir, fechar.
                       GRAVAR a nota e caso da bateria ("nota do marcador").

                       De onde sai cada resposta, pela tela:
                        - "o painel esta aberto?": o "Finalizar teste" deixa de
                          estar cheio de acento, coberto pelo veu ou pelo
                          teclado;
                        - "em que arranjo?": o "Anotar" e o unico verde da
                          tela e muda de lugar -- embaixo sem teclado, em cima
                          com teclado;
                        - "o teclado esta la?": a cor das teclas na faixa de
                          baixo;
                        - "a monitoracao voltou?": o "Finalizar teste" cheio de
                          acento de novo.
                       "A tela mudou" nao serve: fechar o painel tambem muda a
                       faixa de baixo, e passaria por "o teclado subiu".
    --nota-so D        um percurso so do --nota, com D = mouse ou dedo.

    --barra            os dois botoes que a monitoracao poe na BARRA DE STATUS
                       (17/09/2026): o de sair, no canto superior esquerdo, e o
                       de info, a esquerda do sino. Eles moram fora da pagina,
                       num objeto que guiShowPage nunca esconde -- entao alem
                       de "o dedo chega neles" este modo checa o oposto, que e
                       o risco de verdade: DEPOIS de sair da monitoracao, tocar
                       no mesmo ponto nao pode fazer nada. Um botao de abortar
                       exame clicavel de dentro da tela de ajustes seria o
                       defeito, e ele nao aparece em captura nenhuma.

    --widgets          em vez dos seis toques por modo, exercita os controles
                       que a apresentacao usa e que o toque pode quebrar
                       sozinhos: dropdown (abre e escolhe), slider (arrasta),
                       teclado (sobe e escreve) e a troca de grafico por
                       arrasto vertical. Medido em 11/09/2026, tudo passando:
                       lista abriu 11,2% / valor mudou 0,5% ("10 s"->"30 s") /
                       slider 18,8% / teclado subiu 25,6% / teclas escreveram
                       0,9% ("Demo Ventilador"->"...qru") / grafico trocou
                       1,6%. Os limiares sao folgados de proposito: o que se
                       procura e ZERO, que e "o dedo nao chegou".

                       ⚠ E FUMACA, NAO GUARDA DE REGRESSAO. Medido: o binario
                       com o defeito de ordem do toque SABOTADO passa nos seis
                       controles. Com o aperto preso, cada toque produz o
                       efeito do anterior, e a sequencia inteira "funciona"
                       uma acao atrasada. Quem pega aquele defeito e o modo
                       padrao, que isola um toque por vez. Use este para
                       responder "o dropdown/slider/teclado reagem ao dedo?",
                       e o padrao para "um toque basta?".
    --saida            prova o cursor escondido e a SAIDA SEM TECLADO (dedo
                       parado 3 s no canto da bateria, e SOLTO, alterna tela
                       cheia <-> janela), com os controles que nao podem
                       disparar -- inclusive "com o dedo ainda encostado nao
                       troca" e "depois da troca o simulador segue na frente",
                       que foi o que a primeira versao do gesto errou: toque
                       curto no canto e arrasto que entra no canto vindo de
                       fora. A SETA SEGUE A ENTRADA desde 14/09/2026: mexer o
                       mouse de verdade a mostra; depois de um toque ela nao
                       desenha nada. Medida pelos PIXELS do cursor corrente, e
                       nao pelo CURSOR_SHOWING -- depois de toque o Windows marca
                       a seta como suprimida sozinho, e so os pixels dizem se o
                       BlankCursor do simulador esta la.
    --usb              o SELETOR DE EXAMES DO PENDRIVE pelo toque. Cria uma pasta
                       com um CSV ruim na raiz e um bom em METABOLIX, passa como
                       pendrive (HM_BL_USB), e confere pelo log do app: o
                       seletor abre sozinho; toque no ruim nao troca nem fecha;
                       UM toque no bom troca o exame e fecha. As posicoes das
                       linhas vem do log, nao de conta daqui. Pendrive de
                       verdade nao e testado: a deteccao da unidade removivel
                       (usb_win.cpp) fica de fora.
    --arrasto          o ARRASTO NO TEMPO do grafico ampliado, pelo dedo. A
                       bateria prova a CONTA (calChartsPanForTest); este prova o
                       caminho do dedo, que passa pelo lv_indev. Dois
                       percursos, mouse e dedo (o relato de 17/09/2026 era com
                       mouse). Cada um arrasta no grafico e depois na faixa da
                       escala, fora do retangulo do grafico.

                       CHEGA PELO HM_BL_TOUR=30 (08/10/2026): o simulador abre
                       sozinho a tela 30 do tour, quando o splash acaba. Aqui o
                       fluxo real nao serve: arrastar para o passado so existe
                       com MAIS de uma janela de exame gravado, e desde o R-4 o
                       relogio do exame e o tempo real -- seriam mais de dez
                       minutos por percurso. A tela 30 grava 140 amostras em
                       laco fechado. Ate 22/09 o modo chegava nela por PageDown
                       e abria o grafico com F9. Desde o R8-02 (24/09/2026) as
                       teclas do tour sao recusadas gravando, e o percurso
                       parava na tela 14; e desde 06/10 o F9 monta outro
                       estado, sem exame gravando. O gancho passa pela MESMA
                       guarda das teclas (LvglSimulator::tourOpen) e so vale no
                       arranque, quando nao ha exame. Binario anterior a
                       08/10/2026 nao tem o gancho: o modo sai INVALIDO, e diz
                       por que.

                       Armadilhas ja caidas, e por isso o modo confere cada uma:
                        - a tela: sai do LOG do app ("tela 30 ..."), e nao de
                          conta de teclas. Em 17/09/2026, mandando 29 PageDown a
                          0,35 s, o teste arrastou na tela de CALIBRACAO achando
                          que era o grafico;
                        - o estado: a tela 30 deixa a janela no PASSADO, e dali
                          arrastar para o passado nao move nada -- corretamente.
                          Um clique em AO VIVO volta ao agora, e o modo so mede
                          depois de ver o botao sumir. E clique de MOUSE, tambem
                          no percurso do dedo: ate 22/09 era toque, e um dedo
                          que nao chegasse deixava o modo medindo do passado;
                        - a preparacao e a regra: a tela 30 chega ao passado
                          por calChartsPanForTest, que faz a mesma CONTA do
                          arrasto. Por isso o modo NAO exige o botao AO VIVO
                          aceso na chegada: com a conta desfeita ele chega no
                          agora, e o arrasto tem de FALHAR, e nao sair invalido;
                        - a deriva: gravando, a curva anda sozinha, entao
                          "a curva mudou" NAO serve de criterio. Quem decide e o
                          botao AO VIVO, que so aparece fora do agora, lido pela
                          cor de acento na caixa dele.
    --arrasto-so D     um percurso so do --arrasto, com D = mouse ou dedo.
    --escala N         roda o simulador nessa escala (HM_BL_SCALE) e mira por
                       ela. Serve para o caso do painel com escala do Windows
                       diferente de 100%, em que a interface ENCOLHE: com
                       --escala 0.8, 6 de 6 em 11/09/2026.
    --sem-qt-no-path   nao poe o Qt no PATH: para testar um pacote do windeployqt
    --fotos PASTA      guarda a tela depois do primeiro toque de cada modo
                       (desligado por padrao: a foto pega a tela inteira,
                        notificacoes do Windows inclusive)

Precisa de Pillow. A janela abre em tela cheia por ~1 min e move o cursor.
Saida: 0 = ok; 1 = alguma checagem falhou; 3 = invalido (alvo, geometria ou
calibracao); 4 = ABORTADO (a janela da frente nao era o simulador). O 4 existe
separado para uma contra-prova que ABORTA nao passar por uma que FALHOU.
"""
import ctypes, ctypes.wintypes as wt, io, os, re, subprocess, sys, tempfile, time
from PIL import ImageChops, ImageGrab

args = sys.argv[1:]
if not args or args[0].startswith('-'):
    sys.exit(__doc__)
exe = os.path.abspath(args[0])
com_qt = '--sem-qt-no-path' not in args
so_widgets = '--widgets' in args
so_saida = '--saida' in args
so_usb = '--usb' in args
so_barra = '--barra' in args
escala = float(args[args.index('--escala') + 1]) if '--escala' in args else None
fotos = args[args.index('--fotos') + 1] if '--fotos' in args else None
if fotos:
    os.makedirs(fotos, exist_ok=True)

# OS MODOS DE DOIS PERCURSOS, e a frase de quando os dois saem limpos e iguais.
# --<modo> chama o percurso duas vezes; --<modo>-so D e um percurso so.
DOIS_PERCURSOS = [('abortar', 'A PERGUNTA DE ABORTAR RESPONDE AO DEDO, IGUAL AO MOUSE'),
                  ('nota', 'A NOTA DO EVENTO RESPONDE AO DEDO, IGUAL AO MOUSE'),
                  ('arrasto', 'O ARRASTO NO TEMPO RESPONDE AO DEDO, IGUAL AO MOUSE')]


def _so(modo):
    chave = '--%s-so' % modo
    if chave not in args:
        return None
    com = (args[args.index(chave) + 1:] + [None])[0]
    if com not in ('mouse', 'dedo'):
        sys.exit('%s pede "mouse" ou "dedo"' % chave)
    return com


abortar_so, nota_so, arrasto_so = _so('abortar'), _so('nota'), _so('arrasto')
so_abortar, so_nota, so_arrasto = abortar_so is not None, nota_so is not None, arrasto_so is not None


def dois_percursos(modo, frase):
    # UM SIMULADOR POR PERCURSO (ver --abortar no cabecalho). Este processo so
    # chama os dois e compara; quem abre o simulador e toca e cada filho.
    def _percurso(com):
        print('== percurso com o %s ==' % com.upper(), flush=True)
        filho = subprocess.Popen([sys.executable, '-u', os.path.abspath(__file__), exe]
                                 + [a for a in args[1:] if a != '--' + modo] + ['--%s-so' % modo, com],
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                 text=True, errors='replace')
        vistas = []
        for linha in filho.stdout:
            print(linha, end='', flush=True)
            m = re.match(r'  \[\w+\] (.+?)\s{2,}(ok|FALHOU)\b', linha)
            if m:
                vistas.append((m.group(1), m.group(2) == 'ok'))
        return filho.wait(), vistas

    cod_m, ch_m = _percurso('mouse')
    if cod_m in (3, 4):                  # sem controle nao ha o que comparar
        print('O CONTROLE NAO RODOU (codigo %d): o percurso do dedo nao foi feito.' % cod_m)
        sys.exit(cod_m)
    cod_d, ch_d = _percurso('dedo')
    if cod_d in (3, 4):
        print('O PERCURSO DO DEDO NAO RODOU (codigo %d).' % cod_d)
        sys.exit(cod_d)
    print('== mouse x dedo ==')
    if ch_m == ch_d:
        print('  o mesmo resultado nas %d checagens' % len(ch_d))
    else:
        for i in range(max(len(ch_m), len(ch_d))):
            a = ch_m[i] if i < len(ch_m) else ('(nao executada)', None)
            b = ch_d[i] if i < len(ch_d) else ('(nao executada)', None)
            if a != b:
                print('  DIFERE: mouse %s [%s] / dedo %s [%s]' % (a[0], a[1], b[0], b[1]))
    if cod_m == 0 and cod_d == 0:
        if ch_d and ch_m == ch_d:
            print(frase)
            sys.exit(0)
        # Dois zeros com listas diferentes (ou vazias) e defeito DESTA ferramenta:
        # um percurso que nao imprimiu as checagens nao pode passar por verde.
        print('INVALIDO: os dois percursos sairam com 0, mas as checagens nao batem.')
        sys.exit(3)
    if cod_m != 0 and cod_d != 0:
        print('FALHOU COM O MOUSE E COM O DEDO: e a regra (ou o alvo), e nao o caminho do toque.')
    elif cod_d != 0:
        print('FALHOU SO COM O DEDO: o toque do Windows nao faz o que o mouse faz.')
    else:
        print('FALHOU SO COM O MOUSE: o controle nao fecha, e o resultado do dedo nao vale sozinho.')
    sys.exit(1)


for _modo, _frase in DOIS_PERCURSOS:
    if '--' + _modo in args and '--%s-so' % _modo not in args:
        dois_percursos(_modo, _frase)                     # sai por sys.exit

user32 = ctypes.WinDLL('user32', use_last_error=True)
try:
    user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))   # pixel fisico
except Exception:
    user32.SetProcessDPIAware()


class POINTER_INFO(ctypes.Structure):
    _fields_ = [('pointerType', ctypes.c_uint32), ('pointerId', ctypes.c_uint32),
                ('frameId', ctypes.c_uint32), ('pointerFlags', ctypes.c_uint32),
                ('sourceDevice', wt.HANDLE), ('hwndTarget', wt.HWND),
                ('ptPixelLocation', wt.POINT), ('ptHimetricLocation', wt.POINT),
                ('ptPixelLocationRaw', wt.POINT), ('ptHimetricLocationRaw', wt.POINT),
                ('dwTime', wt.DWORD), ('historyCount', ctypes.c_uint32),
                ('InputData', ctypes.c_int32), ('dwKeyStates', wt.DWORD),
                ('PerformanceCount', ctypes.c_uint64), ('ButtonChangeType', ctypes.c_int)]


class POINTER_TOUCH_INFO(ctypes.Structure):
    _fields_ = [('pointerInfo', POINTER_INFO), ('touchFlags', ctypes.c_uint32),
                ('touchMask', ctypes.c_uint32), ('rcContact', wt.RECT),
                ('rcContactRaw', wt.RECT), ('orientation', ctypes.c_uint32),
                ('pressure', ctypes.c_uint32)]


PT_TOUCH = 2
F_INRANGE, F_INCONTACT, F_DOWN, F_UPDATE, F_UP = 0x2, 0x4, 0x10000, 0x20000, 0x40000
if not user32.InitializeTouchInjection(1, 0x3):          # 1 dedo, sem feedback visual
    sys.exit('InitializeTouchInjection falhou: %d' % ctypes.get_last_error())


def _contato(x, y, flags):
    exige_frente()
    c = POINTER_TOUCH_INFO()
    c.pointerInfo.pointerType = PT_TOUCH
    c.pointerInfo.pointerFlags = flags
    c.pointerInfo.ptPixelLocation = wt.POINT(x, y)
    c.touchMask = 0x1 | 0x2 | 0x4                          # area, orientacao, pressao
    c.rcContact = wt.RECT(x - 4, y - 4, x + 4, y + 4)
    c.orientation = 90
    c.pressure = 32000
    if not user32.InjectTouchInput(1, ctypes.byref(c)):
        raise OSError('InjectTouchInput falhou: %d' % ctypes.get_last_error())


def toque(x, y, segura_ms):
    _contato(x, y, F_DOWN | F_INRANGE | F_INCONTACT)
    fim = time.perf_counter() + segura_ms / 1000.0
    while time.perf_counter() < fim:                       # dedo parado: o Windows quer atualizacao
        time.sleep(0.008)
        _contato(x, y, F_UPDATE | F_INRANGE | F_INCONTACT)
    _contato(x, y, F_UP)


def clique_mouse(x, y, segura_ms):
    exige_frente()
    user32.SetCursorPos(x, y); time.sleep(0.05)
    user32.mouse_event(0x2, 0, 0, 0, 0); time.sleep(segura_ms / 1000.0)
    user32.mouse_event(0x4, 0, 0, 0, 0)


def tecla(vk):
    exige_frente()
    user32.keybd_event(vk, 0, 0, 0); time.sleep(0.03); user32.keybd_event(vk, 0, 2, 0)


def pid_da_frente():
    pid = wt.DWORD()
    user32.GetWindowThreadProcessId(user32.GetForegroundWindow(), ctypes.byref(pid))
    return pid.value


ALVO = {'pid': None}


def aborta(motivo):
    print('ABORTADO: ' + motivo, flush=True)
    sys.exit(4)


def exige_frente():
    if ALVO['pid'] is not None and pid_da_frente() != ALVO['pid']:
        aborta('a janela da frente (pid %d) nao e o simulador; nada foi mandado' % pid_da_frente())


# Escala: a mesma conta do displayScaleFor() em tela cheia. ONDE fica a
# superficie, porem, nao se supoe -- e medido com um clique de calibracao (ver
# abaixo). Supor o canto (0,0) custou uma rodada inteira em 11/09/2026: em
# escala 1 a superficie fica centrada na vertical, em (0,300) num monitor
# 1920x1080, e eu media 300 px acima dela.
W, H = user32.GetSystemMetrics(0), user32.GetSystemMetrics(1)
s = escala if escala else max(1.0, min(1080.0 / 480.0, W / 800.0, H / 480.0))

env = dict(os.environ)
for v in ('HM_BL_NAVTEST', 'HM_BL_SHOTS', 'HM_BL_LANG', 'HM_BL_THEME', 'HM_BL_SCALE', 'HM_BL_TOUR'):
    env.pop(v, None)
if escala:
    env['HM_BL_SCALE'] = repr(escala)
if so_arrasto:
    env['HM_BL_TOUR'] = '30'            # 30-grafico-no-passado; ver --arrasto no cabecalho
env['HM_BL_EXAMS'] = tempfile.mkdtemp(prefix='toque-')     # nao toca o AppData de ninguem
env['QT_FORCE_STDERR_LOGGING'] = '1'   # GUI sem console manda o qDebug ao depurador
if com_qt:
    env['PATH'] = r'C:\Qt\6.11.1\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;' + env['PATH']
else:
    env['PATH'] = ';'.join(p for p in env['PATH'].split(';') if 'qt' not in p.lower())
if so_usb:
    # Um "pendrive" de mentira: pasta passada por HM_BL_USB, que o simulador
    # trata como unidade removivel. Um CSV RUIM na raiz e um BOM em METABOLIX,
    # com valores que nao existem no exame embutido (VO2 415), para a troca ser
    # inconfundivel no log.
    usb = tempfile.mkdtemp(prefix='usb-')
    os.makedirs(os.path.join(usb, 'METABOLIX'))
    with open(os.path.join(usb, 'ruim.csv'), 'w', encoding='utf-8') as f:
        f.write('FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin\n11;8.32;360;350\n10;7.98;abc;330\n')
    with open(os.path.join(usb, 'METABOLIX', 'exame-b.csv'), 'w', encoding='utf-8') as f:
        f.write('FR_rpm;VE_Lmin;VO2_mLmin;VCO2_mLmin\n14;9.10;415;372\n13;8.80;402;360\n')
    env['HM_BL_USB'] = usb
logp = os.path.join(env['HM_BL_EXAMS'], 'simulador.log')
log = open(logp, 'w', encoding='utf-8', errors='replace')
p = subprocess.Popen([exe], cwd=os.path.dirname(exe), env=env,
                     stdout=log, stderr=subprocess.STDOUT)
print('log do app: %s' % logp)

resultado = []
try:
    time.sleep(9)                                           # o splash monta as telas
    if p.poll() is not None:
        print('INVALIDO: o simulador saiu sozinho (codigo %s)' % p.returncode)
        sys.exit(3)

    # Traz a janela para a frente: processo de fundo nao rouba o foco, e o Alt
    # apertado durante o SetForegroundWindow e o jeito aceito de liberar isso.
    janelas = []
    CB = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    def _cada(h, _):
        pid = wt.DWORD(); user32.GetWindowThreadProcessId(h, ctypes.byref(pid))
        if pid.value == p.pid and user32.IsWindowVisible(h): janelas.append(h)
        return True
    user32.EnumWindows(CB(_cada), 0)
    if not janelas:
        aborta('nenhuma janela visivel do simulador')

    # A MAIOR janela visivel do processo, e nao a primeira que o EnumWindows devolve.
    def _area(h):
        r = wt.RECT(); user32.GetWindowRect(h, ctypes.byref(r))
        return (r.right - r.left) * (r.bottom - r.top)
    janelas.sort(key=_area, reverse=True)

    # PARA A FRENTE SEM TECLA: anexa a fila de entrada do thread da janela da
    # frente, o que libera o SetForegroundWindow, e desanexa.
    kernel32 = ctypes.WinDLL('kernel32')
    fg_tid = user32.GetWindowThreadProcessId(user32.GetForegroundWindow(), None)
    eu_tid = kernel32.GetCurrentThreadId()
    anexou = bool(fg_tid) and fg_tid != eu_tid and bool(user32.AttachThreadInput(eu_tid, fg_tid, True))
    user32.BringWindowToTop(janelas[0])
    user32.SetForegroundWindow(janelas[0])
    if anexou:
        user32.AttachThreadInput(eu_tid, fg_tid, False)
    time.sleep(0.6)
    if pid_da_frente() != p.pid:
        aborta('o simulador nao veio para a frente; nenhum clique nem toque foi mandado')
    ALVO['pid'] = p.pid     # daqui em diante, toda entrada sintetica confere a frente

    # CALIBRACAO: um clique no canto superior direito, que e a barra de estado
    # (nao faz nada), so para ler no log do proprio app onde a superficie esta.
    user32.SetCursorPos(W - 5, 5); time.sleep(0.05)
    user32.mouse_event(0x2, 0, 0, 0, 0); time.sleep(0.08)
    user32.mouse_event(0x4, 0, 0, 0, 0); time.sleep(0.6)
    log.flush()
    texto = io.open(logp, encoding='utf-8', errors='replace').read()
    casos = list(re.finditer(r'toque janela QPoint\((-?\d+),(-?\d+)\) -> lvgl QPoint\((-?\d+),(-?\d+)\)', texto))
    if not casos:
        print('INVALIDO: nao consegui calibrar, o app nao registrou o clique')
        sys.exit(3)
    sx, sy, lx, ly = map(int, casos[-1].groups())
    ox, oy = sx - lx * s, sy - ly * s
    area = (int(ox), int(oy), int(ox + 800 * s), int(oy + 480 * s))
    bx, by = int(ox + 570 * s), int(oy + 352 * s)   # "Calibracao": 300x44 em (420,330) -> centro (570,352)
    print('tela %dx%d, escala %.2f, superficie em (%d,%d), alvo (%d,%d) = LVGL (570,352)'
          % (W, H, s, ox, oy, bx, by))

    if so_nota or so_arrasto:
        # --nota E --arrasto: UM PERCURSO POR PROCESSO, o do `com`. Quem chama os
        # dois e compara e dois_percursos(), la em cima.
        #
        # As funcoes daqui sao as do --abortar, mais abaixo. Ele fica com as
        # copias dele de proposito: e o modo validado em 07/10/2026 com sete
        # sabotagens, e mexer no corpo dele pediria repetir as sete.
        com = nota_so or arrasto_so
        modo = 'nota' if so_nota else 'arrasto'

        def cor(caixa, pred):
            x0, y0, x1, y1 = caixa
            b = ImageGrab.grab(bbox=(int(ox + x0 * s), int(oy + y0 * s),
                                     int(ox + x1 * s), int(oy + y1 * s))).convert('RGB').tobytes()
            return 100.0 * sum(1 for i in range(0, len(b), 3) if pred(b[i], b[i + 1], b[i + 2])) / (len(b) // 3)

        # MEDIDO nas capturas de 07/10/2026, tema padrao. O acento (24,170,156) e
        # o verde do "Anotar" (41,158,90) sao vizinhos, e quem os separa e o
        # azul: os dois predicados se excluem.
        acento = lambda r, g, b: g > 120 and g > 2 * r and 2 * b >= g + r
        verde = lambda r, g, b: g > 120 and g > 2 * r and 2 * b < g + r

        def foto(x0, y0, x1, y1):
            return ImageGrab.grab(bbox=(int(ox + x0 * s), int(oy + y0 * s),
                                        int(ox + x1 * s), int(oy + y1 * s))).convert('L')

        def mudou(a, b):
            d = ImageChops.difference(a, b).point(lambda v: 255 if v > 32 else 0)
            return 100.0 * d.histogram()[255] / (a.size[0] * a.size[1])

        def guarda_foto(nome):
            if fotos:
                ImageGrab.grab(bbox=area).save(os.path.join(fotos, '%s-%s-%s.png' % (modo, com, nome)))

        def log_agora():
            log.flush()
            return io.open(logp, encoding='utf-8', errors='replace').read()

        def exames():
            return sorted(f for f in os.listdir(env['HM_BL_EXAMS']) if re.match(r'exame-\d+\.bin$', f))

        # A SONDA: uma tecla do tour. Gravando, LvglSimulator::tourOpen a recusa
        # e escreve a recusa no log, sem tocar no exame (caso R8-02 da bateria);
        # fora da gravacao, abre a tela e escreve o nome dela.
        RECUSA = 'tour recusado: exame gravando'

        def sonda(vk):
            t0 = log_agora()
            n_rec, n_tela = t0.count(RECUSA), len(re.findall(r'tela \d+ [\w-]+', t0))
            tecla(vk)
            fim = time.time() + 25
            while time.time() < fim:
                t = log_agora()
                if t.count(RECUSA) > n_rec:
                    return 'gravando'
                telas = re.findall(r'tela \d+ ([\w-]+)', t)
                if len(telas) > n_tela:
                    return telas[-1]
                time.sleep(0.1)
            return 'sem resposta'

        # Cada entrada MEDIDA conta em `entradas`, e vai pelo dispositivo do
        # percurso. Cada clique da PREPARACAO conta em `preparo` (que ja nasce
        # com o da calibracao), e e SEMPRE de mouse, tambem no percurso do dedo:
        # um toque que nao chega tem de FALHAR na primeira coisa que se mede, e
        # nao deixar o ponto de partida sem montar (INVALIDO).
        entradas, preparo = [0], [1]

        def aperta(ponto, ms=80):
            entradas[0] += 1
            x, y = int(ox + ponto[0] * s), int(oy + ponto[1] * s)
            if com == 'dedo':
                toque(x, y, ms)
            else:
                clique_mouse(x, y, ms)

        def prepara(ponto):
            preparo[0] += 1
            clique_mouse(int(ox + ponto[0] * s), int(oy + ponto[1] * s), 80)

        checagens = []

        def confere(texto, ok, detalhe=''):
            checagens.append((texto, bool(ok)))
            print('  [%s] %-70s  %s%s' % (com, texto, 'ok' if ok else 'FALHOU',
                                         '  (%s)' % detalhe if detalhe else ''), flush=True)
            return bool(ok)

        def invalido(motivo, detalhe=''):
            print('INVALIDO: ' + motivo)
            if detalhe:
                print('  ' + detalhe)
            guarda_foto('invalido')
            sys.exit(3)

        def conta_entradas():
            # CADA ENTRADA CHEGOU UMA VEZ, PELO DISPOSITIVO CERTO. O Windows
            # fabrica um clique de mouse de cada toque; aceito, ele vira uma
            # segunda entrada, que cai no que estiver embaixo depois da primeira.
            t = log_agora()
            dedos, cliques = t.count('dedo janela'), t.count('toque janela')
            quer = (entradas[0], preparo[0]) if com == 'dedo' else (0, preparo[0] + entradas[0])
            confere('cada entrada chegou uma vez so, pelo dispositivo certo', (dedos, cliques) == quer,
                    '%d entradas: %d toques e %d cliques de mouse no app, esperados %d e %d; '
                    'mouse fabricado pelo toque e ignorado: %d'
                    % (entradas[0], dedos, cliques, quer[0], quer[1], t.count('mouse vindo do toque, ignorado')))

        def fecha(total):
            ruins = [n for n, ok in checagens if not ok]
            if len(checagens) < total:
                print('  [%s] percurso interrompido na falha: %d de %d checagens nao foram feitas'
                      % (com, total - len(checagens), total), flush=True)
            print('  [%s] %s' % (com, 'PERCURSO OK' if not ruins and len(checagens) == total
                                 else 'FALHOU: %s' % ruins))
            sys.exit(0 if not ruins and len(checagens) == total else 1)

        if so_nota:
            # A NOTA DO EVENTO (desenho 05, 21/09/2026).
            #
            # Coordenadas de TELA, MEDIDAS nas capturas de 07/10/2026 (a caixa da
            # cor de cada botao em 27-nota-do-marcador.png, 36-nota-com-teclado.png
            # e 34-alarme-gravando.png), e nao lidas do codigo: lv_obj_align e
            # relativo a area de conteudo do pai.
            GRAVAR = (709, 448)       # "Iniciar gravacao" e "Finalizar teste", o MESMO botao: 622..795 x 426..469
            MARCAR = (530, 448)       # "Marcar evento": 444..617 x 426..469
            CAMPO = (400, 244)        # o campo, com o painel SEM teclado: 126..675 x 222..266
            ANOTAR = (542, 202)       # "Anotar", com o painel EM CIMA: 410..675 x 179..226
            # Onde se le cada assinatura (o miolo, longe da borda arredondada).
            CX_ANOTAR_BAIXO = (414, 288, 672, 328)   # "Anotar" sem teclado: 410..675 x 284..331
            CX_ANOTAR_CIMA = (414, 183, 672, 223)    # "Anotar" com teclado
            CX_FINALIZAR = (626, 430, 792, 466)      # cheio de acento so GRAVANDO e descoberto
            CX_TECLADO = (0, 252, 800, 476)          # o teclado ocupa y 248..480
            # Medido nas mesmas capturas: "Anotar" 97% no lugar do arranjo e 0% no
            # outro; teclas 36% com o teclado e 6% sem ele (painel aberto, veu por
            # cima); "Finalizar teste" 90% gravando e 0% com o painel aberto.
            cor_de_tecla = lambda r, g, b: abs(r - 24) <= 6 and abs(g - 32) <= 6 and abs(b - 41) <= 6

            def painel():
                embaixo, em_cima = cor(CX_ANOTAR_BAIXO, verde), cor(CX_ANOTAR_CIMA, verde)
                teclas = cor(CX_TECLADO, cor_de_tecla)
                qual = ('sem teclado' if embaixo >= 60 and em_cima <= 5 and teclas < 20 else
                        'com teclado' if em_cima >= 60 and embaixo <= 5 and teclas >= 20 else
                        'fechado' if embaixo <= 5 and em_cima <= 5 else 'indefinido')
                return qual, '"Anotar" embaixo %.0f%%, em cima %.0f%%, teclas %.0f%%' % (embaixo, em_cima, teclas)

            # PREPARACAO, com o MOUSE: F2 abre a monitoracao em "Pronto"; um clique
            # em "Iniciar gravacao" comeca o exame, e um em "Marcar evento" abre o
            # painel. E o caminho do operador.
            tela = sonda(0x71)                                # F2
            time.sleep(1.4)
            pronto = cor(CX_FINALIZAR, acento)
            antes = exames()
            prepara(GRAVAR)
            time.sleep(1.2)
            gravando = cor(CX_FINALIZAR, acento)
            novos = [f for f in exames() if f not in antes]
            estado = sonda(0x70)                              # F1
            if not (tela.startswith('02-') and pronto <= 5 and gravando >= 60
                    and len(novos) == 1 and estado == 'gravando'):
                # Visto no pacote 1.0.13 em 08/10/2026: o exame grava, e o F1 abre
                # a tela inicial assim mesmo. E binario anterior ao R8-02, sem a
                # recusa que serve de sonda.
                antigo = gravando >= 60 and len(novos) == 1 and estado not in ('gravando', 'sem resposta')
                invalido('nao consegui por o exame gravando na monitoracao; nada foi medido.',
                         'F2 -> %s | botao antes %.0f%% e depois %.0f%% de acento | arquivos novos %s | F1 -> %s%s'
                         % (tela, pronto, gravando, novos, estado,
                            ' | o F1 abriu tela com o exame gravando: binario anterior a 24/09/2026 (R8-02)?'
                            if antigo else ''))
            prepara(MARCAR)
            time.sleep(1.2)
            coberto = cor(CX_FINALIZAR, acento)
            aberto, d_aberto = painel()
            # "ABRIU" NAO E "ABRIU SEM TECLADO". O que se exige para medir e so que
            # algo cobriu a monitoracao; o arranjo e a primeira checagem. Com o
            # painel abrindo ja com teclado (como era ate 21/09) o modo tem de
            # FALHAR ali, e nao sair invalido.
            if coberto > 5:
                invalido('o clique em "Marcar evento" nao abriu o painel da nota; nada foi medido.',
                         '"Finalizar teste" segue com %.0f%% de acento | %s' % (coberto, d_aberto))
            print('  [%s] exame gravando em %s, e o painel da nota aberto pelo botao "Marcar evento"'
                  % (com, novos[0]), flush=True)

            def percurso():
                # 1. ABRE SEM TECLADO (o estado que a preparacao deixou).
                guarda_foto('1-aberto')
                if not confere('o painel da nota abre SEM teclado', aberto == 'sem teclado', d_aberto): return

                # 2. O CAMPO SOBE O TECLADO, E O PAINEL SOBE JUNTO.
                faixa = foto(*CX_TECLADO)
                aperta(CAMPO); time.sleep(1.2)
                q, d = painel()
                guarda_foto('2-teclado')
                if not confere('tocar no campo sobe o teclado, e o painel sobe junto', q == 'com teclado',
                               d + ', a faixa de baixo mudou %.1f%%' % mudou(faixa, foto(*CX_TECLADO))): return

                # 3. ANOTAR FECHA TUDO. O ponto e o do "Anotar" com o painel em
                # cima: se o painel nao subiu, o percurso ja parou no passo 2.
                aperta(ANOTAR); time.sleep(1.4)
                q, d = painel()
                f = cor(CX_FINALIZAR, acento)
                guarda_foto('3-fechado')
                if not confere('"Anotar" fecha o painel e o teclado, e a monitoracao volta',
                               q == 'fechado' and f >= 60, d + ', "Finalizar teste" %.0f%%' % f): return

                conta_entradas()

            percurso()
            fecha(4)                                          # sai por sys.exit: daqui em diante e o --arrasto

        # O ARRASTO NO TEMPO DO GRAFICO AMPLIADO.
        #
        # Relatado por uso em 17/09/2026: "o exame continuo nao consigo puxar para
        # ver o que ja saiu da tela", no grafico ampliado e com gravacao em curso.
        # A bateria prova a CONTA do deslocamento chamando calChartsPanForTest(); o
        # que ela nao prova e o caminho do dedo, que passa pelo lv_indev e pode ser
        # tomado por rolagem antes de virar arrasto.
        #
        # COORDENADAS DE TELA, e nao da pagina: a pagina dos graficos comeca em
        # y=40 (a StatusBar fica acima). Na primeira tentativa, em 17/09, a foto
        # era da barra de estado achando que era o botao AO VIVO, e o "0%" nao
        # queria dizer nada. Medido em 30-grafico-no-passado.png (07/10/2026).
        VIVO = (594, 60)                  # botao AO VIVO: 528..659 x 44..75
        CX_VIVO = (532, 48, 656, 72)      # 93% de acento com o botao; 0% sem ele (telas 09, 10, 18, 26 e 31)

        def vivo():
            return cor(CX_VIVO, acento)

        def arrasta(x0, y0, x1, y1):
            # Para a DIREITA = passado, como se a fita corresse sob o dedo.
            entradas[0] += 1
            passos = 30 if com == 'dedo' else 25

            def P(i):
                return (int(ox + (x0 + (x1 - x0) * i / passos) * s),
                        int(oy + (y0 + (y1 - y0) * i / passos) * s))

            if com == 'dedo':
                _contato(*P(0), F_DOWN | F_INRANGE | F_INCONTACT)
                for i in range(1, passos + 1):
                    time.sleep(0.012)
                    _contato(*P(i), F_UPDATE | F_INRANGE | F_INCONTACT)
                time.sleep(0.02)
                _contato(*P(passos), F_UP)
            else:
                # O caminho do mouse no simulador e outro (mouseMoveEvent), e o
                # relato de 17/09/2026 sobre o pacote 1.0.9 era dele: "pelo menos
                # com o mouse o arraste para a direita nao vai".
                exige_frente()
                user32.SetCursorPos(*P(0))
                time.sleep(0.08)
                user32.mouse_event(0x2, 0, 0, 0, 0)            # botao esquerdo desce
                for i in range(1, passos + 1):
                    time.sleep(0.012)
                    exige_frente()
                    user32.SetCursorPos(*P(i))
                time.sleep(0.05)
                user32.mouse_event(0x4, 0, 0, 0, 0)            # e sobe

        # A CHEGADA. Qual tela esta na frente sai do LOG do app; "esta gravando"
        # sai da sonda; "esta no agora" sai do botao AO VIVO sumido depois de um
        # clique de MOUSE nele.
        telas = re.findall(r'tela (\d+) ([\w-]+)', log_agora())
        if not (telas and telas[-1][1].startswith('30-grafico')):
            invalido('o simulador nao abriu a tela 30 do tour pelo HM_BL_TOUR; nada foi arrastado.',
                     'tela na frente pelo log: %s. Binario anterior a 08/10/2026 nao tem o gancho.'
                     % (' '.join(telas[-1]) if telas else '(nenhuma)'))
        estado = sonda(0x70)                                  # F1: gravando, o app recusa e nada muda
        chegada = vivo()
        prepara(VIVO)
        time.sleep(1.2)
        agora = vivo()
        if estado != 'gravando' or agora > 5:
            invalido('nao consegui o grafico ampliado no AGORA com o exame gravando; nada foi arrastado.',
                     'F1 -> %s | AO VIVO %.0f%% ao chegar e %.0f%% depois do clique de mouse' % (estado, chegada, agora))
        print('  [%s] tela 30 do tour pelo HM_BL_TOUR, exame gravando, grafico no agora '
              '(AO VIVO %.0f%% ao chegar, %.0f%% depois do clique de mouse)' % (com, chegada, agora), flush=True)

        def percurso():
            # 1. NO GRAFICO.
            arrasta(400, 260, 700, 260); time.sleep(1.0)
            v = vivo()
            guarda_foto('1-grafico')
            if not confere('arrastar o grafico para a direita mostra o passado', v >= 60,
                           'AO VIVO %.0f%%' % v): return

            # De volta ao agora, com o MOUSE: e preparacao do passo seguinte. Se
            # nao voltar, o passo 2 partiria do passado e o botao ja estaria la.
            prepara(VIVO); time.sleep(1.2)
            v = vivo()
            if v > 5:
                invalido('o clique de mouse em AO VIVO nao devolveu ao agora; a faixa da escala nao foi medida.',
                         'AO VIVO %.0f%%' % v)

            # 2. NA FAIXA DA ESCALA, fora do retangulo do grafico: ate 17/09/2026
            # o arrasto ali nao fazia nada, porque o dedo caia no tile.
            arrasta(25, 260, 325, 260); time.sleep(1.0)      # comeca sobre os numeros
            v = vivo()
            guarda_foto('2-escala')
            if not confere('arrastar na faixa da escala tambem anda no tempo', v >= 60,
                           'AO VIVO %.0f%%' % v): return

            conta_entradas()

        percurso()
        fecha(3)

    if so_usb:
        # O seletor abre SOZINHO ao achar o pendrive (3 s de arranque + a volta
        # de 2 s). As posicoes das linhas saem do log do proprio app, e nao de
        # conta feita aqui: o painel e flex, e supor a altura do titulo erraria
        # a linha sem aviso.
        def log_agora():
            log.flush()
            return io.open(logp, encoding='utf-8', errors='replace').read()

        fim = time.time() + 10
        while 'seletor aberto:' not in log_agora() and time.time() < fim:
            time.sleep(0.25)
        texto = log_agora()
        linhas_sel = {int(m.group(1)): tuple(map(int, m.group(2, 3, 4, 5)))
                      for m in re.finditer(r'seletor linha (\d+) area (-?\d+),(-?\d+),(-?\d+),(-?\d+)', texto)}
        checagens = [('o seletor abriu sozinho ao achar o pendrive', 'seletor aberto:' in texto),
                     ('com o embutido, o ruim e o bom (3 linhas)', len(linhas_sel) == 3)]

        def centro(i):
            x1, y1, x2, y2 = linhas_sel[i]
            return int(ox + (x1 + x2) / 2.0 * s), int(oy + (y1 + y2) / 2.0 * s)

        if len(linhas_sel) == 3:
            antes = ImageGrab.grab(bbox=area)
            toque(*centro(1), 80); time.sleep(0.8)          # ruim.csv: nao pode fazer nada
            t1 = log_agora()
            checagens.append(('toque no arquivo ruim nao troca nada', 'seletor: simulando' not in t1))
            checagens.append(('e o seletor continua aberto', 'seletor fechado' not in t1))

            toque(*centro(2), 80); time.sleep(0.8)          # METABOLIX/exame-b.csv
            depois = ImageGrab.grab(bbox=area)
            t2 = log_agora()
            checagens.append(('UM toque no arquivo bom troca o exame', t2.count('seletor: simulando exame-b.csv') == 1))
            checagens.append(('e fecha o seletor', 'seletor fechado' in t2))
            if fotos:
                antes.save(os.path.join(fotos, 'usb-seletor.png'))
                depois.save(os.path.join(fotos, 'usb-depois.png'))

        ruins = [n for n, ok in checagens if not ok]
        for n, ok in checagens:
            print('  %-50s %s' % (n, 'ok' if ok else 'FALHOU'), flush=True)
        print('SELETOR DO PENDRIVE OK PELO TOQUE' if not ruins else 'FALHOU: %s' % ruins)
        sys.exit(1 if ruins else 0)

    if so_saida:
        class CURSORINFO(ctypes.Structure):
            _fields_ = [('cbSize', wt.DWORD), ('flags', wt.DWORD),
                        ('hCursor', wt.HANDLE), ('ptScreenPos', wt.POINT)]
        hwnd = janelas[0]

        def tela_cheia():
            r = wt.RECT(); user32.GetWindowRect(hwnd, ctypes.byref(r))
            return (r.left, r.top, r.right, r.bottom) == (0, 0, W, H)

        class ICONINFO(ctypes.Structure):
            _fields_ = [('fIcon', wt.BOOL), ('xHotspot', wt.DWORD), ('yHotspot', wt.DWORD),
                        ('hbmMask', wt.HBITMAP), ('hbmColor', wt.HBITMAP)]

        class BITMAP(ctypes.Structure):
            _fields_ = [('bmType', ctypes.c_long), ('bmWidth', ctypes.c_long), ('bmHeight', ctypes.c_long),
                        ('bmWidthBytes', ctypes.c_long), ('bmPlanes', wt.WORD), ('bmBitsPixel', wt.WORD),
                        ('bmBits', ctypes.c_void_p)]

        class BITMAPINFOHEADER(ctypes.Structure):
            _fields_ = [('biSize', wt.DWORD), ('biWidth', ctypes.c_long), ('biHeight', ctypes.c_long),
                        ('biPlanes', wt.WORD), ('biBitCount', wt.WORD), ('biCompression', wt.DWORD),
                        ('biSizeImage', wt.DWORD), ('biXPelsPerMeter', ctypes.c_long),
                        ('biYPelsPerMeter', ctypes.c_long), ('biClrUsed', wt.DWORD), ('biClrImportant', wt.DWORD)]

        gdi32 = ctypes.WinDLL('gdi32')
        # ASSINATURAS DECLARADAS: sem elas o ctypes passa handle de 64 bits como
        # int de 32 e estoura ("int too long to convert") -- foi o que derrubou
        # a primeira rodada desta medida em 12/09/2026, antes de qualquer veredito.
        user32.GetDC.restype = wt.HDC
        user32.GetDC.argtypes = [wt.HWND]
        user32.ReleaseDC.argtypes = [wt.HWND, wt.HDC]
        user32.GetIconInfo.argtypes = [wt.HANDLE, ctypes.c_void_p]
        user32.GetCursorInfo.argtypes = [ctypes.c_void_p]
        gdi32.GetObjectW.argtypes = [wt.HANDLE, ctypes.c_int, ctypes.c_void_p]
        gdi32.GetDIBits.argtypes = [wt.HDC, wt.HANDLE, wt.UINT, wt.UINT, ctypes.c_void_p, ctypes.c_void_p, wt.UINT]
        gdi32.DeleteObject.argtypes = [wt.HANDLE]

        def pixels(hbm):
            bm = BITMAP(); gdi32.GetObjectW(hbm, ctypes.sizeof(BITMAP), ctypes.byref(bm))
            w, h = bm.bmWidth, bm.bmHeight
            bi = BITMAPINFOHEADER(); bi.biSize = ctypes.sizeof(BITMAPINFOHEADER)
            bi.biWidth, bi.biHeight, bi.biPlanes, bi.biBitCount = w, -h, 1, 32
            buf = (ctypes.c_ubyte * (w * h * 4))()
            hdc = user32.GetDC(None)
            gdi32.GetDIBits(hdc, hbm, 0, h, buf, ctypes.byref(bi), 0)
            user32.ReleaseDC(None, hdc)
            return w, h, bytes(buf)

        def cursor_desenha_algo(hcur):
            # OLHA OS PIXELS DO CURSOR, e nao so se ele existe. O Qt::BlankCursor
            # do Qt no Windows e um cursor TRANSPARENTE, com handle de verdade --
            # a primeira versao desta checagem (so hCursor e CURSOR_SHOWING) dizia
            # "seta visivel" com a correcao aplicada, e o teste acusava o
            # simulador em vez da propria medida.
            ii = ICONINFO()
            if not user32.GetIconInfo(hcur, ctypes.byref(ii)):
                return True                                    # na duvida, visivel
            try:
                w, h, mascara = pixels(ii.hbmMask)
                if ii.hbmColor:                                # cursor colorido
                    _, _, cor = pixels(ii.hbmColor)
                    if any(cor[i + 3] for i in range(0, len(cor), 4)):
                        return True                            # alfa > 0: desenha
                    e, x, n = mascara, cor, w * h
                else:                                          # monocromatico: AND em cima, XOR embaixo
                    n = w * (h // 2)
                    e, x = mascara[:n * 4], mascara[n * 4:]
                for i in range(n):
                    if e[i * 4:i * 4 + 3] != bytes((255, 255, 255)) or x[i * 4:i * 4 + 3] != bytes(3):
                        return True                            # AND preto ou XOR aceso: desenha
                return False
            finally:
                if ii.hbmMask: gdi32.DeleteObject(ii.hbmMask)
                if ii.hbmColor: gdi32.DeleteObject(ii.hbmColor)

        def seta_visivel(x, y):
            # mexe o MOUSE de verdade sobre a janela: e isso que faz o Windows
            # pedir o cursor a ela (WM_SETCURSOR)
            exige_frente()
            user32.SetCursorPos(x, y); time.sleep(0.05)
            user32.mouse_event(0x1, 1, 0, 0, 0); time.sleep(0.05)
            user32.mouse_event(0x1, -1, 0, 0, 0); time.sleep(0.25)
            ci = CURSORINFO(); ci.cbSize = ctypes.sizeof(CURSORINFO)
            user32.GetCursorInfo(ctypes.byref(ci))
            return bool(ci.hCursor) and bool(ci.flags & 0x1) and cursor_desenha_algo(ci.hCursor)

        def seta_parada():
            # SEM MEXER O MOUSE: o que o cursor corrente desenharia. Ignora o
            # CURSOR_SHOWING de proposito (ver a docstring do --saida).
            exige_frente()
            ci = CURSORINFO(); ci.cbSize = ctypes.sizeof(CURSORINFO)
            user32.GetCursorInfo(ctypes.byref(ci))
            desenha = bool(ci.hCursor) and cursor_desenha_algo(ci.hCursor)
            print('  seta parada: flags=%d, handle=%s, desenha algo=%s' % (ci.flags, bool(ci.hCursor), desenha))
            return desenha

        def segura(x, y, ms):
            toque(int(x), int(y), ms)

        L = lambda lx, ly: (int(ox + lx * s), int(oy + ly * s))    # LVGL -> tela, em tela cheia
        checagens = []
        guarda = exige_frente

        guarda()
        # A SETA SEGUE A ENTRADA: mouse de verdade a traz, toque a esconde.
        checagens.append(('em tela cheia, mexer o MOUSE mostra a seta', seta_visivel(*L(400, 240))))
        toque(*L(400, 20), 80); time.sleep(0.6)                     # toque no relogio: neutro
        checagens.append(('depois de um TOQUE, a seta nao desenha nada', not seta_parada()))
        checagens.append(('e mexer o mouse de novo traz a seta', seta_visivel(*L(420, 250))))

        guarda()
        toque(*L(770, 20), 150); time.sleep(3.6)
        checagens.append(('toque curto no canto NAO sai da tela cheia', tela_cheia()))

        guarda()                                                   # arrasto que entra no canto vindo de fora
        x0, y0 = L(400, 20); x1, y1 = L(770, 20)
        _contato(x0, y0, F_DOWN | F_INRANGE | F_INCONTACT)
        for i in range(1, 21):
            time.sleep(0.01); _contato(int(x0 + (x1 - x0) * i / 20), y0, F_UPDATE | F_INRANGE | F_INCONTACT)
        fim = time.perf_counter() + 3.6
        while time.perf_counter() < fim:
            time.sleep(0.008); _contato(x1, y1, F_UPDATE | F_INRANGE | F_INCONTACT)
        _contato(x1, y1, F_UP); time.sleep(0.8)
        checagens.append(('arrastar de fora para o canto e segurar NAO sai', tela_cheia()))

        guarda()                                                   # segura 3,6 s, confere, e so entao solta
        xz, yz = L(770, 20)
        _contato(xz, yz, F_DOWN | F_INRANGE | F_INCONTACT)
        fim = time.perf_counter() + 3.6
        while time.perf_counter() < fim:
            time.sleep(0.008); _contato(xz, yz, F_UPDATE | F_INRANGE | F_INCONTACT)
        checagens.append(('com o dedo ainda encostado, NAO troca', tela_cheia()))
        _contato(xz, yz, F_UP); time.sleep(1.2)
        saiu = not tela_cheia()
        checagens.append(('ao soltar, SAI da tela cheia', saiu))
        if saiu:
            # A MOLDURA INTEIRA NA AREA UTIL: barra de titulo e X alcancaveis. A
            # revisao de 14/09/2026 mediu a barra em y=-31. Moldura VISIVEL (DWM),
            # sem a borda invisivel de redimensionar que o GetWindowRect inclui.
            dwm = ctypes.WinDLL('dwmapi')
            dwm.DwmGetWindowAttribute.argtypes = [wt.HWND, wt.DWORD, ctypes.c_void_p, wt.DWORD]
            user32.SystemParametersInfoW.argtypes = [wt.UINT, wt.UINT, ctypes.c_void_p, wt.UINT]
            fr = wt.RECT()
            if dwm.DwmGetWindowAttribute(hwnd, 9, ctypes.byref(fr), ctypes.sizeof(fr)) != 0:
                user32.GetWindowRect(hwnd, ctypes.byref(fr))
            wa = wt.RECT(); user32.SystemParametersInfoW(0x30, 0, ctypes.byref(wa), 0)   # SPI_GETWORKAREA
            print('  moldura (%d,%d)-(%d,%d), area util (%d,%d)-(%d,%d)'
                  % (fr.left, fr.top, fr.right, fr.bottom, wa.left, wa.top, wa.right, wa.bottom))
            checagens.append(('na janela, a barra de titulo e o X ficam dentro da tela',
                              fr.top >= wa.top and fr.left >= wa.left and
                              fr.right <= wa.right and fr.bottom <= wa.bottom))
        checagens.append(('e o simulador segue na frente (o soltar nao caiu fora)', pid_da_frente() == p.pid))

        if saiu:
            r = wt.RECT(); user32.GetClientRect(hwnd, ctypes.byref(r))
            org = wt.POINT(0, 0); user32.ClientToScreen(hwnd, ctypes.byref(org))
            sj = r.right / 800.0                                   # a janela abraca a interface
            J = lambda lx, ly: (int(org.x + lx * sj), int(org.y + ly * sj))
            print('  janela: origem (%d,%d), %dx%d, escala %.3f' % (org.x, org.y, r.right, r.bottom, sj))
            checagens.append(('fora da tela cheia, a seta do mouse volta', seta_visivel(*J(400, 240))))
            if pid_da_frente() == p.pid:
                segura(*J(770, 20), 3600); time.sleep(1.2)
                checagens.append(('o mesmo gesto VOLTA para a tela cheia', tela_cheia()))
            else:
                checagens.append(('o mesmo gesto VOLTA (nao testado: simulador fora da frente)', False))
            checagens.append(('de volta a tela cheia pelo toque, a seta nao desenha nada', not seta_parada()))

        log.flush()
        texto = io.open(logp, encoding='utf-8', errors='replace').read()
        for linha in re.findall(r'(dedo janela .*|gesto de saida: .*)', texto)[-4:]:
            print('  log: ' + linha.strip())
        # SEM MOUSE LIGADO, A SETA NAO MEDE O SIMULADOR (14/10/2026). Com
        # SM_MOUSEPRESENT = 0 o Windows esconde a seta no sistema inteiro: depois
        # de mexer, GetCursorInfo da flags 0 e handle nulo ate sobre outra janela.
        # As tres checagens de "a seta volta" falhavam e acusavam o simulador, e
        # as de "a seta nao desenha nada" passavam sem medir nada. Nesse caso
        # todas as da seta saem INCONCLUSIVO e, se o resto passar, o modo sai
        # INVALIDO (3), e nao FALHOU. As do gesto valem com ou sem mouse.
        sem_mouse = user32.GetSystemMetrics(19) == 0      # SM_MOUSEPRESENT
        ruins = inconclusivas = 0
        for nome, ok in checagens:
            if sem_mouse and 'seta' in nome:
                inconclusivas += 1
                print('  %-50s %s' % (nome, 'INCONCLUSIVO (sem mouse)'))
                continue
            ruins += not ok
            print('  %-50s %s' % (nome, 'ok' if ok else 'FALHOU'))
        if ruins:
            print('%d CHECAGEM(ENS) FALHARAM' % ruins)
            sys.exit(1)
        if inconclusivas:
            print('INVALIDO: o Windows nao ve mouse ligado (SM_MOUSEPRESENT = 0), e sem mouse a '
                  'seta fica escondida em todo o sistema. O gesto de saida passou; as %d '
                  'checagens da seta pedem o mouse ligado.' % inconclusivas)
            sys.exit(3)
        print('CURSOR E SAIDA OK')
        sys.exit(0)

    if so_barra:
        def foto(x0, y0, x1, y1):
            return ImageGrab.grab(bbox=(int(ox + x0 * s), int(oy + y0 * s),
                                        int(ox + x1 * s), int(oy + y1 * s))).convert('L')

        def mudou(a, b):
            d = ImageChops.difference(a, b).point(lambda v: 255 if v > 32 else 0)
            return 100.0 * d.histogram()[255] / (a.size[0] * a.size[1])

        def toca(x, y, ms=80):
            toque(int(ox + x * s), int(oy + y * s), ms)

        # Coordenadas de TELA. A barra de status ocupa y 0..40 e e a mesma em
        # todas as telas; os dois botoes tem 36x30 centrados nela.
        # MEDIDO, e nao lido do codigo. O alinhamento na barra e relativo a
        # area de CONTEUDO dela, e o recuo empurra os dois botoes 22 px: o
        # codigo pede x=6 e o botao nasce em 28..63. A primeira versao deste
        # modo tocou em 24 e 646 -- 4 e 5 px fora -- e acusou "o dedo nao abre o
        # painel" com o dedo chegando certinho na barra, ao lado do botao.
        CASA = (45, 20)         # botao de sair: 28..63
        INFO = (623, 20)        # botao de info: 606..641
        # (o "Fechar" do painel de info mudou de lugar com o Resumo diario;
        # a coordenada dele esta mais abaixo, junto do seletor de data)
        TUDO = (0, 0, 800, 480)

        tecla(0x71)             # F2 = tela 02, a monitoracao
        time.sleep(1.4)
        checagens = []

        a = foto(*TUDO)
        toca(*INFO); time.sleep(1.0)
        b = foto(*TUDO)
        checagens.append(('o dedo abre o resumo diario', mudou(a, b), 5.0, True))

        # O RESUMO DIARIO (21/09/2026) tem um seletor de data: a lista tem de
        # abrir pelo dedo. Ela e um objeto separado do campo, e objeto
        # separado e onde o toque costuma nao chegar.
        SELETOR = (500, 88)     # campo de data do resumo: 408..592, 66..110
        FECHAR = (652, 88)      # "Fechar" do resumo: 602..702, 66..110
        antes = foto(*TUDO)
        toca(*SELETOR); time.sleep(0.9)
        checagens.append(('o seletor de data abre a lista', mudou(antes, foto(*TUDO)), 1.0, True))
        aberta = foto(*TUDO)
        toca(*SELETOR); time.sleep(0.9)
        checagens.append(('e fecha pelo mesmo toque', mudou(aberta, foto(*TUDO)), 1.0, True))

        toca(*FECHAR); time.sleep(1.0)
        checagens.append(('e o Fechar fecha o resumo', mudou(b, foto(*TUDO)), 5.0, True))

        # A VISTA LARGA (desenho 01): o cartao de REE recolhe a coluna da
        # direita, e a pilula de REE a traz de volta.
        CARTAO_REE = (530, 130)  # cartao de REE: 444..617, 72..193
        PILULA_REE = (543, 59)   # pilula de REE na larga: 456..629, 41..77 (PAT_H 38 desde 22/09)
        antes = foto(*TUDO)
        toca(*CARTAO_REE); time.sleep(1.0)
        larga = foto(*TUDO)
        checagens.append(('o cartao de REE abre a vista larga', mudou(antes, larga), 10.0, True))
        toca(*PILULA_REE); time.sleep(1.0)
        checagens.append(('e a pilula volta ao painel', mudou(larga, foto(*TUDO)), 10.0, True))

        c = foto(*TUDO)
        toca(*CASA); time.sleep(1.4)
        d = foto(*TUDO)
        checagens.append(('o dedo sai pela casa', mudou(c, d), 10.0, True))

        # O CONTROLE QUE IMPORTA: fora da monitoracao, o mesmo ponto e barra
        # vazia. Se o botao tivesse ficado para tras, este numero subiria.
        toca(*CASA); time.sleep(1.2)
        checagens.append(('fora dela, o mesmo ponto nao faz nada',
                          mudou(d, foto(*TUDO)), 1.0, False))

        ruins = 0
        for nome, medido, limiar, minimo in checagens:
            ok = (medido >= limiar) if minimo else (medido <= limiar)
            ruins += not ok
            print('  %-38s %5.1f%%  (%s %.1f%%)  %s'
                  % (nome, medido, 'minimo' if minimo else 'maximo', limiar,
                     'ok' if ok else 'FALHOU'))
        if fotos:
            foto(*TUDO).save(os.path.join(fotos, 'barra-fim.png'))
        print('BARRA, RESUMO DIARIO E VISTA LARGA RESPONDEM AO DEDO' if not ruins
              else '%d CHECAGEM(NS) FALHARAM' % ruins)
        sys.exit(1 if ruins else 0)

    if so_abortar:
        # A PERGUNTA DE ABORTAR (R-8, decisao D-5). Um percurso por processo:
        # este e o do `abortar_so`; quem chama os dois e o despacho la em cima.
        com = abortar_so

        # Coordenadas de TELA, MEDIDAS nas capturas de 07/10/2026 (caixa da cor
        # de cada botao, em 39-abortar-confirmacao.png e 34-alarme-gravando.png),
        # e nao lidas do codigo: lv_obj_align e relativo a area de conteudo do pai.
        PARAR = (45, 20)          # botao vermelho da barra: 28..63 x 5..34
        GRAVAR = (709, 448)       # "Iniciar gravacao" e "Finalizar teste", o MESMO botao: 622..795 x 426..469
        MANTER = (259, 306)       # "Manter Exame": 126..391 x 282..329
        DESCARTAR = (543, 306)    # "Descartar Exame": 410..675 x 282..329
        # Onde se le cada assinatura (o miolo, longe da borda arredondada).
        CX_DESCARTAR = (414, 286, 672, 326)   # vermelho de alarme, so com a pergunta aberta
        CX_FAIXA = (130, 214, 672, 254)       # faixa ambar de "nao pode ser desfeita"
        CX_FINALIZAR = (626, 430, 792, 466)   # cheio de acento so GRAVANDO ("Finalizar teste")
        CX_NOVO = (36, 66, 320, 96)           # topo do cartao "Novo exame": so na tela inicial
        TUDO = (0, 0, 800, 480)

        def cor(caixa, pred):
            x0, y0, x1, y1 = caixa
            b = ImageGrab.grab(bbox=(int(ox + x0 * s), int(oy + y0 * s),
                                     int(ox + x1 * s), int(oy + y1 * s))).convert('RGB').tobytes()
            return 100.0 * sum(1 for i in range(0, len(b), 3) if pred(b[i], b[i + 1], b[i + 2])) / (len(b) // 3)

        # Medido nas mesmas capturas: com a pergunta aberta 94% / 93%; nas telas
        # 01, 02, 14, 17, 22 e 34, 0% / 0%. "Finalizar teste" 90%; fora dele, ate 2%.
        vermelho = lambda r, g, b: r > 150 and r > 2 * g and r > 2 * b
        ambar = lambda r, g, b: r > 110 and r > g > b and r - b > 70
        acento = lambda r, g, b: g > 120 and g > 2 * r and b > r

        def pergunta():
            v, a = cor(CX_DESCARTAR, vermelho), cor(CX_FAIXA, ambar)
            qual = 'aberta' if v >= 60 and a >= 60 else 'fechada' if v <= 5 and a <= 5 else 'indefinida'
            return qual, 'vermelho %.0f%%, ambar %.0f%%' % (v, a)

        def foto(x0, y0, x1, y1):
            return ImageGrab.grab(bbox=(int(ox + x0 * s), int(oy + y0 * s),
                                        int(ox + x1 * s), int(oy + y1 * s))).convert('L')

        def mudou(a, b):
            d = ImageChops.difference(a, b).point(lambda v: 255 if v > 32 else 0)
            return 100.0 * d.histogram()[255] / (a.size[0] * a.size[1])

        def guarda_foto(nome):
            if fotos:
                ImageGrab.grab(bbox=area).save(os.path.join(fotos, 'abortar-%s-%s.png' % (com, nome)))

        def log_agora():
            log.flush()
            return io.open(logp, encoding='utf-8', errors='replace').read()

        def exames():
            return sorted(f for f in os.listdir(env['HM_BL_EXAMS']) if re.match(r'exame-\d+\.bin$', f))

        # A SONDA: uma tecla do tour. Gravando, LvglSimulator::tourKey a recusa
        # e escreve a recusa no log, sem tocar no exame (caso R8-02 da bateria);
        # fora da gravacao, abre a tela e escreve o nome dela.
        RECUSA = 'tour recusado: exame gravando'

        def sonda(vk):
            t0 = log_agora()
            n_rec, n_tela = t0.count(RECUSA), len(re.findall(r'tela \d+ [\w-]+', t0))
            tecla(vk)
            fim = time.time() + 25
            while time.time() < fim:
                t = log_agora()
                if t.count(RECUSA) > n_rec:
                    return 'gravando'
                telas = re.findall(r'tela \d+ ([\w-]+)', t)
                if len(telas) > n_tela:
                    return telas[-1]
                time.sleep(0.1)
            return 'sem resposta'

        entradas = [0]

        def aperta(ponto, ms=80):
            entradas[0] += 1
            x, y = int(ox + ponto[0] * s), int(oy + ponto[1] * s)
            if com == 'dedo':
                toque(x, y, ms)
            else:
                clique_mouse(x, y, ms)

        # PREPARACAO, sempre com o MOUSE: F2 abre a monitoracao em "Pronto", e
        # um clique em "Iniciar gravacao" comeca o exame pelo caminho do produto.
        # (O clique de calibracao, la em cima, ja foi um.)
        tela = sonda(0x71)                                # F2
        time.sleep(1.4)
        pronto = cor(CX_FINALIZAR, acento)
        antes = exames()
        clique_mouse(int(ox + GRAVAR[0] * s), int(oy + GRAVAR[1] * s), 80)
        time.sleep(1.2)
        gravando = cor(CX_FINALIZAR, acento)
        com_exame = exames()
        novos = [f for f in com_exame if f not in antes]
        estado = sonda(0x70)                              # F1
        if not (tela.startswith('02-') and pronto <= 5 and gravando >= 60
                and len(novos) == 1 and estado == 'gravando'):
            print('INVALIDO: nao consegui por o exame gravando na monitoracao; nada foi medido.')
            print('  F2 -> %s | botao antes %.0f%% e depois %.0f%% de acento | arquivos novos %s | F1 -> %s'
                  % (tela, pronto, gravando, novos, estado))
            guarda_foto('invalido')
            sys.exit(3)
        print('  [%s] exame gravando em %s, pelo botao "Iniciar gravacao"' % (com, novos[0]), flush=True)

        checagens = []

        def confere(texto, ok, detalhe=''):
            checagens.append((texto, bool(ok)))
            print('  [%s] %-70s  %s%s' % (com, texto, 'ok' if ok else 'FALHOU',
                                         '  (%s)' % detalhe if detalhe else ''), flush=True)
            return bool(ok)

        def segue_gravando():
            e, a = sonda(0x70), exames()
            return e == 'gravando' and a == com_exame, 'F1 -> %s, arquivos %s' % (e, a)

        TOTAL = 12

        def percurso():
            # 1. O PRIMEIRO TOQUE SO PERGUNTA.
            aperta(PARAR); time.sleep(1.0)
            q, d = pergunta()
            guarda_foto('1-pergunta')
            if not confere('um toque no botao vermelho abre a pergunta', q == 'aberta', d): return
            ok, d = segue_gravando()
            if not confere('e NAO descarta: o exame segue gravando, no mesmo arquivo', ok, d): return

            # 2. O VEU ENGOLE. O ponto e o do botao que comecou a gravacao, na
            # preparacao: o alvo esta certo, e sem o veu este toque FINALIZA.
            aperta(GRAVAR); time.sleep(1.2)
            ok, d = segue_gravando()
            if not confere('com a pergunta aberta, tocar em "Finalizar teste" nao finaliza', ok, d): return
            q, d = pergunta()
            if not confere('e a pergunta continua aberta', q == 'aberta', d): return

            # 3. MANTER.
            aperta(MANTER); time.sleep(1.0)
            q, d = pergunta()
            if not confere('"Manter Exame" fecha a pergunta', q == 'fechada', d): return
            ok, d = segue_gravando()
            f = cor(CX_FINALIZAR, acento)
            if not confere('e o exame segue gravando, com a monitoracao de volta', ok and f >= 60,
                           d + ', "Finalizar teste" %.0f%%' % f): return
            monitoracao = foto(*TUDO)

            # 4. DESCARTAR, em dois toques.
            aperta(PARAR); time.sleep(1.0)
            q, d = pergunta()
            if not confere('o botao vermelho pergunta de novo', q == 'aberta', d): return
            aperta(DESCARTAR); time.sleep(1.6)
            q, d = pergunta()
            n = cor(CX_NOVO, acento)
            depois = foto(*TUDO)
            guarda_foto('4-descartado')
            if not confere('"Descartar Exame" fecha a pergunta e leva a tela inicial',
                           q == 'fechada' and n >= 60, d + ', "Novo exame" %.0f%%' % n): return
            a = exames()
            if not confere('sem exame salvo: a gravacao foi apagada e nada ficou no lugar', a == antes,
                           'arquivos %s, antes do exame %s' % (a, antes)): return
            e = sonda(0x70)
            if not confere('e nao ha mais exame gravando', e == '01-inicial', 'F1 -> %s' % e): return
            # O F1 acabou de abrir a tela inicial pelo tour: tem de ser a mesma
            # que o "Descartar" deixou. O relogio da barra muda; o resto nao.
            # E A REGUA SE PROVA NA MESMA RODADA: contra a foto da monitoracao
            # ela tem de acusar diferenca, senao "0,0%" seria so cegueira.
            time.sleep(1.4)
            m, regua = mudou(depois, foto(*TUDO)), mudou(depois, monitoracao)
            if not confere('a tela que ficou e a mesma que o F1 abre', m <= 3.0 and regua >= 10.0,
                           'difere %.1f%%; da monitoracao, %.1f%%' % (m, regua)): return

            # 5. CADA ENTRADA CHEGOU UMA VEZ, PELO DISPOSITIVO CERTO. Cliques de
            # mouse aceitos alem das entradas: 1 da calibracao + 1 da preparacao.
            t = log_agora()
            dedos, cliques = t.count('dedo janela'), t.count('toque janela')
            quer = (entradas[0], 2) if com == 'dedo' else (0, 2 + entradas[0])
            confere('cada entrada chegou uma vez so, pelo dispositivo certo', (dedos, cliques) == quer,
                    '%d entradas: %d toques e %d cliques de mouse no app, esperados %d e %d; '
                    'mouse fabricado pelo toque e ignorado: %d'
                    % (entradas[0], dedos, cliques, quer[0], quer[1], t.count('mouse vindo do toque, ignorado')))

        percurso()
        ruins = [n for n, ok in checagens if not ok]
        if len(checagens) < TOTAL:
            print('  [%s] percurso interrompido na falha: %d de %d checagens nao foram feitas'
                  % (com, TOTAL - len(checagens), TOTAL), flush=True)
        print('  [%s] %s' % (com, 'PERCURSO OK' if not ruins and len(checagens) == TOTAL
                             else 'FALHOU: %s' % ruins))
        sys.exit(0 if not ruins and len(checagens) == TOTAL else 1)

    if so_widgets:
        def foto(x0, y0, x1, y1):
            return ImageGrab.grab(bbox=(int(ox + x0 * s), int(oy + y0 * s),
                                        int(ox + x1 * s), int(oy + y1 * s))).convert('L')

        def mudou(a, b):
            d = ImageChops.difference(a, b).point(lambda v: 255 if v > 32 else 0)
            return 100.0 * d.histogram()[255] / (a.size[0] * a.size[1])

        def arrasta(x0, y0, x1, y1, passos=24, ms=10):
            _contato(int(ox + x0 * s), int(oy + y0 * s), F_DOWN | F_INRANGE | F_INCONTACT)
            for i in range(1, passos + 1):
                time.sleep(ms / 1000.0)
                _contato(int(ox + (x0 + (x1 - x0) * i / passos) * s),
                         int(oy + (y0 + (y1 - y0) * i / passos) * s), F_UPDATE | F_INRANGE | F_INCONTACT)
            time.sleep(0.02)
            _contato(int(ox + x1 * s), int(oy + y1 * s), F_UP)

        def toca(x, y, ms=80):
            toque(int(ox + x * s), int(oy + y * s), ms)

        checagens = []
        # DROPDOWN do intervalo: pagina (24,86) 300x44 -> tela (24,126)-(324,170)
        tecla(0x76); time.sleep(1.2)
        fechado, valor_antes = foto(0, 100, 500, 300), foto(24, 126, 324, 170)
        toca(174, 148); time.sleep(0.9)
        checagens.append(('a lista do dropdown abre', mudou(fechado, foto(0, 100, 500, 300)), 5.0))
        toca(174, 228); time.sleep(0.9)                       # 2a opcao
        checagens.append(('escolher opcao muda o valor', mudou(valor_antes, foto(24, 126, 324, 170)), 0.2))
        # SLIDER do brilho: pagina (420,94) 240x12
        tecla(0x76); time.sleep(1.0)
        a_sl = foto(410, 120, 670, 160)
        arrasta(470, 140, 640, 140); time.sleep(0.8)
        checagens.append(('o dedo arrasta o slider', mudou(a_sl, foto(410, 120, 670, 160)), 5.0))
        # TECLADO do cadastro: campo do nome em (24,88) 340x44
        tecla(0x73); time.sleep(1.2)
        a_kb = foto(0, 240, 800, 480)
        toca(194, 150); time.sleep(1.2)
        checagens.append(('o teclado sobe ao tocar no campo', mudou(a_kb, foto(0, 240, 800, 480)), 10.0))
        a_tx = foto(24, 128, 364, 172)
        for tecla_xy in [(120, 300), (300, 300), (500, 300)]:
            toca(*tecla_xy); time.sleep(0.5)
        checagens.append(('as teclas escrevem no campo', mudou(a_tx, foto(24, 128, 364, 172)), 0.3))
        # TROCA DE GRAFICO por arrasto vertical (tileview em coluna)
        tecla(0x78); time.sleep(1.2)
        a_gr = foto(0, 40, 800, 480)
        arrasta(400, 380, 400, 120); time.sleep(1.2)
        checagens.append(('arrastar para cima troca de grafico', mudou(a_gr, foto(0, 40, 800, 480)), 0.5))

        ruins = 0
        for nome, medido, limiar in checagens:
            ok = medido >= limiar
            ruins += not ok
            print('  %-38s %5.1f%%  (minimo %.1f%%)  %s' % (nome, medido, limiar, 'ok' if ok else 'FALHOU'))
        print('TODOS OS CONTROLES RESPONDEM AO DEDO' if not ruins else '%d CONTROLE(S) NAO RESPONDERAM' % ruins)
        print('(fumaca: nao pega o defeito de ORDEM do toque -- para isso, rode sem --widgets)')
        sys.exit(1 if ruins else 0)

    for modo, segura in [('mouse', 80), ('toque', 10), ('toque', 80), ('toque', 150), ('toque-duplo', 80)]:
        ok = 0
        for n in range(6):
            if pid_da_frente() != p.pid:
                aborta('a janela da frente nao e o simulador')
            tecla(0x76); time.sleep(0.8)                    # F7 = Configuracoes
            a = ImageGrab.grab(bbox=area)
            if modo == 'mouse':
                clique_mouse(bx, by, segura)
            elif modo == 'toque':
                toque(bx, by, segura)
            else:
                toque(bx, by, segura); time.sleep(0.12); toque(bx, by, segura)
            time.sleep(0.8)
            b = ImageGrab.grab(bbox=area)
            dif = ImageChops.difference(a.convert('L'), b.convert('L')).point(lambda v: 255 if v > 24 else 0)
            frac = dif.histogram()[255] / float(dif.size[0] * dif.size[1])
            ok += frac > 0.03                               # navegar troca ~12%; sem clique, 0%
            if fotos and n == 0:
                b.save(os.path.join(fotos, '%s-%03dms.png' % (modo, segura)))
        resultado.append((modo, segura, ok))
        print('  %-12s %3d ms: %d de 6 viraram clique' % (modo, segura, ok), flush=True)
finally:
    p.kill()
    log.close()

if resultado and resultado[0][2] != 6:
    print('INVALIDO: o mouse nao navegou 6 de 6 -- alvo, tela ou escala errados, e nao o toque.')
    sys.exit(3)
perdidos = [r for r in resultado[1:] if r[2] != 6]
print('TODO TOQUE CLICOU' if not perdidos else 'TOQUE PERDIDO: %s' % perdidos)

# CLIQUE DE MOUSE FABRICADO PELO WINDOWS A PARTIR DO TOQUE. A revisao de
# 14/09/2026 contou, num log desta ferramenta, 30 toques e 30 cliques de mouse
# extras ACEITOS. "Tela mudou" nao distingue um clique de dois; a contagem sim.
# Aceitos esperados: 1 de calibracao + 6 do modo mouse.
texto = io.open(logp, encoding='utf-8', errors='replace').read()
aceitos = texto.count('toque janela')
toques = texto.count('dedo janela')
ignorados = texto.count('mouse vindo do toque, ignorado')
extras = max(0, aceitos - 7)
print('cliques de mouse aceitos: %d (esperado 7) | toques: %d | mouse do toque ignorado: %d'
      % (aceitos, toques, ignorados))
print('NENHUM CLIQUE DE MOUSE DUPLICANDO TOQUE' if not extras else 'CLIQUES DE MOUSE A MAIS, ACEITOS: %d' % extras)
sys.exit(1 if (perdidos or extras) else 0)
