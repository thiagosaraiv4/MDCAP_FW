#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "lvglsimulator.h"
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPoint>
#include <QTimer>
#include <QElapsedTimer>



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

    /** Tela cheia <-> janela. O cursor vai junto: some em tela cheia, volta na janela. */
    void alternaTelaCheia();

    /* SAIDA SEM TECLADO: dedo parado SAIDA_MS no canto da bateria e SOLTO, em
     * coordenadas do LVGL. Ver dedoParaLvgl() no .cpp. */
    static constexpr int SAIDA_X0 = 728;        /**< a direita do sino, que e clicavel */
    static constexpr int SAIDA_Y1 = 40;         /**< a barra de estado */
    static constexpr int SAIDA_MS = 3000;
    static constexpr int SAIDA_ATRASO_MS = 300; /**< depois de soltar; ver o .cpp */

    /** Marca a saida como PRONTA se o dedo ja esta parado ha SAIDA_MS. Nao troca
     *  nada: so soltar troca. Quem chama e o m_saidaPoll; publico para a bateria,
     *  que roda sem laco de eventos. */
    bool verificaGestoSaida();
    /** Faz a troca agendada ao soltar. Quem chama e um singleShot; publico idem. */
    bool executaSaidaPendente();
    bool saidaArmada()   const { return m_saidaArmado; }
    bool saidaPendente() const { return m_saidaPendente; }

private:
    Ui::MainWindow *ui;
    LvglSimulator *lvgl;
    /* PEN-141: sem inicializador, a primeira tecla nao mapeada mandava lixo ao
     * keypad do LVGL. Hoje so o switch de keyPressEvent escreve aqui. */
    int act_key = 0;

    QTimer        m_saidaPoll;           /**< so gira com o gesto armado */
    QElapsedTimer m_saidaDesde;
    bool m_saidaArmado   = false;        /**< encostou no canto e nao saiu dele */
    bool m_saidaPronta   = false;        /**< ja segurou SAIDA_MS: soltar agora troca */
    bool m_saidaPendente = false;        /**< soltou pronto: a troca vem em SAIDA_ATRASO_MS */
    bool m_dedoAnterior  = false;
    int  m_saidaGeracao  = 0;            /**< so o agendamento mais novo dispara */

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

    /** Todo dedo e mouse passa por aqui. Devolve true se o evento deve ir para o LVGL. */
    bool dedoParaLvgl(bool dedo, const QPoint & lvglPt);

    /** (Re)agenda a troca pendente para SAIDA_ATRASO_MS a partir de agora. */
    void agendaSaida();

    /** Em tela cheia, mostra ou esconde a seta conforme a ultima entrada. */
    void setaDoMouse(bool mostra);
};
#endif // MAINWINDOW_H
