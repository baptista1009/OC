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
    addi a2,a2,-2      # ha pelo menos 2 elementos?
    blt a2,zero,ajuste

grande:                # 2 produtos por volta
    lw t0,0(a0)
    lw t1,0(a1)
    lw t2,4(a0)
    lw t3,4(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a3,a3,t0
    add a3,a3,t2
    addi a0,a0,8
    addi a1,a1,8
    addi a2,a2,-2
    bge a2,zero,grande

ajuste:
    addi a2,a2,2       # a2 = elementos que sobram (0 a 1)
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
