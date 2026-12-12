# opt_heavy written by hand in plain MIPS.
# Expected output: 5050, 338350, 50, 5050, 1330, 95.

        .data
n:      .word 100
limit:  .word 500
nl:     .asciiz "\n"

        .text
main:
        # 1) Sum, sum of squares, and even partial sums.
        li      $s0, 1          # i
        li      $s1, 0          # sum
        li      $s2, 0          # sumsq
        li      $s3, 0          # evens

sum_lp:
        mul     $t0, $s0, $s0
        addu    $s2, $s2, $t0
        addu    $s1, $s1, $s0

        andi    $t1, $s1, 1
        bnez    $t1, sum_skip
        addiu   $s3, $s3, 1

sum_skip:
        addiu   $s0, $s0, 1
        lw      $t0, n
        ble     $s0, $t0, sum_lp

        move    $a0, $s1
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        move    $a0, $s2
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        move    $a0, $s3
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        # 2) Closed-form sum: n * (n + 1) / 2.
        lw      $t0, n
        addiu   $t1, $t0, 1
        mul     $t0, $t0, $t1
        sra     $a0, $t0, 1
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        # 3) Sum of k*k - k*(k+1)/2 for k = 1..20.
        li      $s0, 1
        li      $s1, 0

fn_lp:
        move    $a0, $s0
        jal     square

        addiu   $sp, $sp, -4
        sw      $v0, 0($sp)

        move    $a0, $s0
        jal     tri

        lw      $t0, 0($sp)
        addiu   $sp, $sp, 4

        subu    $t0, $t0, $v0
        addu    $s1, $s1, $t0

        addiu   $s0, $s0, 1
        ble     $s0, 20, fn_lp

        move    $a0, $s1
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        # 4) Count primes up to 500, checking odd divisors.
        li      $s0, 3          # candidate
        li      $s1, 1          # 2 is prime

outer:
        li      $s2, 3          # divisor

inner:
        mul     $t0, $s2, $s2
        bgt     $t0, $s0, prime

        div     $s0, $s2
        mfhi    $t1
        beqz    $t1, next_candidate

        addiu   $s2, $s2, 2
        j       inner

prime:
        addiu   $s1, $s1, 1

next_candidate:
        addiu   $s0, $s0, 2
        lw      $t0, limit
        ble     $s0, $t0, outer

        move    $a0, $s1
        li      $v0, 1
        syscall
        la      $a0, nl
        li      $v0, 4
        syscall

        li      $v0, 10
        syscall

# square: $v0 = $a0 * $a0
square:
        mul     $v0, $a0, $a0
        jr      $ra

# tri: $v0 = $a0 * ($a0 + 1) / 2
tri:
        addiu   $t0, $a0, 1
        mul     $v0, $a0, $t0
        sra     $v0, $v0, 1
        jr      $ra
