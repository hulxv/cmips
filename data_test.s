# ======================================================================
# Register use in this test file:
#   $t8, $t9      reserved by the templates (cmp result / scratch)
#   $s0-$s2,$t2.. the "program variables" used as register operands
#   $s4           pointer for the offset($reg) operand tests
#   $s5           scratch for test SETUP only
#   $s6, $s7      number of failed checks / number of checks run
#   $a0,$a1,$a2   arguments of the check routine
# ======================================================================
        .data
var_a:      .word 0
sum:        .word 0
total:      .word 0
arr:        .word 100, 200, 300
buf:        .word 0, 0, 0
msg_pass:   .asciiz "PASS  "
msg_fail:   .asciiz "FAIL  "
msg_got:    .asciiz "   (got "
msg_exp:    .asciiz ", expected "
msg_close:  .asciiz ")"
msg_nl:     .asciiz "\n"
msg_sum1:   .asciiz "\n=== checks run: "
msg_sum2:   .asciiz ", failed: "
n001:       .asciiz "mov RM  (label)"
n002:       .asciiz "mov RM  (offset($reg) operand)"
n003:       .asciiz "mov MR  (label)"
n004:       .asciiz "mov MR  (offset($reg) operand)"
n005:       .asciiz "mov MI  (positive)"
n006:       .asciiz "mov MI  (negative)"
n007:       .asciiz "mov RR  (destination)"
n008:       .asciiz "mov RR  (source unchanged)"
n009:       .asciiz "mov RI  (large positive)"
n010:       .asciiz "mov RI  (negative)"
n011:       .asciiz "lea RM  (address of label)"
n012:       .asciiz "lea RM  (label+offset -> arr[2])"
n013:       .asciiz "add RM  (result)"
n014:       .asciiz "add RM  (memory unchanged)"
n015:       .asciiz "add MR  (result)"
n016:       .asciiz "add MR  (register unchanged)"
n017:       .asciiz "add MI  (positive)"
n018:       .asciiz "add MI  (negative)"
n019:       .asciiz "sub RM  (10 - 3)"
n020:       .asciiz "sub RM  (memory unchanged)"
n021:       .asciiz "sub MR  (3 - 10)"
n022:       .asciiz "sub MR  (register unchanged)"
n023:       .asciiz "sub MI  (10 - 4)"
n024:       .asciiz "inc M"
n025:       .asciiz "dec M"
n026:       .asciiz "inc R"
n027:       .asciiz "dec R"
n028:       .asciiz "dec R  (0 -> -1)"
n029:       .asciiz "cmp RR  (equal: 5 vs 5)"
n030:       .asciiz "cmp RR  (greater: 9 vs 4)"
n031:       .asciiz "cmp RR  (less: 4 vs 9)"
n032:       .asciiz "cmp RM  (10 vs mem 3)"
n033:       .asciiz "cmp RM  (memory unchanged)"
n034:       .asciiz "cmp RI  (10 vs 25)"
n035:       .asciiz "cmp RI  (10 vs 0)"
n036:       .asciiz "jz  L  (less: 3 vs 7)"
n037:       .asciiz "jz  L  (equal: 5 vs 5)"
n038:       .asciiz "jz  L  (greater: 9 vs 4)"
n039:       .asciiz "jnz L  (less: 3 vs 7)"
n040:       .asciiz "jnz L  (equal: 5 vs 5)"
n041:       .asciiz "jnz L  (greater: 9 vs 4)"
n042:       .asciiz "jl  L  (less: 3 vs 7)"
n043:       .asciiz "jl  L  (equal: 5 vs 5)"
n044:       .asciiz "jl  L  (greater: 9 vs 4)"
n045:       .asciiz "jg  L  (less: 3 vs 7)"
n046:       .asciiz "jg  L  (equal: 5 vs 5)"
n047:       .asciiz "jg  L  (greater: 9 vs 4)"
n048:       .asciiz "jle L  (less: 3 vs 7)"
n049:       .asciiz "jle L  (equal: 5 vs 5)"
n050:       .asciiz "jle L  (greater: 9 vs 4)"
n051:       .asciiz "jge L  (less: 3 vs 7)"
n052:       .asciiz "jge L  (equal: 5 vs 5)"
n053:       .asciiz "jge L  (greater: 9 vs 4)"
n054:       .asciiz "jmp L  (instruction after the jump is skipped)"
n055:       .asciiz "and RM  (12 and 10)"
n056:       .asciiz "and MR  (10 and 12)"
n057:       .asciiz "or  RM  (12 or 10)"
n058:       .asciiz "or  MR  (10 or 12)"
n059:       .asciiz "xor RM  (12 xor 10)"
n060:       .asciiz "xor MR  (10 xor 12)"
n061:       .asciiz "loop: total = 1+2+...+10"
n062:       .asciiz "loop: counter ends at 11"

        .text
        .globl main
