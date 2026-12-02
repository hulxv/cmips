# Extra: xchg R, M swaps register and memory.
.data
var:
.word 20
msg_pass:
.asciiz "PASS xchg\n"
msg_fail:
.asciiz "FAIL xchg\n"
.text
.globl main
main:
    li   $s0, 10
    # xchg $s0, var
    lw    $t9, var
    sw    $s0, var
    move  $s0, $t9
    li   $t0, 20
    bne  $s0, $t0, fail_exit
    lw   $t1, var
    li   $t0, 10
    bne  $t1, $t0, fail_exit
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
