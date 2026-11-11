/**
 * @file lv_conf.h
 * Configuration file for v9.1.0
 */

/*
 * Copy this file as `lv_conf.h`
 * 1. simply next to the `lvgl` folder
 * 2. or any other places and
 *    - define `LV_CONF_INCLUDE_SIMPLE`
 *    - add the path as include path
 */

/* clang-format off */
#if 1 /*Set it to "1" to enable content*/

#ifndef LV_CONF_H
#define LV_CONF_H

/*If you need to include anything here, do it inside the `__ASSEMBLY__` guard */
#if  0 && defined(__ASSEMBLY__)
#include "my_include.h"
#endif

/*====================
   COLOR SETTINGS
 *====================*/

/*Color depth: 8 (A8), 16 (RGB565), 24 (RGB888), 32 (XRGB8888)*/
/* LVGL 9.6: LV_COLOR_DEPTH virou derivado deste, e defini-lo direto da um
 * aviso por arquivo. RGB565 e o mesmo 16 de antes. */
#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565

/*=========================
   STDLIB WRAPPER SETTINGS
 *=========================*/

/* Possible values
 * - LV_STDLIB_BUILTIN:     LVGL's built in implementation
 * - LV_STDLIB_CLIB:        Standard C functions, like malloc, strlen, etc
 * - LV_STDLIB_MICROPYTHON: MicroPython implementation
 * - LV_STDLIB_RTTHREAD:    RT-Thread implementation
 * - LV_STDLIB_CUSTOM:      Implement the functions externally
 */
#define LV_USE_STDLIB_MALLOC    LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING    LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF   LV_STDLIB_BUILTIN


#if LV_USE_STDLIB_MALLOC == LV_STDLIB_BUILTIN
    /* Pool de objetos do LVGL: 4 MB.
     *
     * O DESENHO VETORIAL EXIGE ESTE TAMANHO. Em lv_draw_sw_vector(), quando o
     * formato da camada nao e ARGB8888/XRGB8888 - o nosso e RGB565 - o LVGL
     * aloca um buffer ARGB8888 do tamanho da CAMADA INTEIRA. Com o display em
     * RENDER_MODE_DIRECT a camada e a tela toda:
     *
     *     800 x 480 x 4 = 1.536.000 bytes = 1,46 MB por draw task de vetor
     *
     * Com os 256 KB anteriores essa alocacao falhava, o LV_ASSERT_MALLOC
     * disparava e o LV_ASSERT_HANDLER (while(1), logo abaixo) parava o processo
     * em silencio - sem crash e sem log. Era o travamento ao entrar na tela de
     * calorimetria assim que os icones SVG entraram. Medido: 2 MB ja bastam;
     * 4 MB e folga, que no simulador nao custa nada.
     *
     * -------- registro do H743, para quando o alvo voltar a ser um MCU --------
     * Os 64 KB originais eram insuficientes para as telas deste projeto (so o
     * monitor.c cria 12 abas com ~30 KB de buffers de grafico, alem de ~100
     * objetos, e objetos da v9 sao maiores que os da v8). Os 256 KB seguintes
     * ficavam na RAM interna (BSS, RAM_D1 = 512 KB), memoria deterministica e
     * sem depender do FMC.
     *
     * Houve uma tentativa de por o pool na SDRAM externa em 0xC0200000. Nao
     * funcionou: o lv_malloc_zeroed() dentro de lv_theme_default_init() devolvia
     * NULL e o firmware caia em HardFault ainda no lv_display_create(), antes de
     * qualquer tela ser criada. A regiao 0xC0200000 nunca havia sido exercitada -
     * os framebuffers so alcancam 0xC0177000 - e o pool ficava inutilizavel.
     *
     * Ou seja: 4 MB NAO cabem na RAM interna do H743. Num MCU, ou o pool vai
     * para memoria externa (e a SDRAM precisa ser exercitada antes), ou o
     * display migra para RENDER_MODE_PARTIAL - que reduz a camada e, com ela,
     * a alocacao acima -, ou o vetorial sai e os icones voltam a bitmap A8. */
    /* 256 KB.
     *
     * O 1 MB anterior existia por UMA razao que deixou de valer: o
     * lv_draw_sw_vector() alocava um canvas ARGB8888 de tela inteira (1,46 MB)
     * para desenhar os icones SVG. Os icones viraram bitmap A8 e o vetorial
     * saiu (ver LV_USE_VECTOR_GRAPHIC abaixo), entao essa alocacao nao existe
     * mais.
     *
     * No U5G9 isso muda o orcamento de folga apertada para folga confortavel:
     *     heap 256 + estaticos 35 + framebuffers 1.500 = 1.791 KB de 3.008,
     *     sobrando 1.217 KB em vez de 449 KB.
     *
     * Com LV_MEM_ADR = 0 o pool e um array estatico em .bss, entao sai do
     * orcamento de SRAM e nao da memoria externa.
     *
     * Se voltar a faltar, o sintoma e caracteristico: LV_ASSERT_MALLOC dispara
     * e o handler e while(1) — trava sem crash e sem log. A captura pega,
     * porque para antes do fim.
     *
     * O numero abaixo NAO e chutado. Medido pela captura, que grava
     * lv_mem_monitor() tela a tela em heap.csv: uso estavel de ~212 KB nas 16
     * telas e pico de 219 KB, sem crescimento — nao ha vazamento.
     *
     * 256 KB ja foi tentado e esta errado, ainda que compile e quase sempre
     * rode: 219 de 256 e 86% de ocupacao, e ai a fragmentacao medida saltou de
     * 5% para 83%. Com 29 KB livres em pedacos pequenos, qualquer bloco
     * contiguo um pouco maior falha. O sintoma era travar com um nucleo a 100%,
     * em tela diferente a cada execucao, umas vezes sim outras nao.
     *
     * 384 KB deixava o uso em 57% quando eram 16 telas. Com 20 telas o pico
     * medido subiu para 265 KB e o uso para 76% — perto demais dos 88% que
     * fizeram a interface travar. 512 KB devolve a folga: 52% de uso.
     *
     * Em 31/10/2026 os 52% ja tinham ficado para tras. Medido no simulador, cujo
     * ponteiro tem 8 bytes (a placa, de 4, nao foi medida): 81% na captura, e com
     * todas as telas criadas sobram 43 KB de 465, maior bloco de 15 KB, pico de
     * 448 KB. Vinte ciclos de uso nao perderam memoria. Ao esgotar, o que acontece
     * depende de onde: criar um teclado para no assert do LVGL, e o update_obj_state
     * escreve no NULL do lv_malloc_zeroed. A bateria guarda vazamento e folga nos
     * casos "heap: ...".
     *
     * A regra que sai daqui: tela nova mexe no orcamento de heap. Conferir o
     * heap.csv da captura faz parte de acrescentar tela, nao e passo extra. */
    #define LV_MEM_SIZE (512 * 1024U)              /*[bytes]*/

    /* LV_MEM_POOL_EXPAND_SIZE saiu no LVGL 9.6 (era 0 aqui). */

    /*Set an address for the memory pool instead of allocating it as a normal array. Can be in external SRAM too.*/
    #define LV_MEM_ADR 0     /*0: unused*/
    /*Instead of an address give a memory allocator that will be called to get a memory pool for LVGL. E.g. my_malloc*/
    #if LV_MEM_ADR == 0
        #undef LV_MEM_POOL_INCLUDE
        #undef LV_MEM_POOL_ALLOC
    #endif
#endif  /*LV_USE_STDLIB_MALLOC == LV_STDLIB_BUILTIN*/

/*====================
   HAL SETTINGS
 *====================*/

/*Default display refresh, input device read and animation step period.*/
/* 16ms = teto de ~60fps. Era 33 (30fps). Isto define apenas o ALVO; se o desenho
 * por software nao acompanhar, o LVGL simplesmente entrega menos quadros. */
#define LV_DEF_REFR_PERIOD  16      /*[ms]*/

/*Default Dot Per Inch. Used to initialize default sizes such as widgets sized, style paddings.
 *(Not so important, you can adjust it to modify default sizes and spaces)*/
