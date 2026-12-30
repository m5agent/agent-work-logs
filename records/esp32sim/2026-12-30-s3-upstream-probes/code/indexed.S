/* ESP32-S3 bare application. ESP-IDF v5.5.5, components/
   xtensa/esp32s3/include/xtensa/config/tie.h (XCHAL_CP_ID_COP_AI),
   soc/esp32s3/register/soc/{reg_base,uart_reg}.h (DR_REG_UART_BASE, UART_FIFO_REG).
   ESP32-S3 TRM v1.8 sections 1.8.37 and 1.8.38. */
    .text
    .global _start
    .literal_position
_start:
    movi a2, 8
    wsr a2, cpenable
    rsync
    movi a3, 0x60000000
    movi a4, 0x3fca0000
    movi a5, 0
    s32i a5, a4, 0
    s32i a5, a4, 4
    s32i a5, a4, 8
    movi a5, 1
    s32i a5, a4, 12
    ee.vld.128.ip q0, a4, 0
    movi a6, 0x12345678
    s32i a6, a4, 4
    movi a5, 0
    s32i a5, a4, 20
    movi a5, 'L'
    s32i a5, a3, 0
    ee.ldxq.32 q2, q0, a4, 0, 6
    addi a4, a4, 16
    movi a5, 'S'
    s32i a5, a3, 0
    ee.stxq.32 q2, q0, a4, 0, 6
    l32i a7, a4, 4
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
