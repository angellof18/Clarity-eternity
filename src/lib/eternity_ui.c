#include "eternity.h"
#include "eternity_clock.h"
#include "eternity_world.h"
#include "eternity_analogue.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct
{
   Eternity *app;
   Eternity_Clock_Config *config;
   Evas_Object *layout, *face;
   struct tm time;
   time_t last_second;
   Eina_Bool time_valid;
} Eternity_Clock;

static Eina_Bool
_eternity_ui_tick(void *data)
{
   Eternity *app = data;
   Eina_List *l;
   Eternity_Clock *clock;
   Eina_Bool motion = !elm_win_iconified_get(app->win) && !elm_win_withdrawn_get(app->win);
   time_t second = time(NULL);
   char text[128];
   double seconds, minutes, angles[3];

   if (motion != app->motion_active)
      {
         app->motion_active = motion;
         elm_layout_signal_emit(
             app->frame, motion ? "eternity,motion,start" : "eternity,motion,stop", "eternity");
      }

   if (app->world) eternity_world_update(app->world, second);

   EINA_LIST_FOREACH (app->clocks, l, clock)
      {
         if (clock->time_valid && clock->last_second == second) continue;
         if (!eternity_clock_time_get(clock->config->zone, second, &clock->time)) continue;

         clock->last_second = second;
         clock->time_valid = EINA_TRUE;
         strftime(text, sizeof(text), app->config->hour12 ? "%I:%M:%S %p" : "%H:%M:%S", &clock->time);
         elm_object_part_text_set(clock->layout, "eternity.time", text);
         strftime(text, sizeof(text), _("%a, %d %b %Y"), &clock->time);
         elm_object_part_text_set(clock->layout, "eternity.date", text);
         elm_layout_signal_emit(clock->layout, "eternity,clock,tick", "eternity");

         if (clock->face)
            {
               seconds = clock->time.tm_sec;
               minutes = clock->time.tm_min + seconds / 60.0;

               angles[0] = (clock->time.tm_hour % 12) * 30.0 + minutes * 0.5;
               angles[1] = minutes * 6.0;
               angles[2] = seconds * 6.0;
               eternity_analogue_update(clock->face, angles);
            }
      }

   return ECORE_CALLBACK_RENEW;
}

void
eternity_ui_save(Eternity *app)
{
   Evas_Object *popup, *body;

   app->config->alarms_view = app->alarms_view;
   if (!eternity_config_save(app->config))
      {
         popup = eternity_popup_add(app, _("Unable to save"), EINA_FALSE);
         body = evas_object_data_get(popup, "body");
         eternity_popup_label_add(body, _("Check your configuration directory permissions."));
         eternity_popup_button_add(popup, _("Close"), eternity_popup_close, popup);
         eternity_popup_show(popup);
         fprintf(stderr, "Eternity: unable to save configuration\n");
      }
}

static void
_eternity_ui_clock_remove(void *data, Evas_Object *obj EINA_UNUSED,
                          const char *emission EINA_UNUSED, const char *source EINA_UNUSED)
{
   Eternity_Clock *clock = data;
   Eternity *app = clock->app;

   eternity_config_clock_remove(app->config, clock->config);
   eternity_ui_clocks_rebuild(app);
   eternity_ui_save(app);
}

