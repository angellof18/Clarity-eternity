#include "eternity.h"
#include <Ecore_Evas.h>
#include <Ecore_File.h>
#include <stdlib.h>
#include <string.h>

void
eternity_theme_shadow_geometry_update(void *data EINA_UNUSED, Evas *canvas,
                                      Evas_Object *frame, void *event EINA_UNUSED)
{
   Ecore_Evas *surface = ecore_evas_ecore_evas_get(canvas);
   Evas_Object *edje = elm_layout_edje_get(frame);
   Evas_Coord x, y, width, height, body_width, body_height;

   if (!surface) return;
   if (!edje_object_part_exists(edje, "eternity.shadow"))
      {
         ecore_evas_shadow_geometry_set(surface, 0, 0, 0, 0);
         return;
      }

   edje_object_calc_force(edje);
   evas_object_geometry_get(edje, NULL, NULL, &width, &height);
   if (edje_object_part_geometry_get(edje, "background", &x, &y, &body_width, &body_height) &&
       x >= 0 && y >= 0 && body_width > 0 && body_height > 0 &&
       width >= x + body_width && height >= y + body_height)
      ecore_evas_shadow_geometry_set(surface, x, width - x - body_width,
                                    y, height - y - body_height);
}

void
eternity_theme_window_state_update(void *data, Evas_Object *window, void *event EINA_UNUSED)
{
   Eternity *app = data;
   Evas_Object *edje = elm_layout_edje_get(app->frame);
   /* The clarity theme uses the window manager's decorations. */
   Eina_Bool native = app->config && app->config->theme &&
                      !strcmp(app->config->theme, "clarity");

   elm_win_borderless_set(window, !native);
   if (native)
      {
         elm_win_alpha_set(window, EINA_FALSE);
         elm_layout_signal_emit(app->frame, "eternity,native", "eternity");
         edje_object_message_signal_process(edje);
         ecore_evas_shadow_geometry_set(ecore_evas_ecore_evas_get(evas_object_evas_get(window)),
                                        0, 0, 0, 0);
         return;
      }
   elm_win_alpha_set(window, edje_object_part_exists(edje, "eternity.shadow"));
   Eina_Bool expanded = elm_win_maximized_get(window) || elm_win_fullscreen_get(window);
   elm_layout_signal_emit(app->frame, expanded ?
                          "eternity,maximized" : "eternity,restored", "eternity");
   edje_object_message_signal_process(edje);
   eternity_theme_shadow_geometry_update(NULL, evas_object_evas_get(app->frame), app->frame, NULL);
}

static const Eternity_Theme_Info _eternity_themes[] = {
   { "undertow", N_("Observatory"), "eternity/world" },
   { "elaro-midnight", N_("Midnight"), "eternity/moon" },
   { "porcelain", N_("Atelier"), "eternity/leaf" },
   { "voltage", N_("Crazy Lab"), "eternity/play" },
   { "clarity", N_("Clarity"), "eternity/sun" }
};

const Eternity_Theme_Info *
eternity_themes_get(unsigned int *count)
{
   if (count) *count = EINA_C_ARRAY_LENGTH(_eternity_themes);

   return _eternity_themes;
}

char *
eternity_theme_path_get(const char *name)
{
   Eina_Bool known;
   unsigned int i;
   const char *base, *path;

   if (!name) return NULL;

   known = EINA_FALSE;

   for (i = 0; i < EINA_C_ARRAY_LENGTH(_eternity_themes); i++)
      if (!strcmp(name, _eternity_themes[i].name))
         {
            known = EINA_TRUE;
            break;
         }

   if (!known) return NULL;

   base = getenv("ETERNITY_THEME_DIR");
   if (!base) base = ETERNITY_DATA_DIR "/themes";

   path = eina_slstr_printf("%s/%s/%s.edj", base, name, name);

   return ecore_file_exists(path) ? strdup(path) : NULL;
}

Eina_Bool
eternity_theme_set(Eternity *app, const char *name)
{
   char *path = eternity_theme_path_get(name);
   char *theme = name ? strdup(name) : NULL;
   Evas_Object *content;
   Eina_Bool ok;

   if (!path || !theme)
      {
         free(path);
         free(theme);

         return EINA_FALSE;
      }

   /* Keep swallowed objects alive while replacing the Edje group. */
   content = elm_object_part_content_unset(app->frame, "eternity.content");
   ok = elm_layout_file_set(app->frame, path, "eternity/window");
   elm_object_part_content_set(app->frame, "eternity.content", content);
   if (!ok)
      {
         free(path);
         free(theme);

         return EINA_FALSE;
      }

   eternity_theme_window_state_update(app, app->win, NULL);
   elm_theme_extension_del(app->theme, app->theme_path);
   elm_theme_extension_add(app->theme, path);
   free(app->theme_path);
   app->theme_path = path;
   free((void *)app->config->theme);
   app->config->theme = theme;
   eternity_theme_window_state_update(app, app->win, NULL);
   if (app->dialog) evas_object_del(app->dialog);
   if (app->menu) evas_object_del(app->menu);
   if (app->about)
      {
         evas_object_del(app->about);
         app->about = NULL;
      }

   app->motion_active = EINA_FALSE;
   eternity_ui_clocks_rebuild(app);
   if (app->alarm_ringing) elm_layout_signal_emit(app->frame, "eternity,alarm,ring", "eternity");
   eternity_ui_save(app);

   return EINA_TRUE;
}

