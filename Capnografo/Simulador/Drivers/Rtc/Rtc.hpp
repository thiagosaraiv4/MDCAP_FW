/*
 * Rtc.hpp — stub de simulacao
 *
 * Espelha a interface de Core/Application/Drivers/Rtc/Rtc.hpp, mas usa o
 * relogio do PC em vez do RTC do STM32H7. set_time() guarda um offset em
 * relacao a hora do host, para que ajustar a hora pela tela de configuracoes
 * tenha efeito visivel no simulador.
 */

#ifndef APPLICATION_DRIVERS_RTC_RTC_HPP_
#define APPLICATION_DRIVERS_RTC_RTC_HPP_

#include <time.h>
#include <commons.hpp>

class Rtc {
public:
    Rtc(void *hrtc) : hrtc_(hrtc), offset_(0) {}

    bool set_time(const struct tm &time_tm)
    {
        if (refusing()) return false;

        struct tm copy = time_tm;
        time_t wanted = mktime(&copy);
        if (wanted == (time_t)-1)
            return false;

        offset_ = wanted - time(NULL);
        return true;
    }

    /**
     * Somente simulacao: reproduz o RTC sem dominio de backup.
     *
     * Quando o supercapacitor/bateria de celula descarrega, HAL_RTC_GetTime e
     * HAL_RTC_GetDate falham, o driver real ignora o retorno delas e a struct
     * sai ZERADA — ano 1900. E o caminho que faz appNowEpoch() devolver 0 em
     * vez de um carimbo plausivel, e sem esta chave nao havia como exercita-lo:
     * o relogio do PC nunca falha. A mutacao que trocava esse 0 por 0xFFFFFFFF
     * passava por todos os testes sem isto.
     *
     * O driver real nao tem este metodo, de proposito.
     */
    static bool & failing() { static bool f = false; return f; }

    /**
     * Somente simulacao (02/12/2026): reproduz o RTC que RECUSA gravar, com a
     * hora que ja tinha continuando valida. No kit e o set_time() devolvendo
     * false porque HAL_RTC_SetTime ou HAL_RTC_SetDate falhou. O relogio do PC
     * nunca recusa (os anos do seletor, 2026 a 2031, o mktime aceita), e sem
     * isto o AUD-CORE-APP-036 nao tinha como ser visto na bateria.
     *
     * O driver real nao tem este metodo, de proposito.
     */
    static bool & refusing() { static bool r = false; return r; }

    struct tm get_time()
    {
        if (failing()) { struct tm zerada = {}; return zerada; }

        time_t now = time(NULL) + offset_;
        struct tm out = {};
#ifdef _WIN32
        localtime_s(&out, &now);
#else
        localtime_r(&now, &out);
#endif
        return out;
    }

    bool set_alarm(const struct tm &alarm_tm)
    {
        alarm_ = alarm_tm;
        return true;
    }

    struct tm get_alarm()
    {
        return alarm_;
    }

private:
    void *hrtc_;
    time_t offset_;
    struct tm alarm_ = {};
};

#endif /* APPLICATION_DRIVERS_RTC_RTC_HPP_ */
