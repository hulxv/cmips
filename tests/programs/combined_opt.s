# Tests interaction between Memory Forwarding (Issue #4) and Peephole Rules
# (Issue #5) across multiple optimization passes.
.data
total: .word 0

.text
main:
    # Pass 1: forward turns `lw $t9, total` into `move $t9, $t3`
    # Pass 2: dead-scratch deletes `move $t9, $t3` because $t9 is overwritten
    li $t3, 42
    sw $t3, total
    lw $t9, total
    li $t9, 99
    addu $s0, $t3, $t9

    # Reload into same register ($t3) is eliminated directly
    lw $t3, total

    li $v0, 10
    syscall