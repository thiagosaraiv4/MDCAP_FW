#include "lvglsimulator.h"
#include <mainwindow.h>

#include <app.h>

LvglSimulator * _lvglSimulator;


extern "C"
{

lv_indev_t * indev_keypad;

void flush_cb(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    Q_UNUSED(area);

    _lvglSimulator->update_frame(disp_drv, color_p);
    lv_disp_flush_ready(disp_drv);
}

void touchpad_read_cb(lv_indev_drv_t *indev_drv, lv_indev_data_t *indev_data)
{
    Q_UNUSED(indev_drv);

    static int16_t last_x = 0;
    static int16_t last_y = 0;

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
void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    Q_UNUSED(indev_drv);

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


LvglSimulator::LvglSimulator(lv_coord_t resHor, lv_coord_t resVer, QWidget *parent)
    : QLabel(parent)
{
    _lvglSimulator = this;
    m_screenBuffer = new QImage(resHor, resVer, QImage::Format_ARGB32);
    lv_color_t *FB1 = (lv_color_t *)malloc((resVer * resHor) * sizeof(lv_color_t));
    lv_color_t *FB2 = (lv_color_t *)malloc((resVer * resHor) * sizeof(lv_color_t));

    // Initialize LVGL
    lv_init();


    // Initialize frame buffer draw buffers
    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, FB1, FB2, (resHor * resVer));

    // Initialize display driver
    lv_disp_drv_init(&lv_display_driver);
    lv_display_driver.direct_mode = true;
    lv_display_driver.hor_res = resHor;
    lv_display_driver.ver_res = resVer;
    lv_display_driver.flush_cb = flush_cb;
    lv_display_driver.draw_buf = &draw_buf;

    // Register display driver
    lv_disp_drv_register(&lv_display_driver);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touchpad_read_cb;
    lv_indev_drv_register(&indev_drv);

    /*Register a keypad input device*/
    static lv_indev_drv_t indev_drv_keypad;
    lv_indev_drv_init(&indev_drv_keypad);
    indev_drv_keypad.type = LV_INDEV_TYPE_ENCODER;
    indev_drv_keypad.read_cb = keypad_read;
    indev_keypad = lv_indev_drv_register(&indev_drv_keypad);

    main_app();

    start();

}

void LvglSimulator::run()
{
    while(1)
    {
        lv_timer_handler();
        lv_tick_inc(16);
        usleep(16);
    }
}

void LvglSimulator::update_frame(lv_disp_drv_t *disp_drv, lv_color_t *color_p)
{
    for(int32_t y = 0; y <= disp_drv->ver_res -1; y++)
        for(int32_t x = 0; x <= disp_drv->hor_res -1; x++)
            m_screenBuffer->setPixel(x , y, lv_color_to32(color_p[(y * disp_drv->hor_res) + x]));

    setPixmap(QPixmap::fromImage(*m_screenBuffer));
}

void LvglSimulator::setLeft_button_down(bool click, lv_coord_t x, lv_coord_t y)
{
    m_left_button_down = click;
    m_last_x = x;
    m_last_y = y;
}
