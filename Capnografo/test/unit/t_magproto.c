/* Testes de unidade do leitor do protocolo do MAG B01.40 (PEN-065).
 * magProto.c e magRx.c reais, sem stub nenhum. */
#include <string.h>
#include "check.h"
#include "magProto.h"
#include "magRx.h"

CHECK_GLOBAIS;

/* Entrega uma string como posicoes da fila (bytes), e um corte onde houver
 * o caractere '\x7f' -- que nao aparece no protocolo. */
static void entrega(const char * s)
{
    uint16_t e[128];
    uint16_t n = 0u;
    for(; *s && n < 128u; s++)
        e[n++] = (*s == '\x7f') ? (uint16_t)MAG_RX_CORTE : (uint16_t)(uint8_t)*s;
    magProtoRecebe(e, n);
}

static void milesimos(void)
{
    int32_t v = 0;
    CASE("milesimos: numeros do formato do MAG");
    CHECK(magProtoLeMilesimos("0.31", 4, &v) && v == 310);
    CHECK(magProtoLeMilesimos("10.20", 5, &v) && v == 10200);
    CHECK(magProtoLeMilesimos("16.845", 6, &v) && v == 16845);
    CHECK(magProtoLeMilesimos("-1.5", 4, &v) && v == -1500);
    CHECK(magProtoLeMilesimos("7", 1, &v) && v == 7000);
    CHECK(magProtoLeMilesimos("999999.999", 10, &v) && v == 999999999);

    CASE("milesimos: o que nao e formato do MAG e recusado e nao mexe na saida");
    v = 12345;
    CHECK(!magProtoLeMilesimos("12.", 3, &v));
    CHECK(!magProtoLeMilesimos(".5", 2, &v));
    CHECK(!magProtoLeMilesimos("-", 1, &v));
    CHECK(!magProtoLeMilesimos("1.2345", 6, &v));      /* quatro casas */
    CHECK(!magProtoLeMilesimos("1234567", 7, &v));     /* sete digitos */
    CHECK(!magProtoLeMilesimos("1,5", 3, &v));
    CHECK(!magProtoLeMilesimos("1.5 ", 4, &v));
    CHECK(!magProtoLeMilesimos("", 0, &v));
    CHECK(v == 12345);
}

static void quadro(void)
{
    magQuadroExame_t q;
    const magProtoContagem_t * c;

    CASE("quadro: o exemplo do documento sai campo a campo");
    magProtoReset();
    entrega("\x03" "0042;072;0.68;0.31;0.26;10.20;16.84;4.82;015\r\n");
    memset(&q, 0, sizeof(q));
    CHECK(magProtoQuadro(&q));
    CHECK(q.t_s == 42u && q.fc_bpm == 72u && q.fr_rpm == 15u);
    CHECK(q.veCiclo_mL == 680 && q.vo2_mLmin == 310 && q.vco2_mLmin == 260);
    CHECK(q.ve_mLmin == 10200 && q.o2_mpct == 16840 && q.co2_mpct == 4820);
    c = magProtoContagem();
    CHECK(c->quadrosExame == 1u && c->recusados == 0u && c->cortados == 0u);

    CASE("quadro: lido uma vez so");
    CHECK(!magProtoQuadro(&q));

    CASE("quadro: oito campos e recusado, e nada chega");
    entrega("\x03" "0042;072;0.68;0.31;0.26;10.20;16.84;015\r\n");
    CHECK(!magProtoQuadro(&q));
    CHECK(magProtoContagem()->recusados == 1u && magProtoContagem()->quadrosExame == 1u);

    CASE("quadro: dez campos e recusado");
    entrega("\x03" "0042;072;0.68;0.31;0.26;10.20;16.84;4.82;015;1\r\n");
    CHECK(!magProtoQuadro(&q));
    CHECK(magProtoContagem()->recusados == 2u);

    CASE("quadro: campo com letra recusa o quadro inteiro");
    entrega("\x03" "0042;072;0.68;0.3x;0.26;10.20;16.84;4.82;015\r\n");
    CHECK(!magProtoQuadro(&q));
    CHECK(magProtoContagem()->recusados == 3u);

    CASE("quadro: corte no meio derruba o quadro e conta como cortado");
    entrega("\x03" "0042;072;0.68;0.\x7f" "31;0.26;10.20;16.84;4.82;015\r\n");
    CHECK(!magProtoQuadro(&q));
    CHECK(magProtoContagem()->cortados == 1u);

    CASE("quadro: depois do corte, o proximo inteiro e lido");
    entrega("\x03" "0050;000;0.70;0.30;0.25;10.00;16.90;0.00;014\r\n");
    CHECK(magProtoQuadro(&q) && q.t_s == 50u && q.vo2_mLmin == 300 && q.co2_mpct == 0);
    CHECK(magProtoContagem()->quadrosExame == 2u);

    CASE("quadro: dois seguidos sem leitura ficam so com o ultimo");
    entrega("\x03" "0060;000;0.70;0.30;0.25;10.00;16.90;4.00;014\r\n"
            "\x03" "0065;000;0.70;0.33;0.25;10.00;16.90;4.00;014\r\n");
    CHECK(magProtoQuadro(&q) && q.t_s == 65u && q.vo2_mLmin == 330);
    CHECK(!magProtoQuadro(&q));

    CASE("quadro: maior que o buffer do MAG e recusado");
    {
        char longo[100];
        memset(longo, '1', sizeof(longo));
        longo[0] = '\x03';
        longo[95] = '\r'; longo[96] = '\n'; longo[97] = '\0';
        const uint32_t antes = magProtoContagem()->quadrosExame;
        entrega(longo);
        CHECK(!magProtoQuadro(&q) && magProtoContagem()->quadrosExame == antes);
    }
}

static void respostas(void)
{
    magResposta_t r;
    CASE("resposta: codigo e texto, na ordem de chegada");
    magProtoReset();
    entrega("\xF1" "0\r" "\xD0" "0\r");
    CHECK(magProtoResposta(&r) && r.codigo == 0xF1u && r.n == 1u && strcmp(r.texto, "0") == 0);
    CHECK(magProtoResposta(&r) && r.codigo == 0xD0u && strcmp(r.texto, "0") == 0);
    CHECK(!magProtoResposta(&r));
    CHECK(magProtoContagem()->respostas == 2u);
}

int main(void)
{
    milesimos();
    quadro();
    respostas();
    CHECK_FIM();
}
