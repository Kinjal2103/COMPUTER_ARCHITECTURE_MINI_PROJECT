;Name: Kinjal Agarwal 
;RollNo: 2401CS95
;Declaration: This submission is my own work.

; Algorithm: Sum of first N natural numbers.
; Expected for n=5: result=15.
        ldc 0x1000
        a2sp
        adj -4 ;(local0->sum,local1->i,local2->n,result)

        ; load n into local2
        ldc n
        ldnl 0
        stl 2

        ; sum = 0 (local0), i = 1 (local1)
        ldc 0
        stl 0
        ldc 1
        stl 1

loop:   ; while i <= n
        ldl 1
        ldl 2
        sub
        brlz body
        brz body
        br done

body:   ; sum += i
        ldl 0
        ldl 1
        add
        stl 0

        ; i++
        ldl 1
        adc 1
        stl 1
        br loop

done:   ; store sum into result
        ldl 0
        ldc result
        stnl 0
        HALT

n:      data 5
result: data 0
