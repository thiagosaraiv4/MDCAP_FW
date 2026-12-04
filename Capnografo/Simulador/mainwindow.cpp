#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QScreen>
#include <QGuiApplication>
#include <QTouchEvent>

#define DISPLAY_VER 480
#define DISPLAY_HOR 800

/**
 * Quanto ampliar a janela.
 *
 * O padrao leva os 480 px do aparelho a 1080 — 2,25x, dando 1800x1080. Serve
 * para mostrar a interface numa tela de congresso sem redesenhar as 32 telas,
 * que sao posicionadas em pixels absolutos de 800x480.
 *
 * NAO amplia alem do que a tela do computador comporta: num monitor menor a
 * janela seria maior que a area util e o rodape — onde ficam "Continuar",
 * "Iniciar gravacao" e o teclado — sairia por baixo, inalcancavel. Cai para o
 * maior fator que cabe, com folga para a barra de titulo.
 *
 * HM_BL_SCALE sobrescreve, para quem quiser 1x no desenvolvimento ou 3x numa
 * tela 4K.
 */
static double displayScaleFor(const QWidget * w, bool telaCheia)
{
    QByteArray env = qgetenv("HM_BL_SCALE");
    if(!env.isEmpty()) {
        bool ok = false;
        double v = env.toDouble(&ok);
        if(ok && v >= 0.25) return v;   /* abaixo de 1 tambem: ver aplicaEscala */
    }

    double desejado = 1080.0 / (double)DISPLAY_VER;   /* 2,25 */

    const QScreen * scr = w->screen() ? w->screen() : QGuiApplication::primaryScreen();
    if(!scr) return desejado;

    /* Em tela cheia nao ha barra de titulo NEM barra de tarefas a descontar: a
     * janela ocupa a tela fisica inteira. Descontar mesmo assim jogava a escala
     * para baixo sem motivo — num monitor de 1920x1080 dava 2,0 e sobrava faixa
     * cinza, quando 2,25 preenche a altura exata. */
    QSize  util     = telaCheia ? scr->geometry().size() : scr->availableSize();
    double desconto = telaCheia ? 0.0 : 80.0;

    /* 80 px de desconto na altura, fora da tela cheia: barra de titulo mais
     * margem do gerenciador de janelas. Sem isso a janela nasce alta demais e o
     * rodape fica fora. */
    double cabeH = (double)util.width()               / (double)DISPLAY_HOR;
    double cabeV = ((double)util.height() - desconto) / (double)DISPLAY_VER;
    double cabe  = (cabeH < cabeV) ? cabeH : cabeV;

    /* SEM PRENDER EM 1,0. Se 800x480 nao couber, ENCOLHE -- ilegivel de longe
     * ainda e melhor que a ultima faixa fora da tela, que e onde ficam
     * "Continuar" e "Iniciar gravacao". Prendia ate 11/09/2026, e o caso real
     * que isso cobre e o painel com escala do Windows diferente de 100%: a
     * 125%, os 800x480 fisicos da Advantech viram 640x384 logicos para o Qt. */
    if(cabe < 0.25) cabe = 0.25;
    return (desejado < cabe) ? desejado : cabe;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    lvgl = new LvglSimulator(DISPLAY_HOR, DISPLAY_VER);
    /* CENTRALIZADA, com moldura preta (27/10/2026). A interface tem a proporcao
     * do aparelho (5:3), e o monitor comum e 16:9: em tela cheia a 1080p ela
     * ocupa 1800 dos 1920 px, e ficava encostada a esquerda com uma faixa
     * cinza de 120 px a direita. Agora sobram 60 px pretos de cada lado, como a
     * moldura do aparelho. Na janela normal nao muda nada: ela abraca a
     * interface. O toque continua certo porque e mapeado pelo proprio widget
     * (toLvgl, mapFrom), e nao pela origem da janela. */
    ui->Frame->addWidget(lvgl, 0, Qt::AlignCenter);
    {
        QPalette pal = palette();
        pal.setColor(QPalette::Window, Qt::black);
        setPalette(pal);
        setAutoFillBackground(true);
        if(centralWidget()) {
            centralWidget()->setPalette(pal);
            centralWidget()->setAutoFillBackground(true);
        }
    }
    /* O titulo nasce com o nome, e nao com o "MainWindow" do .ui. */
    setWindowTitle(QStringLiteral("Metabolix M1"));

    /* NASCE EM TELA CHEIA.
     *
     * O aparelho de apresentacao e um painel Advantech de 7" com EXATAMENTE
     * 800x480 — a mesma resolucao da interface. Nessa tela a janela nao cabe:
     * a barra de titulo (~31 px) empurra a ultima faixa para fora por baixo, e
     * e justamente onde ficam "Continuar" e "Iniciar gravacao". Com a origem em
     * (100,100) que estava aqui antes, ainda saiam 100 px pela direita.
     *
     * Em tela cheia num painel 800x480 a escala resolve para 1,0 e os pixels do
     * LVGL caem um a um sobre os do vidro, sem reamostragem — a mesma condicao
     * do LTDC no aparelho.
     *
     * setWindowState antes do show(): quem mostra a janela e o main(), e
     * showFullScreen() aqui obrigaria a mostrar duas vezes.
     *
     * Ctrl+F continua saindo, para quem tiver teclado. */
    setWindowState(Qt::WindowFullScreen);
    aplicaEscala(true);

    /* O TOQUE ENTRA COMO TOQUE, e nao como mouse que o Qt inventa a partir dele.
     *
     * Sem isto o Qt converte o toque em QMouseEvent, e num toque de verdade do
     * Windows o mousePressEvent chega DEPOIS de o dedo sair: a sequencia vista
     * aqui era "soltou, apertou". O toque ficava preso em PRESSED, nenhum clique
     * saia, e o segundo toque e que soltava -- era o "precisa tocar 2x" que o
     * Ricardo viu no painel em 10/09/2026. Reproduzido com toque injetado pelo
     * proprio Windows (InjectTouchInput): mouse 6 de 6, toque unico 0 de 6,
     * toque duplo 6 de 6. Com o mouse nada disso acontece, por isso passou.
     *
     * Aceitando o toque aqui (ver event()), o Qt nao sintetiza mais o mouse para
     * ele, e o aperto chega quando o dedo encosta. */
    setAttribute(Qt::WA_AcceptTouchEvents);

    /* A SETA SEGUE A ENTRADA, em tela cheia: some com o toque, volta assim que
     * o mouse de verdade se mexe (setaDoMouse).
     *
     * Na 1.0.6 e na 1.0.7 ela sumia SEMPRE em tela cheia -- pedido para o painel
     * de toque, onde a seta ficava parada no meio da interface. Mas o simulador
     * abre em tela cheia tambem no PC, e ali o mouse ficou inusavel: os cliques
     * funcionavam, sem se ver onde (Thiago, 14/09/2026).
     *
     * Nasce escondida: no painel ninguem mexe mouse, e no PC o primeiro
     * movimento a traz. Cursor de WIDGET, e nao setOverrideCursor(): vale so
     * para esta janela. O LvglSimulator herda, e o rastreamento de mouse ligado
     * nos tres niveis faz o movimento SEM botao chegar ate mouseMoveEvent. */
    setCursor(Qt::BlankCursor);
    setMouseTracking(true);
    if(centralWidget()) centralWidget()->setMouseTracking(true);
    lvgl->setMouseTracking(true);

    m_saidaPoll.setInterval(100);
    connect(&m_saidaPoll, &QTimer::timeout, this, [this]() { verificaGestoSaida(); });
}

