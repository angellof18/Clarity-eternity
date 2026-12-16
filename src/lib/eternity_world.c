
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#ifndef _WIN32
# include <unistd.h>
#endif

#include "eternity_compat.h"
#include "eternity_world.h"
#include "eternity_clock.h"
#include "eternity_intl.h"

#define ETERNITY_RAD (M_PI / 180.0)
#define ETERNITY_MAP_WIDTH 720
#define ETERNITY_MAP_HEIGHT 360

typedef struct
{
   Evas_Object *shade;
   time_t last_update;
   Eina_Bool updated;
} Eternity_World;

void
eternity_world_sun_position(time_t now, double *latitude, double *longitude)
{
   double days = (double)now / 86400.0 + 2440587.5 - 2451545.0;
   double mean = fmod(280.460 + 0.9856474 * days, 360.0);
   double anomaly = fmod(357.528 + 0.9856003 * days, 360.0) * ETERNITY_RAD;
   double ecliptic = (mean + 1.915 * sin(anomaly) + 0.020 * sin(2 * anomaly)) * ETERNITY_RAD;
   double obliquity = (23.439 - 0.0000004 * days) * ETERNITY_RAD;
   double ascension = atan2(cos(obliquity) * sin(ecliptic), cos(ecliptic)) / ETERNITY_RAD;
   double sidereal;

   /* Low-order solar ephemeris (apparent geocentric Sun), adequate for a
    * daylight display. Longitude uses Greenwich sidereal time, independent of TZ. */
   *latitude = asin(sin(obliquity) * sin(ecliptic)) / ETERNITY_RAD;

   sidereal = 280.46061837 + 360.98564736629 * days;
   *longitude = remainder(ascension - sidereal, 360.0);
}

double
eternity_world_illumination(double latitude, double longitude, double sun_lat, double sun_lon)
{
   double lat = latitude * ETERNITY_RAD, dec = sun_lat * ETERNITY_RAD;

   return sin(lat) * sin(dec) + cos(lat) * cos(dec) * cos((longitude - sun_lon) * ETERNITY_RAD);
}

static double
_eternity_world_coordinate(const char *text, int digits)
{
   int degrees = 0;
   int i;
   double result;
   int length;

   for (i = 1; i <= digits; i++)
      degrees = degrees * 10 + text[i] - '0';
   result = degrees + ((text[digits + 1] - '0') * 10 + text[digits + 2] - '0') / 60.0;
   length = strlen(text);
   if (length == digits + 5)
      result += ((text[digits + 3] - '0') * 10 + text[digits + 4] - '0') / 3600.0;

   return text[0] == '-' ? -result : result;
}

Eina_Bool
eternity_world_location_get(const char *zone, double *latitude, double *longitude)
{
   char local_zone[256];
   const char *tz;
   FILE *file;
   Eina_Bool ok;
   const char *name;
   char line[1024];
   Eina_Bool found;
   char *save, *country, *coords, *zone_name, *lon, *resolved;

   if (!strcmp(zone, "local"))
      {
         tz = getenv("TZ");
         resolved = eternity_realpath("/etc/localtime");

         if (tz && tz[0]) zone = tz[0] == ':' ? tz + 1 : tz;
         else if (resolved)
           {
              if (strstr(resolved, "/zoneinfo/"))
                 zone = strstr(resolved, "/zoneinfo/") + strlen("/zoneinfo/");
           }
         else
            {
               file = fopen("/etc/timezone", "r");
               if (!file) return EINA_FALSE;

               ok = fgets(local_zone, sizeof(local_zone), file) != NULL;
               fclose(file);
               if (!ok) return EINA_FALSE;

               local_zone[strcspn(local_zone, "\r\n")] = 0;

               zone = local_zone;
            }
         free(resolved);
      }

   if (zone[0] == '/')
      {
         name = strstr(zone, "/zoneinfo/");
         if (!name) return EINA_FALSE;

         zone = name + strlen("/zoneinfo/");
      }

   file = eternity_clock_zone_table_open();
   if (!file) return EINA_FALSE;

   found = EINA_FALSE;
   while (fgets(line, sizeof(line), file))
      {
         if (line[0] == '#') continue;

         country = strtok_r(line, "\t", &save);
         coords = country ? strtok_r(NULL, "\t", &save) : NULL;
         zone_name = coords ? strtok_r(NULL, "\t\r\n", &save) : NULL;
         if (!zone_name || strcmp(zone_name, zone)) continue;

         lon = strpbrk(coords + 1, "+-");
         if (!lon) break;

         *longitude = _eternity_world_coordinate(lon, 3);
         *lon = 0;
         *latitude = _eternity_world_coordinate(coords, 2);

         found = EINA_TRUE;
         break;
      }

   fclose(file);

   return found;
}

