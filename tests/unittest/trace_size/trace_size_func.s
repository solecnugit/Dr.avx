.intel_syntax noprefix
.text
# void loop_<n>(uint8_t *buf): a hot loop whose trace comes close to the
# 64 KB fragment limit. Each group is 16 rewrites, so it is one block, and
# its last two ZMM reads after VZEROUPPER resolve their upper halves apart
# from the next group's first two. Under -store_translations the trace is
# rewritten again as a whole, which joins those resolutions and makes it
# about 600 bytes larger than the size check expected. Loop n adds n masked
# dword stores (about 240 bytes each) to the last block, so some loop lands
# between the estimate and the limit even if the rewrite's size drifts by
# 1.5 KB either way. Beyond 13 stores the last block would split.
.macro group
    vmovdqu64 [rdi], zmm8
    vmovdqu64 [rdi], zmm12
    vzeroupper
    .rept 4
    vpmovwb [rdi]{k1}, zmm16
    .endr
    .rept 8
    kxorw k2, k2, k2
    .endr
    nop
    vmovdqu64 [rdi], zmm0
    vmovdqu64 [rdi], zmm4
.endm

.macro loop n
.globl loop_\n
.type loop_\n, @function
loop_\n:
    mov eax, 0xaaaaaaaa
    kmovd k1, eax
    vmovdqu64 zmm0, [rip + data]
    vmovdqu64 zmm4, [rip + data + 64]
    vmovdqu64 zmm8, [rip + data + 128]
    vmovdqu64 zmm12, [rip + data + 192]
    vmovdqu64 zmm16, [rip + data + 256]
    mov r11d, 40
    jmp 1f
.balign 64
1:
    .rept 7
    group
    .endr
    vmovdqu64 [rdi], zmm8
    vmovdqu64 [rdi], zmm12
    vzeroupper
    .rept \n
    vmovdqu32 [rdi]{k1}, zmm16
    .endr
    vpaddd zmm16, zmm16, zmm4
    dec r11d
    jnz 1b
    vmovdqu64 [rdi + 64], zmm16
    vzeroupper
    ret
.endm

.irp n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13
loop \n
.endr

.data
.balign 64
data:
.rept 80
    .long 0x3f814243
.endr
.section .note.GNU-stack,"",@progbits
