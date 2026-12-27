#ifndef _SETJMP_H
#define _SETJMP_H
typedef int jmp_buf[4];
/* A function of Acorn's library, which may change every register */
#ifndef _ACORN
#define _ACORN __attribute__((no_callee_saved_registers))
#endif
int setjmp(jmp_buf) _ACORN;
void longjmp(jmp_buf, int) _ACORN;
#endif
