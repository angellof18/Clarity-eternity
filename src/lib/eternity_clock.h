#ifndef ETERNITY_CLOCK_H
#define ETERNITY_CLOCK_H
#include <Eina.h>
#include <time.h>
#include <stdio.h>
FILE *
eternity_clock_zone_table_open(void);
Eina_Bool
eternity_clock_zone_valid(const char *zone);
Eina_Bool
eternity_clock_time_get(const char *zone, time_t now, struct tm *result);
time_t
eternity_clock_alarm_next(time_t now, int hour, int minute);
#endif
