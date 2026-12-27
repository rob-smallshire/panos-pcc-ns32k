/*
 * Called at the start of main(), if that was compiled with --ieee. The library then gives infinities where it otherwise
 * gives HUGE_VAL, the largest number.
 */
extern int _ieee;

void __ieee_start(void)
{
	_ieee = 1;
}
