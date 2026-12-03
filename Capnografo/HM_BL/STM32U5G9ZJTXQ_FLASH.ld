/*
 * Linker script para o STM32U5G9ZJT6Q no STM32U5G9J-DK2.
 *
 * MAPA DE MEMORIA -- conferido no stm32u5g9xx.h do CMSIS, nao suposto:
 *
 *   FLASH   0x08000000   4 MB
 *   SRAM1   0x20000000   768 KB
 *   SRAM2   0x200C0000    64 KB
 *   SRAM3   0x200D0000   832 KB
 *   SRAM5   0x201A0000   832 KB
 *   SRAM6   0x20270000   512 KB
 *
 * As cinco sao CONTIGUAS: 0x20000000 ate 0x202F0000, 3008 KB num bloco so.
 * Por isso aqui ha uma regiao RAM unica em vez de cinco -- e por isso os dois
 * framebuffers de 768 KB cabem na memoria interna, sem SDRAM externa, que era
 * o que o projeto do H743 precisava.
 *
 * SRAM4 (16 KB, 0x28000000) fica de fora: e a memoria do dominio SmartRun
 * (SRD), a do LPBAM -- no stm32u5g9xx.h o clock dela esta no RCC_AHB3ENR e o
 * modo autonomo no RCC_SRDAMR. Nao e a SRAM de backup, que e outra
 * (BKPSRAM_BASE_NS). E outro dominio e nao deve entrar no bloco continuo por
 * engano.
 */

ENTRY(Reset_Handler)

_estack    = ORIGIN(RAM) + LENGTH(RAM);

_Min_Heap_Size  = 0x400;    /* a aplicacao nao usa heap da libc; ver PORTE_U5.md */
/* 16 KB desde 02/12/2026 (o Thiago autorizou). So muda a conferencia na
 * ligacao: a pilha e o que sobra acima do .bss ate o _estack, e nao cresce com
 * isto. Os 8 KB cobriam o pico medido no kit em 26/11 (5.480 B, com 2,7 KB de
 * folga), mas nao a estimativa estatica do pior caminho (8,9 KB). Com 16 KB a
 * ligacao falha se o .bss crescer a ponto de deixar menos que isso. */
_Min_Stack_Size = 0x4000;

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 4096K
  /* 3.008K = SRAM1 768 + SRAM2 64 + SRAM3 832 + SRAM5 832 + SRAM6 512.
   *
   * CONFERIDO EM DUAS FONTES INDEPENDENTES, em 26/08/2026:
   *   - datasheet DS14102 §3.5.2, que da os cinco tamanhos;
   *   - o linker script do projeto oficial da LVGL para este mesmo kit, que
   *     divide em duas regioes mas termina no MESMO 0x202F0000.
   * A SRAM4 (16K) fica de fora de proposito: e a memoria do LPBAM, separada.
   *
   * ⚠ ISTO DEPENDE DE A ECC DA SRAM3 ESTAR DESLIGADA. Com ela ligada a SRAM3
   * cai de 832 para 768K -- o datasheet da "3026-Kbyte RAM" com ECC off contra
   * "2962-Kbyte" com ECC on --, e o mapa ganha um buraco no meio. O .bss passa
   * da SRAM3, entao parte dos dados cairia em regiao inacessivel. Conferir com:
   *     STM32_Programmer_CLI -c port=SWD -ob displ
   */
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 3008K
}

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)

    KEEP (*(.init))
    KEEP (*(.fini))

    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  .ARM.extab : {
    . = ALIGN(4);
    *(.ARM.extab* .gnu.linkonce.armextab.*)
    . = ALIGN(4);
  } >FLASH

  .ARM : {
    . = ALIGN(4);
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
    . = ALIGN(4);
  } >FLASH

  .preinit_array :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
    . = ALIGN(4);
  } >FLASH

  .init_array :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
    . = ALIGN(4);
  } >FLASH

  .fini_array :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
    . = ALIGN(4);
  } >FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH

  . = ALIGN(4);
  .bss :
  {
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)

    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  /* Sobrou RAM para pilha e heap? Se nao, o link PARA aqui em vez de produzir
   * um binario que estoura em execucao -- que e o modo de falha caro. */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
