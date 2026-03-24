;Name: Kinjal Agarwal 
;RollNo: 2401CS95
;Declaration: This submission is my own work.
; Bubble Sort in SIMPLEX

;The output should be 1, 3, 4, 7 ,9

        ldc 0x1000     ; stack base
        a2sp
        adj -5         ; locals: n, j, v1, v2, addr
        ldc n          ; load number of elements
        ldnl 0
        stl 0          ; store n in local variable

outer:  ldl 0          ; load n
        adc -1
        stl 0          ; n = n - 1

        ldl 0          ; reload n
        brz done       ; if n == 0 stop

        ldc 0
        stl 1          ; j = 0

inner:  ldl 1
        ldl 0
        sub
        brlz cont
        br outer

cont:   ; load a[j]
        ldc array
        ldl 1
        add
        ldnl 0
        stl 2

        ; load a[j+1]
        ldc array
        ldl 1
        adc 1
        add
        ldnl 0
        stl 3

        ; compare a[j] and a[j+1]
        ldl 2
        ldl 3
        sub
        brlz noswap

        ; ---- swap ----

        ; addr = &array[j]
        ldc array
        ldl 1
        add
        stl 4

        ; array[j] = v2
        ldl 3
        ldl 4
        stnl 0

        ; addr = &array[j+1]
        ldc array
        ldl 1
        adc 1
        add
        stl 4

        ; array[j+1] = v1
        ldl 2
        ldl 4
        stnl 0

noswap: ldl 1
        adc 1
        stl 1          ; j++

        br inner

done:   HALT

; -------- data --------

n:      data 5

array:  data 9
        data 4
        data 7
        data 1
        data 3
