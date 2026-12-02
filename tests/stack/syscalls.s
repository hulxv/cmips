# Test 5: print_int, print_str, exit.
.data
hello:
.asciiz "Hello, cmips!\n"
nl:
.asciiz "\n"
never:
.asciiz "ERROR: exit did not stop the program\n"
.text
.globl main
main:
    li   $s0, 12345
    # print_int $s0
    move  $a0, $s0
    li    $v0, 1
    syscall
    # print_str nl
    la    $a0, nl
    li    $v0, 4
    syscall
    li   $s1, -7
    # print_int $s1
    move  $a0, $s1
    li    $v0, 1
    syscall
    # print_str nl
    la    $a0, nl
    li    $v0, 4
    syscall
    # print_str hello
    la    $a0, hello
    li    $v0, 4
    syscall
    # exit
    li    $v0, 10
    syscall
    # print_str never
    la    $a0, never
    li    $v0, 4
    syscall
