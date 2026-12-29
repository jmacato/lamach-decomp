/* Configuration of a 64-bit host for both versions of GCC. */
#define HOST_BITS_PER_CHAR 8
#define HOST_BITS_PER_SHORT 16
#define HOST_BITS_PER_INT 32
#define HOST_BITS_PER_LONG 64
#define HOST_BITS_PER_LONGLONG 64
/* The 32-bit hosts of 1996 had this size, and it changes the constants that GCC computes. */
#define HOST_BITS_PER_WIDE_INT 32
#define HOST_WIDE_INT int

#define FALSE 0
#define TRUE 1
#define SUCCESS_EXIT_CODE 0
#define FATAL_EXIT_CODE 33

#define POSIX
#define BSTRING
#define STDC_HEADERS 1
#define SYS_SIGLIST_DECLARED 1
#define TIME_WITH_SYS_TIME 1
#define HAVE_BCMP 1
#define HAVE_BCOPY 1
#define HAVE_BZERO 1
#define HAVE_GETRLIMIT 1
#define HAVE_INDEX 1
#define HAVE_KILL 1
#define HAVE_POPEN 1
#define HAVE_PUTENV 1
#define HAVE_RINDEX 1
#define HAVE_SETRLIMIT 1
#define HAVE_STRERROR 1
#define HAVE_SYSCONF 1
#define HAVE_VPRINTF 1
#define HAVE_FCNTL_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDDEF_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_STRINGS_H 1
#define HAVE_SYS_FILE_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_SYS_RESOURCE_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_TIMES_H 1
#define HAVE_TIME_H 1
#define HAVE_UNISTD_H 1

#include "tm.h"
