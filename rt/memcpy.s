# Inputs: $a0 = dest, $a1 = src, $a2 = byte count
# Uses:   $t9 (cmips reserved scratch)

__rt_memcpy:
    blez    $a2, __rt_memcpy_done
__rt_memcpy_loop:
    lb      $t9, 0($a1)
    sb      $t9, 0($a0)
    addiu   $a0, $a0, 1
    addiu   $a1, $a1, 1
    addiu   $a2, $a2, -1
    bnez    $a2, __rt_memcpy_loop
__rt_memcpy_done:
    jr      $ra