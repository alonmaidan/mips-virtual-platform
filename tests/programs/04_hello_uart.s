main:   lui  $s0, 0x1000          # s0 = UART base 0x10000000
        addi $a0, $zero, 72       # 'H'
        jal  putc
        addi $a0, $zero, 101      # 'e'
        jal  putc
        addi $a0, $zero, 108      # 'l'
        jal  putc
        addi $a0, $zero, 108      # 'l'
        jal  putc
        addi $a0, $zero, 111      # 'o'
        jal  putc
        addi $a0, $zero, 10       # '\n'
        jal  putc
        addi $v0, $zero, 10
        syscall
putc:   lw   $t0, 4($s0)          # t0 = UART STATUS
        andi $t0, $t0, 1          # TX ready?
        beq  $t0, $zero, putc     # busy-wait (polling)
        sw   $a0, 0($s0)          # TXDATA = a0
        jr   $ra
