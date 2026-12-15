/* Standard 3DSX loader parameter block; also valid as native CIA entry. */
.syntax unified
.arm
.section .text._start,"ax",%progbits
.global _start
.type _start,%function
_start:
    b .Lboot
    .ascii "_prm"
.global pq_service_list
pq_service_list: .word 0
.global pq_apt_id
pq_apt_id: .word 0x300
    .word 0x100000
    .word 0x100000
.global pq_arglist
pq_arglist: .word 0
.global pq_runflags
pq_runflags: .word 0
/* The HBL entry stack can be only one mapped page. Do not rely on it
 * for the C runtime. The loader maps the following private stack in BSS.
 * No return is expected from pq_main (the runtime owns its main loop). */
.Lboot:
    ldr sp, =pq_stack_top
    b pq_main
    .ltorg
.size _start, .-_start

.section .bss.pq_stack,"aw",%nobits
.balign 16
.global pq_stack_bottom
pq_stack_bottom:
    .space 0x10000
.global pq_stack_top
pq_stack_top:
    /* Keep the top address strictly within the loaded data segment. */
    .space 16

