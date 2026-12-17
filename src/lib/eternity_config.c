#include "eternity_config.h"
#include "eternity_intl.h"
#include "eternity_clock.h"
#include <Eet.h>
#include <Ecore_File.h>
#include <Efreet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Eet_Data_Descriptor *_eternity_config_descriptor, *_eternity_clock_descriptor;

static void
_eternity_config_string_free(const char *text)
{
   free((void *)text);
}

Eina_Bool
eternity_config_init(void)
{
   Eet_Data_Descriptor_Class klass;

   EET_EINA_STREAM_DATA_DESCRIPTOR_CLASS_SET(&klass, Eternity_Clock_Config);
   klass.func.str_alloc = strdup;
   klass.func.str_free = _eternity_config_string_free;

   _eternity_clock_descriptor = eet_data_descriptor_stream_new(&klass);
   if (!_eternity_clock_descriptor) return EINA_FALSE;

   EET_DATA_DESCRIPTOR_ADD_BASIC(_eternity_clock_descriptor, Eternity_Clock_Config, "label", label,
                                 EET_T_STRING);
   EET_DATA_DESCRIPTOR_ADD_BASIC(_eternity_clock_descriptor, Eternity_Clock_Config, "zone", zone,
                                 EET_T_STRING);
   EET_EINA_STREAM_DATA_DESCRIPTOR_CLASS_SET(&klass, Eternity_Config);
   klass.func.str_alloc = strdup;
   klass.func.str_free = _eternity_config_string_free;

   _eternity_config_descriptor = eet_data_descriptor_stream_new(&klass);
   if (!_eternity_config_descriptor)
      {
         eternity_config_shutdown();

         return EINA_FALSE;
      }
#define FIELD(name, type)                                                                          \
   EET_DATA_DESCRIPTOR_ADD_BASIC(_eternity_config_descriptor, Eternity_Config, #name, name, type)
   FIELD(version, EET_T_INT);
   FIELD(width, EET_T_INT);
   FIELD(height, EET_T_INT);
   FIELD(theme, EET_T_STRING);
   FIELD(analogue, EET_T_INT);
   FIELD(hour12, EET_T_INT);
   FIELD(world_view, EET_T_INT);
   FIELD(alarms_view, EET_T_INT);
   FIELD(timer_seconds, EET_T_INT);
   FIELD(alarm_deadline, EET_T_DOUBLE);
   FIELD(scheduled_deadline, EET_T_DOUBLE);
   FIELD(scheduled_hour, EET_T_INT);
   FIELD(scheduled_minute, EET_T_INT);
#undef FIELD
   EET_DATA_DESCRIPTOR_ADD_LIST(_eternity_config_descriptor, Eternity_Config, "clocks", clocks,
                                _eternity_clock_descriptor);

   return EINA_TRUE;
}

void
eternity_config_shutdown(void)
{
   if (_eternity_config_descriptor) eet_data_descriptor_free(_eternity_config_descriptor);
   if (_eternity_clock_descriptor) eet_data_descriptor_free(_eternity_clock_descriptor);

   _eternity_config_descriptor = _eternity_clock_descriptor = NULL;
}

Eternity_Clock_Config *
eternity_config_clock_add(Eternity_Config *config, const char *label, const char *zone)
{
   Eternity_Clock_Config *clock;

   if (!label || !label[0] || !eternity_clock_zone_valid(zone)) return NULL;

   clock = calloc(1, sizeof(*clock));
   if (!clock) return NULL;

   clock->label = strdup(label);
   clock->zone = strdup(zone);
   if (!clock->label || !clock->zone)
      {
         free((void *)clock->label);
         free((void *)clock->zone);
         free(clock);

         return NULL;
      }

   config->clocks = eina_list_append(config->clocks, clock);

   return clock;
}

void
eternity_config_clock_remove(Eternity_Config *config, Eternity_Clock_Config *clock)
{
   config->clocks = eina_list_remove(config->clocks, clock);
   free((void *)clock->label);
   free((void *)clock->zone);
   free(clock);
}

void
eternity_config_free(Eternity_Config *config)
{
   if (!config) return;

   while (config->clocks)
      eternity_config_clock_remove(config, config->clocks->data);
   free((void *)config->theme);
   free(config);
}

Eternity_Config *
eternity_config_load(void)
{
   const char *path = eina_slstr_printf("%s/eternity/eternity.cfg", efreet_config_home_get());
   Eet_File *file = eet_open(path, EET_FILE_MODE_READ);
   Eternity_Config *config = NULL;
   Eina_List *l, *next;
   Eternity_Clock_Config *clock;

   if (file)
      {
         config = eet_data_read(file, _eternity_config_descriptor, "config");
         eet_close(file);
      }

   if (config && config->version != 1)
      {
         eternity_config_free(config);

         config = NULL;
      }

   if (!config)
      {
         config = calloc(1, sizeof(*config));
         if (!config) return NULL;

         config->version = 1;
         config->analogue = 1;
         config->scheduled_hour = 7;
         config->width = 480;
         config->height = 640;
         config->theme = strdup("elaro-midnight");
         eternity_config_clock_add(config, _("Local time"), "local");
         eternity_config_clock_add(config, _("Coordinated Universal Time"), "UTC");
      }

   EINA_LIST_FOREACH_SAFE (config->clocks, l, next, clock)
      if (!clock->label || !clock->label[0] || !eternity_clock_zone_valid(clock->zone))
         eternity_config_clock_remove(config, clock);
   if (!config->theme ||
       (strcmp(config->theme, "porcelain") && strcmp(config->theme, "undertow") &&
        strcmp(config->theme, "voltage") && strcmp(config->theme, "elaro-midnight") && strcmp(config->theme, "clarity")))
     {
        free((void *)config->theme);
        config->theme = strdup("elaro-midnight");
     }
   if (config->timer_seconds < 1 || config->timer_seconds > 359999) config->timer_seconds = 300;
   if (!(config->alarm_deadline >= 0 && config->alarm_deadline < 32503680000.0))
      config->alarm_deadline = 0;
   if (config->scheduled_hour < 0 || config->scheduled_hour > 23) config->scheduled_hour = 7;
   if (config->scheduled_minute < 0 || config->scheduled_minute > 59) config->scheduled_minute = 0;
   if (!(config->scheduled_deadline >= 0 && config->scheduled_deadline < 32503680000.0))
      config->scheduled_deadline = 0;
   config->analogue = !!config->analogue;
   config->hour12 = !!config->hour12;
   config->world_view = !!config->world_view;
   config->alarms_view = !!config->alarms_view;
   if (config->width < 360 || config->width > 4096) config->width = 480;
   if (config->height < 300 || config->height > 4096) config->height = 640;

   return config;
}

Eina_Bool
eternity_config_save(const Eternity_Config *config)
{
   const char *dir = eina_slstr_printf("%s/eternity", efreet_config_home_get());
   const char *path;
   char *temp;
   int fd;
   Eet_File *file;
   Eina_Bool ok;

   if (!ecore_file_mkpath(dir)) return EINA_FALSE;

   path = eina_slstr_printf("%s/eternity.cfg", dir);
   temp = strdup(eina_slstr_printf("%s/.eternity-XXXXXX", dir));
   if (!temp) return EINA_FALSE;

   fd = mkstemp(temp);
   if (fd < 0)
      {
         free(temp);

         return EINA_FALSE;
      }

   close(fd);

   file = eet_open(temp, EET_FILE_MODE_WRITE);
   ok = EINA_FALSE;
   if (file)
      {
         ok = eet_data_write(file, _eternity_config_descriptor, "config", config, 1) > 0;
         if (eet_close(file) != EET_ERROR_NONE) ok = EINA_FALSE;
         if (ok) ok = rename(temp, path) == 0;
      }

   unlink(temp);
   free(temp);

   return ok;
}
