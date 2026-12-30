.data
q:
        .word 1,8,15,22,6,13,20,4
        .word 11,18,2,9,16,23,7,14
        .word 21,5,12,19,3,10,17,1
        .word 8,15,22,6,13,20,4,11
        .word 18,2,9,16,23,7,14,21
        .word 5,12,19,3,10,17,1,8
        .word 15,22,6,13,20,4,11,18
        .word 2,9,16,23,7,14,21,5
        .word 7777
k:
        .word -40,-32,-14,14,52,3,-36,32
        .word 13,4,5,16,37,-29,12,-34
        .word 27,1,-15,-21,-17,-3,21,55
        .word 2,56,23,9,-13,-16,-9,8
        .word 35,-25,22,-18,49,29,19,19
        .word 29,49,-18,22,-25,35,8,-9
        .word -16,-13,9,23,56,2,55,21
        .word -3,-17,-21,-15,1,27,-34,12
        .word 7777
result: .word 0
.text
# Testa o kernel para N = 0, 1, ..., 64.
# No fim: a0 = -1 (0xffffffff) se tudo passou; senao a0 = primeiro N errado.
main:
    li s0,0
    li s1,0
    la s2,q
    la s3,k
t_teste:
    mv a0,s2
    mv a1,s3
    mv a2,s0
    jal ra,kernel
    bne a0,s1,t_falhou
    li t0,64
    beq s0,t0,t_passou
    slli t0,s0,2
    add t1,s2,t0
    add t2,s3,t0
    lw t1,0(t1)
    lw t2,0(t2)
    mul t1,t1,t2
    add s1,s1,t1
    addi s0,s0,1
    j t_teste
t_passou:
    li a0,-1
    j t_fim
t_falhou:
    mv a0,s0
t_fim:
    la t0,result
    sw a0,0(t0)
    li a7,10
    ecall

# ---- apaga daqui para baixo e cola o kernel que queres testar ----
kernel:
    li a3,0            # soma = 0
    addi a2,a2,-4      # ha pelo menos 4 elementos?
    blt a2,zero,ajuste

grande:                # 4 produtos por volta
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
    addi a0,a0,16
    addi a1,a1,16
    addi a2,a2,-4
    bge a2,zero,grande

ajuste:
    addi a2,a2,4       # a2 = elementos que sobram (0 a 3)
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
