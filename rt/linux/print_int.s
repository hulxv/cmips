# __rt_print_int (target=linux): write $a0 as a signed decimal number to
# standard output. Linux has no print-integer call, so the digits are made
# here: divide by 10 again and again, write each digit backwards into a
# 16-byte buffer on the stack, then write the buffer with write ($v0 = 4004).
# Changes $a0-$a3, $v0, $t9 and HI/LO. $sp is the same when it returns.
__rt_print_int:
        addiu   $sp, $sp, -16
        addiu   $a1, $sp, 16            # end of the buffer
        move    $a2, $a0                # keep the sign
        bgez    $a0, __rt_print_int_abs
        subu    $a0, $zero, $a0         # magnitude (also right for -2^31)
__rt_print_int_abs:
        li      $v0, 10
__rt_print_int_digit:
        divu    $a0, $v0
        mfhi    $t9                     # remainder: the next digit
        mflo    $a0                     # quotient
        addiu   $t9, $t9, 48            # '0'
        addiu   $a1, $a1, -1
        sb      $t9, 0($a1)
        bnez    $a0, __rt_print_int_digit
        bgez    $a2, __rt_print_int_write
        li      $t9, 45                 # '-'
        addiu   $a1, $a1, -1
        sb      $t9, 0($a1)
__rt_print_int_write:
        addiu   $a2, $sp, 16
        subu    $a2, $a2, $a1           # length
        li      $a0, 1                  # standard output
        li      $v0, 4004               # write($a0, $a1, $a2)
        syscall
        addiu   $sp, $sp, 16
        jr      $ra