static void
_eternity_world_deleted(void *data, Evas *evas EINA_UNUSED, Evas_Object *object EINA_UNUSED,
                        void *info EINA_UNUSED)
{
   free(data);
}

Evas_Object *
eternity_world_add(Evas_Object *parent, const char *theme, const char *zone)
{
   Evas_Object *object = elm_layout_add(parent);
   Eternity_World *world;
   double latitude, longitude;
   Evas_Object *edje;

   if (!elm_layout_file_set(object, theme, "eternity/world/map"))
      {
         evas_object_del(object);

         return NULL;
      }

   world = calloc(1, sizeof(*world));
   if (!world)
      {
         evas_object_del(object);

         return NULL;
      }

   world->shade = evas_object_image_filled_add(evas_object_evas_get(object));
   evas_object_image_size_set(world->shade, ETERNITY_MAP_WIDTH, ETERNITY_MAP_HEIGHT);
   evas_object_image_alpha_set(world->shade, EINA_TRUE);
   evas_object_pass_events_set(world->shade, EINA_TRUE);
   elm_object_part_content_set(object, "eternity.shade", world->shade);
   evas_object_show(world->shade);

   edje = elm_layout_edje_get(object);
   if (zone && eternity_world_location_get(zone, &latitude, &longitude))
      {
         edje_object_part_drag_value_set(edje, "eternity.location", (longitude + 180) / 360,
                                         (90 - latitude) / 180);
         elm_layout_signal_emit(object, "eternity,location,show", "eternity");
         elm_object_tooltip_text_set(object,
                                     _("Daylight now • marker is the timezone reference location"));
      }
   else
      elm_object_tooltip_text_set(object,
                                  _("Current sunlight • shaded areas show twilight and night"));
   elm_object_tooltip_style_set(object, "eternity");
   evas_object_data_set(object, "world", world);
   evas_object_event_callback_add(object, EVAS_CALLBACK_DEL, _eternity_world_deleted, world);

   return object;
}

void
eternity_world_update(Evas_Object *object, time_t now)
{
   Eternity_World *world = evas_object_data_get(object, "world");
   double sun_lat, sun_lon;
   unsigned int *pixels;
   double cosine[ETERNITY_MAP_WIDTH];
   int x;
   double dec;
   int y;
   double lat, a, b, elevation, night;
   unsigned int alpha;

   if (!world || (world->updated && now / 15 == world->last_update / 15)) return;

   eternity_world_sun_position(now, &sun_lat, &sun_lon);

   pixels = evas_object_image_data_get(world->shade, EINA_TRUE);
   if (!pixels) return;

   for (x = 0; x < ETERNITY_MAP_WIDTH; x++)
      cosine[x] = cos(((x + 0.5) * 360.0 / ETERNITY_MAP_WIDTH - 180 - sun_lon) * ETERNITY_RAD);
   dec = sun_lat * ETERNITY_RAD;

   for (y = 0; y < ETERNITY_MAP_HEIGHT; y++)
      {
         lat = (90 - (y + 0.5) * 180.0 / ETERNITY_MAP_HEIGHT) * ETERNITY_RAD;
         a = sin(lat) * sin(dec);
         b = cos(lat) * cos(dec);

         for (x = 0; x < ETERNITY_MAP_WIDTH; x++)
            {
               /* Solar elevation gives a consistent twilight width at every
                * latitude, including polar day/night. Smoothstep avoids hard
                * bands at sunset and at the end of astronomical twilight. */
               elevation = asin(fmax(-1.0, fmin(1.0, a + b * cosine[x]))) / ETERNITY_RAD;
               night = fmin(1.0, fmax(0.0, (0.833 - elevation) / 18.833));
               night = night * night * (3.0 - 2.0 * night);
               alpha = (unsigned int)(180 * night);

               /* Premultiplied midnight blue retains the coastlines in darkness. */
               pixels[y * ETERNITY_MAP_WIDTH + x] = (alpha << 24) | ((9 * alpha / 255) << 16)
                                                    | ((18 * alpha / 255) << 8)
                                                    | (38 * alpha / 255);
            }
      }

   evas_object_image_data_set(world->shade, pixels);
   evas_object_image_data_update_add(world->shade, 0, 0, ETERNITY_MAP_WIDTH, ETERNITY_MAP_HEIGHT);
   edje_object_part_drag_value_set(elm_layout_edje_get(object), "eternity.sun",
                                   (sun_lon + 180) / 360, (90 - sun_lat) / 180);
   world->last_update = now;
   world->updated = EINA_TRUE;
}
