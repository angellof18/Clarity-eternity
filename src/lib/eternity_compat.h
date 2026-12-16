#ifndef ETERNITY_COMPAT_H
#define ETERNITY_COMPAT_H

#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#ifdef _WIN32
# ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#  undef WIN32_LEAN_AND_MEAN
# else
#  include <windows.h>
# endif
#endif

static inline bool eternity_localtime(const time_t *timep, struct tm *result)
{
#ifdef _WIN32
  return localtime_s(result, timep) == 0;
#else
  return localtime_r(timep, result) != NULL;
#endif
}

static inline char *eternity_realpath(const char *path)
{
#ifdef _WIN32
  return _fullpath(NULL, path, 0);
#else
   return realpath(path, NULL);
#endif
}

static inline bool eternity_setenv(const char *name, const char *value, int overwrite)
{
#ifdef _WIN32
   if (overwrite)
     SetEnvironmentVariable(name, NULL);

   return SetEnvironmentVariable(name, value) != 0;
#else
   return setenv(name, value, overwrite) == 0;
#endif
}

static inline bool eternity_unsetenv(const char *name)
{
#ifdef _WIN32
   return SetEnvironmentVariable(name, NULL) != 0;
#else
   return unsetenv(name) == 0;
#endif
}

#endif
