# x86_extras: uses every group of issue #30. Prints PASS x86_extras, or FAIL <group>.
.data
var:
.word 0
bytes:
.byte -128, 127
okmsg:
.asciiz "PASS x86_extras\n"
f_setcc:
.asciiz "FAIL setcc\n"
f_cmov:
.asciiz "FAIL cmovcc\n"
f_test:
.asciiz "FAIL test\n"
f_arith:
.asciiz "FAIL neg/not/shift/imul\n"
f_byte:
.asciiz "FAIL movzx/movsx\n"
f_frame:
.asciiz "FAIL frames\n"
f_integ:
.asciiz "FAIL integration\n"
.text
.globl main
main:
    li   $s0, 3
    li   $s1, 5
    # cmp  $s0, $s1
    subu $t8, $s0, $s1
    # setz $t0
    sltiu $t0, $t8, 1
    # setnz $t1
    sltu  $t1, $zero, $t8
    # setl $t2
    slt   $t2, $t8, $zero
    # setg $t3
    slt   $t3, $zero, $t8
    # setle $t4
    slti  $t4, $t8, 1
    # setge $t5
    slt   $t5, $t8, $zero
    xori  $t5, $t5, 1
    li   $a1, 0
    bne  $t0, $a1, fail_setcc
    li   $a1, 1
    bne  $t1, $a1, fail_setcc
    li   $a1, 1
    bne  $t2, $a1, fail_setcc
    li   $a1, 0
    bne  $t3, $a1, fail_setcc
    li   $a1, 1
    bne  $t4, $a1, fail_setcc
    li   $a1, 0
    bne  $t5, $a1, fail_setcc
    li   $s0, 5
    li   $s1, 5
    # cmp  $s0, $s1
    subu $t8, $s0, $s1
    # setz $t0
    sltiu $t0, $t8, 1
    # setnz $t1
    sltu  $t1, $zero, $t8
    # setl $t2
    slt   $t2, $t8, $zero
    # setg $t3
    slt   $t3, $zero, $t8
    # setle $t4
    slti  $t4, $t8, 1
    # setge $t5
    slt   $t5, $t8, $zero
    xori  $t5, $t5, 1
    li   $a1, 1
    bne  $t0, $a1, fail_setcc
    li   $a1, 0
    bne  $t1, $a1, fail_setcc
    li   $a1, 0
    bne  $t2, $a1, fail_setcc
    li   $a1, 0
    bne  $t3, $a1, fail_setcc
    li   $a1, 1
    bne  $t4, $a1, fail_setcc
    li   $a1, 1
    bne  $t5, $a1, fail_setcc
    li   $s0, 7
    li   $s1, 5
    # cmp  $s0, $s1
    subu $t8, $s0, $s1
    # setz $t0
    sltiu $t0, $t8, 1
    # setnz $t1
    sltu  $t1, $zero, $t8
    # setl $t2
    slt   $t2, $t8, $zero
    # setg $t3
    slt   $t3, $zero, $t8
    # setle $t4
    slti  $t4, $t8, 1
    # setge $t5
    slt   $t5, $t8, $zero
    xori  $t5, $t5, 1
    li   $a1, 0
    bne  $t0, $a1, fail_setcc
    li   $a1, 1
    bne  $t1, $a1, fail_setcc
    li   $a1, 0
    bne  $t2, $a1, fail_setcc
    li   $a1, 1
    bne  $t3, $a1, fail_setcc
    li   $a1, 0
    bne  $t4, $a1, fail_setcc
    li   $a1, 1
    bne  $t5, $a1, fail_setcc
    li   $s0, 3
    li   $s1, 5
    # cmp  $s0, $s1
    subu $t8, $s0, $s1
    li   $t0, 0
    li   $t6, 9
    # cmovz $t0, $t6
    movz  $t0, $t6, $t8
    li   $t1, 0
    li   $t6, 9
    # cmovnz $t1, $t6
    movn  $t1, $t6, $t8
    li   $t2, 0
    li   $t6, 9
    # cmovl $t2, $t6
    slt   $t9, $t8, $zero
    movn  $t2, $t6, $t9
    li   $t3, 0
    li   $t6, 9
    # cmovg $t3, $t6
    slt   $t9, $zero, $t8
    movn  $t3, $t6, $t9
    li   $t4, 0
    li   $t6, 9
    # cmovle $t4, $t6
    slt   $t9, $zero, $t8
    movz  $t4, $t6, $t9
    li   $t5, 0
    li   $t6, 9
    # cmovge $t5, $t6
    slt   $t9, $t8, $zero
    movz  $t5, $t6, $t9
    li   $a1, 0
    bne  $t0, $a1, fail_cmov
    li   $a1, 9
    bne  $t1, $a1, fail_cmov
    li   $a1, 9
    bne  $t2, $a1, fail_cmov
    li   $a1, 0
    bne  $t3, $a1, fail_cmov
    li   $a1, 9
    bne  $t4, $a1, fail_cmov
    li   $a1, 0
    bne  $t5, $a1, fail_cmov
    li   $s0, 5
    li   $s1, 5
    # cmp  $s0, $s1
    subu $t8, $s0, $s1
    li   $t0, 0
    li   $t6, 9
    # cmovz $t0, $t6
    movz  $t0, $t6, $t8
    li   $t1, 0
    li   $t6, 9
    # cmovnz $t1, $t6
    movn  $t1, $t6, $t8
    li   $t2, 0
    li   $t6, 9
    # cmovl $t2, $t6
    slt   $t9, $t8, $zero
    movn  $t2, $t6, $t9
    li   $t3, 0
    li   $t6, 9
    # cmovg $t3, $t6
    slt   $t9, $zero, $t8
    movn  $t3, $t6, $t9
    li   $t4, 0
    li   $t6, 9
    # cmovle $t4, $t6
    slt   $t9, $zero, $t8
    movz  $t4, $t6, $t9
    li   $t5, 0
    li   $t6, 9
    # cmovge $t5, $t6
    slt   $t9, $t8, $zero
    movz  $t5, $t6, $t9
    li   $a1, 9
    bne  $t0, $a1, fail_cmov
    li   $a1, 0
    bne  $t1, $a1, fail_cmov
    li   $a1, 0
    bne  $t2, $a1, fail_cmov
    li   $a1, 0
    bne  $t3, $a1, fail_cmov
    li   $a1, 9
    bne  $t4, $a1, fail_cmov
    li   $a1, 9
    bne  $t5, $a1, fail_cmov
    li   $s0, 7
    li   $s1, 5
    # cmp  $s0, $s1
    subu $t8, $s0, $s1
    li   $t0, 0
    li   $t6, 9
    # cmovz $t0, $t6
    movz  $t0, $t6, $t8
    li   $t1, 0
    li   $t6, 9
    # cmovnz $t1, $t6
    movn  $t1, $t6, $t8
    li   $t2, 0
    li   $t6, 9
    # cmovl $t2, $t6
    slt   $t9, $t8, $zero
    movn  $t2, $t6, $t9
    li   $t3, 0
    li   $t6, 9
    # cmovg $t3, $t6
    slt   $t9, $zero, $t8
    movn  $t3, $t6, $t9
    li   $t4, 0
    li   $t6, 9
    # cmovle $t4, $t6
    slt   $t9, $zero, $t8
    movz  $t4, $t6, $t9
    li   $t5, 0
    li   $t6, 9
    # cmovge $t5, $t6
    slt   $t9, $t8, $zero
    movz  $t5, $t6, $t9
    li   $a1, 0
    bne  $t0, $a1, fail_cmov
    li   $a1, 9
    bne  $t1, $a1, fail_cmov
    li   $a1, 0
    bne  $t2, $a1, fail_cmov
    li   $a1, 9
    bne  $t3, $a1, fail_cmov
    li   $a1, 0
    bne  $t4, $a1, fail_cmov
    li   $a1, 9
    bne  $t5, $a1, fail_cmov
    li   $s0, 0xF0
    li   $s1, 0x0F
    # test $s0, $s1
    and   $t8, $s0, $s1
    # jnz  fail_test
    bnez $t8, fail_test
    li   $s1, 0x30
    # test $s0, $s1
    and   $t8, $s0, $s1
    # jz   fail_test
    beqz $t8, fail_test
    # test $s0, 0x0F
    andi  $t8, $s0, 0x0F
    # jnz  fail_test
    bnez $t8, fail_test
    # test $s0, 0x80
    andi  $t8, $s0, 0x80
    # jz   fail_test
    beqz $t8, fail_test
    li   $t0, 5
    # neg  $t0
    subu  $t0, $zero, $t0
    li   $a1, -5
    bne  $t0, $a1, fail_arith
    li   $t0, 0
    # not  $t0
    nor   $t0, $t0, $zero
    li   $a1, -1
    bne  $t0, $a1, fail_arith
    li   $t0, 3
    # shl  $t0, 4
    sll   $t0, $t0, 4
    li   $a1, 48
    bne  $t0, $a1, fail_arith
    li   $t0, 0x80
    # shr  $t0, 3
    srl   $t0, $t0, 3
    li   $a1, 16
    bne  $t0, $a1, fail_arith
    li   $t0, -16
    # sar  $t0, 2
    sra   $t0, $t0, 2
    li   $a1, -4
    bne  $t0, $a1, fail_arith
    li   $t0, 6
    # imul $t0, 7
    li    $t9, 7
    mul   $t0, $t0, $t9
    li   $a1, 42
    bne  $t0, $a1, fail_arith
    li   $t0, 5
    sw   $t0, var
    # neg  var
    lw    $t9, var
    subu  $t9, $zero, $t9
    sw    $t9, var
    lw   $t1, var
    li   $a1, -5
    bne  $t1, $a1, fail_arith
    li   $t0, 0
    sw   $t0, var
    # not  var
    lw    $t9, var
    nor   $t9, $t9, $zero
    sw    $t9, var
    lw   $t1, var
    li   $a1, -1
    bne  $t1, $a1, fail_arith
    li   $t0, 3
    sw   $t0, var
    # shl  var, 4
    lw    $t9, var
    sll   $t9, $t9, 4
    sw    $t9, var
    lw   $t1, var
    li   $a1, 48
    bne  $t1, $a1, fail_arith
    li   $t0, 128
    sw   $t0, var
    # shr  var, 3
    lw    $t9, var
    srl   $t9, $t9, 3
    sw    $t9, var
    lw   $t1, var
    li   $a1, 16
    bne  $t1, $a1, fail_arith
    li   $t0, -16
    sw   $t0, var
    # sar  var, 2
    lw    $t9, var
    sra   $t9, $t9, 2
    sw    $t9, var
    lw   $t1, var
    li   $a1, -4
    bne  $t1, $a1, fail_arith
    li   $t0, 7
    sw   $t0, var
    li   $t0, 6
    # imul $t0, var
    lw    $t9, var
    mul   $t0, $t0, $t9
    li   $a1, 42
    bne  $t0, $a1, fail_arith
    # movzx $t0, bytes
    lbu   $t0, bytes
    li   $a1, 128
    bne  $t0, $a1, fail_byte
    # movsx $t0, bytes
    lb    $t0, bytes
    li   $a1, -128
    bne  $t0, $a1, fail_byte
    la   $s0, bytes
    # movzx $t0, 1($s0)
    lbu   $t0, 1($s0)
    li   $a1, 127
    bne  $t0, $a1, fail_byte
    # movsx $t0, 1($s0)
    lb    $t0, 1($s0)
    li   $a1, 127
    bne  $t0, $a1, fail_byte
    move $a3, $sp            # $sp before the frames tests
    li   $s0, 10
    li   $s1, 11
    li   $s2, 12
    li   $s3, 13
    li   $s4, 14
    li   $s5, 15
    li   $s6, 16
    li   $s7, 17
    # pusha
    addiu $sp, $sp, -32
    sw    $s0, 0($sp)
    sw    $s1, 4($sp)
    sw    $s2, 8($sp)
    sw    $s3, 12($sp)
    sw    $s4, 16($sp)
    sw    $s5, 20($sp)
    sw    $s6, 24($sp)
    sw    $s7, 28($sp)
    li   $s0, 0
    li   $s1, 0
    li   $s2, 0
    li   $s3, 0
    li   $s4, 0
    li   $s5, 0
    li   $s6, 0
    li   $s7, 0
    # popa
    lw    $s0, 0($sp)
    lw    $s1, 4($sp)
    lw    $s2, 8($sp)
    lw    $s3, 12($sp)
    lw    $s4, 16($sp)
    lw    $s5, 20($sp)
    lw    $s6, 24($sp)
    lw    $s7, 28($sp)
    addiu $sp, $sp, 32
    li   $a1, 10
    bne  $s0, $a1, fail_frame
    li   $a1, 11
    bne  $s1, $a1, fail_frame
    li   $a1, 12
    bne  $s2, $a1, fail_frame
    li   $a1, 13
    bne  $s3, $a1, fail_frame
    li   $a1, 14
    bne  $s4, $a1, fail_frame
    li   $a1, 15
    bne  $s5, $a1, fail_frame
    li   $a1, 16
    bne  $s6, $a1, fail_frame
    li   $a1, 17
    bne  $s7, $a1, fail_frame
    li   $fp, 1234
    # push 20
    li    $t9, 20
    addiu $sp, $sp, -4
    sw    $t9, 0($sp)
    # call func
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   func
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    addiu $sp, $sp, 4
    li   $a1, 41
    bne  $v0, $a1, fail_frame
    li   $a1, 1234
    bne  $fp, $a1, fail_frame
    bne  $sp, $a3, fail_frame
    # ---- integration: enter/pusha + cmp + neg + cmovl + popa/leave, then test/shr/setnz/loop ----
    li   $s0, 777
    # push -9
    li    $t9, -9
    addiu $sp, $sp, -4
    sw    $t9, 0($sp)
    # push 4
    li    $t9, 4
    addiu $sp, $sp, -4
    sw    $t9, 0($sp)
    # call absmax
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   absmax
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    addiu $sp, $sp, 8
    li   $a1, 9
    bne  $v0, $a1, fail_integ
    li   $a1, 777
    bne  $s0, $a1, fail_integ
    li   $s1, 0xB5
    li   $t1, 0
    li   $t3, 8
