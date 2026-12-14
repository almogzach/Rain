/*
Rain for Clouds — linker script for slot B of the dual boot (STM32F405RG):
the firmware at 0x08040000 (sector 6), after Overcast in slot A. Sector 2
(boot stub + setup block) belongs to the slot A image: here the setup block
is only an address (NOLOAD) that Rain reads, and the stub is discarded.
Derived from Overcast's poly4_flash.ld (MIT).
*/

ENTRY(Reset_Handler)

_estack = 0x20020000;

_Min_Heap_Size = 0;
_Min_Stack_Size = 0x1000;  /* 4 KB reserved for the stack */


MEMORY
{
  RAM (xrw)        : ORIGIN = 0x20000000, LENGTH = 128K
  CCMRAM (xrw)     : ORIGIN = 0x10000000, LENGTH = 64K
  SECTOR2 (r)      : ORIGIN = 0x08008000, LENGTH = 16K
  FLASH (rx)       : ORIGIN = 0x08040000, LENGTH = 384K  /* sectors 6-8 */
}

SECTIONS
{
  /* Sector 2: the shared setup block, read in place (written by the slot A
     image or the configurator). */
  .poly4_config 0x08008200 (NOLOAD) :
  {
    KEEP(*(.poly4_config))
  } >SECTOR2

  /DISCARD/ :
  {
    *(.boot_stub)
  }

  /* Sector 6 (0x08040000) onwards: the firmware, vector table first. */
  .isr_vector 0x08040000 :
  {
    KEEP(*(.isr_vector))            /* Startup code */
    . = ALIGN(16);
  } >FLASH

  .flashtext :
  {
    . = ALIGN(16);
    *(.flashtext)            /* Startup code */
    . = ALIGN(16);
  } >FLASH

  .text :
  {
    . = ALIGN(16);
    *(.text)                   /* remaining code */
    *(.text.*)                 /* remaining code */
    *(.rodata)                 /* read-only data (constants) */
    *(.rodata*)
    *(.glue_7)
    *(.glue_7t)
    KEEP (*(.init))
    KEEP (*(.fini))
    . = ALIGN(16);
     _etext = .;
     
  } >FLASH
  
  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM.exidx :
  {
    __exidx_start = .;
    *(.ARM.exidx* .gnu.linkonce.armexidx.*)
    __exidx_end = .;
  } >FLASH

  _sidata = LOADADDR(.data);
  .data :
  {
    . = ALIGN(16);
    _sdata = . ;
    *(.ramtext*)
    . = ALIGN(16);
    *(.data*)
    *(.data.*)
    . = ALIGN(16);
     _edata = . ;
  } >RAM AT> FLASH

  .bss :
  {
    . = ALIGN(16);
    _sbss = .;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(16);
   _ebss = . ;
  } >RAM
  
  PROVIDE ( end = _ebss );
  PROVIDE ( _end = _ebss );
  
  ._user_heap_stack :
  {
    . = ALIGN(16);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(16);
  } >RAM
  
  /* CCM section, vars must be located here explicitly */
  /* Example: int foo __attribute__ ((section (".ccmdata"))); */
  .ccmdata (NOLOAD) :
  {
    . = ALIGN(16);
    *(.ccmdata)
    . = ALIGN(16);
  } >CCMRAM
 
  DISCARD :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }
}
