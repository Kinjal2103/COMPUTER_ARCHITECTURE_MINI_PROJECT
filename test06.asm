;Name: Kinjal Agarwal 
;RollNo: 2401CS95
;Declaration: This submission is my own work.

; Test error handling 
; This is the sample test case given

label: 
label: ; duplicate label definition 
br nonesuch ; no such label 
ldc 08ge ; not a number 
ldc ; missing operand 
add 5 ; unexpected operand 
ldc 5, 6; extra on end of line 
0def: ; bogus label name 
fibble; bogus mnemonic 
0def ; bogus mnemonic 