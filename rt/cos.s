# __rt_cos: cosine of $f12 (radians); result in $f0.
# cos(x) = sin(pi/2 - x): the steps of __rt_sin, with x = pi/2 - x after
# step 1. Same coefficients as __rt_sin.
# Measured in MARS: error below 3e-7 for |x| <= 1000.
# Changes $f0, $f12, $f30 and $t9.
__rt_cos:
    lui     $t9, 0x3E22             # 1/(2*pi)
    ori     $t9, $t9, 0xF983
    mtc1    $t9, $f30
    mul.s   $f30, $f12, $f30
    round.w.s $f30, $f30
    cvt.s.w $f30, $f30              # k = round(x / (2*pi))
    lui     $t9, 0x40C9             # 2*pi = hi + lo, hi = round(2*pi, 16, RZ)
    ori     $t9, $t9, 0x0F00
    mtc1    $t9, $f0
    mul.s   $f0, $f30, $f0
    sub.s   $f12, $f12, $f0
    lui     $t9, 0x38DA             # lo = round(2*pi - hi, SG, RN)
    ori     $t9, $t9, 0xA221
    mtc1    $t9, $f0
    mul.s   $f0, $f30, $f0
    sub.s   $f12, $f12, $f0         # x - k*2*pi, in [-pi, pi]
    lui     $t9, 0x3FC9             # pi/2
    ori     $t9, $t9, 0x0FDB
    mtc1    $t9, $f30
    sub.s   $f12, $f30, $f12        # cos(x) = sin(pi/2 - x)
    c.le.s  $f12, $f30
    bc1t    __rt_cos_low
    add.s   $f30, $f30, $f30
    sub.s   $f12, $f30, $f12        # x > pi/2: pi - x
    j       __rt_cos_poly
__rt_cos_low:
    neg.s   $f30, $f30
    c.lt.s  $f12, $f30
    bc1f    __rt_cos_poly
    add.s   $f30, $f30, $f30
    sub.s   $f12, $f30, $f12        # x < -pi/2: -pi - x
__rt_cos_poly:
    addiu   $sp, $sp, -4
    swc1    $f12, 0($sp)            # save x
    mul.s   $f12, $f12, $f12        # $f12 = x^2
    lui     $t9, 0x362E             # x^9: 2.60610341e-06
    ori     $t9, $t9, 0xE484
    mtc1    $t9, $f0
    mul.s   $f0, $f0, $f12
    lui     $t9, 0xB94F             # x^7: -0.000198097783
    ori     $t9, $t9, 0xB878
    mtc1    $t9, $f30
    add.s   $f0, $f0, $f30
    mul.s   $f0, $f0, $f12
    lui     $t9, 0x3C08             # x^5: 0.00833306927
    ori     $t9, $t9, 0x876D
    mtc1    $t9, $f30
    add.s   $f0, $f0, $f30
    mul.s   $f0, $f0, $f12
    lui     $t9, 0xBE2A             # x^3: -0.166666597
    ori     $t9, $t9, 0xAAA6
    mtc1    $t9, $f30
    add.s   $f0, $f0, $f30
    mul.s   $f0, $f0, $f12
    lui     $t9, 0x3F80             # x^1: 1
    mtc1    $t9, $f30
    add.s   $f0, $f0, $f30
    lwc1    $f12, 0($sp)
    addiu   $sp, $sp, 4
    mul.s   $f0, $f0, $f12          # x * P(x^2)
    jr      $ra