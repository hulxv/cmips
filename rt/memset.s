# __rt_memset: fill $a2 bytes at $a0 with low byte of $a1
# Inputs: $a0 = dest, $a1 = byte value, $a2 = byte count

__rt_memset:
    blez    $a2, __rt_memset_done
__rt_memset_loop:
    sb      $a1, 0($a0)
    addiu   $a0, $a0, 1
    addiu   $a2, $a2, -1
    bnez    $a2, __rt_memset_loop
__rt_memset_done:
    jr      $ra