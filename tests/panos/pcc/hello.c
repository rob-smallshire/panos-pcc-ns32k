/* Compiled on Panos by the command pcc, with its headers found in three places */
#include <stdio.h>
#include <sys/stat.h>
#include "greet.h"
#include "sub/depth.h"
#include "far.h"

int main(int argc, char **argv)
{
	int panos = argc;	/* not the name of a macro */

	printf("%s %d %d %d %d\n", GREETING, DEPTH, FAR, SIZE, DEBUG);
	printf("%.3f %s, %s\n", 22 / 7.0, argv[panos - 1], argv[0]);
	return S_ISDIR(S_IFDIR) ? 0 : 1;
}
