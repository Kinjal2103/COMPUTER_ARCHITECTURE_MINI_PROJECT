;Name: Kinjal Agarwal 
;RollNo: 2401CS95
;Declaration: This submission is my own work.

; Failure test: this file is intentionally invalid.
; It checks multiple diagnostics:
; 1) operand out of 24-bit signed range
; 2) SET used without label
; 3) undefined label in branch
; 4) unexpected operand for HALT

ldc 9000000
SET 10
br nowhere
HALT 1
