#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "lvglsimulator.h"
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPoint>



QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
    LvglSimulator *lvgl;
    int act_key;
    int m_tourIdx = 0;   /**< Posicao atual para o ciclo PageUp/PageDown. */

protected:
    virtual void mousePressEvent(QMouseEvent *event) override;
    virtual void mouseReleaseEvent(QMouseEvent *event) override;
    virtual void mouseMoveEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    /** Solta o toque quando a janela perde o foco; ver o corpo. */
    bool event(QEvent *event) override;

private:
    /** Posicao da janela -&gt; coordenadas do LVGL, corrigindo o offset do layout. */
    QPoint toLvgl(const QPoint &windowPos) const;

    /** Recalcula a ampliacao e, fora da tela cheia, a geometria da janela. */
    void aplicaEscala(bool telaCheia);
};
#endif // MAINWINDOW_H
