
.syntax unified
.thumb

.section .vectors, "a"
.word _stack_top
.word reset_handler
.word nmi_handler
.word hardfault_handler
.word 0, 0, 0, 0, 0, 0, 0 // reserved on Cortex-M0+
.word svcall_handler
.word 0 // reserved
.word 0 // reserved
.word pendsv_handler
.word systick_handler


.section .text
.thumb_func
.global reset_handler

reset_handler:
    ldr r0, =_data_load
    ldr r1, =_data_start
    ldr r2, =_data_end
copy_data:
    cmp  r1, r2
    bge  zero_bss
    ldr  r3, [r0]
    adds  r0, r0, #4
    str  r3, [r1]
    adds  r1, r1, #4
    b    copy_data

zero_bss:
    ldr  r1, =_bss_start
    ldr  r2, =_bss_end
    movs r3, #0
zero_loop:
    cmp  r1, r2
    bge  call_main
    str  r3, [r1]
    adds  r1, r1, #4
    b    zero_loop
call_main:
    bl main

hang:
    b hang

.thumb_func
.global default_handler

default_handler:
    b default_handler

.weak nmi_handler
.thumb_set nmi_handler, default_handler

.weak hardfault_handler
.thumb_set hardfault_handler, default_handler

.weak svcall_handler
.thumb_set svcall_handler, default_handler

.weak pendsv_handler
.thumb_set pendsv_handler, default_handler

.weak systick_handler
.thumb_set systick_handler, default_handler
