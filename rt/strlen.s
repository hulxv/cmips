# __rt_strlen: count characters at $a0 until the 0 byte; result in $v0.
# Changes $a0, $v0 and $t9.
__rt_strlen:
        move    $v0, $zero
__rt_strlen_loop:
        lb      $t9, 0($a0)
        beqz    $t9, __rt_strlen_done
        addiu   $a0, $a0, 1
        addiu   $v0, $v0, 1
        j       __rt_strlen_loop
__rt_strlen_done:
        jr      $ra