void MainWindow::alternaTelaCheia()
{
    if(isFullScreen()) { showNormal();     aplicaEscala(false); unsetCursor(); }
    else               { showFullScreen();  aplicaEscala(true);  setCursor(Qt::BlankCursor); }
}

/**
 * SAIDA SEM TECLADO -- dedo parado 3 s no canto da bateria, e SOLTO.
 *
 * Na Advantech, sem teclado, a tela cheia nao tinha saida: Ctrl+F e Alt+F4
 * precisam de teclas. O gesto alterna para janela (barra de tarefas e o X de
 * volta) e o mesmo gesto volta para a tela cheia. ALTERNA, e nao fecha: e
 * reversivel, e disparado por engano nao perde exame em andamento.
 *
 * A TROCA E DEPOIS DE SOLTAR, e nao aos 3 s com o dedo encostado. Na primeira
 * versao (12/09/2026) ela vinha aos 3 s: a janela encolhia debaixo do dedo, e o
 * soltar caia FORA dela -- no teste, em x=1732 com a janela nova terminando em
 * ~1702 -- e o Windows deu a frente para a janela de tras. No painel e pior: o
 * canto superior direito de uma janela normal e o X de fechar. Segurar 3 s so
 * deixa PRONTO; soltar troca, SAIDA_ATRASO_MS depois, para o que o Windows gera
 * ao soltar um dedo segurado (o clique direito) ainda cair na tela cheia.
 *
 * ONDE: x >= 728 e y < 40, sobre o percentual e o icone da bateria. Nenhum dos
 * dois reage a toque. O sino, a esquerda, SILENCIA ALARME e e clicavel ate
 * ~716 (a area de clique dele e estendida em 12 px), por isso a zona comeca
 * depois dele, com folga. A bateria confere em TODAS as telas que a zona
 * continua neutra -- se alguem puser um botao ali, ela acusa.
 *
 * O QUE NAO DISPARA: toque curto; dedo que comeca fora e entra arrastando
 * (arrasto de grafico passando pelo canto); dedo que sai da zona; perder o
 * foco. So conta o dedo que ENCOSTA na zona e fica nela.
 */
