# Test 2: nested calls main -> f1 -> f2 -> f3. Checks $ra, $sp, result.
# f3 returns 1; f2 adds 10 after its call; f1 adds 100 after its call => 111.
.data
msg_pass:
.asciiz "PASS nested\n"
msg_fail:
.asciiz "FAIL nested\n"
.text
.globl main
main:
    move $s7, $sp
    la   $s6, main_marker
    move $ra, $s6
    # call f1
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   f1
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
main_marker:
    bne  $ra, $s6, fail_exit
    bne  $sp, $s7, fail_exit
    li   $t0, 111
    bne  $v0, $t0, fail_exit
    j    pass_exit
f1:
    # call f2
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   f2
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    addiu $v0, $v0, 100
    # ret
    jr    $ra
f2:
    # call f3
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   f3
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    addiu $v0, $v0, 10
    # ret
    jr    $ra
f3:
    li   $v0, 1
    # ret
    jr    $ra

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