main:
    li   $s6, 0                  # failed checks
    li   $s7, 0                  # checks run

    # ======================================================================
    #  DATA MOVEMENT
    # ======================================================================

    # ---- mov RM  ->  lw %0, %1 -----------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 42
    sw    $s5, var_a
    # CISC source:
    #     mov $s0, var_a
    # template expansion under test:
    lw    $s0, var_a
    # check: mov RM  (label)
    move  $a0, $s0
    li    $a1, 42
    la    $a2, n001
    jal   check

    # ---- mov RM  with offset($reg) operand -----------------------------------
    # setup (ordinary MIPS, not part of the template)
    la    $s4, arr
    # CISC source:
    #     mov $s1, 4($s4)
    # template expansion under test:
    lw    $s1, 4($s4)
    # check: mov RM  (offset($reg) operand)
    move  $a0, $s1
    li    $a1, 200
    la    $a2, n002
    jal   check

    # ---- mov MR  ->  sw %1, %0 -----------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 77
    # CISC source:
    #     mov var_a, $s0
    # template expansion under test:
    sw    $s0, var_a
    # check: mov MR  (label)
    lw    $a0, var_a
    li    $a1, 77
    la    $a2, n003
    jal   check

    # ---- mov MR  with offset($reg) operand -----------------------------------
    # setup (ordinary MIPS, not part of the template)
    la    $s4, buf
    li    $s0, 88
    # CISC source:
    #     mov 8($s4), $s0
    # template expansion under test:
    sw    $s0, 8($s4)
    # check: mov MR  (offset($reg) operand)
    lw    $a0, buf+8
    li    $a1, 88
    la    $a2, n004
    jal   check

    # ---- mov MI  ->  li $t9, %1 / sw $t9, %0 ---------------------------------
    # CISC source:
    #     mov var_a, 1234
    # template expansion under test:
    li    $t9, 1234
    sw    $t9, var_a
    # check: mov MI  (positive)
    lw    $a0, var_a
    li    $a1, 1234
    la    $a2, n005
    jal   check

    # ---- mov MI  negative immediate ------------------------------------------
    # CISC source:
    #     mov var_a, -5
    # template expansion under test:
    li    $t9, -5
    sw    $t9, var_a
    # check: mov MI  (negative)
    lw    $a0, var_a
    li    $a1, -5
    la    $a2, n006
    jal   check

    # ---- mov RR  ->  move %0, %1 ---------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 99
    li    $s1, 0
    # CISC source:
    #     mov $s1, $s0
    # template expansion under test:
    move  $s1, $s0
    # check: mov RR  (destination)
    move  $a0, $s1
    li    $a1, 99
    la    $a2, n007
    jal   check
    # check: mov RR  (source unchanged)
    move  $a0, $s0
    li    $a1, 99
    la    $a2, n008
    jal   check

    # ---- mov RI  ->  li %0, %1 -----------------------------------------------
    # CISC source:
    #     mov $s0, 70000
    # template expansion under test:
    li    $s0, 70000
    # check: mov RI  (large positive)
    move  $a0, $s0
    li    $a1, 70000
    la    $a2, n009
    jal   check

    # ---- mov RI  negative immediate ------------------------------------------
    # CISC source:
    #     mov $s0, -1
    # template expansion under test:
    li    $s0, -1
    # check: mov RI  (negative)
    move  $a0, $s0
    li    $a1, -1
    la    $a2, n010
    jal   check

    # ---- lea RM  ->  la %0, %1 -----------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s1, 55
    # CISC source:
    #     lea $s0, var_a
    # template expansion under test:
    la    $s0, var_a
    # verify (ordinary MIPS, not part of the template)
    sw    $s1, 0($s0)       # store through the pointer
    # check: lea RM  (address of label)
    lw    $a0, var_a
    li    $a1, 55
    la    $a2, n011
    jal   check

    # ---- lea RM  with label+offset -------------------------------------------
    # CISC source:
    #     lea $s0, arr+8
    # template expansion under test:
    la    $s0, arr+8
    # verify (ordinary MIPS, not part of the template)
    lw    $a0, 0($s0)
    # check: lea RM  (label+offset -> arr[2])
    li    $a1, 300
    la    $a2, n012
    jal   check


    # ======================================================================
    #  ARITHMETIC
    # ======================================================================

    # ---- add RM --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 5
    sw    $s5, var_a
    li    $s0, 10
    # CISC source:
    #     add $s0, var_a
    # template expansion under test:
    lw    $t9, var_a
    addu  $s0, $s0, $t9
    # check: add RM  (result)
    move  $a0, $s0
    li    $a1, 15
    la    $a2, n013
    jal   check
    # check: add RM  (memory unchanged)
    lw    $a0, var_a
    li    $a1, 5
    la    $a2, n014
    jal   check

    # ---- add MR  (the example from the issue diagram) ------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 5
    sw    $s5, sum
    li    $t2, 10
    # CISC source:
    #     add sum, $t2
    # template expansion under test:
    lw    $t9, sum
    addu  $t9, $t9, $t2
    sw    $t9, sum
    # check: add MR  (result)
    lw    $a0, sum
    li    $a1, 15
    la    $a2, n015
    jal   check
    # check: add MR  (register unchanged)
    move  $a0, $t2
    li    $a1, 10
    la    $a2, n016
    jal   check

    # ---- add MI --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 5
    sw    $s5, var_a
    # CISC source:
    #     add var_a, 7
    # template expansion under test:
    lw    $t9, var_a
    addiu $t9, $t9, 7
    sw    $t9, var_a
    # check: add MI  (positive)
    lw    $a0, var_a
    li    $a1, 12
    la    $a2, n017
    jal   check

    # ---- add MI  negative immediate ------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 5
    sw    $s5, var_a
    # CISC source:
    #     add var_a, -20
    # template expansion under test:
    lw    $t9, var_a
    addiu $t9, $t9, -20
    sw    $t9, var_a
    # check: add MI  (negative)
    lw    $a0, var_a
    li    $a1, -15
    la    $a2, n018
    jal   check

    # ---- sub RM --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 3
    sw    $s5, var_a
    li    $s0, 10
    # CISC source:
    #     sub $s0, var_a
    # template expansion under test:
    lw    $t9, var_a
    subu  $s0, $s0, $t9
    # check: sub RM  (10 - 3)
    move  $a0, $s0
    li    $a1, 7
    la    $a2, n019
    jal   check
    # check: sub RM  (memory unchanged)
    lw    $a0, var_a
    li    $a1, 3
    la    $a2, n020
    jal   check

    # ---- sub MR  (operand order: memory - register) --------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 3
    sw    $s5, var_a
    li    $s0, 10
    # CISC source:
    #     sub var_a, $s0
    # template expansion under test:
    lw    $t9, var_a
    subu  $t9, $t9, $s0
    sw    $t9, var_a
    # check: sub MR  (3 - 10)
    lw    $a0, var_a
    li    $a1, -7
    la    $a2, n021
    jal   check
    # check: sub MR  (register unchanged)
    move  $a0, $s0
    li    $a1, 10
    la    $a2, n022
    jal   check

    # ---- sub MI  (uses the MARS pseudo-instruction subi - see note in data.cmh) ---
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 10
    sw    $s5, var_a
    # CISC source:
    #     sub var_a, 4
    # template expansion under test:
    lw    $t9, var_a
    subi  $t9, $t9, 4
    sw    $t9, var_a
    # check: sub MI  (10 - 4)
    lw    $a0, var_a
    li    $a1, 6
    la    $a2, n023
    jal   check

    # ---- inc M ---------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 9
    sw    $s5, var_a
    # CISC source:
    #     inc var_a
    # template expansion under test:
    lw    $t9, var_a
    addiu $t9, $t9, 1
    sw    $t9, var_a
    # check: inc M
    lw    $a0, var_a
    li    $a1, 10
    la    $a2, n024
    jal   check

    # ---- dec M ---------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 9
    sw    $s5, var_a
    # CISC source:
    #     dec var_a
    # template expansion under test:
    lw    $t9, var_a
    addiu $t9, $t9, -1
    sw    $t9, var_a
    # check: dec M
    lw    $a0, var_a
    li    $a1, 8
    la    $a2, n025
    jal   check

    # ---- inc R ---------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    # CISC source:
    #     inc $s0
    # template expansion under test:
    addiu $s0, $s0, 1
    # check: inc R
    move  $a0, $s0
    li    $a1, 10
    la    $a2, n026
    jal   check

    # ---- dec R ---------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    # CISC source:
    #     dec $s0
    # template expansion under test:
    addiu $s0, $s0, -1
    # check: dec R
    move  $a0, $s0
    li    $a1, 8
    la    $a2, n027
    jal   check

    # ---- dec R  below zero ---------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 0
    # CISC source:
    #     dec $s0
    # template expansion under test:
    addiu $s0, $s0, -1
    # check: dec R  (0 -> -1)
    move  $a0, $s0
    li    $a1, -1
    la    $a2, n028
    jal   check


    # ======================================================================
    #  COMPARE   (cmp leaves  op1 - op2  in $t8)
    # ======================================================================

    # ---- cmp RR  (equal) -----------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 5
    li    $s1, 5
    # CISC source:
    #     cmp $s0, $s1        # 5 vs 5
    # template expansion under test:
    subu  $t8, $s0, $s1
    # check: cmp RR  (equal: 5 vs 5)
    move  $a0, $t8
    li    $a1, 0
    la    $a2, n029
    jal   check

    # ---- cmp RR  (greater) ---------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    li    $s1, 4
    # CISC source:
    #     cmp $s0, $s1        # 9 vs 4
    # template expansion under test:
    subu  $t8, $s0, $s1
    # check: cmp RR  (greater: 9 vs 4)
    move  $a0, $t8
    li    $a1, 5
    la    $a2, n030
    jal   check

    # ---- cmp RR  (less) ------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 4
    li    $s1, 9
    # CISC source:
    #     cmp $s0, $s1        # 4 vs 9
    # template expansion under test:
    subu  $t8, $s0, $s1
    # check: cmp RR  (less: 4 vs 9)
    move  $a0, $t8
    li    $a1, -5
    la    $a2, n031
    jal   check

    # ---- cmp RM --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 3
    sw    $s5, var_a
    li    $s0, 10
    # CISC source:
    #     cmp $s0, var_a
    # template expansion under test:
    lw    $t9, var_a
    subu  $t8, $s0, $t9
    # check: cmp RM  (10 vs mem 3)
    move  $a0, $t8
    li    $a1, 7
    la    $a2, n032
    jal   check
    # check: cmp RM  (memory unchanged)
    lw    $a0, var_a
    li    $a1, 3
    la    $a2, n033
    jal   check

    # ---- cmp RI --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 10
    # CISC source:
    #     cmp $s0, 25
    # template expansion under test:
    li    $t9, 25
    subu  $t8, $s0, $t9
    # check: cmp RI  (10 vs 25)
    move  $a0, $t8
    li    $a1, -15
    la    $a2, n034
    jal   check

    # ---- cmp RI  with 0 ------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 10
    # CISC source:
    #     cmp $s0, 0
    # template expansion under test:
    li    $t9, 0
    subu  $t8, $s0, $t9
    # check: cmp RI  (10 vs 0)
    move  $a0, $t8
    li    $a1, 10
    la    $a2, n035
    jal   check


    # ======================================================================
    #  JUMPS   (each conditional jump is tried for  a<b , a==b , a>b)
    # ======================================================================

    # ---- jz L  ->  beqz $t8, L      (less: 3 vs 7, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 3
    li    $s1, 7
    # CISC source:   cmp $s0, $s1   then   jz L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    beqz  $t8, jz_less_taken   # jz L
    j     jz_less_done                   # scaffolding
