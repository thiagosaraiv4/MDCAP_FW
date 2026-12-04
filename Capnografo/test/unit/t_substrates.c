/* Testes de unidade da composicao da energia (substrates.c, D-19 e D-20;
 * PEN-065). substrates.c e calibration.c reais. Os valores esperados foram
 * calculados a parte, em dupla precisao, longe da fronteira de meio ponto. */
#include <math.h>
#include "check.h"
#include "substrates.h"

CHECK_GLOBAIS;

static int soma(substrates_t s) { return s.fat + s.cho + s.prot; }

static void semNitrogenio(void)
{
    substrates_t s;

    CASE("sem nitrogenio: RQ 0,85 da 51 de carboidrato e 49 de gordura");
    s = substratesCompute(0.85f, 250.0f, 212.5f, 0u);
    CHECK(s.ok && !s.hasProt && s.cho == 51 && s.fat == 49 && s.prot == 0);

    CASE("sem nitrogenio: RQ 0,80 e 0,95");
    s = substratesCompute(0.80f, 0.0f, 0.0f, 0u);
    CHECK(s.ok && s.cho == 33 && s.fat == 67);
    s = substratesCompute(0.95f, 0.0f, 0.0f, 0u);
    CHECK(s.ok && s.cho == 84 && s.fat == 16);

    CASE("sem nitrogenio: os extremos e o RQ fora deles");
    s = substratesCompute(0.707f, 0.0f, 0.0f, 0u);
    CHECK(s.ok && s.cho == 0 && s.fat == 100);
    s = substratesCompute(0.60f, 0.0f, 0.0f, 0u);
    CHECK(s.ok && s.cho == 0 && s.fat == 100);
    s = substratesCompute(1.0f, 0.0f, 0.0f, 0u);
    CHECK(s.ok && s.cho == 100 && s.fat == 0);
    s = substratesCompute(1.30f, 0.0f, 0.0f, 0u);
    CHECK(s.ok && s.cho == 100 && s.fat == 0);

    CASE("sem nitrogenio: sem RQ positivo nao ha composicao");
    CHECK(!substratesCompute(0.0f, 250.0f, 200.0f, 0u).ok);
    CHECK(!substratesCompute(-0.5f, 250.0f, 200.0f, 0u).ok);
    CHECK(!substratesCompute(NAN, 250.0f, 200.0f, 0u).ok);
}

static void comNitrogenio(void)
{
    substrates_t s;

    CASE("com nitrogenio: 10 g/24 h, VO2 250 e VCO2 200");
    s = substratesCompute(0.80f, 250.0f, 200.0f, 100u);
    CHECK(s.ok && s.hasProt && s.prot == 16 && s.cho == 28 && s.fat == 56);

    CASE("com nitrogenio: 30 g/24 h pesa na proteina");
    s = substratesCompute(0.80f, 250.0f, 200.0f, 300u);
    CHECK(s.ok && s.hasProt && s.prot == 48 && s.cho == 17 && s.fat == 35);

    CASE("com nitrogenio: RQ alto, quase tudo carboidrato");
    s = substratesCompute(0.96f, 250.0f, 240.0f, 50u);
    CHECK(s.ok && s.prot == 7 && s.cho == 85 && s.fat == 8);

    CASE("com nitrogenio: o RQ passado e ignorado, vale VCO2/VO2 sem a proteina");
    {
        const substrates_t a = substratesCompute(0.70f, 250.0f, 200.0f, 100u);
        const substrates_t b = substratesCompute(0.99f, 250.0f, 200.0f, 100u);
        CHECK(a.ok && b.ok && a.prot == b.prot && a.cho == b.cho && a.fat == b.fat);
    }

    CASE("com nitrogenio: nitrogenio que nao cabe no consumo nao da composicao");
    CHECK(!substratesCompute(0.80f, 250.0f, 200.0f, 5000u).ok);

    CASE("com nitrogenio: sem VO2 ou VCO2 medido nao ha composicao");
    CHECK(!substratesCompute(0.80f, NAN, 200.0f, 100u).ok);
    CHECK(!substratesCompute(0.80f, 250.0f, INFINITY, 100u).ok);
    CHECK(!substratesCompute(0.80f, 0.0f, 200.0f, 100u).ok);
    CHECK(!substratesCompute(0.80f, 250.0f, 0.0f, 100u).ok);
}

static void somaCem(void)
{
    CASE("as tres fracoes sempre somam 100, com ou sem nitrogenio");
    int ruins = 0;
    for(int r = 60; r <= 110; r++) {
        const substrates_t s = substratesCompute((float)r / 100.0f, 0.0f, 0.0f, 0u);
        if(!s.ok || soma(s) != 100 || s.fat < 0 || s.cho < 0) ruins++;
    }
    for(int v = 150; v <= 400; v += 25)
        for(int q = 70; q <= 100; q += 3)
            for(unsigned n = 10u; n <= 200u; n += 30u) {
                const substrates_t s = substratesCompute(0.0f, (float)v, (float)v * (float)q / 100.0f, (uint16_t)n);
                if(s.ok && (soma(s) != 100 || s.fat < 0 || s.cho < 0 || s.prot < 0)) ruins++;
            }
    CHECK(ruins == 0);
}

int main(void)
{
    semNitrogenio();
    comNitrogenio();
    somaCem();
    CHECK_FIM();
}