void MainWindow::setaDoMouse(bool mostra)
{
    if(!isFullScreen()) return;                   /* fora da tela cheia, sempre visivel */
    const bool mostrando = cursor().shape() != Qt::BlankCursor;
    if(mostra == mostrando) return;               /* nao repete a chamada a cada movimento */
    if(mostra) unsetCursor();
    else       setCursor(Qt::BlankCursor);
}

bool MainWindow::dedoParaLvgl(bool dedo, const QPoint & p)
{
    const bool naZona = p.x() >= SAIDA_X0 && p.x() < DISPLAY_HOR &&
                        p.y() >= 0 && p.y() < SAIDA_Y1;

    if(dedo && !m_dedoAnterior) {                 /* encostou agora */
        m_saidaArmado = naZona;
        m_saidaPronta = false;
        if(naZona) { m_saidaDesde.start(); m_saidaPoll.start(); }
    }
    else if(dedo && !naZona) {                    /* arrastou para fora do canto */
        m_saidaArmado = false;
        m_saidaPronta = false;
        m_saidaPoll.stop();
    }
    else if(!dedo) {                              /* soltou */
        if(m_saidaArmado && (m_saidaPronta || m_saidaDesde.elapsed() >= SAIDA_MS))
            m_saidaPendente = true;
        /* Agenda -- ou REAGENDA -- a partir DESTE soltar. Reagendar cobre o dedo
         * que volta a encostar nos 300 ms depois do gesto: a troca espera ele
         * sair, e so vem SAIDA_ATRASO_MS depois do ultimo soltar. */
        if(m_saidaPendente) agendaSaida();
        m_saidaArmado = false;
        m_saidaPronta = false;
        m_saidaPoll.stop();
    }
    m_dedoAnterior = dedo;

    /* Tudo vai ao LVGL, inclusive o dedo do gesto: a zona e neutra (a bateria
     * confere) e, como a troca so vem depois de soltar, nao existe mais dedo
     * encostado sobre a janela ja redimensionada. */
    return true;
}

bool MainWindow::verificaGestoSaida()
{
    if(!m_saidaArmado || m_saidaPronta || m_saidaDesde.elapsed() < SAIDA_MS) return false;
    m_saidaPronta = true;
    m_saidaPoll.stop();
    qDebug() << "gesto de saida: pronto, soltar troca";
    return true;
}

void MainWindow::agendaSaida()
{
    /* So o agendamento mais novo vale: um singleShot antigo, disparando logo
     * depois de um soltar mais recente, trocaria a janela cedo demais. */
    const int geracao = ++m_saidaGeracao;
    QTimer::singleShot(SAIDA_ATRASO_MS, this, [this, geracao]() {
        if(geracao == m_saidaGeracao) executaSaidaPendente();
    });
}

bool MainWindow::executaSaidaPendente()
{
    if(!m_saidaPendente) return false;
    /* DEDO ENCOSTADO DE NOVO: nao troca. Seria o defeito da primeira versao do
     * gesto voltando pela porta dos 300 ms -- soltar pronto e encostar de novo
     * antes da troca. Achado pela revisao de 14/09/2026. O soltar desse dedo
     * reagenda (dedoParaLvgl). */
    if(m_dedoAnterior) return false;
    m_saidaPendente = false;
    qDebug() << "gesto de saida:" << (isFullScreen() ? "tela cheia -> janela" : "janela -> tela cheia");
    lvgl->cancelTouch();
    alternaTelaCheia();
    return true;
}