jz_less_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jz_less_done:
    # check: jz  L  (less: 3 vs 7)
    li    $a1, 0
    la    $a2, n036
    jal   check

    # ---- jz L  ->  beqz $t8, L      (equal: 5 vs 5, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 5
    li    $s1, 5
    # CISC source:   cmp $s0, $s1   then   jz L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    beqz  $t8, jz_equal_taken   # jz L
    j     jz_equal_done                   # scaffolding
jz_equal_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jz_equal_done:
    # check: jz  L  (equal: 5 vs 5)
    li    $a1, 1
    la    $a2, n037
    jal   check

    # ---- jz L  ->  beqz $t8, L      (greater: 9 vs 4, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    li    $s1, 4
    # CISC source:   cmp $s0, $s1   then   jz L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    beqz  $t8, jz_greater_taken   # jz L
    j     jz_greater_done                   # scaffolding
jz_greater_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jz_greater_done:
    # check: jz  L  (greater: 9 vs 4)
    li    $a1, 0
    la    $a2, n038
    jal   check

    # ---- jnz L  ->  bnez $t8, L      (less: 3 vs 7, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 3
    li    $s1, 7
    # CISC source:   cmp $s0, $s1   then   jnz L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bnez  $t8, jnz_less_taken   # jnz L
    j     jnz_less_done                   # scaffolding