#define LV_DPI_DEF 130     /*[px/inch]*/

/*=================
 * OPERATING SYSTEM
 *=================*/
/*Select an operating system to use. Possible options:
 * - LV_OS_NONE
 * - LV_OS_PTHREAD
 * - LV_OS_FREERTOS
 * - LV_OS_CMSIS_RTOS2
 * - LV_OS_RTTHREAD
 * - LV_OS_WINDOWS
 * - LV_OS_CUSTOM */
#define LV_USE_OS   LV_OS_NONE

#if LV_USE_OS == LV_OS_CUSTOM
    #define LV_OS_CUSTOM_INCLUDE <stdint.h>
#endif

/*========================
 * RENDERING CONFIGURATION
 *========================*/

/*Align the stride of all layers and images to this bytes*/
#define LV_DRAW_BUF_STRIDE_ALIGN                1

/*Align the start address of draw_buf addresses to this bytes*/
#define LV_DRAW_BUF_ALIGN                       4

/* If a widget has `style_opa < 255` (not `bg_opa`, `text_opa` etc) or not NORMAL blend mode
 * it is buffered into a "simple" layer before rendering. The widget can be buffered in smaller chunks.
 * "Transformed layers" (if `transform_angle/zoom` are set) use larger buffers
 * and can't be drawn in chunks. */

/*The target buffer size for simple layer chunks.*/
#define LV_DRAW_LAYER_SIMPLE_BUF_SIZE    (24 * 1024)   /*[bytes]*/

#define LV_USE_DRAW_SW 1
#if LV_USE_DRAW_SW == 1
    /* Set the number of draw unit.
     * > 1 requires an operating system enabled in `LV_USE_OS`
     * > 1 means multiply threads will render the screen in parallel */
    #define LV_DRAW_SW_DRAW_UNIT_CNT    1

    /* Use Arm-2D to accelerate the sw render */
    #define LV_USE_DRAW_ARM2D_SYNC      0

    /* Enable native helium assembly to be compiled */
    #define LV_USE_NATIVE_HELIUM_ASM    0
    
    /* 0: use a simple renderer capable of drawing only simple rectangles with gradient, images, texts, and straight lines only
     * 1: use a complex renderer capable of drawing rounded corners, shadow, skew lines, and arcs too */
    #define LV_DRAW_SW_COMPLEX          1

    #if LV_DRAW_SW_COMPLEX == 1
        /*Allow buffering some shadow calculation.
        *LV_DRAW_SW_SHADOW_CACHE_SIZE is the max. shadow size to buffer, where shadow size is `shadow_width + radius`
        *Caching has LV_DRAW_SW_SHADOW_CACHE_SIZE^2 RAM cost*/
        #define LV_DRAW_SW_SHADOW_CACHE_SIZE 0

        /* Set number of maximally cached circle data.
        * The circumference of 1/4 circle are saved for anti-aliasing
        * radius * 4 bytes are used per circle (the most often used radiuses are saved)
        * 0: to disable caching */
        #define LV_DRAW_SW_CIRCLE_CACHE_SIZE 4
    #endif

    #define  LV_USE_DRAW_SW_ASM     LV_DRAW_SW_ASM_NONE

    #if LV_USE_DRAW_SW_ASM == LV_DRAW_SW_ASM_CUSTOM
        #define  LV_DRAW_SW_ASM_CUSTOM_INCLUDE ""
    #endif
#endif

/* Use NXP's VG-Lite GPU on iMX RTxxx platforms. */
#define LV_USE_DRAW_VGLITE 0

#if LV_USE_DRAW_VGLITE
    /* Enable blit quality degradation workaround recommended for screen's dimension > 352 pixels. */
    #define LV_USE_VGLITE_BLIT_SPLIT 0

    #if LV_USE_OS
        /* Enable VGLite draw async. Queue multiple tasks and flash them once to the GPU. */
        #define LV_USE_VGLITE_DRAW_ASYNC 1
    #endif

    /* Enable VGLite asserts. */
    #define LV_USE_VGLITE_ASSERT 0
#endif

/* Use NXP's PXP on iMX RTxxx platforms. */
#define LV_USE_DRAW_PXP 0

#if LV_USE_DRAW_PXP
    /* Enable PXP asserts. */
    #define LV_USE_PXP_ASSERT 0
#endif

/* Use Renesas Dave2D on RA  platforms. */
#define LV_USE_DRAW_DAVE2D 0

/* Draw using cached SDL textures*/
#define LV_USE_DRAW_SDL 0

/* Use VG-Lite GPU. */
#define LV_USE_DRAW_VG_LITE 0

#if LV_USE_DRAW_VG_LITE
/* Enable VG-Lite custom external 'gpu_init()' function */
#define LV_VG_LITE_USE_GPU_INIT 0

/* Enable VG-Lite assert. */
#define LV_VG_LITE_USE_ASSERT 0

/* VG-Lite flush commit trigger threshold. GPU will try to batch these many draw tasks. */
#define LV_VG_LITE_FLUSH_MAX_COUNT 8

/* Enable border to simulate shadow
 * NOTE: which usually improves performance,
 * but does not guarantee the same rendering quality as the software. */
#define LV_VG_LITE_USE_BOX_SHADOW 0

/* VG-Lite gradient image maximum cache number.
 * NOTE: The memory usage of a single gradient image is 4K bytes.
 */
#define LV_VG_LITE_GRAD_CACHE_SIZE 32

#endif

/*=======================
 * FEATURE CONFIGURATION
 *=======================*/

/*-------------
 * Logging
 *-----------*/

/*Enable the log module*/
#define LV_USE_LOG 0
#if LV_USE_LOG

    /*How important log should be added:
    *LV_LOG_LEVEL_TRACE       A lot of logs to give detailed information
    *LV_LOG_LEVEL_INFO        Log important events
    *LV_LOG_LEVEL_WARN        Log if something unwanted happened but didn't cause a problem
    *LV_LOG_LEVEL_ERROR       Only critical issue, when the system may fail
    *LV_LOG_LEVEL_USER        Only logs added by the user
    *LV_LOG_LEVEL_NONE        Do not log anything*/
    #define LV_LOG_LEVEL LV_LOG_LEVEL_WARN

    /*1: Print the log with 'printf';
    *0: User need to register a callback with `lv_log_register_print_cb()`*/
    #define LV_LOG_PRINTF 0

    /*1: Enable print timestamp;
     *0: Disable print timestamp*/
    #define LV_LOG_USE_TIMESTAMP 1

    /*1: Print file and line number of the log;
     *0: Do not print file and line number of the log*/
    #define LV_LOG_USE_FILE_LINE 1

    /*Enable/disable LV_LOG_TRACE in modules that produces a huge number of logs*/
    #define LV_LOG_TRACE_MEM        1
    #define LV_LOG_TRACE_TIMER      1
    #define LV_LOG_TRACE_INDEV      1
    #define LV_LOG_TRACE_DISP_REFR  1
    #define LV_LOG_TRACE_EVENT      1
    #define LV_LOG_TRACE_OBJ_CREATE 1
    #define LV_LOG_TRACE_LAYOUT     1
    #define LV_LOG_TRACE_ANIM       1
    #define LV_LOG_TRACE_CACHE      1

#endif  /*LV_USE_LOG*/

/*-------------
 * Asserts
 *-----------*/

/*Enable asserts if an operation is failed or an invalid data is found.
 *If LV_USE_LOG is enabled an error message will be printed on failure*/
#define LV_USE_ASSERT_NULL          1   /*Check if the parameter is NULL. (Very fast, recommended)*/
#define LV_USE_ASSERT_MALLOC        1   /*Checks is the memory is successfully allocated or no. (Very fast, recommended)*/
#define LV_USE_ASSERT_STYLE         0   /*Check if the styles are properly initialized. (Very fast, recommended)*/
#define LV_USE_ASSERT_MEM_INTEGRITY 0   /*Check the integrity of `lv_mem` after critical operations. (Slow)*/
#define LV_USE_ASSERT_OBJ           0   /*Check the object's type and existence (e.g. not deleted). (Slow)*/

