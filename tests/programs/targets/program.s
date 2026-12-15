# targets: the same program in plain MIPS for MARS (the hand-written version).
        .data
nl:     .asciiz "\n"

        .text
main:   li      $t0, 1
        move    $a0, $t0
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        li      $t1, 10
        move    $a0, $t1
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        li      $t2, 42
        move    $a0, $t2
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        li      $t3, 10
        move    $a0, $t3
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall
        li      $v0, 10
        syscall
