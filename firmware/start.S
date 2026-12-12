.syntax unified
.thumb
.section .vectors,"a"
.word 0x20020000, reset
.rept 9
.word trap
.endr
.word vPortSVCHandler, trap, 0, xPortPendSVHandler, xPortSysTickHandler
.rept 82
.word trap
.endr
.text
.thumb_func
trap: b trap
