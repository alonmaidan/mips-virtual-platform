main:   addi $s0, $zero, 0x100    # array base = 0x100
        addi $t0, $zero, 10
        sw   $t0, 0($s0)          # A[0] = 10
        addi $t0, $zero, 20
        sw   $t0, 4($s0)          # A[1] = 20
        addi $t0, $zero, -5
        sw   $t0, 8($s0)          # A[2] = -5
        addi $t0, $zero, 7
        sw   $t0, 12($s0)         # A[3] = 7
        add  $a0, $s0, $zero      # a0 = &A[0]
        addi $a1, $zero, 4        # a1 = 4
        jal  sum_array            # v0 = sum(A)
        add  $s1, $v0, $zero      # s1 = 32
        sw   $s1, 16($s0)         # A[4] = 32
        lw   $s2, 16($s0)         # s2 = 32 (read back)
        lw   $s3, -4($a0)         # s3 = A[3] = 7 (negative offset)
        addi $v0, $zero, 10
        syscall
sum_array:                        # v0 = a0[0] + ... + a0[a1-1]
        addi $v0, $zero, 0
sa_loop: beq $a1, $zero, sa_done
        lw   $t1, 0($a0)
        add  $v0, $v0, $t1
        addi $a0, $a0, 4
        addi $a1, $a1, -1
        j    sa_loop
sa_done: jr  $ra
