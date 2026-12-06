# Test 4: loop counts down from 5; body runs 5 times, counter ends at 0.
.data
msg_iter:
.asciiz "iterations="
msg_cnt:
.asciiz " counter="
nl:
.asciiz "\n"
.text
.globl main
main:
    li   $t1, 5
    li   $t2, 0
again:
    addiu $t2, $t2, 1
    # loop $t1, again
    addiu $t1, $t1, -1
    bnez  $t1, again
    # print_str msg_iter
    la    $a0, msg_iter
    li    $v0, 4
    syscall
    # print_int $t2
    move  $a0, $t2
    li    $v0, 1
    syscall
    # print_str msg_cnt
    la    $a0, msg_cnt
    li    $v0, 4
    syscall
    # print_int $t1
    move  $a0, $t1
    li    $v0, 1
    syscall
    # print_str nl
    la    $a0, nl
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