jnz_less_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jnz_less_done:
    # check: jnz L  (less: 3 vs 7)
    li    $a1, 1
    la    $a2, n039
    jal   check

    # ---- jnz L  ->  bnez $t8, L      (equal: 5 vs 5, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 5
    li    $s1, 5
    # CISC source:   cmp $s0, $s1   then   jnz L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bnez  $t8, jnz_equal_taken   # jnz L
    j     jnz_equal_done                   # scaffolding
jnz_equal_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jnz_equal_done:
    # check: jnz L  (equal: 5 vs 5)
    li    $a1, 0
    la    $a2, n040
    jal   check

    # ---- jnz L  ->  bnez $t8, L      (greater: 9 vs 4, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    li    $s1, 4
    # CISC source:   cmp $s0, $s1   then   jnz L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bnez  $t8, jnz_greater_taken   # jnz L
    j     jnz_greater_done                   # scaffolding
jnz_greater_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jnz_greater_done:
    # check: jnz L  (greater: 9 vs 4)
    li    $a1, 1
    la    $a2, n041
    jal   check

    # ---- jl L  ->  bltz $t8, L      (less: 3 vs 7, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 3
    li    $s1, 7
    # CISC source:   cmp $s0, $s1   then   jl L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bltz  $t8, jl_less_taken   # jl L
    j     jl_less_done                   # scaffolding
