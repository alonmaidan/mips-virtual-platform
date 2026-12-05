        addi $t0, $zero, 5        # $t0 = 5
        addi $t1, $zero, -3       # $t1 = -3 (sign-extended)
        add  $t2, $t0, $t1        # $t2 = 2
        sub  $t3, $t1, $t0        # $t3 = -8
        and  $t4, $t0, $t1        # $t4 = 5
        or   $t5, $t0, $t1        # $t5 = -3
        slt  $t6, $t1, $t0        # $t6 = 1  (-3 < 5, signed)
        slt  $t7, $t0, $t1        # $t7 = 0
        lui  $s0, 0x1234          # $s0 = 0x12340000
        ori  $s0, $s0, 0xabcd     # $s0 = 0x1234abcd (zero-extended)
        andi $s1, $t1, 0xff00     # $s1 = 0x0000ff00 (zero-extended)
        addi $zero, $zero, 7      # $zero must stay 0
        addi $v0, $zero, 10       # exit code for MARS
        syscall                   # halt
