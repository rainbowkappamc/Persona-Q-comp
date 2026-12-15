/* Standard 3DSX loader parameter block; also valid as native CIA entry. */
.syntax unified
.arm
.section .text._start,"ax",%progbits
.global _start
.type _start,%function
_start:
    b pq_main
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
.size _start, .-_start
