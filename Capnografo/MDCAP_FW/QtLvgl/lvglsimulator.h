#ifndef LVGLSIMULATOR_H
#define LVGLSIMULATOR_H

#include <QLabel>
#include <QObject>
#include <QThread>
#include <QElapsedTimer>
#include <lvgl.h>

class LvglSimulator : public QLabel, QThread
{
public:
    LvglSimulator(lv_coord_t resHor, lv_coord_t resVer, QWidget *parent = nullptr);

    ~LvglSimulator()
    {
        terminate();
        delete m_screenBuffer;
    }

    uint32_t getTick() { return (uint32_t)tick.elapsed(); }
    void update_frame(lv_disp_drv_t *disp_drv, lv_color_t *color_p);
    QImage *m_screenBuffer;

    lv_coord_t m_last_x = 0;
    lv_coord_t m_last_y = 0;
    bool m_left_button_down = false;
    int act_key = 0;

    void setLeft_button_down(bool click, lv_coord_t x, lv_coord_t y);

private:
    QElapsedTimer tick;
    lv_disp_drv_t lv_display_driver;

protected:
    void run();
};

#endif // LVGLSIMULATOR_H
