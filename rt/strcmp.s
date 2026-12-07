# __rt_strcmp: compare the strings at $a0 and $a1; $v0 < 0, 0 or > 0.
# Changes $a0, $a1, $a2, $v0 and $t9.
__rt_strcmp:
        lbu     $a2, 0($a0)
        lbu     $t9, 0($a1)
        bne     $a2, $t9, __rt_strcmp_diff
        beqz    $a2, __rt_strcmp_diff
        addiu   $a0, $a0, 1
        addiu   $a1, $a1, 1
        j       __rt_strcmp
__rt_strcmp_diff:
        subu    $v0, $a2, $t9
        jr      $ra