# Tests safety invariants: instructions that MUST NOT be folded, deleted,
# or reordered across control flow, labels, calls, pointer stores, or overflow.
.data
val: .word 5

.text
main:
    # 1. Targeted label between instructions prevents folding & stack-merge
    addiu $t0, $t0, 1
target_lbl:
    addiu $t0, $t0, 2
    bltz $t0, target_lbl

    # 2. Function call (jal) blocks push-pop and stack-merge
    addiu $sp, $sp, -4
    sw $ra, 0($sp)
    jal helper
    lw $ra, 0($sp)
    addiu $sp, $sp, 4

    # 3. Pointer store blocks memory forwarding across unknown alias
    lw $t1, val
    sw $t0, 0($s0)
    lw $t2, val

    # 4. 16-bit immediate overflow (30000 + 10000 = 40000 > 32767) must not fold
    addiu $t4, $t4, 30000
    addiu $t4, $t4, 10000

    # 5. Scratch register ($t8 / $t9) read before second write must remain
    li $t8, 4
    beqz $t8, exit_lbl
    li $t8, 9

    li $t9, 12
    addu $t5, $t5, $t9
    li $t9, 24

exit_lbl:
    li $v0, 10
    syscall

helper:
    jr $ra