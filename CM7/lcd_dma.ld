/* DMA1 不能访问 CM7 默认的 DTCM，单独把刷屏缓冲放到 AXI SRAM。 */
MEMORY
{
  AXI_SRAM (rw) : ORIGIN = 0x24000000, LENGTH = 512K
}

SECTIONS
{
  .lcd_dma (NOLOAD) : ALIGN(32)
  {
    *(.lcd_dma)
  } >AXI_SRAM
}