jl_less_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jl_less_done:
    # check: jl  L  (less: 3 vs 7)
    li    $a1, 1
    la    $a2, n042
    jal   check

    # ---- jl L  ->  bltz $t8, L      (equal: 5 vs 5, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 5
    li    $s1, 5
    # CISC source:   cmp $s0, $s1   then   jl L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bltz  $t8, jl_equal_taken   # jl L
    j     jl_equal_done                   # scaffolding
jl_equal_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jl_equal_done:
    # check: jl  L  (equal: 5 vs 5)
    li    $a1, 0
    la    $a2, n043
    jal   check

    # ---- jl L  ->  bltz $t8, L      (greater: 9 vs 4, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    li    $s1, 4
    # CISC source:   cmp $s0, $s1   then   jl L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bltz  $t8, jl_greater_taken   # jl L
    j     jl_greater_done                   # scaffolding
jl_greater_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jl_greater_done:
    # check: jl  L  (greater: 9 vs 4)
    li    $a1, 0
    la    $a2, n044
    jal   check

    # ---- jg L  ->  bgtz $t8, L      (less: 3 vs 7, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 3
    li    $s1, 7
    # CISC source:   cmp $s0, $s1   then   jg L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bgtz  $t8, jg_less_taken   # jg L
    j     jg_less_done                   # scaffolding
jg_less_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jg_less_done:
    # check: jg  L  (less: 3 vs 7)
    li    $a1, 0
    la    $a2, n045
    jal   check

    # ---- jg L  ->  bgtz $t8, L      (equal: 5 vs 5, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 5
    li    $s1, 5
    # CISC source:   cmp $s0, $s1   then   jg L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bgtz  $t8, jg_equal_taken   # jg L
    j     jg_equal_done                   # scaffolding
jg_equal_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jg_equal_done:
    # check: jg  L  (equal: 5 vs 5)
    li    $a1, 0
    la    $a2, n046
    jal   check

    # ---- jg L  ->  bgtz $t8, L      (greater: 9 vs 4, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    li    $s1, 4
    # CISC source:   cmp $s0, $s1   then   jg L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bgtz  $t8, jg_greater_taken   # jg L
    j     jg_greater_done                   # scaffolding
