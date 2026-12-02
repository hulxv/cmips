# Test 3: recursive factorial. fact($a0) -> $v0. Uses call/ret/push/pop.
.data
msg0:
.asciiz "fact(0)="
msg1:
.asciiz "fact(1)="
msg5:
.asciiz "fact(5)="
msg10:
.asciiz "fact(10)="
nl:
.asciiz "\n"
msg_pass:
.asciiz "PASS factorial\n"
msg_fail:
.asciiz "FAIL factorial\n"
.text
.globl main
main:
    move $s7, $sp
    la   $s6, m0
    move $ra, $s6
    li   $a0, 0
    # call fact
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   fact
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
m0:
    move $s0, $v0
    # print_str msg0
    la    $a0, msg0
    li    $v0, 4
    syscall
    # print_int $s0
    move  $a0, $s0
    li    $v0, 1
    syscall
    # print_str nl
    la    $a0, nl
    li    $v0, 4
    syscall
    li   $t0, 1
    bne  $s0, $t0, fail_exit
    bne  $sp, $s7, fail_exit
    bne  $ra, $s6, fail_exit
    li   $a0, 1
    # call fact
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   fact
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    move $s0, $v0
    # print_str msg1
    la    $a0, msg1
    li    $v0, 4
    syscall
    # print_int $s0
    move  $a0, $s0
    li    $v0, 1
    syscall
    # print_str nl
    la    $a0, nl
    li    $v0, 4
    syscall
    li   $t0, 1
    bne  $s0, $t0, fail_exit
    bne  $sp, $s7, fail_exit
    li   $a0, 5
    # call fact
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   fact
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    move $s0, $v0
    # print_str msg5
    la    $a0, msg5
    li    $v0, 4
    syscall
    # print_int $s0
    move  $a0, $s0
    li    $v0, 1
    syscall
    # print_str nl
    la    $a0, nl
    li    $v0, 4
    syscall
    li   $t0, 120
    bne  $s0, $t0, fail_exit
    bne  $sp, $s7, fail_exit
    li   $a0, 10
    # call fact
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   fact
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    move $s0, $v0
    # print_str msg10
    la    $a0, msg10
    li    $v0, 4
    syscall
    # print_int $s0
    move  $a0, $s0
    li    $v0, 1
    syscall
    # print_str nl
    la    $a0, nl
    li    $v0, 4
    syscall
    li   $t0, 3628800
    bne  $s0, $t0, fail_exit
    bne  $sp, $s7, fail_exit
    bne  $ra, $s6, fail_exit
    j    pass_exit

# fact(n): n in $a0, result in $v0. n<=1 -> 1, else n * fact(n-1)
fact:
    li   $t0, 1
    bgtu $a0, $t0, fact_rec
    li   $v0, 1
    # ret
    jr    $ra
fact_rec:
    # push $a0
    addiu $sp, $sp, -4
    sw    $a0, 0($sp)
    addiu $a0, $a0, -1
    # call fact
    addiu $sp, $sp, -4
    sw    $ra, 0($sp)
    jal   fact
    lw    $ra, 0($sp)
    addiu $sp, $sp, 4
    # pop  $t0
    lw    $t0, 0($sp)
    addiu $sp, $sp, 4
    mul  $v0, $v0, $t0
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
