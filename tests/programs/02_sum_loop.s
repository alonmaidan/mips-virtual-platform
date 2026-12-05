        addi $t0, $zero, 0        # sum = 0
        addi $t1, $zero, 1        # i = 1
        addi $t2, $zero, 11       # limit
loop:   beq  $t1, $t2, done       # while (i != 11)
        add  $t0, $t0, $t1        #   sum += i
        addi $t1, $t1, 1          #   i++
        j    loop
done:   addi $v0, $zero, 10
        syscall                   # $t0 = 55
