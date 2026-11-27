/**
 * @file magProto.c
 * @brief Leitura do que o MAG manda (protocolo B01.40). Ver magProto.h.
 *
 * Maquina de quatro estados, alimentada byte a byte:
 *
 *   ESPERA     descarta tudo ate um byte de inicio (0x02, 0x03, >= 0x80)
 *   EXAME      junta o ASCII do quadro 0x03 ate o CR
 *   VVM        junta o ASCII do quadro 0x02 ate o CR
 *   RESPOSTA   junta o campo ASCII de uma resposta ate o CR
 *
 * Em qualquer estado:
 *   - MAG_RX_CORTE descarta o que estava em curso e volta a ESPERA;
 *   - outro byte de inicio descarta o que estava em curso e comeca o novo
 *     (o inicio nunca aparece dentro do ASCII, entao ele e um recomeco certo);
 *   - caractere fora do ASCII imprimivel, ou quadro maior que 80, descarta.
 *
 * O LF que fecha o quadro de exame chega quando ja se voltou a ESPERA e e
 * descartado ali, junto com o resto do que nao e protocolo.
 */
#include "magProto.h"
#include "magRx.h"

#define RESP_FILA 8u

typedef enum { ESPERA = 0, EXAME, VVM, RESPOSTA } estado_t;

static estado_t           s_estado;
static uint8_t            s_codigo;                 /* da resposta em curso */
static char               s_buf[MAG_PROTO_MAX + 1u];
static uint8_t            s_n;

static magQuadroExame_t   s_quadro;
static bool               s_quadroNovo;

static magResposta_t      s_resp[RESP_FILA];
static uint8_t            s_respIni, s_respN;

static magProtoContagem_t s_cont;

#define INCR(c) do { if((c) != UINT32_MAX) (c)++; } while(0)

void magProtoReset(void)
{
    s_estado    = ESPERA;
    s_codigo    = 0u;
    s_n         = 0u;
    s_quadroNovo = false;
    s_respIni   = 0u;
    s_respN     = 0u;
    s_cont      = (magProtoContagem_t){ 0 };
}

const magProtoContagem_t * magProtoContagem(void) { return &s_cont; }

/* ─── numeros ─────────────────────────────────────────────────────────────── */

bool magProtoLeMilesimos(const char * s, uint8_t n, int32_t * out)
{
    uint8_t i = 0u;
    bool    neg = false;
    int32_t inteiro = 0;
    int32_t frac = 0;
    uint8_t dInt = 0u, dFrac = 0u;

    if(s == 0 || out == 0 || n == 0u) return false;

    if(s[0] == '-') { neg = true; i = 1u; }

    for(; i < n && s[i] != '.'; i++) {
        if(s[i] < '0' || s[i] > '9') return false;
        if(++dInt > 6u) return false;
        inteiro = inteiro * 10 + (s[i] - '0');
    }
    if(i < n) {                       /* achou o ponto */
        i++;
        for(; i < n; i++) {
            if(s[i] < '0' || s[i] > '9') return false;
            if(++dFrac > 3u) return false;
            frac = frac * 10 + (s[i] - '0');
        }
        if(dFrac == 0u) return false; /* "12." nao e formato do MAG */
    }
    if(dInt == 0u) return false;      /* ".5" e "-" tambem nao       */

    while(dFrac < 3u) { frac *= 10; dFrac++; }

    *out = neg ? -(inteiro * 1000 + frac) : (inteiro * 1000 + frac);
    return true;
}

/* Inteiro sem sinal e sem ponto: t, FC e FR vem em %ld/%03d. */
static bool leInteiro(const char * s, uint8_t n, uint32_t * out)
{
    uint32_t v = 0u;
    if(n == 0u || n > 9u) return false;
    for(uint8_t i = 0u; i < n; i++) {
        if(s[i] < '0' || s[i] > '9') return false;
        v = v * 10u + (uint32_t)(s[i] - '0');
    }
    *out = v;
    return true;
}

/* ─── quadro de exame ─────────────────────────────────────────────────────── */

