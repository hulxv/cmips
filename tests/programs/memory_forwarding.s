.data
value: .word 0

.text
main:
    li $t3, 42
    sw $t3, value
    lw $t9, value
    lw $t8, value

    li $v0, 10
    syscall