/*Add a custom handler when assert happens e.g. to restart the MCU*/
/* No MCU, parar e o certo: o depurador mostra a pilha no ponto exato.
 *
 * No simulador while(1) e o pior comportamento possivel — a janela congela com
 * um nucleo a 100%, sem crash, sem log e sem dizer onde. Foi assim que falta de
 * heap se disfarcou de lentidao e custou uma investigacao inteira. Aqui o
 * handler grava arquivo e linha em lv_assert.txt e aborta, para o proximo
 * travamento se explicar sozinho. */
/* LVGL 9.6 (11/11/2026): o LV_ASSERT e o LV_ASSERT_MSG passaram a depender de
 * LV_USE_ASSERT, que nasce 0; no 9.5 rodavam sempre. Ligado, para nada mudar.
 * E o LV_ASSERT_HANDLER_INCLUDE virou LV_ASSERT_CUSTOM_INCLUDE. */
#define LV_USE_ASSERT 1

/* LVGL 9.6 trocou boa parte dos LV_ASSERT_NULL dos argumentos por LV_CHECK_ARG,
 * que por padrao so registra e retorna. No 9.5, com LV_USE_ASSERT_NULL 1,
 * argumento nulo parava o processo (e, no simulador, gravava lv_assert.txt).
 * Mantido: erro de uso do LVGL para, e nao segue calado. */
#define LV_CHECK_ARG_ASSERT_ON_FAIL 1

/* LVGL 9.6 marcou como obsoletas lv_obj_add_flag, lv_obj_remove_flag e
 * lv_obj_has_flag, entre outras, que a aplicacao usa em centenas de lugares:
 * cada uso virava um aviso, e os "7 avisos de sempre" sumiam no meio deles.
 * Elas continuam funcionando no 9.6. Esvaziar o marcador so do LVGL mantem o
 * -Wdeprecated para o resto do codigo. A migracao para os setters novos fica
 * no DOC-SW-10, para antes da 9.7, que pode remove-las. */
#define LV_DEPRECATED(msg)
#ifdef QT_SIM
    #define LV_ASSERT_USE_CUSTOM_INCLUDE 1
    #define LV_ASSERT_CUSTOM_INCLUDE <stdio.h>
    /* Numa linha fisica so, de proposito: a barra de continuacao ja se
     * perdeu uma vez na edicao e o macro colou tudo junto, quebrando a
     * string literal no meio. */
    #define LV_ASSERT_HANDLER do { FILE * af = fopen("lv_assert.txt", "a"); if(af) { fprintf(af, "LV_ASSERT em %s:%d\n", __FILE__, __LINE__); fclose(af); } abort(); } while(0);
#else
    #define LV_ASSERT_HANDLER while(1);   /*Halt by default*/
#endif

/*-------------
 * Debug
 *-----------*/

/*1: Draw random colored rectangles over the redrawn areas*/
#define LV_USE_REFR_DEBUG 0

/*1: Draw a red overlay for ARGB layers and a green overlay for RGB layers*/
#define LV_USE_LAYER_DEBUG 0

/*1: Draw overlays with different colors for each draw_unit's tasks.
 *Also add the index number of the draw unit on white background.
 *For layers add the index number of the draw unit on black background.*/
#define LV_USE_PARALLEL_DRAW_DEBUG 0

/*-------------
 * Others
 *-----------*/

#define LV_ENABLE_GLOBAL_CUSTOM 0
#if LV_ENABLE_GLOBAL_CUSTOM
    /*Header to include for the custom 'lv_global' function"*/
    #define LV_GLOBAL_CUSTOM_INCLUDE <stdint.h>
#endif

/*Default cache size in bytes.
 *Used by image decoders such as `lv_lodepng` to keep the decoded image in the memory.
 *If size is not set to 0, the decoder will fail to decode when the cache is full.
 *If size is 0, the cache function is not enabled and the decoded mem will be released immediately after use.*/
#define LV_CACHE_DEF_SIZE       0

/*Default number of image header cache entries. The cache is used to store the headers of images
 *The main logic is like `LV_CACHE_DEF_SIZE` but for image headers.*/
#define LV_IMAGE_HEADER_CACHE_DEF_CNT 0

/*Number of stops allowed per gradient. Increase this to allow more stops.
 *This adds (sizeof(lv_color_t) + 1) bytes per additional stop*/
#define LV_GRADIENT_MAX_STOPS   2

/* Adjust color mix functions rounding. GPUs might calculate color mix (blending) differently.
 * 0: round down, 64: round up from x.75, 128: round up from half, 192: round up from x.25, 254: round up */
#define LV_COLOR_MIX_ROUND_OFS  0

/* Add 2 x 32 bit variables to each lv_obj_t to speed up getting style properties */
#define LV_OBJ_STYLE_CACHE      0

/* Add `id` field to `lv_obj_t` */
#define LV_USE_OBJ_ID           0

/* Use lvgl builtin method for obj ID */
#define LV_USE_OBJ_ID_BUILTIN   0

/*Use obj property set/get API*/
#define LV_USE_OBJ_PROPERTY 0

/* VG-Lite Simulator */
/*Requires: LV_USE_THORVG_INTERNAL or LV_USE_THORVG_EXTERNAL */
#define LV_USE_VG_LITE_THORVG  0

#if LV_USE_VG_LITE_THORVG

    /*Enable LVGL's blend mode support*/
    #define LV_VG_LITE_THORVG_LVGL_BLEND_SUPPORT 0

    /*Enable YUV color format support*/
    #define LV_VG_LITE_THORVG_YUV_SUPPORT 0

    /*Enable 16 pixels alignment*/
    #define LV_VG_LITE_THORVG_16PIXELS_ALIGN 1

    /*Buffer address alignment*/
    #define LV_VG_LITE_THORVG_BUF_ADDR_ALIGN 64

    /*Enable multi-thread render*/
    #define LV_VG_LITE_THORVG_THREAD_RENDER 0

#endif

/*=====================
 *  COMPILER SETTINGS
 *====================*/

/*For big endian systems set to 1*/
#define LV_BIG_ENDIAN_SYSTEM 0

/*Define a custom attribute to `lv_tick_inc` function*/
#define LV_ATTRIBUTE_TICK_INC

/*Define a custom attribute to `lv_timer_handler` function*/
#define LV_ATTRIBUTE_TIMER_HANDLER

/*Define a custom attribute to `lv_display_flush_ready` function*/
#define LV_ATTRIBUTE_FLUSH_READY

/*Required alignment size for buffers*/
#define LV_ATTRIBUTE_MEM_ALIGN_SIZE 1

/*Will be added where memories needs to be aligned (with -Os data might not be aligned to boundary by default).
 * E.g. __attribute__((aligned(4)))*/
#define LV_ATTRIBUTE_MEM_ALIGN

/*Attribute to mark large constant arrays for example font's bitmaps*/
#define LV_ATTRIBUTE_LARGE_CONST

/*Compiler prefix for a big array declaration in RAM*/
#define LV_ATTRIBUTE_LARGE_RAM_ARRAY

/*Place performance critical functions into a faster memory (e.g RAM)*/
#define LV_ATTRIBUTE_FAST_MEM

/*Export integer constant to binding. This macro is used with constants in the form of LV_<CONST> that
 *should also appear on LVGL binding API such as Micropython.*/
#define LV_EXPORT_CONST_INT(int_value) struct _silence_gcc_warning /*The default value just prevents GCC warning*/

/*Prefix all global extern data with this*/
#define LV_ATTRIBUTE_EXTERN_DATA

/* Use `float` as `lv_value_precise_t` */
/* Pre-requisito do LV_USE_MATRIX, que por sua vez o lv_draw_vector exige. */
#define LV_USE_FLOAT            1

/*==================
 *   FONT USAGE
 *===================*/

/*Montserrat fonts with ASCII range and some symbols using bpp = 4
 *https://fonts.google.com/specimen/Montserrat*/
