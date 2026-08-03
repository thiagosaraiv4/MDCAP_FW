/*
 * Rtc.hpp
 *
 *  Created on: Jun 16, 2024
 *      Author: Samuel
 */

#ifndef APPLICATION_DEVICES_RTC_RTC_HPP_
#define APPLICATION_DEVICES_RTC_RTC_HPP_


#include <time.h>
#include <commons.hpp>

class Rtc {
public:
	Rtc(RTC_HandleTypeDef *hrtc) : hrtc_(hrtc) {}

    // Configura o RTC com uma estrutura tm
    bool set_time(const struct tm &time_tm) {
        RTC_TimeTypeDef sTime = {};
        RTC_DateTypeDef sDate = {};

        sTime.Hours = time_tm.tm_hour;
        sTime.Minutes = time_tm.tm_min;
        sTime.Seconds = time_tm.tm_sec;

        sDate.WeekDay = time_tm.tm_wday == 0 ? 7 : time_tm.tm_wday;  // tm_wday: 0 = Sunday, RTC: 1 = Monday
        sDate.Month = time_tm.tm_mon + 1;  // tm_mon: 0 = January, RTC: 1 = January
        sDate.Date = time_tm.tm_mday;
        sDate.Year = time_tm.tm_year - 100;  // tm_year: years since 1900, RTC: years since 2000

        // Configure RTC with sTime and sDate
        if (HAL_RTC_SetTime(hrtc_, &sTime, RTC_FORMAT_BIN) != HAL_OK) {
            return false;
        }
        if (HAL_RTC_SetDate(hrtc_, &sDate, RTC_FORMAT_BIN) != HAL_OK) {
            return false;
        }

        return true;
    }

    // Obtém o tempo atual do RTC
    struct tm get_time() {
        RTC_TimeTypeDef sTime = {};
        RTC_DateTypeDef sDate = {};
        struct tm time_tm = {};

        // Obter a data e hora do RTC
        HAL_RTC_GetTime(hrtc_, &sTime, RTC_FORMAT_BIN);
        HAL_RTC_GetDate(hrtc_, &sDate, RTC_FORMAT_BIN);

        // Preencher a estrutura tm com os valores do RTC
        time_tm.tm_sec = sTime.Seconds;
        time_tm.tm_min = sTime.Minutes;
        time_tm.tm_hour = sTime.Hours;
        time_tm.tm_wday = sDate.WeekDay == 7 ? 0 : sDate.WeekDay;  // tm_wday: 0 = Sunday, RTC: 1 = Monday
        time_tm.tm_mday = sDate.Date;
        time_tm.tm_mon = sDate.Month - 1;  // tm_mon: 0 = January, RTC: 1 = January
        time_tm.tm_year = sDate.Year + 100;  // tm_year: years since 1900, RTC: years since 2000
        time_tm.tm_isdst = 0;  // Não considera horário de verão

        return time_tm;
    }

    // Configura o alarme do RTC
    bool set_alarm(const struct tm &alarm_tm) {
        RTC_AlarmTypeDef sAlarm = {};

        sAlarm.AlarmTime.Hours = alarm_tm.tm_hour;
        sAlarm.AlarmTime.Minutes = alarm_tm.tm_min;
        sAlarm.AlarmTime.Seconds = alarm_tm.tm_sec;
        sAlarm.Alarm = RTC_ALARM_A;  // Usar o Alarme A

        // Configure RTC Alarm
        if (HAL_RTC_SetAlarm(hrtc_, &sAlarm, RTC_FORMAT_BIN) != HAL_OK) {
            return false;
        }

        return true;
    }

    // Obtém o alarme atual do RTC
    struct tm get_alarm() {
        RTC_AlarmTypeDef sAlarm = {};
        struct tm alarm_tm = {};

        // Obter o alarme do RTC
        HAL_RTC_GetAlarm(hrtc_, &sAlarm, RTC_ALARM_A, RTC_FORMAT_BIN);

        // Preencher a estrutura tm com os valores do alarme do RTC
        alarm_tm.tm_sec = sAlarm.AlarmTime.Seconds;
        alarm_tm.tm_min = sAlarm.AlarmTime.Minutes;
        alarm_tm.tm_hour = sAlarm.AlarmTime.Hours;
        // Nota: O RTC Alarm não inclui dia, mês ou ano

        return alarm_tm;
    }

private:
    RTC_HandleTypeDef *hrtc_;
};


#endif /* APPLICATION_DEVICES_RTC_RTC_HPP_ */
