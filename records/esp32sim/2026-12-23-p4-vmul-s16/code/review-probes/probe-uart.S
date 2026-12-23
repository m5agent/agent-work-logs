.option norelax
.section .text
.balign 16
.word 0xabcd5432
.zero 252
.global _start
_start:
    csrci mstatus, 8
    li a0, 1
    csrw 0x7f2, a0
    .macro mul count,sat,rm,cfg
    li a0, \count
    esp.movx.w.sar a0
    li a0, \cfg
    esp.movx.w.cfg a0
    la a0, x
    esp.vld.128.ip q4,a0,16
    esp.vld.128.ip q2,a0,16
    esp.vmul.s16 q4,q4,q2,\sat,\rm
    la a0, output
    esp.vst.128.ip q4,a0,0
    lw a1, 0(a0)
    lw a2, 4(a0)
    lw a3, 8(a0)
    lw a4, 12(a0)
    esp.movx.r.cfg a5
    la a0, .Lfmt\@
    jal uart_print
    j .Lnext\@
.Lfmt\@:
    .asciz "vmul count=\count \sat \rm cfg=\cfg lanes=%08x,%08x,%08x,%08x flags=%08x\n"
    .balign 4
.Lnext\@:
    .endm
    .macro add sat
    li a0, 0
    esp.movx.w.sar a0
    li a0, 0x100
    esp.movx.w.cfg a0
    la a0, x
    esp.vld.128.ip q4,a0,16
    esp.vld.128.ip q2,a0,16
    esp.vadd.s16 q4,q4,q2,\sat
    la a0, output
    esp.vst.128.ip q4,a0,0
    lw a1, 0(a0)
    lw a2, 4(a0)
    lw a3, 8(a0)
    lw a4, 12(a0)
    esp.movx.r.cfg a5
    la a0, .Lfmt\@
    jal uart_print
    j .Lnext\@
.Lfmt\@:
    .asciz "vadd \sat cfg=0x100 lanes=%08x,%08x,%08x,%08x flags=%08x\n"
    .balign 4
.Lnext\@:
    .endm
    mul 2,sat,dyn,0x00
    mul 2,sat,dyn,0x10
    mul 2,sat,dyn,0x20
    mul 2,sat,dyn,0x30
    mul 2,sat,dyn,0x40
    mul 2,sat,dyn,0x50
    mul 2,sat,dyn,0x60
    mul 2,sat,dyn,0x70
    mul 2,sat,dyn,0x80
    mul 2,sat,dyn,0x90
    mul 2,sat,dyn,0xa0
    mul 2,sat,dyn,0xb0
    mul 2,sat,dyn,0xc0
    mul 2,sat,dyn,0xd0
    mul 2,sat,dyn,0xe0
    mul 2,sat,dyn,0xf0
    mul 0,sat,dyn,0x70
    mul 33,sat,dyn,0x20
    add sat
    add trunc
    la a0, done
    li t0, 0x4fc00024
    jalr t0
1:  j 1b

uart_print:
    li t3,0x500ca000
    .macro print_reg reg
    mv t0,\reg
    li t1,8
1:
    srli t2,t0,28
    addi t2,t2,48
    li t4,58
    blt t2,t4,2f
    addi t2,t2,39
2:
    sw t2,0(t3)
    addi t1,t1,-1
    slli t0,t0,4
    bnez t1,1b
    li t4,32
    sw t4,0(t3)
    .endm
    li t4,64
    sw t4,0(t3)
    print_reg a1
    print_reg a2
    print_reg a3
    print_reg a4
    print_reg a5
    print_reg a6
    li t4,10
    sw t4,0(t3)
    ret

.balign 16
x: .half -32768,-32768,-10,-7,7,10,-5,5
y: .half -32768,32767,1,1,1,1,1,1
output: .space 16
done: .asciz "PIE_PROBE_DONE\n"
