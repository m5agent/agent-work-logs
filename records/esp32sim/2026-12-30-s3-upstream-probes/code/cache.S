/* ESP-IDF v5.5.5 components/esp_system/port/cpu_start.c (CONFIG_ESP32S3_DATA_CACHE_16KB),
   esp_rom/esp32s3/ld/esp32s3.rom.ld (Cache_Occupy_Addr), soc/esp32s3/include/soc/soc.h
   (SOC_DROM_LOW), soc/esp32s3/register/soc/{reg_base,uart_reg}.h (UART0 FIFO). */
    .text
    .global _start
    .literal_position
_start:
    movi a3, 0x60000000
    movi a5, 'C'
    s32i a5, a3, 0
    movi a10, 0x3c000000
    movi a11, 0x4000
    movi a8, 0x400018d8
    callx8 a8
    bnez a10, fail
    movi a5, 'H'
    s32i a5, a3, 0
    movi a4, 0x3c000000
    movi a6, 0x12345678
    s32i a6, a4, 36
    l32i a7, a4, 36
    bne a6, a7, fail
    movi a5, 'O'
    s32i a5, a3, 0
    movi a5, 'K'
    s32i a5, a3, 0
done:
    j done
fail:
    movi a5, 'F'
    s32i a5, a3, 0
    j done
    .section .flash.rodata,"a",@progbits
    .long 0x67452301
    .section .flash.text,"ax",@progbits
    .long 0