void
eternity_mode_set(Eternity *app, Eina_Bool analogue)
{
   if (app->menu) evas_object_del(app->menu);
   app->config->analogue = !!analogue;
   app->motion_active = EINA_FALSE;
   eternity_ui_clocks_rebuild(app);
   if (app->alarm_ringing) elm_layout_signal_emit(app->frame, "eternity,alarm,ring", "eternity");
   eternity_ui_save(app);
}

/* Copy the color classes of the active Elementary theme into Edje's global
 * table, so Eternity's own .edj follows the system palette (dark/light). */
static Eina_Bool
_eternity_config_changed(void *data, int type EINA_UNUSED, void *event EINA_UNUSED)
{
   eternity_color_classes_sync(data);

   return ECORE_CALLBACK_PASS_ON;
}

void
eternity_color_classes_sync(Eternity *app)
{
   static const char *names[] = {
      ":bg", ":fg", ":selected", "/bg/normal/frame", "/bg/normal/frame/title", "/bg/normal/entry",
      "/bg/selected/list/item",
      "/bg/normal/button", "/bg/pressed/button", "/bg/normal/entry/selection",
      "/fg/normal/button", "/fg/disabled/button", "/fg/normal/frame/separator"
   };
   static Ecore_Event_Handler *handler = NULL;
   Evas_Object *probe, *edje;
   unsigned int i;
   int n = 0;

   if (!app || !app->win) return;
   if (!handler)
      handler = ecore_event_handler_add(ELM_EVENT_CONFIG_ALL_CHANGED,
                                        _eternity_config_changed, app);

   probe = elm_layout_add(app->win);
   if (!probe) return;
   if (!elm_layout_theme_set(probe, "button", "base", "default"))
     {
        evas_object_del(probe);
        return;
     }
   edje = elm_layout_edje_get(probe);

   for (i = 0; i < EINA_C_ARRAY_LENGTH(names); i++)
     {
        int r, g, b, a, r2, g2, b2, a2, r3, g3, b3, a3;

        /* drop our previous override so the probe reads the theme's value */
        edje_color_class_del(names[i]);
        if (edje_object_color_class_get(edje, names[i], &r, &g, &b, &a,
                                        &r2, &g2, &b2, &a2, &r3, &g3, &b3, &a3))
          {
             fprintf(stderr, "cc %s = %d %d %d %d\n", names[i], r, g, b, a);
             edje_color_class_set(names[i], r, g, b, a, r2, g2, b2, a2,
                                  r3, g3, b3, a3);
             n++;
          }
     }
   fprintf(stderr, "eternity: %d/%u color classes synced from theme\n",
           n, (unsigned int)EINA_C_ARRAY_LENGTH(names));
   /* ETCARDS: reaplicar los overlays de palette_editor (el del -del de arriba los borra) */
   {
      const Eina_List *ol;
      const Elm_Color_Overlay *ov;
      EINA_LIST_FOREACH(elm_config_color_overlay_list_get(), ol, ov)
        edje_color_class_set(ov->color_class, ov->color.r, ov->color.g, ov->color.b, ov->color.a,
                             ov->outline.r, ov->outline.g, ov->outline.b, ov->outline.a,
                             ov->shadow.r, ov->shadow.g, ov->shadow.b, ov->shadow.a);
   }
   evas_object_del(probe);
}

/* Paint a button's icon and text with the theme's :selected colour while "active",
 * by overriding the :fg colour class on that button only (clarity theme). */
void
eternity_theme_button_active_set(Evas_Object *button, Eina_Bool active)
{
   Evas_Object *edje;
   int r, g, b, a, r2, g2, b2, a2, r3, g3, b3, a3;

   if (!button) return;
   edje = elm_layout_edje_get(button);
   if (!edje) return;
   if (!active)
      {
         edje_object_color_class_del(edje, ":fg");
         return;
      }
   if (edje_color_class_get(":selected", &r, &g, &b, &a, &r2, &g2, &b2, &a2,
                            &r3, &g3, &b3, &a3))
      edje_object_color_class_set(edje, ":fg", r, g, b, a, r2, g2, b2, a2,
                                  r3, g3, b3, a3);
}

Eina_Bool
eternity_theme_native_get(Eternity *app)
{
   return app && app->config && app->config->theme &&
          !strcmp(app->config->theme, "clarity");
}

/* 12/24-hour clock; the clocks pick the new format on their next tick (<= 1 s). */
void
eternity_hour12_set(Eternity *app, Eina_Bool hour12)
{
   if (app->menu) evas_object_del(app->menu);
   app->config->hour12 = !!hour12;
   eternity_alarm_hour_format_update(app);
   eternity_ui_save(app);
}
