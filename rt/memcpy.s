# __rt_memcpy: copy $a2 bytes from address $a1 to address $a0.
# Changes $a0, $a1, $a2 and $t9.
__rt_memcpy:
        beqz    $a2, __rt_memcpy_done
__rt_memcpy_loop:
        lb      $t9, 0($a1)
        sb      $t9, 0($a0)
        addiu   $a0, $a0, 1
        addiu   $a1, $a1, 1
        addiu   $a2, $a2, -1
        bnez    $a2, __rt_memcpy_loop
__rt_memcpy_done:
        jr      $ra