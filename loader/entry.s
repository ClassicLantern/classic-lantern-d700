 .section .text.start,"ax"
 .global loader_entry
loader_entry:
 ldi:32 #loader_open,r12
 jmp @r12
