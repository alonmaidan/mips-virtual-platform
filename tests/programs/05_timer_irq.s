        j    main                 # 0x00: skip over the handler
        nop                       # padding (0x04)
        nop                       # padding (0x08)
        nop                       # padding (0x0c)
        nop                       # padding (0x10)
        nop                       # padding (0x14)
        nop                       # padding (0x18)
        nop                       # padding (0x1c)
        nop                       # padding (0x20)
        nop                       # padding (0x24)
        nop                       # padding (0x28)
        nop                       # padding (0x2c)
        nop                       # padding (0x30)
        nop                       # padding (0x34)
        nop                       # padding (0x38)
        nop                       # padding (0x3c)
        nop                       # padding (0x40)
        nop                       # padding (0x44)
        nop                       # padding (0x48)
        nop                       # padding (0x4c)
        nop                       # padding (0x50)
        nop                       # padding (0x54)
        nop                       # padding (0x58)
        nop                       # padding (0x5c)
        nop                       # padding (0x60)
        nop                       # padding (0x64)
        nop                       # padding (0x68)
        nop                       # padding (0x6c)
        nop                       # padding (0x70)
        nop                       # padding (0x74)
        nop                       # padding (0x78)
        nop                       # padding (0x7c)
handler:                          # 0x80: interrupt vector
        lui  $k0, 0x1000          # k0 = UART base
        addi $k1, $zero, 84       # 'T'
        sw   $k1, 0($k0)          # print 'T'
        addi $s0, $s0, 1          # ticks++
        ori  $k0, $k0, 0x100c     # k0 = TIMER STATUS (0x1000100c)
        addi $k1, $zero, 1
        sw   $k1, 0($k0)          # write-1-to-clear -> irq line drops
        eret                      # PC = EPC, EXL = 0
main:   lui  $t0, 0x1000
        ori  $t0, $t0, 0x1000     # t0 = TIMER base 0x10001000
        addi $t1, $zero, 20
        sw   $t1, 4($t0)          # PERIOD = 20
        addi $t1, $zero, 3
        sw   $t1, 0($t0)          # CTRL = EN | IRQ_EN
        addi $t1, $zero, 1
        mtc0 $t1, $12             # Status.IE = 1
        addi $t2, $zero, 3
wait:   bne  $s0, $t2, wait       # spin until 3 interrupts
        mtc0 $zero, $12           # Status.IE = 0
        lui  $t0, 0x1000
        addi $t1, $zero, 10
        sw   $t1, 0($t0)          # print '\n'
        addi $v0, $zero, 10
        syscall