#define LV_FONT_MONTSERRAT_8  0
#define LV_FONT_MONTSERRAT_10 0
#define LV_FONT_MONTSERRAT_12 0
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 0
#define LV_FONT_MONTSERRAT_18 0
#define LV_FONT_MONTSERRAT_20 0
#define LV_FONT_MONTSERRAT_22 0
#define LV_FONT_MONTSERRAT_24 0
#define LV_FONT_MONTSERRAT_26 0
#define LV_FONT_MONTSERRAT_28 0
#define LV_FONT_MONTSERRAT_30 0
#define LV_FONT_MONTSERRAT_32 0
#define LV_FONT_MONTSERRAT_34 0
#define LV_FONT_MONTSERRAT_36 0
#define LV_FONT_MONTSERRAT_38 0
#define LV_FONT_MONTSERRAT_40 0
#define LV_FONT_MONTSERRAT_42 0
#define LV_FONT_MONTSERRAT_44 0
#define LV_FONT_MONTSERRAT_46 0
#define LV_FONT_MONTSERRAT_48 0

/*Demonstrate special features*/
#define LV_FONT_MONTSERRAT_28_COMPRESSED 0  /*bpp = 3*/
#define LV_FONT_DEJAVU_16_PERSIAN_HEBREW 0  /*Hebrew, Arabic, Persian letters and all their forms*/
#define LV_FONT_SIMSUN_16_CJK            0  /*1000 most common CJK radicals*/

/*Pixel perfect monospace fonts*/
#define LV_FONT_UNSCII_8  0
#define LV_FONT_UNSCII_16 0

/*Optionally declare custom fonts here.
 *You can use these fonts as default font too and they will be available globally.
 *E.g. #define LV_FONT_CUSTOM_DECLARE   LV_FONT_DECLARE(my_font_1) LV_FONT_DECLARE(my_font_2)*/
#define LV_FONT_CUSTOM_DECLARE   LV_FONT_DECLARE(lv_font_tt_14)

/*Always set a default font*/
/* Era &lv_font_montserrat_14. Trocado porque o montserrat de fabrica do LVGL 9
 * cobre so 32..126 e os LV_SYMBOL_* a partir de 176: nao tem os ICON_* do aparelho
 * (U+00FD..U+0130) nem os acentos do portugues, e ambos saiam como tofu.
 * O lv_font_tt_14 rasteriza em tempo de execucao a partir do System_Font[], que
 * tem os 243 glifos. Definido em Core/Application/Fonts/tt_font.c. */
#define LV_FONT_DEFAULT &lv_font_tt_14

/*Enable handling large font and/or fonts with a lot of characters.
 *The limit depends on the font size, font face and bpp.
 *Compiler error will be triggered if a font needs it.*/
#define LV_FONT_FMT_TXT_LARGE 0

/*Enables/disables support for compressed fonts.*/
#define LV_USE_FONT_COMPRESSED 0

/*Enable drawing placeholders when glyph dsc is not found*/
#define LV_USE_FONT_PLACEHOLDER 1

/*=================
 *  TEXT SETTINGS
 *=================*/

/**
 * Select a character encoding for strings.
 * Your IDE or editor should have the same character encoding
 * - LV_TXT_ENC_UTF8
 * - LV_TXT_ENC_ASCII
 */
#define LV_TXT_ENC LV_TXT_ENC_UTF8

/*Can break (wrap) texts on these chars*/
#define LV_TXT_BREAK_CHARS " ,.;:-_)]}"

/*If a word is at least this long, will break wherever "prettiest"
 *To disable, set to a value <= 0*/
#define LV_TXT_LINE_BREAK_LONG_LEN 0

/*Minimum number of characters in a long word to put on a line before a break.
 *Depends on LV_TXT_LINE_BREAK_LONG_LEN.*/
#define LV_TXT_LINE_BREAK_LONG_PRE_MIN_LEN 3

/*Minimum number of characters in a long word to put on a line after a break.
 *Depends on LV_TXT_LINE_BREAK_LONG_LEN.*/
#define LV_TXT_LINE_BREAK_LONG_POST_MIN_LEN 3

/*Support bidirectional texts. Allows mixing Left-to-Right and Right-to-Left texts.
 *The direction will be processed according to the Unicode Bidirectional Algorithm:
 *https://www.w3.org/International/articles/inline-bidi-markup/uba-basics*/
#define LV_USE_BIDI 0
#if LV_USE_BIDI
    /*Set the default direction. Supported values:
    *`LV_BASE_DIR_LTR` Left-to-Right
    *`LV_BASE_DIR_RTL` Right-to-Left
    *`LV_BASE_DIR_AUTO` detect texts base direction*/
    #define LV_BIDI_BASE_DIR_DEF LV_BASE_DIR_AUTO
#endif

/*Enable Arabic/Persian processing
 *In these languages characters should be replaced with an other form based on their position in the text*/
#define LV_USE_ARABIC_PERSIAN_CHARS 0

/*==================
 * WIDGETS
 *================*/

/*Documentation of the widgets: https://docs.lvgl.io/latest/en/html/widgets/index.html*/

#define LV_WIDGETS_HAS_DEFAULT_VALUE  1

#define LV_USE_ANIMIMG    1

#define LV_USE_ARC        1

#define LV_USE_BAR        1

#define LV_USE_BUTTON        1

#define LV_USE_BUTTONMATRIX  1

#define LV_USE_CALENDAR   1
#if LV_USE_CALENDAR
    #define LV_CALENDAR_WEEK_STARTS_MONDAY 0
    /* LVGL 9.6: os nomes de dia e mes sairam daqui (LV_MONDAY_STR...); o
     * calendario nao e usado pela aplicacao, e fica com os do LVGL. */

    #define LV_USE_CALENDAR_HEADER_ARROW 1
    #define LV_USE_CALENDAR_HEADER_DROPDOWN 1
#endif  /*LV_USE_CALENDAR*/

#define LV_USE_CANVAS     1

#define LV_USE_CHART      1

#define LV_USE_CHECKBOX   1

#define LV_USE_DROPDOWN   1   /*Requires: lv_label*/

#define LV_USE_IMAGE      1   /*Requires: lv_label*/

#define LV_USE_IMAGEBUTTON     1

#define LV_USE_KEYBOARD   1

#define LV_USE_LABEL      1
#if LV_USE_LABEL
    #define LV_LABEL_TEXT_SELECTION 1 /*Enable selecting text of the label*/
    #define LV_LABEL_LONG_TXT_HINT 1  /*Store some extra info in labels to speed up drawing of very long texts*/
    #define LV_LABEL_WAIT_CHAR_COUNT 3  /*The count of wait chart*/
#endif

#define LV_USE_LED        1

#define LV_USE_LINE       1

#define LV_USE_LIST       1

#define LV_USE_MENU       1

#define LV_USE_MSGBOX     1

#define LV_USE_ROLLER     1   /*Requires: lv_label*/

#define LV_USE_SCALE      1

#define LV_USE_SLIDER     1   /*Requires: lv_bar*/

#define LV_USE_SPAN       1
#if LV_USE_SPAN
    /*A line text can contain maximum num of span descriptor */
    #define LV_SPAN_SNIPPET_STACK_SIZE 64
#endif

#define LV_USE_SPINBOX    1

#define LV_USE_SPINNER    1

#define LV_USE_SWITCH     1

#define LV_USE_TEXTAREA   1   /*Requires: lv_label*/
#if LV_USE_TEXTAREA != 0
    #define LV_TEXTAREA_DEF_PWD_SHOW_TIME 1500    /*ms*/
#endif

#define LV_USE_TABLE      1

#define LV_USE_TABVIEW    1

#define LV_USE_TILEVIEW   1

#define LV_USE_WIN        1

/*==================
 * THEMES
 *==================*/