void
eternity_ui_clocks_rebuild(Eternity *app)
{
   Eternity_Clock *clock;
   Eina_List *l;
   Eternity_Clock_Config *config;
   Evas_Object *label;
   unsigned int i;

   /* External rebuilds cancel the transition; the hidden callback preserves it. */
   if (app->tab_content && !app->tab_rebuilding)
      {
         app->tab_transition = EINA_FALSE;
         elm_layout_signal_emit(app->tab_content, "eternity,tab,reset", "eternity");
         edje_object_message_signal_process(elm_layout_edje_get(app->tab_content));
         evas_object_freeze_events_set(app->scroller, EINA_FALSE);
      }

   if (app->timer)
      {
         ecore_timer_del(app->timer);
         app->timer = NULL;
      }

   EINA_LIST_FREE (app->clocks, clock)
      free(clock);
   app->alarm_status = app->alarm_hours = app->alarm_minutes = app->alarm_seconds = NULL;
   app->scheduled_status = app->scheduled_hours = app->scheduled_minutes = NULL;
   app->alarm_sound_button = NULL;
   app->world = NULL;
   elm_box_clear(app->box);
   if (app->alarms_view) eternity_alarm_view_add(app);
   else if (app->config->world_view)
      {
         app->world = eternity_world_add(app->box, app->theme_path, NULL);
         if (app->world)
            {
               evas_object_size_hint_weight_set(app->world, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
               evas_object_size_hint_align_set(app->world, EVAS_HINT_FILL, EVAS_HINT_FILL);
               evas_object_size_hint_min_set(app->world, ELM_SCALE_SIZE(300), ELM_SCALE_SIZE(150));
               evas_object_size_hint_aspect_set(app->world, EVAS_ASPECT_CONTROL_HORIZONTAL, 2, 1);
               elm_box_pack_end(app->box, app->world);
               evas_object_show(app->world);
            }
      }

   EINA_LIST_FOREACH ((app->config->world_view || app->alarms_view) ? NULL : app->config->clocks, l,
                      config)
      {
         clock = calloc(1, sizeof(*clock));
         if (!clock) continue;

         clock->app = app;
         clock->config = config;
         clock->layout = elm_layout_add(app->box);
         elm_layout_file_set(clock->layout, app->theme_path,
                             app->config->analogue ? "eternity/clock/analogue" : "eternity/clock");
         if (app->config->analogue)
            {
               clock->face = eternity_analogue_add(clock->layout, app->theme_path);
               if (clock->face)
                  elm_object_part_content_set(clock->layout, "eternity.face", clock->face);
            }

         evas_object_size_hint_weight_set(clock->layout, EVAS_HINT_EXPAND, 0);
         evas_object_size_hint_align_set(clock->layout, EVAS_HINT_FILL, 0);
         evas_object_size_hint_min_set(clock->layout, ELM_SCALE_SIZE(300),
                                       ELM_SCALE_SIZE(app->config->analogue ? 300 : 166));
         elm_object_part_text_set(clock->layout, "eternity.label", config->label);
         elm_object_part_text_set(clock->layout, "eternity.zone", config->zone);
         elm_layout_signal_callback_add(clock->layout, "eternity,remove", "*",
                                        _eternity_ui_clock_remove, clock);
         elm_box_pack_end(app->box, clock->layout);
         evas_object_show(clock->layout);
         app->clocks = eina_list_append(app->clocks, clock);
      }

   if (!app->clocks && !app->config->world_view && !app->alarms_view)
      {
         label = elm_label_add(app->box);
         elm_object_text_set(label, _("No clocks yet. Use the menu to add a clock."));
         elm_box_pack_end(app->box, label);
         evas_object_show(label);
      }

   _eternity_ui_tick(app);

   for (i = 0; i < 3; i++)
      elm_object_signal_emit(app->tabs[i],
                             i == (app->alarms_view ? 1u : (app->config->world_view ? 2u : 0u))
                                 ? "eternity,selected"
                                 : "eternity,unselected",
                             "eternity");
   app->timer = ecore_timer_add(app->config->world_view || app->alarms_view ? 0.25 : 1.0,
                                _eternity_ui_tick, app);
}

void
eternity_ui_quit(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   Eternity *app = data;

   evas_object_geometry_get(app->win, NULL, NULL, &app->config->width, &app->config->height);
   eternity_ui_save(app);
   elm_exit();
}

static void
_eternity_ui_window_signal(void *data, Evas_Object *obj EINA_UNUSED, const char *emission,
                           const char *source EINA_UNUSED)
{
   Eternity *app = data;

   if (!strcmp(emission, "eternity,close")) eternity_ui_quit(app, NULL, NULL);
   else if (!strcmp(emission, "eternity,menu")) eternity_menu_show(app);
   else if (!strcmp(emission, "eternity,minimize")) elm_win_iconified_set(app->win, EINA_TRUE);
   else if (!strcmp(emission, "eternity,maximize"))
      elm_win_maximized_set(app->win, !elm_win_maximized_get(app->win));
   else if (!strcmp(emission, "eternity,move"))
      elm_win_move_resize_start(app->win, ELM_WIN_MOVE_RESIZE_MOVE);
   else if (!strcmp(emission, "eternity,resize") && !elm_win_maximized_get(app->win) &&
            !elm_win_fullscreen_get(app->win))
      elm_win_move_resize_start(app->win, ELM_WIN_MOVE_RESIZE_BOTTOM | ELM_WIN_MOVE_RESIZE_RIGHT);
}

void
eternity_ui_view_set(Eternity *app, Eina_Bool world)
{
   if (!app->alarms_view && app->config->world_view == !!world)
      {
         if (app->tab_transition) eternity_ui_clocks_rebuild(app);

         return;
      }

   app->alarms_view = EINA_FALSE;
   app->config->world_view = !!world;
   eternity_ui_clocks_rebuild(app);
   elm_scroller_region_show(app->scroller, 0, 0, 1, 1);
   eternity_ui_save(app);
}

static void
_eternity_ui_tab_signal(void *data, Evas_Object *obj EINA_UNUSED, const char *emission,
                        const char *source EINA_UNUSED)
{
   Eternity *app = data;
   unsigned int current;

   if (!app->tab_transition) return;
   if (!strcmp(emission, "eternity,tab,hidden"))
      {
         app->alarms_view = app->tab_target == 1;
         app->config->world_view = app->tab_target == 2;
         app->tab_rebuilding = EINA_TRUE;
         eternity_ui_clocks_rebuild(app);
         app->tab_rebuilding = EINA_FALSE;
         elm_scroller_region_show(app->scroller, 0, 0, 1, 1);
         eternity_ui_save(app);
         elm_layout_signal_emit(app->tab_content, "eternity,tab,in", "eternity");
      }
   else if (!strcmp(emission, "eternity,tab,shown"))
      {
         current = app->alarms_view ? 1u : (app->config->world_view ? 2u : 0u);
         if (current != app->tab_target)
            elm_layout_signal_emit(app->tab_content, "eternity,tab,out", "eternity");
         else
            {
               app->tab_transition = EINA_FALSE;
               evas_object_freeze_events_set(app->scroller, EINA_FALSE);
            }
      }
}

static void
_eternity_ui_tab_clicked(void *data, Evas_Object *obj, void *info EINA_UNUSED)
{
   Eternity *app = data;
   unsigned int target = obj == app->tabs[1] ? 1u : (obj == app->tabs[2] ? 2u : 0u);
   unsigned int current = app->alarms_view ? 1u : (app->config->world_view ? 2u : 0u);

   app->tab_target = target;

   /* Finish the current fade before handling another request. */
   if (app->tab_transition || target == current) return;

   app->tab_transition = EINA_TRUE;
   evas_object_freeze_events_set(app->scroller, EINA_TRUE);
   elm_layout_signal_emit(app->tab_content, "eternity,tab,out", "eternity");
}

Eina_Bool
eternity_ui_add(Eternity *app)
{
   Evas_Object *icon, *tabbar;
   const char *tab_names[] = { _("Clocks"), _("Alarm Clock"), _("World Clock") };
   const char *tab_styles[] = { "eternity/tab/clock", "eternity/tab/alarm", "eternity/tab/world" };
   unsigned int i;
   Evas_Object *scroller;

   app->alarms_view = app->config->alarms_view;
   app->theme_path = eternity_theme_path_get(app->config->theme);
   if (!app->theme_path) app->theme_path = eternity_theme_path_get("elaro-midnight");
   if (!app->theme_path)
      {
         fprintf(
             stderr,
             "Eternity: themes not found; set ETERNITY_THEME_DIR or install the application.\n");

         return EINA_FALSE;
      }

   /* The themed shadow needs a transparent canvas behind the frame. */
   elm_config_scroll_thumbscroll_enabled_set(EINA_FALSE);
   elm_config_accel_preference_set("none");
   app->win = elm_win_add(NULL, "eternity", ELM_WIN_BASIC);
   if (!app->win)
      {
         free(app->theme_path);

         return EINA_FALSE;
      }

   elm_win_title_set(app->win, "Eternity");

   icon = elm_icon_add(app->win);
   if (elm_icon_standard_set(icon, "eternity")
       || elm_image_file_set(icon, ETERNITY_ICON_FILE, NULL))
      elm_win_icon_object_set(app->win, icon);
   else evas_object_del(icon);

   app->theme = elm_theme_new();
   elm_theme_ref_set(app->theme, elm_theme_default_get());
   elm_theme_extension_add(app->theme, app->theme_path);
   elm_object_theme_set(app->win, app->theme);
   eternity_color_classes_sync(app);
   elm_win_borderless_set(app->win, !(app->config->theme &&
                                       !strcmp(app->config->theme, "clarity")));
   evas_object_smart_callback_add(app->win, "delete,request", eternity_ui_quit, app);

   app->frame = elm_layout_add(app->win);
   if (!elm_layout_file_set(app->frame, app->theme_path, "eternity/window"))
      {
         evas_object_del(app->win);
         elm_theme_free(app->theme);
         free(app->theme_path);

         return EINA_FALSE;
      }

   evas_object_size_hint_weight_set(app->frame, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(app->frame, EVAS_HINT_FILL, EVAS_HINT_FILL);
   evas_object_size_hint_min_set(app->frame, ELM_SCALE_SIZE(360), ELM_SCALE_SIZE(300));
   elm_win_resize_object_add(app->win, app->frame);
   elm_layout_signal_callback_add(app->frame, "eternity,*", "*", _eternity_ui_window_signal, app);

   evas_object_event_callback_add(app->frame, EVAS_CALLBACK_RESIZE,
                                  eternity_theme_shadow_geometry_update, NULL);
   eternity_theme_window_state_update(app, app->win, NULL);
   evas_object_smart_callback_add(app->win, "maximized", eternity_theme_window_state_update, app);
   evas_object_smart_callback_add(app->win, "unmaximized", eternity_theme_window_state_update, app);
   evas_object_smart_callback_add(app->win, "fullscreen", eternity_theme_window_state_update, app);
   evas_object_smart_callback_add(app->win, "unfullscreen", eternity_theme_window_state_update, app);
   eternity_theme_window_state_update(app, app->win, NULL);

   app->root = elm_box_add(app->frame);
   elm_box_padding_set(app->root, 0, ELM_SCALE_SIZE(8));
   evas_object_size_hint_weight_set(app->root, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(app->root, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_object_part_content_set(app->frame, "eternity.content", app->root);

   tabbar = elm_box_add(app->root);
   elm_box_horizontal_set(tabbar, EINA_TRUE);
   elm_box_homogeneous_set(tabbar, EINA_TRUE);
   elm_box_padding_set(tabbar, ELM_SCALE_SIZE(4), 0);
   evas_object_size_hint_weight_set(tabbar, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(tabbar, EVAS_HINT_FILL, 0);

   for (i = 0; i < 3; i++)
      {
         app->tabs[i] = elm_button_add(tabbar);
         elm_object_style_set(app->tabs[i], tab_styles[i]);
         elm_object_text_set(app->tabs[i], tab_names[i]);
         evas_object_size_hint_weight_set(app->tabs[i], EVAS_HINT_EXPAND, 0);
         evas_object_size_hint_align_set(app->tabs[i], EVAS_HINT_FILL, 0.5);
         evas_object_smart_callback_add(app->tabs[i], "clicked", _eternity_ui_tab_clicked, app);
         elm_box_pack_end(tabbar, app->tabs[i]);
         evas_object_show(app->tabs[i]);
      }

   elm_box_pack_end(app->root, tabbar);
   evas_object_show(tabbar);
   evas_object_show(app->root);

   scroller = elm_scroller_add(app->root);
   app->scroller = scroller;
   elm_object_style_set(scroller, "eternity");
   elm_scroller_policy_set(scroller, ELM_SCROLLER_POLICY_OFF, ELM_SCROLLER_POLICY_AUTO);
   evas_object_size_hint_weight_set(scroller, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(scroller, EVAS_HINT_FILL, EVAS_HINT_FILL);

   app->tab_content = elm_layout_add(app->root);
   elm_layout_file_set(app->tab_content, app->theme_path, "eternity/tab/content");
   elm_layout_signal_callback_add(app->tab_content, "eternity,tab,*", "eternity",
                                  _eternity_ui_tab_signal, app);
   evas_object_size_hint_weight_set(app->tab_content, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(app->tab_content, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_object_part_content_set(app->tab_content, "eternity.content", scroller);
   elm_box_pack_end(app->root, app->tab_content);
   evas_object_show(app->tab_content);

   /* The theme module preserves the root when swapping the frame. */
   app->box = elm_box_add(scroller);
   elm_box_padding_set(app->box, 0, ELM_SCALE_SIZE(10));
   evas_object_size_hint_weight_set(app->box, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(app->box, EVAS_HINT_FILL, 0);
   elm_object_content_set(scroller, app->box);
   evas_object_show(app->box);
   eternity_ui_clocks_rebuild(app);
   eternity_alarm_init(app);
   evas_object_show(scroller);
   evas_object_show(app->frame);
   evas_object_resize(app->win, MAX(app->config->width, ELM_SCALE_SIZE(360)),
                      MAX(app->config->height, ELM_SCALE_SIZE(300)));
   evas_object_show(app->win);

   return EINA_TRUE;
}

void
eternity_ui_shutdown(Eternity *app)
{
   Eternity_Clock *clock;

   app->tab_transition = EINA_FALSE;
   eternity_alarm_shutdown(app);
   if (app->timer) ecore_timer_del(app->timer);

   EINA_LIST_FREE (app->clocks, clock)
      free(clock);
   app->frame = NULL;
   evas_object_del(app->win);
   elm_theme_free(app->theme);
   free(app->theme_path);
}
