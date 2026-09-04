#ifndef SPLASH_H
#define SPLASH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_splashPage;

void SplashInit();

/** Desenha a abertura com o brilho parado na posicao dada (0..1000), sem
 *  animacao e sem reinicializar as telas. Existe para a captura: o splash real
 *  se apaga sozinho em 1,7 s e nunca apareceria numa foto. */
void SplashPreviewForTest(int32_t pos);


#ifdef __cplusplus
}
#endif

#endif // SPLASH_H
