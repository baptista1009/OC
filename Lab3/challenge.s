.data
q:      .word 2,-1,3,0,1,-2,4,1
k:      .word 1,3,-2,4,0,1,2,-1
result:  .word 0
.text
main:
    la a0,q
    la a1,k
    li a2,8
    jal ra,kernel
    la t0,result
    sw a0,0(t0)
    li a7,10
    ecall

kernel:
    li a3,0            # soma = 0
    addi a2,a2,-8      # ha pelo menos 8 elementos?
    blt a2,zero,ajuste

grande:                # 8 produtos por volta
    # elementos 0 a 3
    lw t0,0(a0)
    lw t1,0(a1)
    lw t2,4(a0)
    lw t3,4(a1)
    lw t4,8(a0)
    lw t5,8(a1)
    lw a4,12(a0)
    lw a5,12(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    mul t4,t4,t5
    mul a4,a4,a5
    add a3,a3,t0
    add a3,a3,t2
    add a3,a3,t4
    add a3,a3,a4
    # elementos 4 a 7
    lw t0,16(a0)
    lw t1,16(a1)
    lw t2,20(a0)
    lw t3,20(a1)
    lw t4,24(a0)
    lw t5,24(a1)
    lw a4,28(a0)
    lw a5,28(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    mul t4,t4,t5
    mul a4,a4,a5
    add a3,a3,t0
    add a3,a3,t2
    add a3,a3,t4
    add a3,a3,a4
    addi a0,a0,32
    addi a1,a1,32
    addi a2,a2,-8
    bge a2,zero,grande

ajuste:
    addi a2,a2,8       # a2 = elementos que sobram (0 a 7)
    beq a2,zero,done

pequeno:               # 1 produto por volta
    lw t0,0(a0)
    lw t1,0(a1)
    addi a0,a0,4
    addi a1,a1,4
    mul t0,t0,t1
    addi a2,a2,-1
    add a3,a3,t0
    bne a2,zero,pequeno

done:
    mv a0,a3
    ret