void MainWindow::aplicaEscala(bool telaCheia)
{
    double s = displayScaleFor(this, telaCheia);
    lvgl->setDisplayScale(s);

    if(telaCheia) return;   /* em tela cheia quem manda na geometria e o sistema */

    const int larg = (int)(DISPLAY_HOR * s);
    const int alt  = (int)(DISPLAY_VER * s);

    /* A janela acompanha o widget e nao o contrario: o LvglSimulator tem
     * tamanho fixo depois da escala, e deixar a janela redimensionavel so
     * criaria faixa cinza em volta. */
    resize(larg, alt);
    adjustSize();

    /* MOVE, E NAO setGeometry. Numa janela de topo, setGeometry() posiciona a
     * AREA INTERNA: com y=0, a barra de titulo -- e o X de fechar -- ia para
     * y=-31, fora da tela. Medido pela revisao de 14/09/2026 neste PC, e pela
     * conta o mesmo no painel 800x480: la, depois do gesto de saida, o X que o
     * LEIA-ME prometia nao era alcancavel por dedo. move() posiciona a MOLDURA.
     *
     * availableGeometry(), e nao availableSize(): a barra de tarefas pode estar
     * em cima ou a esquerda, e a origem da area util deixa de ser (0,0).
     *
     * A origem +100 so serve em tela grande; num painel encosta no canto. */
    const QScreen * scr = screen() ? screen() : QGuiApplication::primaryScreen();
    const QRect util = scr ? scr->availableGeometry() : QRect(0, 0, larg, alt);
    const int x = util.left() + ((util.width()  >= larg + 100) ? 100 : 0);
    const int y = util.top()  + ((util.height() >= alt  + 100) ? 100 : 0);
    move(x, y);
}

/**
 * Solta o toque quando a janela deixa de ser a ativa.
 *
 * m_left_button_down so voltava a false no mouseReleaseEvent. Se o release se
 * perde — teclado virtual do Windows subindo, notificacao roubando a ativacao
 * no meio do toque, o gesto de segurar do Windows virando botao direito — o
 * LVGL fica lendo PRESSED para sempre e a tela passa a se comportar como se
 * houvesse um dedo encostado. Nao ha como sair disso sem reiniciar, e numa
 * apresentacao isso e o fim.
 *
 * WindowDeactivate e TouchCancel, e nao Leave: durante um arrasto o Qt agarra o
 * mouse e o Leave chega em movimento legitimo — cancelaria a panoramica do
 * grafico de tendencias (calCharts.c), que e um arrasto de verdade.
 */
bool MainWindow::event(QEvent *e)
{
    if(e->type() == QEvent::WindowDeactivate || e->type() == QEvent::TouchCancel) {
        lvgl->cancelTouch();   /* solta E descarta aperto nao lido: sem clique fantasma */
        m_saidaArmado = false; /* e o gesto de saida nao sobrevive a um toque perdido */
        m_saidaPronta = false;
        m_saidaPoll.stop();
        m_dedoAnterior = false;
    }

    /* O dedo, direto para o LVGL -- ver o WA_AcceptTouchEvents no construtor.
     *
     * So o primeiro ponto: o aparelho e de um dedo, e o LVGL tambem. A posicao
     * sai da coordenada GLOBAL, e nao de position(): o toque pode ser entregue a
     * este widget vindo de um filho, e o global nao depende de quem recebeu.
     *
     * Aceitar e devolver true e o que impede o Qt de fabricar o mouse. */
    if(e->type() == QEvent::TouchBegin || e->type() == QEvent::TouchUpdate ||
       e->type() == QEvent::TouchEnd) {
        const QTouchEvent * t = static_cast<const QTouchEvent *>(e);
        if(!t->points().isEmpty()) {
            const QEventPoint & pt = t->points().first();
            const QPoint p = toLvgl(mapFromGlobal(pt.globalPosition()).toPoint());
            const bool dedo = e->type() != QEvent::TouchEnd &&
                              pt.state() != QEventPoint::Released;
            /* So no primeiro contato, para nao encher o log: e o que a
             * ferramenta de toque le para saber onde a interface esta. */
            if(e->type() == QEvent::TouchBegin) {
                qDebug() << "dedo janela" << mapFromGlobal(pt.globalPosition()).toPoint() << "-> lvgl" << p;
                setaDoMouse(false);               /* toque: a seta sai de cima da interface */
            }
            if(dedoParaLvgl(dedo, p)) lvgl->setLeft_button_down(dedo, p.x(), p.y());
        }
        e->accept();
        return true;
    }
    return QMainWindow::event(e);
}

