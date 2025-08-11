.import readWord
.import printHex

main:
    lis $4
    .word 4
    lis $8
    .word 12
    lis $19
    .word 1
    lis $5
    .word readWord
    lis $6
    .word printHex
    lis $23
    .word 0x10000
    lis $24
    .word 0x100000

    sw  $31, -4($30)
    sub $30, $30, $4

    jalr $5
    add $10, $3, $0
    add $11, $3, $0
    add $12, $3, $0

    jalr $5
    jalr $5
    add $21, $3, $0
    jalr $5
    add $9, $3, $0
    sub $9, $9, $8
    sub $21, $21, $4

loop1:
    beq $9, $0, reloc
    jalr $5
    add $1, $3, $0
    sub $9, $9, $4
    sub $21, $21, $4
    jalr $6
    sw $1, 0($10)
    add $10, $10, $4
    beq $0, $0, loop1

reloc:
    beq $21, $0, exec
    jalr $5
    bne $3, $19, else

    jalr $5
    add $13, $11, $3
    sub $13, $13, $8
    lw $14, 0($13)
    sub $14, $14, $8
    add $14, $14, $11
    sw $14, 0($13)

else:
    sub  $21, $21, $4
    sub  $21, $21, $4
    beq  $0,  $0, reloc

exec:
    sw $10, -4($30)
    sub $30, $30, $4
    sw $11, -4($30)
    sub $30, $30, $4

    lis $4
    .word main
    add $4, $4, $24
    add $4, $4, $24
    sw $30, 4($4)
    add $30, $4, $0
    jalr $11

    lis $4
    .word 4
    lis $6
    .word printHex
    lis $8
    .word 12
    lis $23
    .word 0x10000
    lis $24
    .word 0x100000
    lis $30
    .word main
    add $30, $30, $24
    add $30, $30, $24
    lw $30, 4($30)
    add $30, $30, $4
    lw $11, -4($30)
    add $30, $30, $4
    lw $10, -4($30)

loop2:
    beq $10, $11, end
    lw $1, 0($11)
    jalr $6
    add $11, $11, $4
    beq $0, $0, loop2

end:
    add $30, $30, $4
    lw $31, -4($30)
    jr $31
