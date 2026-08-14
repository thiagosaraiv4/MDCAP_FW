#ifndef LVGLSIMULATOR_H
#define LVGLSIMULATOR_H

#include <QLabel>
#include <QObject>
#include <QTimer>
#include <QElapsedTimer>
#include <lvgl.h>

/*
 * Backend de display/entrada do LVGL 9 sobre um QLabel.
 *
 * Diferenca em relacao a versao antiga (LVGL 8): o loop do LVGL roda num
 * QTimer na thread da GUI, e nao numa QThread. Chamar setPixmap() de fora da
 * thread principal e proibido pelo Qt, e o LVGL aqui esta compilado com
 * LV_USE_OS = LV_OS_NONE (sem locks internos), entao a thread separada era
 * fonte de travamento e corrupcao de tela.
 */
class LvglSimulator : public QLabel
{
    Q_OBJECT

public:
    LvglSimulator(int32_t resHor, int32_t resVer, QWidget *parent = nullptr);
    ~LvglSimulator();

    /** Copia o framebuffer RGB565 recem-renderizado para o QLabel. */
    void update_frame(lv_display_t *disp, uint8_t *px_map);

    void setLeft_button_down(bool click, int32_t x, int32_t y);

    /**
     * @brief Abre uma tela pelo indice do tour (F1..F11 na janela).
     *
     * Atalho de simulador. O firmware ainda nao tem caminho de navegacao para
     * as telas novas de calorimetria, e esperar a navegacao ficar pronta para
     * poder olhar o desenho inverteria a ordem das coisas.
     */
    void showTourScreen(int idx);
    static int tourCount();
    /** Nome da tela no tour, para registro no console. */
    static const char * tourName(int idx);

    int32_t m_last_x = 0;
    int32_t m_last_y = 0;
    bool m_left_button_down = false;
    int act_key = 0;

private:
    void tick();

    /** Escreve fps/CPU/render na barra de titulo, uma vez por segundo. */
    void updateTitleStats();

    /** Percorre as telas salvando PNGs; ativo so com MDCAP_SHOTS definido. */
    void captureStep();

    QElapsedTimer m_titleTimer;
    uint32_t m_framesSinceTitle = 0;

    QString m_shotDir;
    bool m_navTest = false;
    QElapsedTimer m_shotTimer;
    int m_shot = -1;

    QImage *m_screenBuffer = nullptr;
    QTimer m_timer;

    int32_t m_hor = 0;
    int32_t m_ver = 0;

    lv_display_t *m_display = nullptr;
    uint8_t *m_fb1 = nullptr;
    uint8_t *m_fb2 = nullptr;
};

#endif // LVGLSIMULATOR_H
