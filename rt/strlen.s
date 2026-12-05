# __rt_strlen: count characters until null terminator
# Inputs: $a0 = string address
# Output: $v0 = length (excluding '\0')
# Uses:   $t9


__rt_strlen:
    li      $v0, 0
__rt_strlen_loop:
    lbu     $t9, 0($a0)
    beqz    $t9, __rt_strlen_done
    addiu   $a0, $a0, 1
    addiu   $v0, $v0, 1
    j       __rt_strlen_loop
__rt_strlen_done:
    jr      $ra