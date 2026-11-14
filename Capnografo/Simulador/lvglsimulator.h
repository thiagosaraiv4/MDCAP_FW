#ifndef LVGLSIMULATOR_H
#define LVGLSIMULATOR_H

#include <QLabel>
#include <QObject>
#include <QTimer>
#include <QElapsedTimer>
#include <QStringList>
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

    /** O ultimo quadro entregue, em RGB565, como a tela o mostra. Para a
     *  bateria comparar PIXELS, e nao o modelo (ver as escalas como imagem). */
    const QImage * screenImage() const { return m_screenBuffer; }

    void setLeft_button_down(bool click, int32_t x, int32_t y);

    /**
     * Amplia o que aparece na janela, SEM mexer no que o LVGL desenha.
     *
     * O aparelho tem 800x480 e a aplicacao inteira e posicionada em pixels
     * absolutos desse tamanho — mudar a resolucao do display exigiria redesenhar
     * as 32 telas. O que esta escala faz e esticar o resultado na hora de
     * mostrar, para caber numa tela de congresso.
     *
     * O framebuffer, as capturas em PNG e toda a geometria de toque continuam
     * em 800x480. E por isso que as capturas seguem sendo "os pixels exatos que
     * o LVGL desenhou": a ampliacao acontece depois delas.
     */
    void setDisplayScale(double s);
    double displayScale() const { return m_scale; }

    /**
     * @brief Abre uma tela pelo indice do tour (F1..F11 na janela).
     *
     * Atalho de simulador. O firmware ainda nao tem caminho de navegacao para
     * as telas novas de calorimetria, e esperar a navegacao ficar pronta para
     * poder olhar o desenho inverteria a ordem das coisas.
     */
    static void showTourScreen(int idx);
    static int tourCount();
    /** Nome da tela no tour, para registro no console. */
    static const char * tourName(int idx);

    /**
     * @brief Teclas do tour: PageUp/PageDown percorrem, F1..F15 abrem direto.
     * @return true se a tecla era do tour (consumida), false se nao era.
     *
     * COM EXAME GRAVANDO a tecla e consumida e nada acontece (24/09/2026, R8-02
     * da segunda revisao). Varios loaders do tour comecam por examFlowAbort()
     * ou mexem no estado do exame: F6, F14 e PageUp/PageDown apagavam a
     * gravacao em curso, F4 e F5 a deixavam com o arquivo aberto fora de
     * RECORDING (o exame seguinte era recusado ate reiniciar), e F2/F3 injetavam
     * dez minutos de amostras em milissegundos. Fica na classe, e nao na
     * janela, para a bateria exercitar o mesmo caminho que a tecla.
     */
    static bool tourKey(int qtKey);

    /**
     * @brief Abre a tela `idx` do tour, se nao houver exame gravando.
     * @return true se abriu; false se recusou (e escreveu a recusa no log).
     *
     * A UNICA porta do tour para quem usa o simulador: as teclas (tourKey) e a
     * tela de arranque do HM_BL_TOUR passam por aqui, e e aqui que mora a
     * guarda do R8-02. A captura e a bateria chamam os roteiros direto, sem
     * exame de ninguem em jogo; quem abrir tela do tour por outro caminho fica
     * sem a guarda.
     */
    static bool tourOpen(int idx);

    /**
     * Solta o dedo e DESCARTA um aperto ainda nao lido pelo LVGL.
     *
     * Para quando o toque se perde (a janela perde o foco, o Windows cancela o
     * toque): ali nao houve toque completo, e o aperto guardado em
     * m_press_latched nao pode virar um clique fantasma na leitura seguinte.
     */
    void cancelTouch();

    /**
     * Abre o seletor de exames do pendrive (Ctrl+E na janela).
     *
     * Sem pendrive com CSV, abre assim mesmo, so com o exame embutido: e o
     * unico caminho de VOLTA a ele depois de tirar o pendrive, ja que o exame
     * escolhido continua na memoria.
     */
    void abrirSeletorUsb();

    int32_t m_last_x = 0;
    int32_t m_last_y = 0;
    bool m_left_button_down = false;
    /** Aperto que ainda nao passou por uma leitura do indev; ver touchpad_read_cb. */
    bool m_press_latched = false;
    int act_key = 0;

private:
    void tick();

    /** Escreve fps/CPU/render na barra de titulo, uma vez por segundo. */
    void updateTitleStats();

    /** Percorre as telas salvando PNGs; ativo so com HM_BL_SHOTS definido. */
    void captureStep();

    /** Registra cada novo maximo de render; ativo so com HM_BL_PERF definido. */
    void perfReportMax();

    /** Procura pendrive novo com CSV e, achando, abre o seletor. */
    void usbVerifica();
    QTimer        m_usbTimer;
    QElapsedTimer m_desdeInicio;
    QStringList   m_usbVistos;

    QElapsedTimer m_titleTimer;
    uint32_t m_framesSinceTitle = 0;

    QString m_shotDir;
    bool m_navTest = false;
    QElapsedTimer m_shotTimer;
    int m_shot = -1;
    /** Tela do tour a abrir quando o splash acabar (HM_BL_TOUR); -1 = nenhuma. */
    int m_tourInicial = -1;

    QImage *m_screenBuffer = nullptr;
    QTimer m_timer;

    int32_t m_hor = 0;
    int32_t m_ver = 0;
    double  m_scale = 1.0;   /**< so de exibicao; ver setDisplayScale() */

    lv_display_t *m_display = nullptr;
    uint8_t *m_fb1 = nullptr;
    uint8_t *m_fb2 = nullptr;
};

#endif // LVGLSIMULATOR_H