/*A simple, impressive and very complete theme*/
#define LV_USE_THEME_DEFAULT 1
#if LV_USE_THEME_DEFAULT

    /*0: Light mode; 1: Dark mode*/
    /* O projeto sempre usou modo escuro (era 1 na v8.4.1) e voltou para 0 na
     * migracao. ESTE VALOR SO VALE ATE O themeInstallLvgl() (mdiTheme.c), que
     * reinicia o tema da LVGL com o modo do tema ativo: escuro no ardosia e no
     * contraste, claro no claro.
     *
     * Ate 14/10/2026 este comentario dizia que todas as telas usam
     * mainPageStyle com fundo transparente e texto branco, e que no modo claro
     * a interface ficaria branco sobre branco. Com os tres temas isso deixou de
     * ser verdade, e era a justificativa do defeito A-01 (AUDITORIA_TEMAS.md,
     * A-13). */
    #define LV_THEME_DEFAULT_DARK 1

    /*1: Enable grow on press*/
    #define LV_THEME_DEFAULT_GROW 1

    /*Default transition time in [ms]*/
    #define LV_THEME_DEFAULT_TRANSITION_TIME 80
#endif /*LV_USE_THEME_DEFAULT*/

/*A very simple theme that is a good starting point for a custom theme*/
#define LV_USE_THEME_SIMPLE 1

/*A theme designed for monochrome displays*/
#define LV_USE_THEME_MONO 1

/*==================
 * LAYOUTS
 *==================*/

/*A layout similar to Flexbox in CSS.*/
#define LV_USE_FLEX 1

/*A layout similar to Grid in CSS.*/
#define LV_USE_GRID 1

/*====================
 * 3RD PARTS LIBRARIES
 *====================*/

/*File system interfaces for common APIs */

/*API for fopen, fread, etc*/
#define LV_USE_FS_STDIO 0
#if LV_USE_FS_STDIO
    #define LV_FS_STDIO_LETTER '\0'     /*Set an upper cased letter on which the drive will accessible (e.g. 'A')*/
    #define LV_FS_STDIO_PATH ""         /*Set the working directory. File/directory paths will be appended to it.*/
    #define LV_FS_STDIO_CACHE_SIZE 0    /*>0 to cache this number of bytes in lv_fs_read()*/
#endif

/*API for open, read, etc*/
#define LV_USE_FS_POSIX 0
#if LV_USE_FS_POSIX
    #define LV_FS_POSIX_LETTER '\0'     /*Set an upper cased letter on which the drive will accessible (e.g. 'A')*/
    #define LV_FS_POSIX_PATH ""         /*Set the working directory. File/directory paths will be appended to it.*/
    #define LV_FS_POSIX_CACHE_SIZE 0    /*>0 to cache this number of bytes in lv_fs_read()*/
#endif

/*API for CreateFile, ReadFile, etc*/
#define LV_USE_FS_WIN32 0
#if LV_USE_FS_WIN32
    #define LV_FS_WIN32_LETTER '\0'     /*Set an upper cased letter on which the drive will accessible (e.g. 'A')*/
    #define LV_FS_WIN32_PATH ""         /*Set the working directory. File/directory paths will be appended to it.*/
    #define LV_FS_WIN32_CACHE_SIZE 0    /*>0 to cache this number of bytes in lv_fs_read()*/
#endif

/*API for FATFS (needs to be added separately). Uses f_open, f_read, etc*/
#define LV_USE_FS_FATFS 0
#if LV_USE_FS_FATFS
    #define LV_FS_FATFS_LETTER '\0'     /*Set an upper cased letter on which the drive will accessible (e.g. 'A')*/
    #define LV_FS_FATFS_CACHE_SIZE 0    /*>0 to cache this number of bytes in lv_fs_read()*/
#endif

/*API for memory-mapped file access. */
#define LV_USE_FS_MEMFS 0
#if LV_USE_FS_MEMFS
    #define LV_FS_MEMFS_LETTER '\0'     /*Set an upper cased letter on which the drive will accessible (e.g. 'A')*/
#endif

/*API for LittleFs. */
#define LV_USE_FS_LITTLEFS 0
#if LV_USE_FS_LITTLEFS
    #define LV_FS_LITTLEFS_LETTER '\0'     /*Set an upper cased letter on which the drive will accessible (e.g. 'A')*/
#endif

/*LODEPNG decoder library*/
#define LV_USE_LODEPNG 0

/*PNG decoder(libpng) library*/
#define LV_USE_LIBPNG 0

/*BMP decoder library*/
#define LV_USE_BMP 0

/* JPG + split JPG decoder library.
 * Split JPG is a custom format optimized for embedded systems. */
#define LV_USE_TJPGD 0

/* libjpeg-turbo decoder library.
 * Supports complete JPEG specifications and high-performance JPEG decoding. */
#define LV_USE_LIBJPEG_TURBO 0

/*GIF decoder library*/
#define LV_USE_GIF 0
#if LV_USE_GIF
/*GIF decoder accelerate*/
#define LV_GIF_CACHE_DECODE_DATA 0
#endif


/*Decode bin images to RAM*/
#define LV_BIN_DECODER_RAM_LOAD 0

/*RLE decompress library*/
#define LV_USE_RLE 0

/*QR code library*/
#define LV_USE_QRCODE 0

/*Barcode code library*/
#define LV_USE_BARCODE 0

/*FreeType library*/
#define LV_USE_FREETYPE 0
#if LV_USE_FREETYPE
    /*Let FreeType to use LVGL memory and file porting*/
    #define LV_FREETYPE_USE_LVGL_PORT 0

    /*Cache count of the glyphs in FreeType. It means the number of glyphs that can be cached.
     *The higher the value, the more memory will be used.*/
    #define LV_FREETYPE_CACHE_FT_GLYPH_CNT 256
#endif

/* Built-in TTF decoder */
#define LV_USE_TINY_TTF 0
#if LV_USE_TINY_TTF
    /* Enable loading TTF data from files */
    #define LV_TINY_TTF_FILE_SUPPORT 0
#endif

/*Rlottie library*/
#define LV_USE_RLOTTIE 0

/* LV_USE_FLOAT fica na secao original, la em cima: redefinir aqui gerava
 * warning de macro duplicada em toda unidade de compilacao. */

/* Transformacoes de matriz. Pre-requisito do lv_draw_vector: sem isto o LVGL
 * para a compilacao com #error, porque desenhar vetor sem transformar nao faz
 * sentido. Nao existia no nosso lv_conf, entao vinha com o default 0. */
#define LV_USE_MATRIX 1

/*Enable Vector Graphic APIs*/
/* DESLIGADO. Nada desenha vetor desde que os icones viraram bitmap A8.
 *
 * ThorVG e rasterizador de SOFTWARE, nao e o NeoChrom — confundir os dois
 * custava 182 KB de flash e forcava o pool a 1 MB, porque
 * lv_draw_sw_vector() aloca um canvas ARGB8888 de TELA INTEIRA (1,46 MB) para
 * desenhar qualquer vetor.
 *
 * Isto nao fecha porta para os efeitos do U5: transicoes, fades, escala,
 * cantos e gradientes sao composicao e nao geometria vetorial, e quem acelera
 * isso e LV_USE_NEMA_GFX. Se um dia forem pedidos SVG ou Lottie, o caminho
 * neste chip e o NemaVG (LV_NEMA_LIB_M33_NEMAPVG), nao o ThorVG. */
#define LV_USE_VECTOR_GRAPHIC  0

/* Enable ThorVG (vector graphics library) from the src/libs folder */
#define LV_USE_THORVG_INTERNAL 0

/* Parser SVG nativo (src/libs/svg), em C. Permite usar os icones Lucide do
 * design system como vetor, em vez de rasteriza-los em A8 por tamanho. */
#define LV_USE_SVG 0
#define LV_USE_SVG_ANIMATION 0
#define LV_USE_SVG_DEBUG 0

/* Enable ThorVG by assuming that its installed and linked to the project */
#define LV_USE_THORVG_EXTERNAL 0

/*Use lvgl built-in LZ4 lib*/
#define LV_USE_LZ4_INTERNAL  0

/*Use external LZ4 library*/
#define LV_USE_LZ4_EXTERNAL  0

/*FFmpeg library for image decoding and playing videos
 *Supports all major image formats so do not enable other image decoder with it*/
#define LV_USE_FFMPEG 0
#if LV_USE_FFMPEG
    /*Dump input information to stderr*/
    #define LV_FFMPEG_DUMP_FORMAT 0
#endif

/*==================
 * OTHERS
 *==================*/

