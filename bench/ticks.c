/* The BBC Micro's TIME, for programs linked with Acorn's library, which has no clock() */
#include <panos.h>
long ticks(void)
{
	unsigned int block[2];

	OSWord(1, block);
	return (long)(block[0] & 0x7fffffff);
}
