# mem_to_mem reference plain MIPS program.

        .data
a:      .word 0
b:      .word 0
idx:    .word 0
limit:  .word 3
src_buf: .word 11, 22, 33
dst_buf: .word 0, 0, 0
nl:     .asciiz "\n"

        .text
main:
        li      $t0, 64
        sw      $t0, b
        lw      $t0, b
        sw      $t0, a
        move    $a0, $t0
        jal     print_int_nl

        li      $t0, 15
        sw      $t0, a
        li      $t1, 25
        sw      $t1, b
        lw      $t0, a
        lw      $t1, b
        addu    $t0, $t0, $t1
        sw      $t0, a
        move    $a0, $t0
        jal     print_int_nl

        li      $t0, 40
        sw      $t0, a
        li      $t1, 12
        sw      $t1, b
        lw      $t0, a
        lw      $t1, b
        subu    $t0, $t0, $t1
        sw      $t0, a
        move    $a0, $t0
        jal     print_int_nl

        li      $a0, -5
        jal     print_int_nl

        li      $t0, 100
        sw      $t0, a
        li      $t1, 200
        sw      $t1, b
        lw      $t0, a
        lw      $t1, b
        sw      $t1, a
        sw      $t0, b
        lw      $a0, a
        jal     print_int_nl
        lw      $a0, b
        jal     print_int_nl

        li      $t0, 12
        li      $t1, 10
        and     $t0, $t0, $t1
        sw      $t0, a
        move    $a0, $t0
        jal     print_int_nl

        li      $t0, 12
        li      $t1, 10
        or      $t0, $t0, $t1
        sw      $t0, a
        move    $a0, $t0
        jal     print_int_nl

        li      $t0, 12
        li      $t1, 10
        xor     $t0, $t0, $t1
        sw      $t0, a
        move    $a0, $t0
        jal     print_int_nl

        sw      $zero, idx
        la      $t0, src_buf
        la      $t1, dst_buf
loop_start:
        lw      $t2, idx
        lw      $t3, limit
        bge     $t2, $t3, loop_end
        lw      $t4, 0($t0)
        sw      $t4, 0($t1)
        addiu   $t0, $t0, 4
        addiu   $t1, $t1, 4
        addiu   $t2, $t2, 1
        sw      $t2, idx
        j       loop_start

loop_end:
        lw      $a0, dst_buf
        jal     print_int_nl
        lw      $a0, src_buf+8
        jal     print_int_nl

        li      $v0, 10
        syscall

print_int_nl:
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall
        jr      $ra
