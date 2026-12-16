#define EFL_BETA_API_SUPPORT
#include "eternity_analogue.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

typedef struct
{
   Efl_Canvas_Vg_Node *root, *hands[3];
} Eternity_Analogue;

static void
_eternity_analogue_tint(Efl_Canvas_Vg_Node *node, int r, int g, int b, int a)
{
   Eina_Iterator *children;
   Efl_Canvas_Vg_Node *child;

   if (efl_isa(node, EFL_CANVAS_VG_SHAPE_CLASS)) efl_gfx_color_set(node, r, g, b, a);
   else if (efl_isa(node, EFL_CANVAS_VG_CONTAINER_CLASS))
      {
         children = efl_canvas_vg_container_children_get(node);

         EINA_ITERATOR_FOREACH (children, child)
            _eternity_analogue_tint(child, r, g, b, a);
         eina_iterator_free(children);
      }
}

static void
_eternity_analogue_deleted(void *data, Evas *evas EINA_UNUSED, Evas_Object *object EINA_UNUSED,
                           void *info EINA_UNUSED)
{
   free(data);
}

static void
_eternity_analogue_resized(void *data, Evas *evas EINA_UNUSED, Evas_Object *object,
                           void *info EINA_UNUSED)
{
   Eternity_Analogue *clock = data;
   int width, height;
   double scale;
   Eina_Matrix3 matrix;

   evas_object_geometry_get(object, NULL, NULL, &width, &height);

   scale = fmin(width, height) / 200.0;
   matrix = (Eina_Matrix3){ scale, 0,     (width - 200 * scale) / 2,
                            0,     scale, (height - 200 * scale) / 2,
                            0,     0,     1 };
   efl_canvas_vg_node_transformation_set(clock->root, &matrix);
}

Evas_Object *
eternity_analogue_add(Evas_Object *parent, const char *theme)
{
   Evas *evas = evas_object_evas_get(parent);
   Evas_Object *source = edje_object_add(evas);
   Evas_Object *object;
   Eternity_Analogue *clock;
   Efl_Canvas_Vg_Container *root;
   const char *parts[] = { "dial", "hour", "minute", "second", "pin" };
   unsigned int i;
   const Evas_Object *part;
   Efl_Canvas_Vg_Node *svg, *copy;
   int r, g, b, a;
   const char *color;

   if (!edje_object_file_set(source, theme, "eternity/analogue/artwork"))
      {
         evas_object_del(source);

         return NULL;
      }

   evas_object_resize(source, 200, 200);
   edje_object_calc_force(source);

   object = efl_add(EFL_CANVAS_VG_OBJECT_CLASS, evas);
   clock = calloc(1, sizeof(*clock));
   if (!object || !clock)
      {
         evas_object_del(source);
         evas_object_del(object);
         free(clock);

         return NULL;
      }

   root = efl_add(EFL_CANVAS_VG_CONTAINER_CLASS, object);

   for (i = 0; i < EINA_C_ARRAY_LENGTH(parts); i++)
      {
         part = edje_object_part_object_get(source, parts[i]);
         svg = efl_canvas_vg_object_root_node_get(part);
         copy = svg ? efl_duplicate(svg) : NULL;
         if (!copy)
            {
               evas_object_del(source);
               evas_object_del(object);
               free(clock);

               return NULL;
            }

         /* Each face owns its SVG trees: no mutable file-cache roots or mapped
          * offscreen surfaces shared between clocks, sizes, or clipping regions. */
         efl_canvas_vg_node_transformation_set(copy, NULL);
         efl_gfx_entity_position_set(copy, EINA_POSITION2D(0, 0));
         efl_name_set(copy, parts[i]);
         efl_parent_set(copy, root);

         r = g = b = a = 255;
         color = i == 1 || i == 2   ? edje_object_data_get(source, "ink")
                 : i == 3 || i == 4 ? edje_object_data_get(source, "accent")
                                    : NULL;
         if (color) sscanf(color, "%d %d %d %d", &r, &g, &b, &a);
         if (color) _eternity_analogue_tint(copy, r, g, b, a);
         if (i > 0 && i < 4) clock->hands[i - 1] = copy;
         efl_unref(copy);
      }

   efl_canvas_vg_object_root_node_set(object, root);
   clock->root = root;
   efl_canvas_vg_object_viewbox_set(object, EINA_RECT(0, 0, 200, 200));
   evas_object_event_callback_add(object, EVAS_CALLBACK_RESIZE, _eternity_analogue_resized, clock);
   evas_object_pass_events_set(object, EINA_TRUE);
   evas_object_data_set(object, "analogue", clock);
   evas_object_event_callback_add(object, EVAS_CALLBACK_DEL, _eternity_analogue_deleted, clock);
   evas_object_del(source);

   return object;
}

void
eternity_analogue_update(Evas_Object *object, const double angles[3])
{
   Eternity_Analogue *clock = evas_object_data_get(object, "analogue");
   unsigned int i;
   double radians, c, s;
   Eina_Matrix3 matrix;

   if (!clock) return;

   for (i = 0; i < 3; i++)
      {
         radians = angles[i] * M_PI / 180.0;
         c = cos(radians);
         s = sin(radians);
         matrix = (Eina_Matrix3){ c, -s, 100 - 100 * c + 100 * s, s, c, 100 - 100 * s - 100 * c, 0,
                                  0, 1 };
         efl_canvas_vg_node_transformation_set(clock->hands[i], &matrix);
      }
}
