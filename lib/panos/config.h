/* PCC's configuration when it is itself built for Panos */
#define PACKAGE_NAME "Portable C Compiler"
#define PACKAGE_VERSION "1.2.0.DEVEL"
#define PACKAGE_STRING "Portable C Compiler 1.2.0.DEVEL"
#define PACKAGE_BUGREPORT ""
#define PCC_MAJOR 1
#define PCC_MINOR 2
#define PCC_MINORMINOR 0
#define TARGSTR "ns32k-acorn-panos"
#define VERSSTR "Portable C Compiler 1.2.0.DEVEL for ns32k-acorn-panos"
#define CROSS_COMPILING 1		/* or softfloat.c does its sums again on the FPU, which traps infinities */
#define HOST_LITTLE_ENDIAN 1
#define TARGET_LITTLE_ENDIAN 1
#define HAVE_MKSTEMP 1		/* not so, but it is only for the driver */
#define HAVE_SNPRINTF 1
#define HAVE_VSNPRINTF 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_SYS_TYPES_H 1
#define STDC_HEADERS 1
#define WCHAR_TYPE INT
#define WCHAR_SIZE 4
#define SIZEOF_INT_P 4
#define MEMCHUNKSZ 8184		/* with its header, two of the 4 KB units that malloc gets from Panos */
#define YYTEXT_POINTER 1
