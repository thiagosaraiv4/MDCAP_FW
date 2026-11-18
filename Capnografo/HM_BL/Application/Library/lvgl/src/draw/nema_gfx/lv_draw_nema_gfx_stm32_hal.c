/**
 * @file lv_draw_nema_gfx_stm32_hal.c
 *
 * Global functions that implement some HAL functionality
 * which Nema will call directly.
 */

/*********************
 *      INCLUDES
 *********************/

#include "../../lv_conf_internal.h"
#if LV_USE_NEMA_GFX

#if LV_USE_NEMA_HAL == LV_NEMA_HAL_STM32

#include "lv_draw_nema_gfx_utils.h"

#include "../../misc/lv_types.h"
#include "../../misc/lv_assert.h"
#include "../../stdlib/lv_string.h"
#include "../../osal/lv_os_private.h"

#include <assert.h>
#include <string.h>

#include LV_NEMA_STM32_HAL_INCLUDE
#include "perf_measure.h"   /* HM_BL: a espera da GPU, para a bancada 2 */

/* HM_BL (16/11/2026): teto da espera da GPU. A maior espera medida no kit foi
 * de 1,9 ms; 2 s nao estoura em uso normal. Ver board_shim.c. */
#define HMBL_GPU_TETO_MS 2000u
void HmblGpuNaoRespondeu(void);

extern GPU2D_HandleTypeDef hgpu2d;

/*********************
 *      DEFINES
 *********************/

#define RING_SIZE                      1024 /* Ring Buffer Size in byte */

/* NemaGFX byte pool size in bytes.
 * One byte per peixel for masking/stencling plus 10240 for additional allocations.
 */
#if defined(LV_NEMA_GFX_MAX_RESX) && defined(LV_NEMA_GFX_MAX_RESY)
    #define NEMAGFX_MEM_POOL_SIZE          ((LV_NEMA_GFX_MAX_RESX * LV_NEMA_GFX_MAX_RESY) + 10240)
#else
    /* LV_USE_NEMA_VG is 0 so masking/stencling memory is not needed. */
    #define NEMAGFX_MEM_POOL_SIZE          10240
#endif

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

#if (USE_HAL_GPU2D_REGISTER_CALLBACKS == 1)
    static void GPU2D_CommandListCpltCallback(GPU2D_HandleTypeDef * hgpu2d, uint32_t CmdListID);
#endif

/**********************
 *  STATIC VARIABLES
 **********************/

static uint8_t nemagfx_pool_mem[NEMAGFX_MEM_POOL_SIZE] LV_NEMA_STM32_HAL_ATTRIBUTE_POOL_MEM; /* NemaGFX memory pool */

static nema_ringbuffer_t ring_buffer_str;
static volatile int last_cl_id = -1;

/* HM_BL, 18/11/2026 (R16-05): VOLTA DO CONTADOR DE ENVIOS.
 * O numero do envio vai de 1 a 0xFFFFFF e volta a 0 (nema_rb_submit_cmdlist2);
 * a lista 0 nao pede interrupcao (nema_rb_submit_cl_id: numero <= 0 retorna).
 * Com o teste antigo, while(last_cl_id < cl_id), as esperas das listas 0 e 1
 * depois da volta retornavam sem esperar: a CPU seguia com a GPU ainda lendo ou
 * escrevendo (~45 min de animacao a 6160 envios/s; com o envio por lista,
 * ~3,1 mil/s, perto de 1,5 h). Provado no kit em
 * 18/11/2026 forcando o contador a 0x00FFFFF0: g_clVoltas 1, tela identica. */
#define HMBL_CL_ID_MASCARA  0x00FFFFFFu
#define HMBL_CL_ID_MARCA    0x00800000    /* numero da marca da lista 0 */
/* Funcao da biblioteca (libnemagfx), sem prototipo em header publico: poe na
 * fila da GPU "grava o numero no registro 0x148 e pede interrupcao". E a que
 * nema_cl_submit chama depois de cada envio. */
void nema_rb_submit_cl_id(int cl_id);
uint32_t g_clVoltas;    /* esperas da lista 0 feitas pela marca (SWD) */

/* A lista cl_id ainda nao acabou? Comparacao circular em 24 bits: a distancia
 * entre o pedido e o ultimo acabado e sempre pequena (cada envio espera o
 * anterior), entao metade do circulo separa "falta" de "ja passou". */
static bool hmblClFalta(int cl_id)
{
    const uint32_t d = ((uint32_t)cl_id - (uint32_t)last_cl_id) & HMBL_CL_ID_MASCARA;
    return (d != 0u) && (d < 0x00800000u);
}
static lv_thread_sync_t sync;

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

#if (USE_HAL_GPU2D_REGISTER_CALLBACKS == 1)
    static void GPU2D_CommandListCpltCallback(GPU2D_HandleTypeDef * hgpu2d, uint32_t CmdListID)
#else
    void HAL_GPU2D_CommandListCpltCallback(GPU2D_HandleTypeDef * hgpu2d, uint32_t CmdListID)
#endif
{
    LV_UNUSED(hgpu2d);

    last_cl_id = CmdListID;
    lv_thread_sync_signal_isr(&sync);
}

