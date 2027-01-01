/* Fixed configuration for the embedded build (replaces ./configure). */
#ifndef RFPS_CONFIG_H
#define RFPS_CONFIG_H
#define HAVE_FCNTL_H 1
#define HAVE_FORK 1
#define HAVE_GETGID 1
#define HAVE_GETPASS 1
#define HAVE_GETPWUID 1
#define HAVE_GETUID 1
#define HAVE_LIMITS_H 1
#define HAVE_PWD_H 1
#define HAVE_SETGID 1
#define HAVE_SETUID 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1
#define HAVE_WORKING_FORK 1
#define HAVE_ERASECHAR 1
#define HAVE_KILLCHAR 1
/* No SCOREFILE: the front end keeps the top ten.
 * No MASTER: no wizard mode.  No DUMP: no crash saves. */
#define NUMSCORES 10
#define NUMNAME "Ten"
/* The core runs with a chosen seed: Rogue seeds itself from time() + getpid(). */
#include <time.h>
#include <unistd.h>
time_t vt_time(time_t *t);
pid_t vt_getpid(void);
#endif
