/* A variable that is only declared, defined without a value, or both */
#include "testio.h"
int alone; extern int both; int both; int twice; int twice; static int own; int array[5]; extern int later;
int main(void) { alone = 1; both += 2; twice += 3; own += 4; array[4] = 5; show("sum", alone + both + twice + own + array[4] + array[0] + later); return 0; }
int later = 600;
