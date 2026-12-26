int printf(const char *, ...);
int pcctest(void), acctest(void);

/* Acorn's format has no weak symbols, so these are ordinary ones.  An address from another module is true. */
int weak_variable __attribute__((weak)) = 5;
int weak_function(void) __attribute__((weak));
int weak_function(void) { return weak_variable + 1; }

int main(void)
{
	pcctest(); acctest();
	printf("weak %d %d\n", weak_variable, weak_function());
	printf("address %d %d %d\n", pcctest ? 1 : 2, !acctest ? 1 : 2, weak_function ? 1 : 2);
	return 0;
}
