/* Passa um fluxo de bytes do MAG pelo leitor do firmware (magRx, magProto,
 * magSensor) e imprime o que saiu, em chave=valor. Usado por
 * tools/emulador-mag.py --teste; compilado com o gcc do Qt.
 *
 * Os bytes entram de 7 em 7, e o leitor e consultado depois de cada lote,
 * como o laco do firmware faria entre uma volta e outra. */
#include <stdio.h>
#include "magRx.h"
#include "magProto.h"
#include "magSensor.h"

int main(int argc, char ** argv)
{
    FILE * f;
    int c, n = 0, quadros = 0, faults = 0, primeira = 1;
    long vo2 = -1;
    uint16_t buf[64];
    char seq[512] = "";
    size_t pos = 0;

    if(argc < 2 || (f = fopen(argv[1], "rb")) == NULL) return 2;
    magRxReset();
    magProtoReset();

    for(;;) {
        c = fgetc(f);
        if(c != EOF) { magRxPoe((uint8_t)c); n++; }
        if(c == EOF || n % 7 == 0) {
            uint16_t k;
            magQuadroExame_t q;
            magResposta_t r;
            sensorReading_t s;
            while((k = magRxTira(buf, 64)) > 0) magProtoRecebe(buf, k);
            while(magProtoQuadro(&q)) {
                magSensorConverte(&q, &s);
                quadros++;
                if(s.fault) faults++;
                vo2 = (long)s.VO2;
            }
            while(magProtoResposta(&r) && pos + 24 < sizeof(seq)) {
                pos += (size_t)snprintf(seq + pos, sizeof(seq) - pos, "%s%02X:%s", primeira ? "" : ",", r.codigo, r.texto);
                primeira = 0;
            }
        }
        if(c == EOF) break;
    }
    fclose(f);

    printf("bytes=%d\nquadros=%d\nfault=%d\nvo2_ultimo=%ld\nrecusados=%u\ncortados=%u\ndescartados=%u\nrespostas_seq=%s\n",
           n, quadros, faults, vo2,
           (unsigned)magProtoContagem()->recusados, (unsigned)magProtoContagem()->cortados,
           (unsigned)magProtoContagem()->descartados, seq);
    return 0;
}
