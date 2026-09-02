#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QScreen>
#include <QGuiApplication>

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
static double displayScaleFor(const QWidget * w)
{
    QByteArray env = qgetenv("HM_BL_SCALE");
    if(!env.isEmpty()) {
        bool ok = false;
        double v = env.toDouble(&ok);
        if(ok && v >= 1.0) return v;
    }

    double desejado = 1080.0 / (double)DISPLAY_VER;   /* 2,25 */

    const QScreen * scr = w->screen() ? w->screen() : QGuiApplication::primaryScreen();
    if(!scr) return desejado;

    QSize util = scr->availableSize();
    /* 80 px de desconto na altura: barra de titulo mais margem do gerenciador
     * de janelas. Sem isso a janela nasce alta demais e o rodape fica fora. */
    double cabeH = (double)util.width()          / (double)DISPLAY_HOR;
    double cabeV = ((double)util.height() - 80.0) / (double)DISPLAY_VER;
    double cabe  = (cabeH < cabeV) ? cabeH : cabeV;

    if(cabe < 1.0) cabe = 1.0;
    return (desejado < cabe) ? desejado : cabe;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    lvgl = new LvglSimulator(DISPLAY_HOR, DISPLAY_VER);
    ui->Frame->addWidget(lvgl);

    double s = displayScaleFor(this);
    lvgl->setDisplayScale(s);

    QRect size;
    size.setRect(100, 100, (int)(DISPLAY_HOR * s), (int)(DISPLAY_VER * s));
    setGeometry(size);
    /* A janela acompanha o widget e nao o contrario: o LvglSimulator tem
     * tamanho fixo depois da escala, e deixar a janela redimensionavel so
     * criaria faixa cinza em volta. */
    adjustSize();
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
    double s = lvgl->displayScale();
    if(s > 1.0) {
        p.setX((int)(p.x() / s));
        p.setY((int)(p.y() / s));
    }
    return p;
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    QPoint p = toLvgl(event->pos());
    lvgl->setLeft_button_down(true, p.x(), p.y());
    qDebug() << "toque janela" << event->pos() << "-> lvgl" << p;
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    QPoint p = toLvgl(event->pos());
    lvgl->setLeft_button_down(false, p.x(), p.y());
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    QPoint p = toLvgl(event->pos());
    lvgl->setLeft_button_down(true, p.x(), p.y());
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
        if(isFullScreen()) showNormal();
        else               showFullScreen();
        return;
    }

    if(event->key() == Qt::Key_PageDown || event->key() == Qt::Key_PageUp)
    {
        int n = LvglSimulator::tourCount();
        m_tourIdx = (event->key() == Qt::Key_PageDown)
                        ? (m_tourIdx + 1) % n
                        : (m_tourIdx + n - 1) % n;
        lvgl->showTourScreen(m_tourIdx);
        qDebug() << "tela" << (m_tourIdx + 1) << LvglSimulator::tourName(m_tourIdx);
        return;
    }

    if(event->key() >= Qt::Key_F1 && event->key() <= Qt::Key_F15)
    {
        int idx = event->key() - Qt::Key_F1;
        if(idx < LvglSimulator::tourCount())
        {
            m_tourIdx = idx;
            lvgl->showTourScreen(idx);
            qDebug() << "tela" << (idx + 1) << LvglSimulator::tourName(idx);
            return;
        }
    }

    switch (event->key())
    {
    case Qt::Key_Enter:     act_key = LV_KEY_ENTER; break;
    case Qt::Key_Up:        act_key = LV_KEY_UP;    break;
    case Qt::Key_Down:      act_key = LV_KEY_DOWN; 	break;
    case Qt::Key_Left:      act_key = LV_KEY_LEFT;  break;
    case Qt::Key_Right:     act_key = LV_KEY_RIGHT; break;
    case Qt::Key_Delete:    act_key = LV_KEY_END;  break;
    case Qt::Key_Escape:    act_key = LV_KEY_ESC; break;
    case Qt::Key_Backspace: act_key = LV_KEY_BACKSPACE; break;
    default: break;
    }

    lvgl->act_key = act_key;
    qDebug() << event->key();
}


int huart4;
int huart7;
int hrtc;