pc_loop:
    # test $s1, 1
    andi  $t8, $s1, 1
    # setnz $t2
    sltu  $t2, $zero, $t8
    addu $t1, $t1, $t2
    # shr  $s1, 1
    srl   $s1, $s1, 1
    # loop $t3, pc_loop
    addiu $t3, $t3, -1
    bnez  $t3, pc_loop
    li   $a1, 5
    bne  $t1, $a1, fail_integ
    bne  $sp, $a3, fail_integ
    # print_str okmsg
    la    $a0, okmsg
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
func:
    # enter 8
    addiu $sp, $sp, -4
    sw    $fp, 0($sp)
    move  $fp, $sp
    addiu $sp, $sp, -8
    lw   $t0, 8($fp)
    # shl  $t0, 1
    sll   $t0, $t0, 1
    sw   $t0, -4($fp)
    # call nothing
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   nothing
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    lw   $v0, -4($fp)
    addiu $v0, $v0, 1
    # leave
    move  $sp, $fp
    lw    $fp, 0($sp)
    addiu $sp, $sp, 4
    # ret
    jr    $ra
nothing:
    # ret
    jr    $ra
absmax:
    # enter 0
    addiu $sp, $sp, -4
    sw    $fp, 0($sp)
    move  $fp, $sp
    addiu $sp, $sp, -0
    # pusha
    addiu $sp, $sp, -32
    sw    $s0, 0($sp)
    sw    $s1, 4($sp)
    sw    $s2, 8($sp)
    sw    $s3, 12($sp)
    sw    $s4, 16($sp)
    sw    $s5, 20($sp)
    sw    $s6, 24($sp)
    sw    $s7, 28($sp)
    lw   $s0, 8($fp)
    lw   $s1, 12($fp)
    move $t0, $s0
    # neg  $t0
    subu  $t0, $zero, $t0
    # cmp  $s0, $zero
    subu $t8, $s0, $zero
    # cmovl $s0, $t0
    slt   $t9, $t8, $zero
    movn  $s0, $t0, $t9
    move $t0, $s1
    # neg  $t0
    subu  $t0, $zero, $t0
    # cmp  $s1, $zero
    subu $t8, $s1, $zero
    # cmovl $s1, $t0
    slt   $t9, $t8, $zero
    movn  $s1, $t0, $t9
    # cmp  $s0, $s1
    subu $t8, $s0, $s1
    move $v0, $s0
    # cmovl $v0, $s1
    slt   $t9, $t8, $zero
    movn  $v0, $s1, $t9
    # popa
    lw    $s0, 0($sp)
    lw    $s1, 4($sp)
    lw    $s2, 8($sp)
    lw    $s3, 12($sp)
    lw    $s4, 16($sp)
    lw    $s5, 20($sp)
    lw    $s6, 24($sp)
    lw    $s7, 28($sp)
    addiu $sp, $sp, 32
    # leave
    move  $sp, $fp
    lw    $fp, 0($sp)
    addiu $sp, $sp, 4
    # ret
    jr    $ra
fail_setcc:
    # print_str f_setcc
    la    $a0, f_setcc
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
fail_cmov:
    # print_str f_cmov
    la    $a0, f_cmov
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
fail_test:
    # print_str f_test
    la    $a0, f_test
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
fail_arith:
    # print_str f_arith
    la    $a0, f_arith
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
fail_byte:
    # print_str f_byte
    la    $a0, f_byte
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
fail_frame:
    # print_str f_frame
    la    $a0, f_frame
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
fail_integ:
    # print_str f_integ
    la    $a0, f_integ
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