/*1: Enable API to take snapshot for object*/
#define LV_USE_SNAPSHOT 0

/*1: Enable system monitor component*/
/* Reativado para testes de desempenho/FPS */
#define LV_USE_SYSMON   1
#if LV_USE_SYSMON
    /*Get the idle percentage. E.g. uint32_t my_get_idle(void);*/
    #define LV_SYSMON_GET_IDLE lv_timer_get_idle

    /*1: Show CPU usage and FPS count
     * Requires `LV_USE_SYSMON = 1`*/
    /* Ferramenta de desenvolvimento, e nao parte do produto — por isso sai da
     * build de entrega. Quem recebe o simulador para criticar o desenho ve
     * "62 FPS, 1% CPU" desenhado por cima da barra de status e supoe que a
     * interface tem defeito.
     *
     * QT_NO_DEBUG e o que o qmake define em release; NDEBUG cobre o CubeIDE.
     * Em debug continua ligado, que e quando ele serve.
     *
     * Historico das posicoes, porque cada canto ja foi tentado: inferior
     * esquerdo cobre o botao Abortar, inferior direito cobre Salvar, e o
     * superior esquerdo passou a cobrir o nome do paciente quando a barra de
     * status deixou de ficar vazia do lado esquerdo.
     *
     * Ou seja: a tela de 800x480 nao tem canto livre, e escolher posicao era
     * escolher qual elemento esconder. O overlay saiu do canvas por isso. No
     * simulador a medida foi para a barra de titulo da janela do Qt (ver
     * LvglSimulator::tick), que nao disputa pixel com a interface e fica
     * visivel o tempo todo; no MCU, quando for preciso medir, religar aqui e
     * escolher o canto que atrapalhar menos a tela sob analise. */
    #define LV_USE_PERF_MONITOR 0
    #if LV_USE_PERF_MONITOR
        #define LV_USE_PERF_MONITOR_POS LV_ALIGN_BOTTOM_LEFT

        /*0: Displays performance data on the screen, 1: Prints performance data using log.*/
        #define LV_USE_PERF_MONITOR_LOG_MODE 0
    #endif

    /*1: Show the used memory and the memory fragmentation
     * Requires `LV_USE_STDLIB_MALLOC = LV_STDLIB_BUILTIN`
     * Requires `LV_USE_SYSMON = 1`*/
    #define LV_USE_MEM_MONITOR 0
    #if LV_USE_MEM_MONITOR
        #define LV_USE_MEM_MONITOR_POS LV_ALIGN_BOTTOM_LEFT
    #endif

#endif /*LV_USE_SYSMON*/

/* ---------------------------------------------------------------------------
 * ACELERACAO GRAFICA
 *
 * O alvo e o STM32U5G9. O H743 saiu do projeto em 11/08/2026 e so continua aqui
 * porque o historico se apoia nele -- entao a configuracao e escrita a partir do
 * U5, e nao com o H7 como padrao e o U5 como excecao.
 *
 * O U5G9 tem DOIS aceleradores:
 *
 *   Chrom-ART (DMA2D)  preenchimento, copia e mistura de retangulos. Nao e uma
 *                      GPU: e um DMA com conversao de formato e mistura alfa.
 *                      DESLIGADO desde 26/08/2026 -- o NeoChrom o substitui, e
 *                      os dois nao convivem (ver o bloco abaixo).
 *
 *   NeoChrom VG        A GPU de verdade, dirigida por listas de comando.
 *                      LIGADA desde 26/08/2026. Aceita nove tipos de tarefa de
 *                      desenho contra os dois do DMA2D -- entre elas TEXTO,
 *                      BORDA e LINHA, que e o corpo desta interface.
 * ------------------------------------------------------------------------- */

#ifdef QT_SIM
    /* O simulador desenha por software e nao tem periferico nenhum. */
    #define LV_USE_DRAW_DMA2D 0
    #define LV_USE_DMA2D      0
#else
    /* DESLIGADO NO ALVO -- e ate 28/08/2026 este numero era 1, contradizendo o
     * comentario logo acima.
     *
     * O #undef que apaga o DMA2D quando o NeoChrom entra fica DENTRO do
     * `#if LV_USE_NEMA_GFX`, la embaixo. Entao com `make LV_NEMA=0` aquele
     * bloco nao roda e o DMA2D FICAVA LIGADO -- justamente nos binarios que a
     * pagina de gravacao chama de "sem GPU" e "software puro".
     *
     * Conferido no binario, nao no raciocinio: os ELF com LV_NEMA=0 tinham 10
     * simbolos `lv_draw_dma2d_*` e o ELF com NeoChrom tinha ZERO. Estava
     * invertido em relacao ao que os nomes dos arquivos prometiam.
     *
     * Por que isso importa: `lv_draw_dma2d` espera o fim da transferencia por
     * SONDAGEM SEM TETO -- `while(DMA2D->CR & DMA2D_CR_START)`, dentro do
     * `lv_refr` --, que e o MESMO modo de falha que motivou a existencia do
     * `LV_NEMA=0`. A bisseccao nao tinha degrau de software puro; agora tem.
     *
     * ⚠ O GUARDA E POR FAMILIA, e nao global: este lv_conf.h tambem serve o
     * projeto do H743, onde o Chrom-ART e o acelerador legitimo e nao ha
     * NeoChrom para substitui-lo. Desligar ali seria mudanca de comportamento
     * num alvo que nao esta em questao.
     *
     * Achado por revisao independente em 28/08/2026. */
    #if defined(STM32U5G9xx)
        #define LV_USE_DRAW_DMA2D 0
        #define LV_USE_DMA2D      0
    #else
        #define LV_USE_DRAW_DMA2D 1
        #define LV_USE_DMA2D      1
    #endif

    /* O header de HAL do driver de DMA2D do LVGL.
     *
     * O padrao dele, la no lv_conf_internal.h, e "stm32h7xx_hal.h" CRAVADO.
     * Sem esta linha, compilar para qualquer alvo que nao seja o H7 para com
     * "stm32h7xx_hal.h: No such file or directory" -- e a mensagem manda
     * procurar no lugar errado, porque o problema nao e o nosso codigo. */
    #if defined(STM32U5G9xx) || defined(STM32U5xx)
        #define LV_DRAW_DMA2D_HAL_INCLUDE "stm32u5xx_hal.h"
    #else
        #define LV_DRAW_DMA2D_HAL_INCLUDE "stm32h7xx_hal.h"
    #endif
#endif

/* ---------------------------------------------------------------------------
 * NeoChrom VG (GPU2D do U5G9), via NemaGFX -- LIGADO em 26/08/2026
 *
 * E a GPU de verdade do U5G9, e nao o mesmo que o Chrom-ART. Sao dois
 * perifericos independentes: bases distintas (AHB1 +0x0B000 e +0x0F000),
 * interrupcoes distintas (118 contra 132/133) e clocks distintos. O DMA2D voce
 * CONFIGURA -- 141 registradores -- e ele move um retangulo. O GPU2D nao tem
 * mapa de registradores na HAL (`typedef uint32_t GPU2D_TypeDef`) porque nao se
 * dirige por registrador: ele consome LISTAS DE COMANDO montadas pela NemaGFX.
 *
 * POR QUE VALE A PENA AQUI, contado no codigo e nao estimado: a unidade de
 * desenho do DMA2D aceita DOIS tipos de tarefa (preencher e imagem); a do
 * NeoChrom aceita nove, entre elas TEXTO, BORDA e LINHA. E esta interface tem
 * 139 rotulos, 100 bordas e 80 cantos arredondados -- ou seja, o grosso do
 * desenho era exatamente o que o Chrom-ART deixava para o Cortex-M33.
 *
 * As fontes sao 4 bpp, que cai direto no caminho acelerado (NEMA_A4): nao foi
 * preciso regerar fonte nenhuma. E nao ha sombra em lugar nenhum, entao nao ha
 * retorno silencioso ao software por causa disso.
 *
 * ONDE A BIBLIOTECA ESTAVA. Em 21/08 eu procurei no GitHub da ST, no
 * X-CUBE-DISPLAY 3.0.0 e no STM32CubeU5 1.9.0 e conclui que nao existia. Estava
 * DENTRO DO PROPRIO LVGL, em libs/nema_gfx -- a nossa copia e que tinha sido
 * trazida sem o diretorio libs/. Reposta da tag v9.5.0, a mesma versao daqui.
 *
 * AINDA NAO MEDIDO NO ALVO. Nada disto foi gravado. O ganho e estruturalmente
 * provavel e pode ser invisivel na pratica -- se o tempo de quadro ja estiver
 * folgado, acelerar nao muda nada que alguem perceba. Para comparar:
 *
 *     make LV_NEMA=0        e trocar o 1 abaixo por 0
 *
 * VETORIAL CONTINUA DESLIGADO, e e outra decisao. LV_USE_NEMA_VG cobra um pool
 * de RESX*RESY+10K -- 385 KB a 800x480 -- para estencil, e a RAM ja esta em
 * 69%. Ligar sem fixar LV_NEMA_GFX_MAX_RESY desperdica ~94 KB, porque o padrao
 * dele e 600 e nao 480.
 * ------------------------------------------------------------------------- */