int32_t nema_sys_init(void)
{
    int error_code = 0;

    lv_thread_sync_init(&sync);

    /* Setup GPU2D Callback */
#if (USE_HAL_GPU2D_REGISTER_CALLBACKS == 1)
    /* Register Command List Complete Callback */
    HAL_GPU2D_RegisterCommandListCpltCallback(&hgpu2d, GPU2D_CommandListCpltCallback);
#endif

    /* Initialise Mem Space */
    error_code = tsi_malloc_init_pool_aligned(0, (void *)nemagfx_pool_mem, (uintptr_t)nemagfx_pool_mem,
                                              NEMAGFX_MEM_POOL_SIZE, 1, 8);
    LV_ASSERT(error_code == 0);

    /* Allocate ring_buffer memory */
    ring_buffer_str.bo = nema_buffer_create(RING_SIZE);
    LV_ASSERT(ring_buffer_str.bo.base_virt);

    /* Initialize Ring Buffer */
    error_code = nema_rb_init(&ring_buffer_str, 1);
    if(error_code < 0) {
        return error_code;
    }

    /* Reset last_cl_id counter */
    last_cl_id = 0;

    return error_code;
}

uint32_t nema_reg_read(uint32_t reg)
{
    return HAL_GPU2D_ReadRegister(&hgpu2d, reg);
}

void nema_reg_write(uint32_t reg, uint32_t value)
{
    HAL_GPU2D_WriteRegister(&hgpu2d, reg, value);
}




int nema_wait_irq(void)
{
    lv_thread_sync_wait(&sync);
    return 0;
}


int nema_wait_irq_cl(int cl_id)
{
    /* HM_BL, bancada 2 (11/11/2026): quanto a CPU fica aqui. Sem sistema
     * operacional (LV_USE_OS LV_OS_NONE) o nema_wait_irq() nao dorme, e este
     * laco e a CPU girando ate a GPU acabar a lista. So mede; nao muda a
     * espera. Ver perf_measure.h (gpu_waits, gpu_wait_us_sum). */
    const uint32_t hmblInicio = perf_start();

    /* HM_BL (16/11/2026): com teto. Pelo HAL_GetTick, e nao pelo DWT: o tique
     * nao depende de o contador de ciclos estar ligado, e isto roda sempre em
     * modo thread, com o SysTick vivo. Estourando, nao volta. */
    const uint32_t hmblTique = HAL_GetTick();

    if(cl_id == 0) {
        /* HM_BL (R16-05): a lista 0 nao avisa quando acaba. A marca entra na
         * fila DEPOIS dela; a GPU executa em ordem, entao a interrupcao da
         * marca diz que a lista 0 acabou. Nenhuma outra lista esta na fila
         * (cada envio espera o anterior, e quem espera e esta funcao), entao
         * zerar last_cl_id aqui nao corre com a interrupcao. */
        g_clVoltas++;
        nema_rb_submit_cl_id(HMBL_CL_ID_MARCA);
        while(last_cl_id != HMBL_CL_ID_MARCA) {
            (void)nema_wait_irq();
            if((HAL_GetTick() - hmblTique) > HMBL_GPU_TETO_MS) HmblGpuNaoRespondeu();
        }
        last_cl_id = 0;
    }
    else {
        while(hmblClFalta(cl_id)) {
            (void)nema_wait_irq();
            if((HAL_GetTick() - hmblTique) > HMBL_GPU_TETO_MS) HmblGpuNaoRespondeu();
        }
    }

    perfGpuWait(DWT->CYCCNT - hmblInicio);
    return 0;
}

int nema_wait_irq_brk(int brk_id)
{
    while(nema_reg_read(GPU2D_BREAKPOINT) == 0U) {
        (void)nema_wait_irq();
    }

    return 0;
}

void nema_host_free(void * ptr)
{
    tsi_free(ptr);
}

void * nema_host_malloc(unsigned size)
{
    return tsi_malloc(size);
}

nema_buffer_t nema_buffer_create(int size)
{
    nema_buffer_t bo;
    lv_memset(&bo, 0, sizeof(bo));
    bo.base_virt = tsi_malloc(size);
    bo.base_phys = (uint32_t)bo.base_virt;
    bo.size      = size;
    LV_ASSERT_MSG(bo.base_virt != 0, "Unable to allocate memory in nema_buffer_create");

    return bo;
}

nema_buffer_t nema_buffer_create_pool(int pool, int size)
{
    LV_UNUSED(pool);

    return nema_buffer_create(size);
}

void * nema_buffer_map(nema_buffer_t * bo)
{
    return bo->base_virt;
}

void nema_buffer_unmap(nema_buffer_t * bo)
{
    LV_UNUSED(bo);
}

void nema_buffer_destroy(nema_buffer_t * bo)
{
    if(bo->fd == -1) {
        return; /* Buffer weren't allocated! */
    }

    tsi_free(bo->base_virt);

    bo->base_virt = (void *)0;
    bo->base_phys = 0;
    bo->size      = 0;
    bo->fd        = -1; /* Buffer not allocated */
}

uintptr_t nema_buffer_phys(nema_buffer_t * bo)
{
    return bo->base_phys;
}

void nema_buffer_flush(nema_buffer_t * bo)
{
    LV_UNUSED(bo);
}

int nema_mutex_lock(int mutex_id)
{
    int retval = 0;

    LV_UNUSED(mutex_id);

    return retval;
}

int nema_mutex_unlock(int mutex_id)
{
    int retval = 0;

    LV_UNUSED(mutex_id);

    return retval;
}

void platform_disable_cache(void)
{

}

void platform_invalidate_cache(void)
{

}

/**********************
 *   STATIC FUNCTIONS
 **********************/

#endif /* LV_USE_NEMA_HAL == LV_NEMA_HAL_STM32 */

#endif /* LV_USE_NEMA_GFX */
