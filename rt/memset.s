# __rt_memset: fill $a2 bytes at $a0 with the low byte of $a1.
# Changes $a0 and $a2.
__rt_memset:
        blez    $a2, __rt_memset_done
__rt_memset_loop:
        sb      $a1, 0($a0)
        addiu   $a0, $a0, 1
        addiu   $a2, $a2, -1
        bnez    $a2, __rt_memset_loop
__rt_memset_done:
        jr      $ra