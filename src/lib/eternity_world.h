#ifndef ETERNITY_WORLD_H
#define ETERNITY_WORLD_H
#include <Elementary.h>
#include <time.h>
void
eternity_world_sun_position(time_t now, double *latitude, double *longitude);
double
eternity_world_illumination(double latitude, double longitude, double sun_lat, double sun_lon);
Eina_Bool
eternity_world_location_get(const char *zone, double *latitude, double *longitude);
Evas_Object *
eternity_world_add(Evas_Object *parent, const char *theme, const char *zone);
void
eternity_world_update(Evas_Object *object, time_t now);
#endif
