.text
.macro save
    vmovdqu64 %zmm26, (%rsi)
    add $64, %rsi
.endm
.macro check op,src,dst,mid_src,mid_dst,bc,rc
    vmovdqu64 (%rdi), %zmm26
    \op %\src\()26, %\dst\()26{%k3}
    save
    .ifc \mid_dst,xmm
        \op\()y (%rdi), %xmm26{%k3}{z}
    .else
        \op (%rdi), %\mid_dst\()26{%k3}{z}
    .endif
    save
    \op (%rdi){1to\bc}, %\dst\()26{%k3}
    save
    \op %xmm2, %xmm26{%k3}
    save
    \op %\mid_src\()2, %\mid_dst\()26{%k3}
    save
    .ifnb \rc
        \op {\rc}, %\src\()2, %\dst\()26{%k3}{z}
    .else
        \op %\src\()2, %\dst\()26{%k3}{z}
    .endif
    save
    vstmxcsr (%rsi)
    add $4, %rsi
    vldmxcsr (%rsp)
    jmp 1f
1:
.endm
.globl packed
.type packed, @function
packed:
    sub $8, %rsp
    vstmxcsr (%rsp)
    kmovw %edx, %k3
    vmovdqu64 (%rdi), %zmm2
    check vcvtudq2pd, ymm, zmm, xmm, ymm, 8
    check vcvtdq2pd, ymm, zmm, xmm, ymm, 8
    check vcvtps2pd, ymm, zmm, xmm, ymm, 8, sae
    check vcvtpd2ps, zmm, ymm, ymm, xmm, 8, ru-sae
    check vcvtpd2dq, zmm, ymm, ymm, xmm, 8, rd-sae
    check vcvttpd2dq, zmm, ymm, ymm, xmm, 8, sae
    check vcvtdq2ps, zmm, zmm, ymm, ymm, 16, rz-sae
    check vcvtudq2ps, zmm, zmm, ymm, ymm, 16, ru-sae
    check vcvtps2dq, zmm, zmm, ymm, ymm, 16, rn-sae
    check vcvttps2dq, zmm, zmm, ymm, ymm, 16, sae
    check vcvtps2udq, zmm, zmm, ymm, ymm, 16, rd-sae
    check vcvttps2udq, zmm, zmm, ymm, ymm, 16, sae
    check vcvtpd2udq, zmm, ymm, ymm, xmm, 8, ru-sae
    check vcvttpd2udq, zmm, ymm, ymm, xmm, 8, sae
    check vcvtps2qq, ymm, zmm, xmm, ymm, 8, rn-sae
    check vcvttps2qq, ymm, zmm, xmm, ymm, 8, sae
    check vcvtpd2qq, zmm, zmm, ymm, ymm, 8, rd-sae
    check vcvttpd2qq, zmm, zmm, ymm, ymm, 8, sae
    check vcvtps2uqq, ymm, zmm, xmm, ymm, 8, ru-sae
    check vcvttps2uqq, ymm, zmm, xmm, ymm, 8, sae
    check vcvtpd2uqq, zmm, zmm, ymm, ymm, 8, rz-sae
    check vcvttpd2uqq, zmm, zmm, ymm, ymm, 8, sae
    check vcvtqq2pd, zmm, zmm, ymm, ymm, 8, rn-sae
    check vcvtuqq2pd, zmm, zmm, ymm, ymm, 8, ru-sae
    check vcvtqq2ps, zmm, ymm, ymm, xmm, 8, rd-sae
    check vcvtuqq2ps, zmm, ymm, ymm, xmm, 8, rz-sae
    mov $-4, %eax
    kmovw %eax, %k3
    vcvtps2pd (%rcx), %xmm26{%k3}
    save
    vcvtudq2pd (%rcx){1to2}, %xmm26{%k3}{z}
    save
    vcvtdq2pd (%rdi), %xmm26
    save
    vcvtps2uqq (%rcx){1to2}, %xmm26{%k3}
    save
    vcvttpd2udqx (%rcx), %xmm26{%k3}{z}
    save
    vcvtqq2ps (%rcx){1to2}, %xmm26{%k3}
    save
    vstmxcsr (%rsi)
    add $8, %rsp
    ret
.section .note.GNU-stack,"",@progbits
