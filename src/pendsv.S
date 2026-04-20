.syntax unified
    .thumb

    .section .text
    .thumb_func
    .global pendsv_handler
pendsv_handler:
    /* disable interrupts during the switch */
    cpsid i

    /* get current task PSP — this is where the task's stack lives */
    mrs r0, psp

    /* if no current task yet, skip save path (first switch bootstrap) */
    ldr r1, =current_task
    ldr r2, [r1]
    cmp r2, #0
    beq pendsv_pick_next

    /* save callee saved registers onto task stack (hardware saved r0-r3,r12,lr,pc,xpsr) */
    subs r0, r0, #32
    str r4, [r0, #0]
    str r5, [r0, #4]
    str r6, [r0, #8]
    str r7, [r0, #12]
    mov r3, r8
    str r3, [r0, #16]
    mov r3, r9
    str r3, [r0, #20]
    mov r3, r10
    str r3, [r0, #24]
    mov r3, r11
    str r3, [r0, #28]

    /* save updated sp into current TCB — sp is the first member so [tcb] == sp */
    str r0, [r2]

pendsv_pick_next:
    /* call C scheduler to pick next task — returns next TCB pointer in r0 */
    sub sp, sp, #4
    mov r3, lr
    str r3, [sp, #0]
    bl scheduler_next
    ldr r3, [sp, #0]
    mov lr, r3
    add sp, sp, #4

    /* store new current_task */
    ldr r1, =current_task
    str r0, [r1]

    /* no runnable task — return to interrupted context */
    cmp r0, #0
    beq pendsv_exit

    /* load saved sp from new TCB */
    ldr r0, [r0]

    /* restore callee saved registers from new task stack */
    ldr r4, [r0, #0]
    ldr r5, [r0, #4]
    ldr r6, [r0, #8]
    ldr r7, [r0, #12]
    ldr r3, [r0, #16]
    mov r8, r3
    ldr r3, [r0, #20]
    mov r9, r3
    ldr r3, [r0, #24]
    mov r10, r3
    ldr r3, [r0, #28]
    mov r11, r3
    adds r0, r0, #32

    /* update PSP to new task stack */
    msr psp, r0

pendsv_exit:

    /* re-enable interrupts */
    cpsie i

    /* EXC_RETURN — hardware restores r0-r3,r12,lr,pc,xpsr from PSP */
    bx lr