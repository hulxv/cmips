# __rt_strcmp: compare null-terminated strings $a0 and $a1
# Inputs: $a0 = s1, $a1 = s2
# Output: $v0 < 0 if s1 < s2, 0 if equal, > 0 if s1 > s2
# Uses:   $t8, $t9


__rt_strcmp:
__rt_strcmp_loop:
    lbu     $t8, 0($a0)
    lbu     $t9, 0($a1)
    bne     $t8, $t9, __rt_strcmp_diff
    beqz    $t8, __rt_strcmp_equal
    addiu   $a0, $a0, 1
    addiu   $a1, $a1, 1
    j       __rt_strcmp_loop
__rt_strcmp_diff:
    subu    $v0, $t8, $t9
    jr      $ra
__rt_strcmp_equal:
    li      $v0, 0
    jr      $ra