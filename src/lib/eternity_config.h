#ifndef ETERNITY_CONFIG_H
#define ETERNITY_CONFIG_H
#include <Eina.h>

typedef struct
{
   const char *label;
   const char *zone;
} Eternity_Clock_Config;

typedef struct
{
   int version, width, height;
   int analogue;
   int hour12;
   int world_view, alarms_view;
   int timer_seconds;
   double alarm_deadline, scheduled_deadline;
   int scheduled_hour, scheduled_minute;
   const char *theme;
   Eina_List *clocks;
} Eternity_Config;

Eina_Bool
eternity_config_init(void);
void
eternity_config_shutdown(void);
Eternity_Config *
eternity_config_load(void);
Eina_Bool
eternity_config_save(const Eternity_Config *config);
void
eternity_config_free(Eternity_Config *config);
Eternity_Clock_Config *
eternity_config_clock_add(Eternity_Config *config, const char *label, const char *zone);
void
eternity_config_clock_remove(Eternity_Config *config, Eternity_Clock_Config *clock);
#endif
