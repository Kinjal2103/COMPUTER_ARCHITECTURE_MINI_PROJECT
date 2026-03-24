;Name: Kinjal Agarwal 
;RollNo: 2401CS95
;Declaration: This submission is my own work.

; Algorithm: GCD using subtraction.
; Expected for a=48, b=18: result=6.

        ldc 0x1000
        a2sp
        adj -4 ;(a,b)

        ; local0 = a, local1 = b
        ldc ainit
        ldnl 0
        stl 0

        ldc binit
        ldnl 0
        stl 1

gcdloop:
        ; d = a - b
        ldl 0
        ldl 1
        sub
        brz gcddone
        brlz aless

        ; a = a - b
        ldl 0
        ldl 1
        sub
        stl 0
        br gcdloop

aless:
        ; b = b - a
        ldl 1
        ldl 0
        sub
        stl 1
        br gcdloop

gcddone:
        ldl 0
        ldc result
        stnl 0
        HALT

ainit: data 48
binit: data 18
result: data 0
