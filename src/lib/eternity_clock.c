#include "eternity_compat.h"
#include "eternity_clock.h"
#include "eternity_build.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static const char *
_eternity_clock_zoneinfo_dir_get(void)
{
   const char *dir = getenv("ETERNITY_ZONEINFO_DIR");

   return dir && dir[0] == '/' ? dir : ETERNITY_DATA_DIR "/zoneinfo";
}

FILE *
eternity_clock_zone_table_open(void)
{
   char path[PATH_MAX];

   if (snprintf(path, sizeof(path), "%s/zone.tab", _eternity_clock_zoneinfo_dir_get())
       >= (int)sizeof(path)) return NULL;

   return fopen(path, "r");
}

static Eina_Bool
_eternity_clock_zone_path_get(const char *zone, char *path, size_t size)
{
   const char *p;
   FILE *file;
   char magic[4];
   Eina_Bool valid;

   if (!zone || !zone[0]) return EINA_FALSE;
   if (zone[0] == '/' || strstr(zone, "..")) return EINA_FALSE;

   for (p = zone; *p; p++)
      if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9')
            || strchr("/_-+", *p)))
         return EINA_FALSE;
   if (snprintf(path, size, "%s/%s", _eternity_clock_zoneinfo_dir_get(), zone) >= (int)size)
      return EINA_FALSE;
   file = fopen(path, "rb");

   if (!file) return EINA_FALSE;

   valid = fread(magic, 1, 4, file) == 4 && !memcmp(magic, "TZif", 4);
   fclose(file);

   return valid;
}

Eina_Bool
eternity_clock_zone_valid(const char *zone)
{
   char path[PATH_MAX];

   return zone && (!strcmp(zone, "local") ||
                   _eternity_clock_zone_path_get(zone, path, sizeof(path)));
}

Eina_Bool
eternity_clock_time_get(const char *zone, time_t now, struct tm *result)
{
   char tz[PATH_MAX + 1] = ":";
   const char *current;
   char *saved;
   Eina_Bool ok;

   /* TZ is process-wide. Call only from the UI thread, never a worker. */
   if (zone && !strcmp(zone, "local"))
     return eternity_localtime(&now, result) != EINA_FALSE;
   if (!_eternity_clock_zone_path_get(zone, tz + 1, sizeof(tz) - 1)) return EINA_FALSE;

   current = getenv("TZ");
   saved = current ? strdup(current) : NULL;
   if (current && !saved) return EINA_FALSE;
   if (!eternity_setenv("TZ", tz, 1))
      {
         free(saved);

         return EINA_FALSE;
      }

   tzset();

   ok = eternity_localtime(&now, result);
   if (saved) eternity_setenv("TZ", saved, 1);
   else eternity_unsetenv("TZ");
   tzset();
   free(saved);

   return ok;
}

/* The next occurrence of a local wall-clock time. Try both DST interpretations
 * so the second occurrence of a repeated hour is not skipped. Nonexistent
 * spring-forward times follow mktime's local calendar normalization. */
time_t
eternity_clock_alarm_next(time_t now, int hour, int minute)
{
   struct tm local;
   int day;
   struct tm calendar;
   time_t best, normalized;
   Eina_Bool exists;
   int dst;
   struct tm target, actual;
   time_t candidate;

   if (hour < 0 || hour > 23 || minute < 0 || minute > 59) return (time_t)-1;

   if (!eternity_localtime(&now, &local)) return (time_t)-1;

   for (day = 0; day < 3; day++)
      {
         calendar = local;
         calendar.tm_mday += day;
         calendar.tm_hour = 12;
         calendar.tm_min = calendar.tm_sec = 0;
         calendar.tm_isdst = -1;
         if (mktime(&calendar) == (time_t)-1) continue;

         best = (time_t)-1;
         normalized = (time_t)-1;
         exists = EINA_FALSE;

         for (dst = -1; dst <= 1; dst++)
            {
               target = calendar;
               target.tm_hour = hour;
               target.tm_min = minute;
               target.tm_sec = 0;
               target.tm_isdst = dst;

               candidate = mktime(&target);
               if (candidate == (time_t)-1 || !eternity_localtime(&candidate, &actual)) continue;
               if (actual.tm_year != calendar.tm_year || actual.tm_yday != calendar.tm_yday)
                  continue;
               if (actual.tm_hour == hour && actual.tm_min == minute)
                  {
                     exists = EINA_TRUE;
                     if (candidate > now && (best == (time_t)-1 || candidate < best))
                        best = candidate;
                  }
               else if (candidate > now && actual.tm_hour * 60 + actual.tm_min > hour * 60 + minute
                        && (normalized == (time_t)-1 || candidate < normalized))
                  normalized = candidate;
            }

         if (best != (time_t)-1) return best;
         if (!exists && normalized != (time_t)-1) return normalized;
      }

   return (time_t)-1;
}
