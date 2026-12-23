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
    li t0, 0x4fc00024
    jalr t0
    j .Lnext\@
.Lfmt\@:
    .asciz "vmul count=\count \sat \rm cfg=\cfg lanes=%08x,%08x,%08x,%08x flags=%08x\n"
    .balign 4
.Lnext\@:
    .endm
    mul 0,sat,dyn,0x100
    mul 2,sat,dyn,0x100
    mul 31,sat,dyn,0
    mul 32,sat,dyn,0
    mul 63,sat,dyn,0
    mul 2,sat,dyn,0x60
    mul 2,sat,dyn,0x70
    mul 2,sat,rdn,0
    mul 2,sat,rup,0
    mul 2,sat,raz,0
    mul 2,sat,rtz,0
    mul 2,sat,rhaz,0
    mul 2,sat,rhtz,0
    mul 2,sat,rne,0
    mul 0,trunc,dyn,0x100
    la a0, done
    li t0, 0x4fc00024
    jalr t0
1:  j 1b
.balign 16
x: .half -32768,-32768,-10,-6,6,10,-5,5
y: .half -32768,32767,1,1,1,1,1,1
output: .space 16
done: .asciz "PIE_PROBE_DONE\n"