MainWindow::~MainWindow()
{
    delete ui;
}

/**
 * Converte a posicao do mouse para o espaco de coordenadas do LVGL.
 *
 * event->pos() e relativo a JANELA. O widget do LVGL fica dentro de um layout,
 * abaixo da barra de titulo, entao havia um deslocamento constante para cima:
 * o LVGL recebia sempre um Y menor que o ponto realmente clicado.
 *
 * No meio da tela isso passava despercebido — o alvo e grande e o erro cabia
 * dentro dele. Na ultima fileira de botoes o deslocamento jogava o toque para
 * fora do botao, e "Iniciar gravacao" nunca era clicado. mapFrom() resolve
 * qualquer que seja a margem do layout.
 */
QPoint MainWindow::toLvgl(const QPoint &windowPos) const
{
    QPoint p = lvgl->mapFrom(const_cast<MainWindow *>(this), windowPos);

    /* DESFAZ A AMPLIACAO. O widget mostra 800x480 esticado; o LVGL so conhece
     * 800x480. Sem esta divisao, um toque no canto direito da janela ampliada
     * chegaria ao LVGL como x=1800 — fora da tela, e todo toque da metade
     * direita seria engolido. */
    /* DIVIDE EM QUALQUER ESCALA, e nao so acima de 1. Com a interface
     * encolhida (escala < 1), nao dividir punha o dedo mais para a direita e
     * mais para baixo do que ele estava -- e quanto mais longe do canto, maior
     * o erro. Ate 11/09/2026 escala < 1 nem existia, entao o `if` bastava. */
    const double s = lvgl->displayScale();
    if(s > 0.0 && s != 1.0) {
        p.setX((int)(p.x() / s));
        p.setY((int)(p.y() / s));
    }
    return p;
}

/**
 * O MOUSE QUE O WINDOWS FABRICA A PARTIR DO TOQUE fica de fora.
 *
 * O toque ja chega inteiro por event() (TouchBegin/Update/End). Mas o Windows
 * gera tambem um clique esquerdo de mouse para cada toque, e o Qt o entrega
 * marcado como sintetizado pelo sistema. A revisao de 14/09/2026 contou, nos
 * logs dos testes de toque real: 30 toques e 30 cliques de mouse extras
 * ACEITOS. Neste PC eles se fundiam com o toque (tres toques escreveram tres
 * letras), mas isso dependia de o LVGL nao ler o dedo entre os dois -- num PC
 * mais lento, um toque podia virar dois cliques, e no arrasto o ponteiro
 * saltava de volta ao ponto de partida.
 *
 * Duas marcas, porque o Qt usa uma ou outra conforme a versao: a origem do
 * evento (source) e o tipo do dispositivo apontador.
 */
static bool mouseVemDoToque(const QMouseEvent * e)
{
    QT_WARNING_PUSH
    QT_WARNING_DISABLE_DEPRECATED
    const bool sintetizado = e->source() != Qt::MouseEventNotSynthesized;
    QT_WARNING_POP
    const bool dispositivoDeToque = e->pointingDevice() &&
        e->pointingDevice()->type() == QInputDevice::DeviceType::TouchScreen;
    return sintetizado || dispositivoDeToque;
}

/* SO O BOTAO ESQUERDO APERTA A TELA. O Windows transforma "segurar o dedo" em
 * clique DIREITO ao soltar; sem este filtro, cada gesto de saida mandaria um
 * aperto a mais para o LVGL. E botao direito nunca foi toque. */