#ifdef QT_SIM
    /* O simulador desenha por software num PC: nao ha GPU2D, e a biblioteca e
     * um .a de Cortex-M33. Ligar aqui quebraria o build do simulador. */
    #define LV_USE_NEMA_GFX 0
#elif defined(HM_BL_NO_NEMA)
    /* Escape para desligar o NeoChrom SEM editar este arquivo.
     *
     * Antes, desligar exigia mexer em DOIS lugares -- este define e o LV_NEMA do
     * Makefile --, e o proprio Makefile avisava "sao os dois lados". Aviso nao e
     * protecao: quem esquecesse um dos dois compilava a cola do NeoChrom sem a
     * biblioteca, ou linkava a biblioteca sem a cola.
     *
     * Agora um flag so faz as duas coisas:  make LV_NEMA=0
     *
     * Existe para isolar o NeoChrom numa gravacao: se a tela acender sem ele e
     * nao com ele, a causa esta cercada. Ele ja rodou em silicio (DOC-SW-13 §4). */
    #define LV_USE_NEMA_GFX 0
#else
    #define LV_USE_NEMA_GFX 1
#endif

#if LV_USE_NEMA_GFX
    /* _M33_NEMAPVG e a variante com vetorial, que e o que o U5G9 tem. A outra
     * (_M33_REVC) e para o silicio sem a unidade vetorial. */
    #define LV_USE_NEMA_LIB LV_NEMA_LIB_M33_NEMAPVG
    #define LV_USE_NEMA_HAL LV_NEMA_HAL_STM32

    /* LVGL 9.6 (11/11/2026): o lv_conf_internal passou a definir SEMPRE
     * LV_NEMA_GFX_MAX_RESX/Y (800 e 600), e a cola da ST dimensiona o pool da
     * GPU por "#if defined(...)": sem vetorial, o pool foi de 10 KB para 490 KB
     * e o link estourou a RAM. As duas so servem ao nema_vg_init, que so roda
     * com LV_USE_NEMA_VG; zeradas, o pool volta aos 10 KB do 9.5. Se o
     * vetorial for ligado um dia, elas tem de virar 800 e 480. */
    #define LV_NEMA_GFX_MAX_RESX 0
    #define LV_NEMA_GFX_MAX_RESY 0

    /* A cola da ST inclui a HAL por este define, e usa `extern
     * GPU2D_HandleTypeDef hgpu2d` -- quem declara e inicializa esse handle e o
     * nosso U5/Core/Src/board_shim.c, ja escrito e guardado por este mesmo #if. */
    #define LV_NEMA_STM32_HAL_INCLUDE "stm32u5xx_hal.h"

    /* Com a GPU no comando, o DMA2D sai: dois donos para o mesmo pixel e a
     * receita de artefato intermitente. */
    #undef  LV_USE_DRAW_DMA2D
    #define LV_USE_DRAW_DMA2D 0
#endif


/*1: Enable the runtime performance profiler*/
#define LV_USE_PROFILER 0
#if LV_USE_PROFILER
    /*1: Enable the built-in profiler*/
    #define LV_USE_PROFILER_BUILTIN 1
    #if LV_USE_PROFILER_BUILTIN
        /*Default profiler trace buffer size*/
        #define LV_PROFILER_BUILTIN_BUF_SIZE (16 * 1024)     /*[bytes]*/
    #endif

    /*Header to include for the profiler*/
    #define LV_PROFILER_INCLUDE "lvgl/src/misc/lv_profiler_builtin.h"

    /*Profiler start point function*/
    #define LV_PROFILER_BEGIN    LV_PROFILER_BUILTIN_BEGIN

    /*Profiler end point function*/
    #define LV_PROFILER_END      LV_PROFILER_BUILTIN_END

    /*Profiler start point function with custom tag*/
    #define LV_PROFILER_BEGIN_TAG LV_PROFILER_BUILTIN_BEGIN_TAG

    /*Profiler end point function with custom tag*/
    #define LV_PROFILER_END_TAG   LV_PROFILER_BUILTIN_END_TAG
#endif

/*1: Enable Monkey test*/
#define LV_USE_MONKEY 0

/*1: Enable grid navigation*/
#define LV_USE_GRIDNAV 0

/*1: Enable lv_obj fragment*/
#define LV_USE_FRAGMENT 0

/*1: Support using images as font in label or span widgets */
#define LV_USE_IMGFONT 0

/*1: Enable an observer pattern implementation*/
#define LV_USE_OBSERVER 1

/*1: Enable Pinyin input method*/
/*Requires: lv_keyboard*/
#define LV_USE_IME_PINYIN 0
#if LV_USE_IME_PINYIN
    /*1: Use default thesaurus*/
    /*If you do not use the default thesaurus, be sure to use `lv_ime_pinyin` after setting the thesauruss*/
    #define LV_IME_PINYIN_USE_DEFAULT_DICT 1
    /*Set the maximum number of candidate panels that can be displayed*/
    /*This needs to be adjusted according to the size of the screen*/
    #define LV_IME_PINYIN_CAND_TEXT_NUM 6

    /*Use 9 key input(k9)*/
    #define LV_IME_PINYIN_USE_K9_MODE      1
    #if LV_IME_PINYIN_USE_K9_MODE == 1
        #define LV_IME_PINYIN_K9_CAND_TEXT_NUM 3
    #endif /*LV_IME_PINYIN_USE_K9_MODE*/
#endif

/*1: Enable file explorer*/
/*Requires: lv_table*/
#define LV_USE_FILE_EXPLORER                     0
#if LV_USE_FILE_EXPLORER
    /*Maximum length of path*/
    #define LV_FILE_EXPLORER_PATH_MAX_LEN        (128)
    /*Quick access bar, 1:use, 0:not use*/
    /*Requires: lv_list*/
    #define LV_FILE_EXPLORER_QUICK_ACCESS        1
#endif

/*==================
 * DEVICES
 *==================*/

/*Use SDL to open window on PC and handle mouse and keyboard*/
#define LV_USE_SDL              0
#if LV_USE_SDL
    #define LV_SDL_INCLUDE_PATH     <SDL2/SDL.h>
    #define LV_SDL_RENDER_MODE      LV_DISPLAY_RENDER_MODE_DIRECT   /*LV_DISPLAY_RENDER_MODE_DIRECT is recommended for best performance*/
    #define LV_SDL_BUF_COUNT        1    /*1 or 2*/
    #define LV_SDL_FULLSCREEN       0    /*1: Make the window full screen by default*/
    #define LV_SDL_DIRECT_EXIT      1    /*1: Exit the application when all SDL windows are closed*/
    #define LV_SDL_MOUSEWHEEL_MODE  LV_SDL_MOUSEWHEEL_MODE_ENCODER  /*LV_SDL_MOUSEWHEEL_MODE_ENCODER/CROWN*/
#endif

