#include "lvglsimulator.h"
#include <mainwindow.h>

#include <app.h>
#include <perf_measure.h>

LvglSimulator * _lvglSimulator;

/* Base de tempo do LVGL. Em vez de somar 16 ms por iteracao (que mentia sempre
 * que o frame demorava mais que isso), entregamos o tempo real decorrido. */
static QElapsedTimer s_tick;

extern "C"
{

lv_indev_t * indev_keypad;

static uint32_t tick_get_cb(void)
{
    return (uint32_t)s_tick.elapsed();
}

void flush_cb(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map)
{
    /* Render mode DIRECT: px_map sempre aponta para o inicio do framebuffer
     * completo, entao a area alterada nao precisa ser tratada aqui. */
    Q_UNUSED(area);

    _lvglSimulator->update_frame(disp, px_map);
    lv_display_flush_ready(disp);
}

void touchpad_read_cb(lv_indev_t * indev, lv_indev_data_t * indev_data)
{
    Q_UNUSED(indev);

    static int32_t last_x = 0;
    static int32_t last_y = 0;

    if(_lvglSimulator->m_left_button_down)
    {
        indev_data->point.x = _lvglSimulator->m_last_x;
        indev_data->point.y = _lvglSimulator->m_last_y;
        indev_data->state = LV_INDEV_STATE_PRESSED;
        last_x = indev_data->point.x;
        last_y = indev_data->point.y;
    }
    else
    {
        indev_data->point.x = last_x;
        indev_data->point.y = last_y;
        indev_data->state = LV_INDEV_STATE_RELEASED;
    }
}

/*Will be called by the library to read the mouse*/
void keypad_read(lv_indev_t * indev, lv_indev_data_t * data)
{
    Q_UNUSED(indev);

    static uint32_t last_key = 0;

    /*Get whether the a key is pressed and save the pressed key*/
    if(_lvglSimulator->act_key != 0)
    {
        data->state = LV_INDEV_STATE_PRESSED;
        last_key = _lvglSimulator->act_key;
        _lvglSimulator->act_key = 0;
    }
    else {
        data->state = LV_INDEV_STATE_RELEASED;
    }

    data->key = last_key;
}
}


LvglSimulator::LvglSimulator(int32_t resHor, int32_t resVer, QWidget *parent)
    : QLabel(parent)
    , m_hor(resHor)
    , m_ver(resVer)
{
    _lvglSimulator = this;

    /* LV_COLOR_DEPTH 16 -> o framebuffer do LVGL ja e RGB565, mesmo formato do
     * QImage::Format_RGB16. A copia por pixel com lv_color_to32() da versao
     * antiga era desnecessaria e custava caro a cada frame. */
    m_screenBuffer = new QImage(resHor, resVer, QImage::Format_RGB16);

    const size_t fbBytes = (size_t)resHor * (size_t)resVer * 2u;
    m_fb1 = (uint8_t *)malloc(fbBytes);
    m_fb2 = (uint8_t *)malloc(fbBytes);

    /* Mesma ordem de Core/Src/main.c. initTTfont() TEM de vir depois de
     * lv_init() e antes de lv_display_create(): LV_FONT_DEFAULT e lv_font_tt_14,
     * e o LVGL ja cria labels durante lv_display_create() (o monitor do
     * LV_USE_SYSMON). Com o motor TrueType sem inicializar, isso desreferencia
     * a fonte vazia e o programa morre no arranque. */
    s_tick.start();
    perf_init();
    lv_init();
    lv_tick_set_cb(tick_get_cb);
    initTTfont();

    m_display = lv_display_create(resHor, resVer);
    lv_display_set_flush_cb(m_display, flush_cb);
    lv_display_set_buffers(m_display, m_fb1, m_fb2, (uint32_t)fbBytes,
                           LV_DISPLAY_RENDER_MODE_DIRECT);

    lv_indev_t * indev_pointer = lv_indev_create();
    lv_indev_set_type(indev_pointer, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev_pointer, touchpad_read_cb);

    /*Register a keypad input device*/
    indev_keypad = lv_indev_create();
    lv_indev_set_type(indev_keypad, LV_INDEV_TYPE_ENCODER);
    lv_indev_set_read_cb(indev_keypad, keypad_read);

    main_app();

    connect(&m_timer, &QTimer::timeout, this, &LvglSimulator::tick);
    m_timer.start(16);
}

LvglSimulator::~LvglSimulator()
{
    m_timer.stop();
    delete m_screenBuffer;
    free(m_fb1);
    free(m_fb2);
}

void LvglSimulator::tick()
{
    /* Mesma instrumentacao que Core/Src/main.c faz no laco do MCU, para que a
     * tela de performance mostre algo tambem no simulador. Os numeros aqui vem
     * de clock() (ver perf_measure.h) e nao sao comparaveis com o hardware. */
    uint32_t t_render_start = perf_start();

    lv_timer_handler();

    g_perf.render_us = perf_stop_us(t_render_start);
    if(g_perf.render_us > g_perf.max_render_us) {
        g_perf.max_render_us = g_perf.render_us;
    }
    g_perf.frame_count++;
}

void LvglSimulator::update_frame(lv_display_t *disp, uint8_t *px_map)
{
    Q_UNUSED(disp);

    memcpy(m_screenBuffer->bits(), px_map, (size_t)m_hor * (size_t)m_ver * 2u);
    setPixmap(QPixmap::fromImage(*m_screenBuffer));
}

void LvglSimulator::setLeft_button_down(bool click, int32_t x, int32_t y)
{
    m_left_button_down = click;
    m_last_x = x;
    m_last_y = y;
}