void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if(event->button() != Qt::LeftButton) return;
    if(mouseVemDoToque(event)) {
        qDebug() << "mouse vindo do toque, ignorado" << event->pos();
        return;
    }
    setaDoMouse(true);                            /* mouse de verdade: a seta volta */
    QPoint p = toLvgl(event->pos());
    if(dedoParaLvgl(true, p)) lvgl->setLeft_button_down(true, p.x(), p.y());
    qDebug() << "toque janela" << event->pos() << "-> lvgl" << p;
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if(event->button() != Qt::LeftButton || mouseVemDoToque(event)) return;
    QPoint p = toLvgl(event->pos());
    if(dedoParaLvgl(false, p)) lvgl->setLeft_button_down(false, p.x(), p.y());
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    /* O movimento que o Windows fabrica a partir do toque NAO traz a seta:
     * sem este filtro vindo primeiro, cada toque a esconderia e a traria de
     * volta no mesmo instante. */
    if(mouseVemDoToque(event)) return;
    setaDoMouse(true);                            /* mouse de verdade: a seta volta */
    if(!(event->buttons() & Qt::LeftButton)) return;
    QPoint p = toLvgl(event->pos());
    if(dedoParaLvgl(true, p)) lvgl->setLeft_button_down(true, p.x(), p.y());
}

extern "C"
{
extern void loadPowerScreen();
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    /* F1..F11 abrem as telas direto. O numero da tecla e o mesmo do prefixo do
     * PNG que a captura gera:
     *   F1  monitor      F2 menu        F3 home       F4 configuracoes
     *   F5  geral        F6 alarmes     F7 paciente   F8 sensor CO2
     *   F9  sensor SpO2  F10 calorimetro Ventilador   F11 calorimetro Espontaneo
     *   F12 paciente e modo             F13 calibracao
     * Atalho de simulador: as telas novas ainda nao tem caminho de navegacao
     * no firmware, e sem isto nao ha como olha-las rodando. */
    /* PageDown/PageUp percorrem TODAS as telas em ciclo. Existe porque a maioria
     * dos teclados para no F12, e as telas de 13 em diante ficariam
     * inalcancaveis. Este e o caminho que sempre funciona; as teclas F sao
     * atalho para quem tem. */
    /* Ctrl+F alterna tela cheia. F1..F15 e PageUp/PageDown ja sao das telas do
     * tour, entao nao sobrou tecla de funcao — e sem tela cheia a barra de
     * titulo rouba altura justamente onde ela e escassa, num projetor. */
    if(event->key() == Qt::Key_F &&
       (event->modifiers() & Qt::ControlModifier)) {
        alternaTelaCheia();
        return;
    }

    /* Ctrl+E: exames do pendrive. No painel o seletor abre sozinho ao espetar;
     * a tecla e para o PC, e para voltar ao exame embutido sem pendrive. */
    if(event->key() == Qt::Key_E &&
       (event->modifiers() & Qt::ControlModifier)) {
        lvgl->abrirSeletorUsb();
        return;
    }

    /* PageUp/PageDown e F1..F15. A regra de quando abrir (nunca gravando) mora
     * em LvglSimulator::tourOpen, por onde tourKey passa e a bateria a alcanca. */
    if(lvgl->tourKey(event->key())) return;

    /* PEN-141: Key_Return e o Enter do teclado principal (Key_Enter e so o do
     * teclado numerico), entao o Enter comum nao chegava ao LVGL. E tecla nao
     * mapeada nao reenvia a ultima: antes o default caia no envio com o
     * act_key da tecla anterior, e qualquer letra repetia um ENTER ou uma seta. */
    switch (event->key())
    {
    case Qt::Key_Return:
    case Qt::Key_Enter:     act_key = LV_KEY_ENTER; break;
    case Qt::Key_Up:        act_key = LV_KEY_UP;    break;
    case Qt::Key_Down:      act_key = LV_KEY_DOWN; 	break;
    case Qt::Key_Left:      act_key = LV_KEY_LEFT;  break;
    case Qt::Key_Right:     act_key = LV_KEY_RIGHT; break;
    case Qt::Key_Delete:    act_key = LV_KEY_END;  break;
    case Qt::Key_Escape:    act_key = LV_KEY_ESC; break;
    case Qt::Key_Backspace: act_key = LV_KEY_BACKSPACE; break;
    default:
        qDebug() << event->key();
        return;
    }

    lvgl->act_key = act_key;
    qDebug() << event->key();
}


int huart4;
int huart7;
int hrtc;