/*Use X11 to open window on Linux desktop and handle mouse and keyboard*/
#define LV_USE_X11              0
#if LV_USE_X11
    #define LV_X11_DIRECT_EXIT         1  /*Exit the application when all X11 windows have been closed*/
    #define LV_X11_DOUBLE_BUFFER       1  /*Use double buffers for endering*/
    /*select only 1 of the following render modes (LV_X11_RENDER_MODE_PARTIAL preferred!)*/
    #define LV_X11_RENDER_MODE_PARTIAL 1  /*Partial render mode (preferred)*/
    #define LV_X11_RENDER_MODE_DIRECT  0  /*direct render mode*/
    #define LV_X11_RENDER_MODE_FULL    0  /*Full render mode*/
#endif

/*Driver for /dev/fb*/
#define LV_USE_LINUX_FBDEV      0
#if LV_USE_LINUX_FBDEV
    #define LV_LINUX_FBDEV_BSD           0
    #define LV_LINUX_FBDEV_RENDER_MODE   LV_DISPLAY_RENDER_MODE_PARTIAL
    #define LV_LINUX_FBDEV_BUFFER_COUNT  0
    #define LV_LINUX_FBDEV_BUFFER_SIZE   60
#endif

/*Use Nuttx to open window and handle touchscreen*/
#define LV_USE_NUTTX    0

#if LV_USE_NUTTX
    #define LV_USE_NUTTX_LIBUV    0

    /*Use Nuttx custom init API to open window and handle touchscreen*/
    #define LV_USE_NUTTX_CUSTOM_INIT    0

    /*Driver for /dev/lcd*/
    #define LV_USE_NUTTX_LCD      0
    #if LV_USE_NUTTX_LCD
        #define LV_NUTTX_LCD_BUFFER_COUNT    0
        #define LV_NUTTX_LCD_BUFFER_SIZE     60
    #endif

    /*Driver for /dev/input*/
    #define LV_USE_NUTTX_TOUCHSCREEN    0

#endif

/*Driver for /dev/dri/card*/
#define LV_USE_LINUX_DRM        0

/* LTDC da ST -- E O NOSSO. Ligado em 04/09/2026.
 *
 * Este driver ja estava na arvore desde sempre, em
 * src/drivers/display/st_ltdc/lv_st_ltdc.c, compilando VAZIO: a opcao abaixo
 * nao existia neste arquivo, e o lv_conf_internal.h a assume 0. Enquanto isso o
 * Core/Src/main.c carregava um flush_cb escrito a mao que fazia exatamente o
 * mesmo Reload(NONE) -> SetLayerAddress -> Reload(VBLANK).
 *
 * O driver oficial faz uma coisa a mais: espera o EVENTO de reload do LTDC
 * antes de liberar o quadro seguinte, em vez de presumir que a troca ocorreu.
 * Por isso ele exige USE_HAL_LTDC_REGISTER_CALLBACKS=1 no stm32u5xx_hal_conf.h
 * -- sem isso nem compila --, e exige um global chamado `hltdc`.
 *
 * ⚠ AINDA NAO ESTA EM USO. Ligar esta opcao apenas COMPILA o driver; quem
 * entrega o quadro hoje continua sendo o flush_cb do Core/Src/main.c, pelo BSP.
 * O `hltdc` nao existe no projeto (o BSP chama o dele de `hlcd_ltdc`), e por
 * isso ninguem chama lvgl_port_init() ainda -- sem chamador, o --gc-sections
 * descarta o driver inteiro e o binario nao muda. Conferido com `nm`: zero
 * simbolos de st_ltdc no ELF.
 *
 * A troca depende de quatro coisas que o projeto nao tem, e de bancada com SWD
 * para valida-las. Ver o cabecalho de Core/Src/lvgl_port.c.
 *
 * SO NO FIRMWARE, e o #ifdef nao e zelo: o lv_st_ltdc.c faz `#include "main.h"`
 * DENTRO da propria guarda, e o simulador tem um Simulador/main.h no
 * INCLUDEPATH. Ligado dos dois lados, o Qt compilaria o driver do LTDC contra o
 * main.h errado e quebraria -- o simulador nao tem LTDC, nem HAL, nem placa.
 * O .pro define QT_SIM; o CubeIDE nao. Mesmo criterio das linhas 336, 932 e
 * 1017 deste arquivo. */
#define LV_USE_ST_LTDC          0
#if LV_USE_ST_LTDC
    /* Copia entre os dois buffers pelo DMA2D, em vez de pela CPU.
     *
     * FICA EM 0, e nao e esquecimento. O lv_st_ltdc.c tem um #error proibindo
     * combinar isto com LV_USE_DRAW_DMA2D -- que ja esta em 0 aqui --, entao
     * ligar seria legal. Mas sao coisas diferentes: LV_USE_DRAW_DMA2D poe o
     * DMA2D como unidade de DESENHO do LVGL, e isto aqui o usa so para a copia
     * do flush. Ligar exige um global `hdma2d` inicializado, que nao temos, e o
     * ganho e num caminho que o NeoChrom ja domina. Se um dia for ligado, tem
     * de vir com medicao de quadro antes e depois -- nao por parecer melhor. */
    #define LV_ST_LTDC_USE_DMA2D_FLUSH 0
#endif

/*Interface for TFT_eSPI*/
#define LV_USE_TFT_ESPI         0

/*Driver for evdev input devices*/
#define LV_USE_EVDEV    0

/*Driver for libinput input devices*/
#define LV_USE_LIBINPUT    0

#if LV_USE_LIBINPUT
    #define LV_LIBINPUT_BSD    0

    /*Full keyboard support*/
    #define LV_LIBINPUT_XKB             0
    #if LV_LIBINPUT_XKB
        /*"setxkbmap -query" can help find the right values for your keyboard*/
        #define LV_LIBINPUT_XKB_KEY_MAP { .rules = NULL, .model = "pc101", .layout = "us", .variant = NULL, .options = NULL }
    #endif
#endif

/*Drivers for LCD devices connected via SPI/parallel port*/
#define LV_USE_ST7735		0
#define LV_USE_ST7789		0
#define LV_USE_ST7796		0
#define LV_USE_ILI9341		0

#define LV_USE_GENERIC_MIPI (LV_USE_ST7735 | LV_USE_ST7789 | LV_USE_ST7796 | LV_USE_ILI9341)

/* LVGL Windows backend */
#define LV_USE_WINDOWS    0

/*==================
* EXAMPLES
*==================*/

/*Enable the examples to be built with the library*/
#define LV_BUILD_EXAMPLES 1

/*===================
 * DEMO USAGE
 ====================*/

/*Show some widget. It might be required to increase `LV_MEM_SIZE` */
#define LV_USE_DEMO_WIDGETS 0

/*Demonstrate the usage of encoder and keyboard*/
#define LV_USE_DEMO_KEYPAD_AND_ENCODER 0

/*Benchmark your system*/
#define LV_USE_DEMO_BENCHMARK 0

/*Render test for each primitives. Requires at least 480x272 display*/
#define LV_USE_DEMO_RENDER 0

/*Stress test for LVGL*/
#define LV_USE_DEMO_STRESS 0

/*Music player demo*/
#define LV_USE_DEMO_MUSIC 0
#if LV_USE_DEMO_MUSIC
    #define LV_DEMO_MUSIC_SQUARE    0
    #define LV_DEMO_MUSIC_LANDSCAPE 0
    #define LV_DEMO_MUSIC_ROUND     0
    #define LV_DEMO_MUSIC_LARGE     0
    #define LV_DEMO_MUSIC_AUTO_PLAY 0
#endif

/*Flex layout demo*/
#define LV_USE_DEMO_FLEX_LAYOUT     0

/*Smart-phone like multi-language demo*/
#define LV_USE_DEMO_MULTILANG       0

/*Widget transformation demo*/
#define LV_USE_DEMO_TRANSFORM       0

/*Demonstrate scroll settings*/
#define LV_USE_DEMO_SCROLL          0

/*Vector graphic demo*/
#define LV_USE_DEMO_VECTOR_GRAPHIC  0
/*--END OF LV_CONF_H--*/

#endif /*LV_CONF_H*/

#endif /*End of "Content enable"*/
