/* Minimal freestanding C99 declarations for this ARM11 build. */
#ifndef PQ_FREESTANDING_STDDEF_H
#define PQ_FREESTANDING_STDDEF_H
typedef __SIZE_TYPE__ size_t;
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#define NULL ((void *)0)
#define offsetof(type, member) __builtin_offsetof(type, member)
#endif
