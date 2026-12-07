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
	/* O parametro nao se chama hrtc: escondia o global de main.h (MISRA 5.3,
	 * -Wshadow, 07/12/2026). */
	Rtc(RTC_HandleTypeDef *handle) : hrtc_(handle) {}

    /* O RTC EXISTE?
     *
     * Desde 28/08/2026 o BoardShim_RtcInit do U5 pode DESISTIR e deixar o
     * arranque seguir -- um relogio que nao parte nao pode mais impedir a tela
     * de acender. Quando ele desiste, deixa hrtc.Instance em NULL.
     *
     * Este teste nao e enfeite. HAL_RTC_GetTime faz UNUSED(hrtc) e le RTC->TR
     * pelo ENDERECO FIXO do periferico -- conferido no
     * stm32u5xx_hal_rtc.c. Ou seja: o ponteiro nulo nao protege nada sozinho,
     * a HAL leria o registrador de qualquer jeito, e com o clock RTCAPB
     * desligado. Quem tem de barrar a leitura e este `if`, aqui.
     *
     * Sem hora valida, get_time() devolve a struct ZERADA -- ano 1900 --, como
     * o RTC com o LSE em falha. (Com o dominio de backup perdido ele recomeca
     * de 01/01/2000, e quem recusa isso e o appNowEpoch, R16-11.)
     * civilToEpoch() recusa, appNowEpoch() devolve 0 e a aplicacao ja sabe
     * lidar com isso: e o caminho que o Rtc::failing() do simulador exercita.
     * Nao inventamos um estado novo; reusamos um que ja tem teste. */
    bool disponivel() const { return hrtc_ != nullptr && hrtc_->Instance != nullptr; }

    // Configura o RTC com uma estrutura tm
    bool set_time(const struct tm &time_tm) {
        if (!disponivel()) return false;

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

    /* Obtem o tempo atual do RTC.
     *
     * LE DUAS VEZES E COMPARA, ate duas leituras seguidas baterem. Nao e
     * paranoia: e o contorno que a errata ES0595 rev 4 do U5F/U5G manda aplicar
     * -- "RTC calendar read may return transient incorrect value". Os
     * registradores de calendario podem ser copiados para os registradores
     * sombra bem no meio de uma transicao, e a leitura sai errada por um ciclo
     * do relogio do RTC.
     *
     * A probabilidade e baixa. O estrago nao e: aqui o calendario carimba a
     * data do EXAME e o relogio da barra de status. Um exame com hora errada
     * nao tem como ser detectado depois -- o numero e plausivel.
     *
     * O outro lado do contorno e o BYPSHAD, ligado no board_shim do U5. A
     * errata pede os dois: o bit sozinho nao resolve, e a dupla leitura sem o
     * bit tambem nao.
     *
     * O laco tem teto. Sem ele, um RTC parado (sem LSE) daria duas leituras
     * sempre iguais -- ou sempre diferentes, se o hardware nao responder --, e
     * a tela travaria dentro de um getter. Estourando o teto devolve a ultima
     * leitura, que e o que o codigo fazia antes desta correcao. */
    struct tm get_time() {
        RTC_TimeTypeDef sTime = {};
        RTC_DateTypeDef sDate = {};
        struct tm time_tm = {};

        /* Ver disponivel(): sem RTC a struct sai zerada, e nao tocamos no
         * periferico. */
        if (!disponivel()) return time_tm;

        /* A ORDEM IMPORTA e nao pode ser trocada: ler TR trava os
         * registradores sombra, e ler DR os destrava. Invertendo, a data pode
         * vir de um instante e a hora de outro. */
        HAL_RTC_GetTime(hrtc_, &sTime, RTC_FORMAT_BIN);
        HAL_RTC_GetDate(hrtc_, &sDate, RTC_FORMAT_BIN);

        for(int tentativa = 0; tentativa < 3; tentativa++) {
            RTC_TimeTypeDef t2 = {};
            RTC_DateTypeDef d2 = {};
            HAL_RTC_GetTime(hrtc_, &t2, RTC_FORMAT_BIN);
            HAL_RTC_GetDate(hrtc_, &d2, RTC_FORMAT_BIN);

            if(t2.Seconds == sTime.Seconds && t2.Minutes == sTime.Minutes &&
               t2.Hours   == sTime.Hours   && d2.Date    == sDate.Date    &&
               d2.Month   == sDate.Month   && d2.Year    == sDate.Year) {
                break;      /* duas leituras seguidas iguais: vale */
            }
            sTime = t2;
            sDate = d2;
        }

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
        if (!disponivel()) return false;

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

        if (!disponivel()) return alarm_tm;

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