jg_greater_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jg_greater_done:
    # check: jg  L  (greater: 9 vs 4)
    li    $a1, 1
    la    $a2, n047
    jal   check

    # ---- jle L  ->  blez $t8, L      (less: 3 vs 7, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 3
    li    $s1, 7
    # CISC source:   cmp $s0, $s1   then   jle L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    blez  $t8, jle_less_taken   # jle L
    j     jle_less_done                   # scaffolding
jle_less_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jle_less_done:
    # check: jle L  (less: 3 vs 7)
    li    $a1, 1
    la    $a2, n048
    jal   check

    # ---- jle L  ->  blez $t8, L      (equal: 5 vs 5, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 5
    li    $s1, 5
    # CISC source:   cmp $s0, $s1   then   jle L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    blez  $t8, jle_equal_taken   # jle L
    j     jle_equal_done                   # scaffolding
jle_equal_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jle_equal_done:
    # check: jle L  (equal: 5 vs 5)
    li    $a1, 1
    la    $a2, n049
    jal   check

    # ---- jle L  ->  blez $t8, L      (greater: 9 vs 4, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    li    $s1, 4
    # CISC source:   cmp $s0, $s1   then   jle L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    blez  $t8, jle_greater_taken   # jle L
    j     jle_greater_done                   # scaffolding
jle_greater_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jle_greater_done:
    # check: jle L  (greater: 9 vs 4)
    li    $a1, 0
    la    $a2, n050
    jal   check

    # ---- jge L  ->  bgez $t8, L      (less: 3 vs 7, expect not taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 3
    li    $s1, 7
    # CISC source:   cmp $s0, $s1   then   jge L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bgez  $t8, jge_less_taken   # jge L
    j     jge_less_done                   # scaffolding
jge_less_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jge_less_done:
    # check: jge L  (less: 3 vs 7)
    li    $a1, 0
    la    $a2, n051
    jal   check

    # ---- jge L  ->  bgez $t8, L      (equal: 5 vs 5, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 5
    li    $s1, 5
    # CISC source:   cmp $s0, $s1   then   jge L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bgez  $t8, jge_equal_taken   # jge L
    j     jge_equal_done                   # scaffolding
jge_equal_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jge_equal_done:
    # check: jge L  (equal: 5 vs 5)
    li    $a1, 1
    la    $a2, n052
    jal   check

    # ---- jge L  ->  bgez $t8, L      (greater: 9 vs 4, expect taken) --------
    # setup (ordinary MIPS, not part of the template)
    li    $s0, 9
    li    $s1, 4
    # CISC source:   cmp $s0, $s1   then   jge L
    # template expansion under test:
    subu  $t8, $s0, $s1       # cmp RR
    li    $a0, 0                # scaffolding: 0 = not taken
    bgez  $t8, jge_greater_taken   # jge L
    j     jge_greater_done                   # scaffolding
jge_greater_taken:
    li    $a0, 1                # scaffolding: 1 = taken
jge_greater_done:
    # check: jge L  (greater: 9 vs 4)
    li    $a1, 1
    la    $a2, n053
    jal   check

    # ---- jmp L  ->  j %0 -----------------------------------------------------
    # CISC source:
    #     jmp jmp_target
    # template expansion under test:
    li    $a0, 1
    j     jmp_target
    li    $a0, 0     # must be skipped
