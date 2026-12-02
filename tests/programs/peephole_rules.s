# Tests all 7 Issue #5 peephole rules and multi-pass fixed-point convergence.
.text
main:
    # 1. push-pop: different registers -> move $s1, $s0
    addiu $sp, $sp, -4
    sw $s0, 0($sp)
    lw $s1, 0($sp)
    addiu $sp, $sp, 4

    # 2. push-pop + no-op (multi-pass): same register -> move $t0, $t0 -> deleted
    addiu $sp, $sp, -4
    sw $t0, 0($sp)
    lw $t0, 0($sp)
    addiu $sp, $sp, 4

    # 3. stack-merge (3 steps -> single step across 2 passes)
    addiu $sp, $sp, -4
    addiu $sp, $sp, -4
    addiu $sp, $sp, -8
    addiu $sp, $sp, 16

    # 4. fold: consecutive constant additions on $t1
    addiu $t1, $t1, 10
    addiu $t1, $t1, -3

    # 5. no-op: redundant move and zero addiu
    move $t2, $t2
    addiu $t2, $t2, 0

    # 6. dead-scratch: overwritten $t8 and $t9 before read
    li $t8, 1
    li $t8, 2
    li $t9, 100
    addiu $t9, $zero, 200
    addu $t3, $t8, $t9

    # 7. jump-chain: branch and jump through trampoline labels
    beq $t1, $t3, chain_1
    j chain_1

chain_1:
    j chain_2

chain_2:
    addiu $t4, $zero, 7

    # 8. jump-next: jump directly to the immediately following label
    j next_lbl
next_lbl:
    li $v0, 10
    syscall