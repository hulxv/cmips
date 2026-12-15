# __rt_print_str (target=linux): write the 0-terminated string at $a0 to
# standard output, with the write system call (o32: $v0 = 4004).
# Changes $a0-$a3 and $v0 and $t9.
__rt_print_str:
        move    $a1, $a0                # buffer for write
        move    $a2, $zero              # length
__rt_print_str_len:
        addu    $t9, $a1, $a2
        lb      $t9, 0($t9)
        beqz    $t9, __rt_print_str_write
        addiu   $a2, $a2, 1
        j       __rt_print_str_len
__rt_print_str_write:
        li      $a0, 1                  # standard output
        li      $v0, 4004               # write($a0, $a1, $a2)
        syscall
        jr      $ra