jmp_target:
    # check: jmp L  (instruction after the jump is skipped)
    li    $a1, 1
    la    $a2, n054
    jal   check


    # ======================================================================
    #  LOGIC (extra)   s0 = 12 (1100b), var_a = 10 (1010b)
    # ======================================================================

    # ---- and RM --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 10
    sw    $s5, var_a
    li    $s0, 12
    # CISC source:
    #     and $s0, var_a
    # template expansion under test:
    lw    $t9, var_a
    and   $s0, $s0, $t9
    # check: and RM  (12 and 10)
    move  $a0, $s0
    li    $a1, 8
    la    $a2, n055
    jal   check

    # ---- and MR --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 10
    sw    $s5, var_a
    li    $s0, 12
    # CISC source:
    #     and var_a, $s0
    # template expansion under test:
    lw    $t9, var_a
    and   $t9, $t9, $s0
    sw    $t9, var_a
    # check: and MR  (10 and 12)
    lw    $a0, var_a
    li    $a1, 8
    la    $a2, n056
    jal   check

    # ---- or RM ---------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 10
    sw    $s5, var_a
    li    $s0, 12
    # CISC source:
    #     or $s0, var_a
    # template expansion under test:
    lw    $t9, var_a
    or    $s0, $s0, $t9
    # check: or  RM  (12 or 10)
    move  $a0, $s0
    li    $a1, 14
    la    $a2, n057
    jal   check

    # ---- or MR ---------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 10
    sw    $s5, var_a
    li    $s0, 12
    # CISC source:
    #     or var_a, $s0
    # template expansion under test:
    lw    $t9, var_a
    or    $t9, $t9, $s0
    sw    $t9, var_a
    # check: or  MR  (10 or 12)
    lw    $a0, var_a
    li    $a1, 14
    la    $a2, n058
    jal   check

    # ---- xor RM --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 10
    sw    $s5, var_a
    li    $s0, 12
    # CISC source:
    #     xor $s0, var_a
    # template expansion under test:
    lw    $t9, var_a
    xor   $s0, $s0, $t9
    # check: xor RM  (12 xor 10)
    move  $a0, $s0
    li    $a1, 6
    la    $a2, n059
    jal   check

    # ---- xor MR --------------------------------------------------------------
    # setup (ordinary MIPS, not part of the template)
    li    $s5, 10
    sw    $s5, var_a
    li    $s0, 12
    # CISC source:
    #     xor var_a, $s0
    # template expansion under test:
    lw    $t9, var_a
    xor   $t9, $t9, $s0
    sw    $t9, var_a
    # check: xor MR  (10 xor 12)
    lw    $a0, var_a
    li    $a1, 6
    la    $a2, n060
    jal   check


    # ======================================================================
    #  INTEGRATION: a loop that sums 1..10 using several templates together
    # ======================================================================

    # CISC source:
    #       mov  total, 0        ; mov MI
    #       mov  $s0, 1          ; mov RI
    #   loop_sum:
    #       add  total, $s0      ; add MR
    #       inc  $s0             ; inc R
    #       cmp  $s0, 10         ; cmp RI
    #       jle  loop_sum        ; jle L
    # template expansion under test:
    li    $t9, 0
    sw    $t9, total
    li    $s0, 1
loop_sum:
    lw    $t9, total
    addu  $t9, $t9, $s0
    sw    $t9, total
    addiu $s0, $s0, 1
    li    $t9, 10
    subu  $t8, $s0, $t9
    blez  $t8, loop_sum
    # check: loop: total = 1+2+...+10
    lw    $a0, total
    li    $a1, 55
    la    $a2, n061
    jal   check
    # check: loop: counter ends at 11
    move  $a0, $s0
    li    $a1, 11
    la    $a2, n062
    jal   check

    # ---- summary ------------------------------------------------------
    li   $v0, 4
    la   $a0, msg_sum1
    syscall
    li   $v0, 1
    move $a0, $s7
    syscall
    li   $v0, 4
    la   $a0, msg_sum2
    syscall
    li   $v0, 1
    move $a0, $s6
    syscall
    li   $v0, 4
    la   $a0, msg_nl
    syscall
    li   $v0, 10                 # exit
    syscall

# ----------------------------------------------------------------------
# check:  $a0 = actual value, $a1 = expected value, $a2 = address of name
# ----------------------------------------------------------------------
check:
    addiu $s7, $s7, 1            # one more check run
    move $t0, $a0
    move $t1, $a1
    bne  $t0, $t1, check_fail
    li   $v0, 4
    la   $a0, msg_pass
    syscall
    li   $v0, 4
    move $a0, $a2
    syscall
    j    check_end
check_fail:
    addiu $s6, $s6, 1            # one more failure
    li   $v0, 4
    la   $a0, msg_fail
    syscall
    li   $v0, 4
    move $a0, $a2
    syscall
    li   $v0, 4
    la   $a0, msg_got
    syscall
    li   $v0, 1
    move $a0, $t0
    syscall
    li   $v0, 4
    la   $a0, msg_exp
    syscall
    li   $v0, 1
    move $a0, $t1
    syscall
    li   $v0, 4
    la   $a0, msg_close
    syscall
check_end:
    li   $v0, 4
    la   $a0, msg_nl
    syscall
    jr   $ra
