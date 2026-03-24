;Name: Kinjal Agarwal 
;RollNo: 2401CS95
;Declaration: This submission is my own work.

; Algorithm: Fibonacci (iterative).
; Expected for n=8: result=21.

        ldc 0x1000
        a2sp
        adj -8 ;(a,b,i,n)

        ; load n into local4
        ldc n
        ldnl 0
        stl 4

        ; a=0 (local0), b=1 (local1), i=2 (local2)
        ldc 0
        stl 0
        ldc 1
        stl 1
        ldc 2
        stl 2

        ; if n == 0 -> result = a
        ldl 4
        brz nzero

        ; if n == 1 -> result = b
        ldl 4
        adc -1
        brz none

fibloop:
        ; while i <= n
        ldl 2
        ldl 4
        sub
        brlz fibstep
        brz fibstep
        br fibdone

fibstep:
        ; temp = a + b (local3)
        ldl 0
        ldl 1
        add
        stl 3

        ; a = b
        ldl 1
        stl 0

        ; b = temp
        ldl 3
        stl 1

        ; i++
        ldl 2
        adc 1
        stl 2
        br fibloop

nzero:
        ldl 0
        ldc result
        stnl 0
        HALT

none:
        ldl 1
        ldc result
        stnl 0
        HALT

fibdone:
        ldl 1
        ldc result
        stnl 0
        HALT

n:      data 8
result: data 0
