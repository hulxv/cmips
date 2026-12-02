# Test 1: push/pop with R, I, M operands; checks values and $sp balance.
.data
var_a:
.word 111
var_b:
.word 0
msg_pass:
.asciiz "PASS push_pop\n"
msg_fail:
.asciiz "FAIL push_pop\n"
.text
.globl main
main:
    move $s7, $sp
    li   $s0, 7
    # push $s0
    addiu $sp, $sp, -4
    sw    $s0, 0($sp)
    # push 42
    li    $t9, 42
    addiu $sp, $sp, -4
    sw    $t9, 0($sp)
    # push var_a
    lw    $t9, var_a
    addiu $sp, $sp, -4
    sw    $t9, 0($sp)
    lw   $t0, 0($sp)
    li   $t1, 111
    bne  $t0, $t1, fail_exit
    lw   $t0, 4($sp)
    li   $t1, 42
    bne  $t0, $t1, fail_exit
    lw   $t0, 8($sp)
    li   $t1, 7
    bne  $t0, $t1, fail_exit
    addiu $t0, $s7, -12
    bne  $sp, $t0, fail_exit
    # pop  var_b
    lw    $t9, 0($sp)
    addiu $sp, $sp, 4
    sw    $t9, var_b
    # pop  $s1
    lw    $s1, 0($sp)
    addiu $sp, $sp, 4
    # pop  $s2
    lw    $s2, 0($sp)
    addiu $sp, $sp, 4
    lw   $t0, var_b
    li   $t1, 111
    bne  $t0, $t1, fail_exit
    li   $t1, 42
    bne  $s1, $t1, fail_exit
    li   $t1, 7
    bne  $s2, $t1, fail_exit
    bne  $sp, $s7, fail_exit
    j    pass_exit

pass_exit:
    # print_str msg_pass
    la    $a0, msg_pass
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
fail_exit:
    # print_str msg_fail
    la    $a0, msg_fail
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
