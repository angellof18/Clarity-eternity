
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include <Elementary.h>
#include <Efreet.h>
#include <Ecore_File.h>

#include "eternity_compat.h"
#include "eternity_config.h"
#include "eternity_clock.h"

static void
_eternity_test_legacy_config_write(void)
{
   Eet_Data_Descriptor_Class klass;
   Eet_Data_Descriptor *legacy;
   Eternity_Config config;
   const char *path;
   Eet_File *file;

   EET_EINA_STREAM_DATA_DESCRIPTOR_CLASS_SET(&klass, Eternity_Config);

   legacy = eet_data_descriptor_stream_new(&klass);
#define LEGACY_FIELD(name, type)                                                                   \
   EET_DATA_DESCRIPTOR_ADD_BASIC(legacy, Eternity_Config, #name, name, type)
   LEGACY_FIELD(version, EET_T_INT);
   LEGACY_FIELD(width, EET_T_INT);
   LEGACY_FIELD(height, EET_T_INT);
   LEGACY_FIELD(theme, EET_T_STRING);
#undef LEGACY_FIELD
   config = (Eternity_Config){ .version = 1, .width = 550, .height = 650, .theme = "porcelain" };
   path = eina_slstr_printf("%s/eternity/eternity.cfg", efreet_config_home_get());
   file = eet_open(path, EET_FILE_MODE_WRITE);
   assert(file && eet_data_write(file, legacy, "config", &config, 1));
   assert(eet_close(file) == EET_ERROR_NONE);
   eet_data_descriptor_free(legacy);
}

static time_t
_eternity_test_local(int year, int month, int day, int hour, int minute, int dst)
{
   struct tm local = { .tm_year = year - 1900,
                       .tm_mon = month - 1,
                       .tm_mday = day,
                       .tm_hour = hour,
                       .tm_min = minute,
                       .tm_isdst = dst };

   return mktime(&local);
}

static void
_eternity_test_scheduled_times(void)
{
   time_t now, next;
   struct tm local;

   eternity_setenv("TZ", "UTC", 1);
   tzset();

   now = _eternity_test_local(2026, 12, 31, 23, 50, -1);
   assert(eternity_clock_alarm_next(now, 0, 5) == now + 15 * 60);

   now = _eternity_test_local(2026, 11, 16, 8, 30, -1);
   assert(eternity_clock_alarm_next(now, 8, 30) == now + 86400);
   assert(eternity_clock_alarm_next(now, 9, 0) == now + 1800);
   assert(eternity_clock_alarm_next(now, 24, 0) == (time_t)-1);
   eternity_setenv("TZ", "Europe/London", 1);
   tzset();

   now = _eternity_test_local(2026, 3, 28, 12, 0, -1);
   assert(eternity_clock_alarm_next(now, 7, 0) == now + 18 * 3600);

   now = _eternity_test_local(2026, 3, 29, 0, 30, 0);
   next = eternity_clock_alarm_next(now, 1, 30);

   assert(eternity_localtime(&next, &local) && local.tm_mday == 29 && local.tm_hour == 2
          && local.tm_min == 30);

   /* During the autumn repeated hour, use the second occurrence if the first passed. */
   now = _eternity_test_local(2026, 10, 25, 1, 45, 1);
   assert(eternity_clock_alarm_next(now, 1, 30) == _eternity_test_local(2026, 10, 25, 1, 30, 0));

   /* A summer alarm already passed must not become an hour-late alarm today. */
   now = _eternity_test_local(2026, 7, 1, 8, 45, 1);
   assert(eternity_clock_alarm_next(now, 8, 30) == _eternity_test_local(2026, 7, 2, 8, 30, 1));
   eternity_unsetenv("TZ");
   tzset();
}

int
main(void)
{
   Eternity_Config *config;
   Eternity_Clock_Config *clock;
   struct tm time;

   eina_init();
   eet_init();
   ecore_init();
   ecore_file_init();
   efreet_init();
   assert(eternity_config_init());

   config = calloc(1, sizeof(*config));
   config->version = 1;
   config->width = 510;
   config->height = 620;
   config->analogue = 1;
   config->world_view = 1;
   config->alarms_view = 1;
   config->timer_seconds = 125;
   config->alarm_deadline = 1800000000.5;
   config->scheduled_deadline = 1800000060;
   config->scheduled_hour = 7;
   config->scheduled_minute = 30;
   config->theme = strdup("porcelain");
   assert(!eternity_config_clock_add(config, "Invalid", "../../etc/passwd"));
   assert(!eternity_clock_zone_valid("zone.tab"));
   assert(!eternity_clock_zone_valid("Imaginary/City"));
   assert(eternity_config_clock_add(config, "London <&>", "Europe/London"));
   assert(eternity_config_clock_add(config, "UTC", "UTC"));
   assert(eternity_config_save(config));
   eternity_config_free(config);

   config = eternity_config_load();
   assert(config && config->width == 510 && config->height == 620);
   assert(!strcmp(config->theme, "porcelain"));
   assert(config->analogue == 1 && config->world_view == 1);
   assert(config->alarms_view == 1);
   assert(config->timer_seconds == 125 && config->alarm_deadline == 1800000000.5);
   assert(config->scheduled_deadline == 1800000060);
   assert(config->scheduled_hour == 7 && config->scheduled_minute == 30);
   assert(eina_list_count(config->clocks) == 2);

   clock = config->clocks->data;
   assert(!strcmp(clock->label, "London <&>"));
   assert(!strcmp(clock->zone, "Europe/London"));

   eternity_setenv("TZ", "UTC", 1);
   tzset();
   assert(eternity_clock_time_get("Europe/London", 1782907200, &time));
   assert(time.tm_hour == 13); /* July 1, 2026: British Summer Time. */
   assert(!strcmp(getenv("TZ"), "UTC"));
   eternity_unsetenv("TZ");
   tzset();
   assert(eternity_clock_time_get("UTC", 0, &time));
   assert(time.tm_hour == 0 && !getenv("TZ"));
   while (config->clocks)
      eternity_config_clock_remove(config, config->clocks->data);
   assert(eternity_config_save(config));
   eternity_config_free(config);

   config = eternity_config_load();
   assert(config && !config->clocks); /* An empty collection stays empty. */
   eternity_config_free(config);
   _eternity_test_legacy_config_write();

   config = eternity_config_load();
   assert(config && !config->analogue && !config->world_view && !config->clocks);
   assert(config->timer_seconds == 300 && config->alarm_deadline == 0);
   assert(config->scheduled_deadline == 0);
   assert(config->width == 550 && config->height == 650);
   assert(!strcmp(config->theme, "porcelain"));
   eternity_config_free(config);
   _eternity_test_scheduled_times();
   eternity_config_shutdown();
   efreet_shutdown();
   ecore_file_shutdown();
   ecore_shutdown();
   eet_shutdown();
   eina_shutdown();

   return 0;
}
