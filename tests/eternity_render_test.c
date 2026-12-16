#define EFL_BETA_API_SUPPORT
#include "eternity_analogue.h"
#include "eternity_world.h"
#include <Ecore_Evas.h>
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static void
_eternity_test_face_pixels(Ecore_Evas *buffer, Evas_Object *face)
{
   const unsigned int *pixels;
   int x, y, w, h;
   unsigned int visible;
   int row, col;

   ecore_evas_manual_render(buffer);

   pixels = ecore_evas_buffer_pixels_get(buffer);
   assert(pixels);

   evas_object_geometry_get(face, &x, &y, &w, &h);

   visible = 0;

   for (row = y; row < y + h; row++)
      for (col = x; col < x + w; col++)
         if (pixels[row * 480 + col] >> 24) visible++;

   /* The opaque dial occupies most of the square. A missing dial, or a scene
    * lost after clipping, fails even if the remaining hands still animate. */
   assert(visible > (unsigned int)(w * h * 0.65));
}

static void
_eternity_test_frame(const char *theme)
{
   Ecore_Evas *buffer = ecore_evas_buffer_new(240, 240);
   Evas_Object *frame = edje_object_add(ecore_evas_get(buffer));
   const unsigned int *pixels;
   int x, y, w, h;

   ecore_evas_alpha_set(buffer, EINA_TRUE);
   assert(edje_object_file_set(frame, theme, "eternity/window"));
   evas_object_resize(frame, 240, 240);
   evas_object_show(frame);
   ecore_evas_manual_render(buffer);

   pixels = ecore_evas_buffer_pixels_get(buffer);
   assert(pixels);
   assert(edje_object_part_geometry_get(frame, "background", &x, &y, &w, &h));
   assert(x == 8 && y == 5 && w == 224 && h == 223);
   assert((pixels[0] >> 24) < 255);
   assert((pixels[y * 240] >> 24) < 255);
   /* The bottom shadow fades from the case to the transparent canvas edge. */
   assert((pixels[(y + h) * 240 + 120] >> 24) >
          (pixels[(y + h + 4) * 240 + 120] >> 24));
   assert((pixels[(y + h + 4) * 240 + 120] >> 24) > 0);
   assert((pixels[239 * 240 + 120] >> 24) == 0);
   /* The body stays opaque away from the artwork's rounded corners. */
   assert((pixels[(y + 20) * 240 + x + 20] >> 24) == 255);
   assert((pixels[(y + h - 21) * 240 + x + w - 21] >> 24) == 255);

   edje_object_signal_emit(frame, "eternity,maximized", "eternity");
   edje_object_message_signal_process(frame);
   ecore_evas_manual_render(buffer);
   assert((pixels[0] >> 24) == 255);
   assert((pixels[240 * 240 - 1] >> 24) == 255);

   edje_object_signal_emit(frame, "eternity,restored", "eternity");
   edje_object_message_signal_process(frame);
   ecore_evas_manual_render(buffer);
   assert((pixels[(y + h) * 240 + 120] >> 24) > 0);
   assert((pixels[239 * 240 + 120] >> 24) == 0);

   ecore_evas_free(buffer);
}

static void
_eternity_test_render(const char *theme)
{
   Ecore_Evas *buffer = ecore_evas_buffer_new(480, 300);
   Evas *evas;
   Evas_Object *parent, *face, *other, *clip;
   unsigned int previous[200 * 200];
   int i;
   double angles[3];
   const unsigned int *pixels;
   unsigned int changed;
   int y, x;
   unsigned int pixel;

   assert(buffer);

   evas = ecore_evas_get(buffer);
   parent = evas_object_rectangle_add(evas);
   face = eternity_analogue_add(parent, theme);
   other = eternity_analogue_add(parent, theme);
   assert(face && other);
   evas_object_resize(face, 200, 200);
   evas_object_move(face, 10, 10);
   evas_object_resize(other, 128, 128);
   evas_object_move(other, 300, 30);
   evas_object_show(face);
   evas_object_show(other);

   clip = evas_object_rectangle_add(evas);
   evas_object_move(clip, 10, 10);
   evas_object_resize(clip, 200, 200);
   evas_object_show(clip);
   evas_object_clip_set(face, clip);

   /* Separate the hands so each shaft can be checked on both sides of its axis. */
   eternity_analogue_update(face, (double[]){ 0, 90, 180 });
   ecore_evas_manual_render(buffer);
   pixels = ecore_evas_buffer_pixels_get(buffer);
   pixel = pixels[75 * 480 + 109];
   assert(pixels[75 * 480 + 107] == pixel && pixels[75 * 480 + 112] == pixel);
   assert(pixels[75 * 480 + 106] != pixel && pixels[75 * 480 + 113] != pixel);
   pixel = pixels[109 * 480 + 145];
   assert(pixels[108 * 480 + 145] == pixel && pixels[111 * 480 + 145] == pixel);
   assert(pixels[107 * 480 + 145] != pixel && pixels[112 * 480 + 145] != pixel);

   for (i = 0; i < 16; i++)
      {
         angles[0] = i * 22.5;
         angles[1] = i * 27.1;
         angles[2] = i * 29.3;
         eternity_analogue_update(face, angles);
         angles[2] += 90;
         eternity_analogue_update(other, angles);
         evas_object_resize(clip, 0, 0); /* Scroll fully out of the viewport. */
         ecore_evas_manual_render(buffer);
         evas_object_resize(clip, 200, 200);
         _eternity_test_face_pixels(buffer, face);
         _eternity_test_face_pixels(buffer, other);

         pixels = ecore_evas_buffer_pixels_get(buffer);
         changed = 0;

         for (y = 0; y < 200; y++)
            for (x = 0; x < 200; x++)
               {
                  pixel = pixels[(y + 10) * 480 + x + 10];
                  if (i && previous[y * 200 + x] != pixel) changed++;
                  previous[y * 200 + x] = pixel;
               }

         if (i) assert(changed > 100); /* Actual hand pixels, not just angles. */
         evas_object_hide(face);
         ecore_evas_manual_render(buffer);
         evas_object_show(face);
         evas_object_resize(face, 180, 180);
         _eternity_test_face_pixels(buffer, face);
         evas_object_resize(face, 200, 200);
      }

   ecore_evas_free(buffer);
}

int
main(int argc, char **argv)
{
   double latitude, longitude;
   int i;

   assert(argc > 1);
   assert(ecore_evas_init());
   assert(edje_init());

   eternity_world_sun_position(1774008000, &latitude, &longitude); /* 2026-03-20 noon UTC. */
   assert(fabs(latitude) < 1 && fabs(longitude) < 5);
   assert(eternity_world_illumination(latitude, longitude, latitude, longitude) > 0.999);
   assert(eternity_world_illumination(-latitude, longitude + 180, latitude, longitude) < -0.999);
   eternity_world_sun_position(1782043200, &latitude, &longitude); /* June solstice. */
   assert(latitude > 23 && latitude < 24);
   assert(eternity_world_illumination(90, 0, latitude, longitude) > 0);
   assert(eternity_world_illumination(-90, 0, latitude, longitude) < 0);
   assert(eternity_world_location_get("Asia/Tokyo", &latitude, &longitude));
   assert(latitude > 35 && latitude < 36 && longitude > 139 && longitude < 140);
   assert(!eternity_world_location_get("UTC", &latitude, &longitude));

   for (i = 1; i < argc; i++)
      {
         _eternity_test_frame(argv[i]);
         _eternity_test_render(argv[i]);
      }

   edje_shutdown();
   ecore_evas_shutdown();

   return 0;
}
