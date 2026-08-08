#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>

#define DISPLAY_VER 480
#define DISPLAY_HOR 800

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    QRect size;
    size.setRect(100, 100, DISPLAY_HOR, DISPLAY_VER);
    setGeometry(size);
    lvgl = new LvglSimulator(DISPLAY_HOR, DISPLAY_VER);
    ui->Frame->addWidget(lvgl);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    lvgl->setLeft_button_down(true, event->pos().x(), event->pos().y());
    qDebug() << "X: " << event->pos().x() << "Y: " <<  event->pos().y();
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event)
{
    lvgl->setLeft_button_down(false, event->pos().x(), event->pos().y());
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    lvgl->setLeft_button_down(true, event->pos().x(), event->pos().y());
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