/* Nove campos separados por ';', nem mais nem menos. */
static bool interpretaExame(const char * b, uint8_t n, magQuadroExame_t * q)
{
    uint8_t ini[9], tam[9];
    uint8_t campos = 0u, comeco = 0u;

    for(uint8_t i = 0u; i <= n; i++) {
        if(i == n || b[i] == ';') {
            if(campos >= 9u) return false;
            ini[campos] = comeco;
            tam[campos] = (uint8_t)(i - comeco);
            campos++;
            comeco = (uint8_t)(i + 1u);
        }
    }
    if(campos != 9u) return false;

    uint32_t t, fc, fr;
    int32_t  v[6];
    if(!leInteiro(&b[ini[0]], tam[0], &t))  return false;
    if(!leInteiro(&b[ini[1]], tam[1], &fc)) return false;
    for(uint8_t k = 0u; k < 6u; k++) {
        if(!magProtoLeMilesimos(&b[ini[2u + k]], tam[2u + k], &v[k])) return false;
    }
    if(!leInteiro(&b[ini[8]], tam[8], &fr)) return false;

    q->t_s        = t;
    q->fc_bpm     = fc;
    q->veCiclo_mL = v[0];
    q->vo2_mLmin  = v[1];
    q->vco2_mLmin = v[2];
    q->ve_mLmin   = v[3];
    q->o2_mpct    = v[4];
    q->co2_mpct   = v[5];
    q->fr_rpm     = fr;
    return true;
}

/* ─── respostas ───────────────────────────────────────────────────────────── */

static void guardaResposta(uint8_t codigo, const char * txt, uint8_t n)
{
    magResposta_t * r;

    if(s_respN == RESP_FILA) {        /* cheia: sai a mais antiga */
        s_respIni = (uint8_t)((s_respIni + 1u) % RESP_FILA);
        s_respN--;
    }
    r = &s_resp[(s_respIni + s_respN) % RESP_FILA];
    s_respN++;

    if(n > sizeof(r->texto) - 1u) n = (uint8_t)(sizeof(r->texto) - 1u);
    r->codigo = codigo;
    r->n      = n;
    for(uint8_t i = 0u; i < n; i++) r->texto[i] = txt[i];
    r->texto[n] = '\0';
    INCR(s_cont.respostas);
}

bool magProtoResposta(magResposta_t * out)
{
    if(s_respN == 0u || out == 0) return false;
    *out = s_resp[s_respIni];
    s_respIni = (uint8_t)((s_respIni + 1u) % RESP_FILA);
    s_respN--;
    return true;
}

bool magProtoQuadro(magQuadroExame_t * out)
{
    if(!s_quadroNovo || out == 0) return false;
    *out = s_quadro;
    s_quadroNovo = false;
    return true;
}

/* ─── a maquina ───────────────────────────────────────────────────────────── */

static bool ehInicio(uint16_t c)
{
    return c == MAG_QUADRO_EXAME || c == MAG_QUADRO_VVM || (c >= 0x80u && c <= 0xFFu);
}

static void comeca(uint8_t c)
{
    s_n = 0u;
    if(c == MAG_QUADRO_EXAME)    s_estado = EXAME;
    else if(c == MAG_QUADRO_VVM) s_estado = VVM;
    else { s_estado = RESPOSTA; s_codigo = c; }
}

static void fecha(void)
{
    if(s_estado == EXAME) {
        magQuadroExame_t q;
        if(interpretaExame(s_buf, s_n, &q)) {
            s_quadro     = q;
            s_quadroNovo = true;
            INCR(s_cont.quadrosExame);
        }
        else INCR(s_cont.recusados);
    }
    else if(s_estado == VVM) INCR(s_cont.quadrosVvm);
    else if(s_estado == RESPOSTA) guardaResposta(s_codigo, s_buf, s_n);

    s_estado = ESPERA;
    s_n = 0u;
}

static void umaPosicao(uint16_t c)
{
    if(c == MAG_RX_CORTE) {
        if(s_estado != ESPERA) INCR(s_cont.cortados);
        s_estado = ESPERA;
        s_n = 0u;
        return;
    }

    if(ehInicio(c)) {
        if(s_estado != ESPERA) INCR(s_cont.cortados);
        comeca((uint8_t)c);
        return;
    }

    if(s_estado == ESPERA) { INCR(s_cont.descartados); return; }

    if(c == 0x0Du) { fecha(); return; }

    /* Dentro de quadro so entra ASCII imprimivel. LF, TAB ou controle no meio
     * quer dizer que o que se esta juntando nao e o que se pensava. */
    if(c < 0x20u || c > 0x7Eu || s_n >= MAG_PROTO_MAX) {
        INCR(s_cont.recusados);
        s_estado = ESPERA;
        s_n = 0u;
        return;
    }

    s_buf[s_n++] = (char)c;
}

void magProtoRecebe(const uint16_t * e, uint16_t n)
{
    if(e == 0) return;
    for(uint16_t i = 0u; i < n; i++) umaPosicao(e[i]);
}
