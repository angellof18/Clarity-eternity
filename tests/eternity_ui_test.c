#define EFL_BETA_API_SUPPORT
#include "eternity.h"
#include "eternity_analogue.h"
#include "eternity_world.h"
#include <Ecore_Evas.h>
#include <Ecore_File.h>
#include <math.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static Eina_Bool
_eternity_test_render(void *data)
{
   elm_win_render(data);

   return ECORE_CALLBACK_RENEW;
}

typedef struct
{
   Evas_Object *win;
   const Efl_Canvas_Vg_Node *hand;
   int samples, changes;
   double last_x, last_y;
} Eternity_Test_Motion;

static Eina_Bool
_eternity_test_motion_sample(void *data)
{
   Eternity_Test_Motion *motion = data;
   const Eina_Matrix3 *matrix;

   edje_message_signal_process();
   elm_win_render(motion->win);

   matrix = efl_canvas_vg_node_transformation_get(motion->hand);
   assert(matrix);
   if (motion->samples
       && (fabs(matrix->xx - motion->last_x) > 0.000001
           || fabs(matrix->xy - motion->last_y) > 0.000001))
      motion->changes++;
   motion->last_x = matrix->xx;
   motion->last_y = matrix->xy;
   if (++motion->samples == 8)
      {
         ecore_main_loop_quit();

         return ECORE_CALLBACK_CANCEL;
      }

   return ECORE_CALLBACK_RENEW;
}

typedef struct
{
   Evas_Object *edje, *win;
   const char *part;
   int samples, changes, alpha;
} Eternity_Test_Accent;

static Eina_Bool
_eternity_test_accent_sample(void *data)
{
   Eternity_Test_Accent *sample = data;
   int alpha;

   edje_object_message_signal_process(sample->edje);
   elm_win_render(sample->win);

   evas_object_color_get(edje_object_part_object_get(sample->edje, sample->part), NULL, NULL, NULL,
                         &alpha);
   if (sample->samples && alpha != sample->alpha) sample->changes++;
   sample->alpha = alpha;
   if (++sample->samples == 8)
      {
         ecore_main_loop_quit();

         return ECORE_CALLBACK_CANCEL;
      }

   return ECORE_CALLBACK_RENEW;
}

static void
_eternity_test_accent(Evas_Object *win, Evas_Object *edje, const char *part)
{
   Eternity_Test_Accent sample = { .win = win, .edje = edje, .part = part };

   assert(edje_object_part_exists(edje, part));
   ecore_timer_add(0.08, _eternity_test_accent_sample, &sample);
   ecore_main_loop_begin();
   assert(sample.changes >= 2);
}

static Eina_Bool
_eternity_test_alarm_wait(void *data EINA_UNUSED)
{
   ecore_main_loop_quit();

   return ECORE_CALLBACK_CANCEL;
}

static Eina_Bool
_eternity_test_fade_wait(void *data EINA_UNUSED)
{
   ecore_main_loop_quit();

   return ECORE_CALLBACK_CANCEL;
}

static unsigned int
_eternity_test_fade_pixel(Ecore_Evas *buffer, double delay)
{
   const unsigned int *pixels;

   ecore_timer_add(delay, _eternity_test_fade_wait, NULL);
   ecore_main_loop_begin();
   edje_message_signal_process();
   ecore_evas_manual_render(buffer);

   pixels = ecore_evas_buffer_pixels_get(buffer);
   assert(pixels);

   return pixels[32 * 64 + 32] >> 24;
}

static void
_eternity_test_tab_fade(const char *theme)
{
   Ecore_Evas *buffer = ecore_evas_buffer_new(64, 64);
   Evas *canvas;
   Evas_Object *win, *layout, *box, *content;
   unsigned int alpha;

   ecore_evas_alpha_set(buffer, EINA_TRUE);

   canvas = ecore_evas_get(buffer);
   win = elm_win_fake_add(buffer);
   layout = edje_object_add(canvas);
   assert(edje_object_file_set(layout, theme, "eternity/tab/content"));
   evas_object_resize(layout, 64, 64);
   evas_object_show(layout);

   /* Nested external content catches swallow colours that animate without
    * affecting the rendered widgets. */
   box = elm_box_add(win);
   content = evas_object_rectangle_add(canvas);
   evas_object_size_hint_weight_set(content, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(content, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_box_pack_end(box, content);
   evas_object_show(content);
   evas_object_show(box);
   assert(edje_object_part_swallow(layout, "eternity.content", box));
   assert(_eternity_test_fade_pixel(buffer, 0.02) == 255);
   edje_object_signal_emit(layout, "eternity,tab,out", "eternity");
   edje_object_message_signal_process(layout);

   alpha = _eternity_test_fade_pixel(buffer, 0.09);
   assert(alpha > 0 && alpha < 255);
   assert(_eternity_test_fade_pixel(buffer, 0.16) == 0);
   edje_object_signal_emit(layout, "eternity,tab,in", "eternity");
   edje_object_message_signal_process(layout);

   alpha = _eternity_test_fade_pixel(buffer, 0.09);
   assert(alpha > 0 && alpha < 255);
   assert(_eternity_test_fade_pixel(buffer, 0.16) == 255);
   edje_object_signal_emit(layout, "eternity,tab,out", "eternity");
   edje_object_message_signal_process(layout);
   _eternity_test_fade_pixel(buffer, 0.06);
   edje_object_signal_emit(layout, "eternity,tab,reset", "eternity");
   assert(_eternity_test_fade_pixel(buffer, 0.02) == 255);
   assert(_eternity_test_fade_pixel(buffer, 0.20) == 255);
   evas_object_del(layout);
   evas_object_del(win);
   ecore_evas_free(buffer);
}

static void
_eternity_test_alarm_popup_bounds(Eternity *app)
{
   Evas_Object *frame = evas_object_data_get(app->alarm_popup, "frame");
   Evas_Object *actions = evas_object_data_get(app->alarm_popup, "actions");
   Eina_List *children = elm_box_children_get(actions);
   Evas_Object *button = eina_list_data_get(children);
   int fx, fy, fw, fh, mx, my, mw, mh, bx, by, bw, bh;

   assert(frame && button && app->alarm_message);
   evas_smart_objects_calculate(evas_object_evas_get(app->win));
   evas_object_geometry_get(frame, &fx, &fy, &fw, &fh);
   evas_object_geometry_get(app->alarm_message, &mx, &my, &mw, &mh);
   evas_object_geometry_get(button, &bx, &by, &bw, &bh);
   assert(mw > 0 && mh > 0 && bw > 0 && bh > 0);
   assert(mx >= fx && mx + mw <= fx + fw);
   assert(my >= fy && my + mh <= by);
   assert(bx >= fx && bx + bw <= fx + fw);
   assert(by + bh + ELM_SCALE_SIZE(12) <= fy + fh);
   eina_list_free(children);
}

static void
_eternity_test_translations(void)
{
   char directory[] = "/tmp/eternity-intl-XXXXXX";
   const char *catalog = getenv("ETERNITY_TEST_CATALOG");
   const char *messages, *destination, *locale;
   Eternity app = { 0 };
   Evas_Object *actions, *button, *body, *hero;
   Eina_List *children;

   assert(catalog && mkdtemp(directory));
   messages = eina_slstr_printf("%s/zz/LC_MESSAGES", directory);
   assert(ecore_file_mkpath(messages));
   destination = eina_slstr_printf("%s/eternity.mo", messages);
   assert(ecore_file_cp(catalog, destination));

   assert(!setenv("LANGUAGE", "zz", 1));
   /* GNU gettext deliberately disables catalogs for the C locale, including
    * C.UTF-8 on some systems. Use an installed language locale as the base. */
   setlocale(LC_ALL, "");
   locale = setlocale(LC_MESSAGES, NULL);
   if (!locale || !strncmp(locale, "C", 1) || !strcmp(locale, "POSIX"))
      locale = setlocale(LC_ALL, "en_US.UTF-8");
   if (!locale) locale = setlocale(LC_ALL, "en_GB.UTF-8");
   if (!locale)
      {
         fprintf(stderr, "Translation check skipped: no non-C locale is installed.\n");
         assert(ecore_file_recursive_rm(directory));

         return;
      }
   assert(bindtextdomain(ETERNITY_GETTEXT_DOMAIN, directory));
   assert(bind_textdomain_codeset(ETERNITY_GETTEXT_DOMAIN, "UTF-8"));
   assert(!strcmp(_("Clocks"), "Horloges"));

   app.config = eternity_config_load();
   assert(app.config && eternity_ui_add(&app));
   assert(!strcmp(elm_object_text_get(app.tabs[0]), "Horloges"));
   eternity_menu_show(&app);
   assert(app.menu);
   actions = evas_object_data_get(app.menu, "actions");
   children = elm_box_children_get(actions);
   button = eina_list_data_get(children);
   assert(button);
   assert(!strcmp(elm_object_text_get(button), "Ajouter une horloge…"));
   assert(!strcmp(elm_object_style_get(button), "eternity/add"));
   eina_list_free(children);

   eternity_about_show(&app, NULL, NULL);
   body = evas_object_data_get(app.about, "body");
   children = elm_box_children_get(body);
   hero = eina_list_data_get(children);
   assert(hero);
   assert(!strcmp(elm_object_part_text_get(hero, "description"), "Un peu de temps, partout."));
   eina_list_free(children);

   eternity_ui_shutdown(&app);
   eternity_config_free(app.config);
   assert(ecore_file_recursive_rm(directory));
}

int
main(int argc, char **argv)
{
   Eternity app;
   const char *view, *preview_theme;
   int i, x, y, w, h;
   Evas_Object *content, *actions;
   Evas_Object *theme_button, *entry, *zones;
   Elm_Object_Item *item;
   Evas_Object *row;
   Evas *canvas;
   unsigned int count;
   Evas_Object *button;
   Eternity_Clock_Config *clock;
   Eina_List *children;
   Evas_Object *layout, *viewport;
   int win_w, win_h;
   unsigned int theme_count;
   const Eternity_Theme_Info *themes;
   unsigned int theme_index;
   const char *controls[] = { "menu", "minimize", "maximize", "close" };
   Evas_Object *frame_edje;
   unsigned int control;
   int alpha, analogue;
   const char *file, *group;
   Evas_Object *face;
   Efl_Canvas_Vg_Node *root;
   Eternity_Test_Motion motion;
   unsigned int clock_count;
   int fade_alpha;
   Evas_Object *map, *shade;
   int width, height;
   const unsigned int *pixels;
   unsigned int dusk, twilight;
   double preview_timer, preview_alarm;
   Evas_Object *scheduled_panel, *timer_panel;
   double scheduled, deadline;
   Evas_Object *popup;
   double future_timer;

   setenv("ALSA_CONFIG_PATH", "/dev/null", 1);
   assert(elm_init(argc, argv));
   assert(eternity_config_init());

   app = (Eternity){ 0 };
   app.config = eternity_config_load();
   assert(app.config);
   assert(eternity_ui_add(&app));
   assert(elm_win_borderless_get(app.win));
   eternity_ui_view_set(&app, EINA_FALSE);

   view = getenv("ETERNITY_TEST_VIEW");
   if (view)
      {
         preview_theme = getenv("ETERNITY_TEST_THEME");
         eternity_theme_set(&app, preview_theme
                                      ? preview_theme
                                      : (strstr(view, "porcelain") ? "porcelain" : "elaro-midnight"));
         if (strstr(view, "single"))
            {
               while (eina_list_count(app.config->clocks) > 1)
                  eternity_config_clock_remove(app.config,
                                               eina_list_last_data_get(app.config->clocks));
               evas_object_resize(app.win, ELM_SCALE_SIZE(400), ELM_SCALE_SIZE(480));
            }
         eternity_mode_set(&app, EINA_FALSE);
         if (strstr(view, "alarms")) evas_object_smart_callback_call(app.tabs[1], "clicked", NULL);
         if (strstr(view, "world")) eternity_ui_view_set(&app, EINA_TRUE);
         if (strstr(view, "analogue")) eternity_mode_set(&app, EINA_TRUE);
         if (strstr(view, "menu")) eternity_menu_show(&app);
         if (strstr(view, "dialog")) eternity_ui_clock_add_show(&app, NULL, NULL);
         if (strstr(view, "about")) eternity_about_show(&app, NULL, NULL);
         if (strstr(view, "ringing")) eternity_alarm_start(&app, 1);
         ecore_timer_add(0.1, _eternity_test_render, app.win);
         elm_run();
         eternity_ui_shutdown(&app);
         eternity_config_free(app.config);
         eternity_config_shutdown();
         elm_shutdown();

         return 0;
      }

   for (i = 0; i < 10; i++)
      {
         ecore_main_loop_iterate_may_block(EINA_FALSE);
         elm_win_render(app.win);
      }

   evas_object_geometry_get(app.frame, &x, &y, &w, &h);
   assert(x == 0 && y == 0 && w >= ELM_SCALE_SIZE(360) && h >= ELM_SCALE_SIZE(300));

   content = elm_object_part_content_get(app.frame, "eternity.content");
   assert(content);
   assert(eternity_theme_set(&app, "porcelain"));
   assert(content == elm_object_part_content_get(app.frame, "eternity.content"));
   assert(content == app.root);
   assert(elm_object_content_get(app.scroller) == app.box);
   assert(!strcmp(app.config->theme, "porcelain"));
   eternity_menu_show(&app);
   assert(app.menu);
   eternity_menu_show(&app);
   assert(!app.menu); /* Clicking the menu again toggles it closed. */
   eternity_menu_show(&app);
   evas_object_smart_callback_call(app.menu, "block,clicked", NULL);
   assert(!app.menu);
   eternity_menu_show(&app);
   evas_event_feed_key_down(evas_object_evas_get(app.win), "Escape", "Escape", NULL, NULL, 0, NULL);
   assert(!app.menu);
   eternity_menu_show(&app);

   theme_button = elm_table_child_get(evas_object_data_get(app.menu, "theme-table"), 0, 0);
   assert(theme_button);
   evas_object_smart_callback_call(theme_button, "changed", NULL);
   assert(!app.menu && !strcmp(app.config->theme, "undertow"));
   eternity_about_show(&app, NULL, NULL);
   assert(app.about);
   assert(eternity_theme_set(&app, "elaro-midnight"));
   assert(!app.about);
   eternity_about_show(&app, NULL, NULL);
   layout = evas_object_data_get(app.about, "frame");
   button = elm_object_part_content_get(layout, "eternity.close");
   assert(button);
   evas_smart_objects_calculate(evas_object_evas_get(app.win));
   evas_object_geometry_get(button, &x, &y, &w, &h);
   assert(w > 0 && h > 0);
   canvas = evas_object_evas_get(app.win);
   evas_event_feed_mouse_move(canvas, x + w / 2, y + h / 2, 0, NULL);
   evas_event_feed_mouse_down(canvas, 1, EVAS_BUTTON_NONE, 0, NULL);
   evas_event_feed_mouse_up(canvas, 1, EVAS_BUTTON_NONE, 0, NULL);
   edje_message_signal_process();
   assert(!app.about);
   eternity_about_show(&app, NULL, NULL);
   eternity_ui_clock_add_show(&app, NULL, NULL);
   assert(app.dialog);

   entry = evas_object_data_get(app.dialog, "label");
   elm_entry_entry_set(entry, "Tokyo");

   entry = evas_object_data_get(app.dialog, "search");
   elm_entry_entry_set(entry, "not-a-real-place");
   edje_message_signal_process();

   zones = evas_object_data_get(app.dialog, "zones");
   assert(!elm_genlist_first_item_get(zones));
   assert(elm_object_disabled_get(evas_object_data_get(app.dialog, "add")));
   elm_entry_entry_set(entry, "tOkYo");
   edje_message_signal_process();

   item = elm_genlist_first_item_get(zones);
   assert(item && !elm_genlist_item_next_get(item));
   assert(!strcmp(elm_object_item_data_get(item), "Asia/Tokyo"));

   for (i = 0; i < 10; i++)
      {
         ecore_main_loop_iterate_may_block(EINA_FALSE);
         elm_win_render(app.win);
      }

   row = elm_object_item_track(item);
   evas_object_geometry_get(row, &x, &y, &w, &h);
   assert(w > 0 && h > 0);

   canvas = evas_object_evas_get(app.win);
   evas_event_feed_mouse_move(canvas, x + w / 2, y + h / 2, 0, NULL);
   evas_event_feed_mouse_down(canvas, 1, EVAS_BUTTON_NONE, 0, NULL);
   evas_event_feed_mouse_up(canvas, 1, EVAS_BUTTON_NONE, 0, NULL);
   edje_message_signal_process();
   elm_object_item_untrack(item);
   assert(evas_object_data_get(app.dialog, "selected-zone"));

   count = eina_list_count(app.config->clocks);
   button = evas_object_data_get(app.dialog, "add");
   evas_object_smart_callback_call(button, "clicked", NULL);
   assert(!app.dialog);
   assert(eina_list_count(app.config->clocks) == count + 1);

   clock = eina_list_last_data_get(app.config->clocks);
   assert(!strcmp(clock->zone, "Asia/Tokyo"));

   /* The layout owns the remove action, independent of the selected theme. */
   children = elm_box_children_get(app.box);
   layout = eina_list_last_data_get(children);
   elm_layout_signal_emit(layout, "eternity,remove", "test");
   edje_object_message_signal_process(elm_layout_edje_get(layout));
   eina_list_free(children);
   assert(eina_list_count(app.config->clocks) == count);
   eternity_ui_clock_add_show(&app, NULL, NULL);
   assert(app.dialog);
   evas_event_feed_key_down(evas_object_evas_get(app.win), "Escape", "Escape", NULL, NULL, 0, NULL);
   assert(!app.dialog); /* Escape also works while the search entry owns focus. */
   evas_object_resize(app.win, ELM_SCALE_SIZE(360), ELM_SCALE_SIZE(300));

   for (i = 0; i < 10; i++)
      {
         ecore_main_loop_iterate_may_block(EINA_FALSE);
         elm_win_render(app.win);
      }

   eternity_ui_clock_add_show(&app, NULL, NULL);

   for (i = 0; i < 10; i++)
      {
         ecore_main_loop_iterate_may_block(EINA_FALSE);
         elm_win_render(app.win);
      }

   viewport = elm_object_content_get(app.dialog);
   evas_object_geometry_get(viewport, &x, &y, &w, &h);

   evas_object_geometry_get(app.win, NULL, NULL, &win_w, &win_h);
   assert(x >= 0 && y >= 0 && x + w <= win_w && y + h <= win_h);
   evas_object_del(app.dialog);

   themes = eternity_themes_get(&theme_count);
   assert(theme_count == 4);

   for (theme_index = 0; theme_index < theme_count; theme_index++)
      {
         assert(eternity_theme_set(&app, themes[theme_index].name));
         _eternity_test_tab_fade(app.theme_path);

         frame_edje = elm_layout_edje_get(app.frame);
         _eternity_test_accent(app.win, frame_edje, "motion_0");

         for (control = 0; control < EINA_C_ARRAY_LENGTH(controls); control++)
            {
               edje_object_signal_emit(frame_edje, "mouse,in", controls[control]);
               edje_object_message_signal_process(frame_edje);

               evas_object_color_get(edje_object_part_object_get(frame_edje, controls[control]),
                                     NULL, NULL, NULL, &alpha);
               assert(alpha == 0); /* No boxed background around border icons. */
               edje_object_signal_emit(frame_edje, "mouse,out", controls[control]);
            }

         for (analogue = 0; analogue < 2; analogue++)
            {
               eternity_mode_set(&app, analogue);
               assert(app.timer && ecore_timer_interval_get(app.timer) == 1.0);

               children = elm_box_children_get(app.box);
               layout = children->data;

               elm_layout_file_get(layout, &file, &group);
               assert(!strcmp(group, analogue ? "eternity/clock/analogue" : "eternity/clock"));
               edje_object_message_signal_process(elm_layout_edje_get(layout));
               if (analogue)
                  {
                     face = elm_object_part_content_get(layout, "eternity.face");
                     assert(face && !evas_object_map_enable_get(face));
                     assert(
                         !strcmp(efl_class_name_get(efl_class_get(face)), "Efl.Canvas.Vg.Object"));
                     root = efl_canvas_vg_object_root_node_get(face);
                     assert(efl_name_find(root, "dial"));

                     motion = (Eternity_Test_Motion){ .win = app.win,
                                                      .hand = efl_name_find(root, "second") };
                     assert(motion.hand);
                     ecore_timer_add(0.16, _eternity_test_motion_sample, &motion);
                     ecore_main_loop_begin();

                     /* The second hand should advance once during the sample window. */
                     assert(motion.changes == 1);
                  }

               eina_list_free(children);
            }
      }

   clock_count = eina_list_count(app.config->clocks);
   evas_object_smart_callback_call(app.tabs[2], "clicked", NULL);
   assert(app.tab_transition);
   ecore_timer_add(0.08, _eternity_test_alarm_wait, NULL);
   ecore_main_loop_begin();

   evas_object_color_get(edje_object_part_object_get(elm_layout_edje_get(app.tab_content), "fade"),
                         NULL, NULL, NULL, &fade_alpha);
   assert(fade_alpha > 0 && fade_alpha < 255);

   /* The latest tab click during fade-out wins. */
   evas_object_smart_callback_call(app.tabs[1], "clicked", NULL);
   evas_object_smart_callback_call(app.tabs[2], "clicked", NULL);
   ecore_timer_add(0.4, _eternity_test_alarm_wait, NULL);
   ecore_main_loop_begin();
   assert(!app.tab_transition && !evas_object_freeze_events_get(app.scroller));
   assert(app.config->world_view && app.timer);

   children = elm_box_children_get(app.box);
   assert(eina_list_count(children) == 1 && children->data == app.world);

   map = app.world;
   assert(map && elm_object_part_content_get(map, "eternity.shade"));
   eternity_world_update(map, 1774008000);

   shade = elm_object_part_content_get(map, "eternity.shade");

   evas_object_image_size_get(shade, &width, &height);

   pixels = evas_object_image_data_get(shade, EINA_FALSE);
   assert(pixels && width == 720 && height == 360);
   assert((pixels[180 * width + 360] >> 24) < 10);
   assert((pixels[180 * width] >> 24) > 150);

   /* Twilight progresses smoothly into a blue night, with readable geography. */
   dusk = pixels[180 * width + 548] >> 24;
   twilight = pixels[180 * width + 560] >> 24;
   assert(dusk > 0 && dusk < twilight && twilight < 180);
   assert((pixels[180 * width] & 255) > ((pixels[180 * width] >> 16) & 255));
   eina_list_free(children);
   assert(eternity_config_clock_add(app.config, "World Test", "Asia/Tokyo"));
   eternity_ui_clocks_rebuild(&app);

   children = elm_box_children_get(app.box);
   assert(eina_list_count(children) == 1 && children->data == app.world);
   eina_list_free(children);
   eternity_ui_view_set(&app, EINA_FALSE);

   children = elm_box_children_get(app.box);
   assert(eina_list_count(children) == clock_count + 1);

   layout = eina_list_last_data_get(children);
   elm_layout_signal_emit(layout, "eternity,remove", "test");
   edje_object_message_signal_process(elm_layout_edje_get(layout));
   eina_list_free(children);
   assert(eina_list_count(app.config->clocks) == clock_count);

   for (i = 0; i < 4; i++)
      {
         eternity_ui_view_set(&app, EINA_FALSE);
         eternity_theme_set(&app, i % 2 ? "elaro-midnight" : "porcelain");
         eternity_ui_view_set(&app, EINA_TRUE);
      }

   eternity_ui_view_set(&app, EINA_FALSE);
   assert(!strcmp(elm_object_text_get(app.tabs[0]), "Clocks"));
   assert(!strcmp(elm_object_text_get(app.tabs[1]), "Alarm Clock"));
   assert(!strcmp(elm_object_text_get(app.tabs[2]), "World Clock"));
   evas_object_smart_callback_call(app.tabs[1], "clicked", NULL);
   ecore_timer_add(0.4, _eternity_test_alarm_wait, NULL);
   ecore_main_loop_begin();
   assert(!app.tab_transition);
   assert(app.alarms_view && app.alarm_status && !app.world);
   assert(app.alarm_sound_button);

   preview_timer = app.config->alarm_deadline;
   preview_alarm = app.config->scheduled_deadline;
   evas_object_smart_callback_call(app.alarm_sound_button, "clicked", NULL);
   assert(app.alarm_preview && app.alarm_player && !app.alarm_ringing);
   evas_object_smart_callback_call(app.alarm_sound_button, "clicked", NULL);
   assert(!app.alarm_preview && !app.alarm_player);
   assert(app.config->alarm_deadline == preview_timer
          && app.config->scheduled_deadline == preview_alarm);

   /* An empty ALSA configuration exercises visible playback failure. */
   eternity_alarm_sound_preview(&app);
   ecore_timer_add(0.5, _eternity_test_alarm_wait, NULL);
   ecore_main_loop_begin();
   assert(!app.alarm_preview && !app.alarm_player && app.alarm_audio_failed);
   assert(strstr(elm_object_text_get(app.alarm_sound_button), "retry"));

   children = elm_box_children_get(app.box);
   scheduled_panel = children->data;
   timer_panel = eina_list_last_data_get(children);
   eina_list_free(children);
   elm_spinner_value_set(app.alarm_hours, 0);
   elm_spinner_value_set(app.alarm_minutes, 2);
   elm_spinner_value_set(app.alarm_seconds, 0);
   evas_object_smart_callback_call(evas_object_data_get(timer_panel, "start"), "clicked", NULL);
   assert(app.config->timer_seconds == 120);
   elm_spinner_value_set(app.scheduled_hours, 7);
   elm_spinner_value_set(app.scheduled_minutes, 30);
   evas_object_smart_callback_call(evas_object_data_get(scheduled_panel, "start"), "clicked", NULL);

   scheduled = app.config->scheduled_deadline;
   assert(scheduled > ecore_time_unix_get());
   assert(app.config->scheduled_hour == 7 && app.config->scheduled_minute == 30);

   deadline = app.config->alarm_deadline;
   assert(deadline > ecore_time_unix_get() && !app.alarm_ringing);
   assert(elm_object_disabled_get(app.alarm_minutes));
   eternity_ui_view_set(&app, EINA_TRUE);
   assert(app.world && app.config->alarm_deadline == deadline);
   eternity_theme_set(&app, "porcelain");
   assert(app.config->alarm_deadline == deadline);
   eternity_alarm_stop(&app);
   assert(!app.config->alarm_deadline && !app.alarm_popup && !app.alarm_player);
   assert(app.config->scheduled_deadline == scheduled);
   eternity_alarm_schedule_cancel(&app);
   assert(!app.config->scheduled_deadline);
   eternity_alarm_start(&app, 1);

   /* The alarm triggers even while the world map is selected. */
   ecore_timer_add(1.3, _eternity_test_alarm_wait, NULL);
   ecore_main_loop_begin();
   assert(app.alarm_ringing && app.alarm_popup);
   _eternity_test_accent(
       app.win, elm_layout_edje_get(evas_object_data_get(app.alarm_popup, "frame")), "alert_glow");
   _eternity_test_alarm_popup_bounds(&app);
   actions = evas_object_data_get(app.alarm_popup, "actions");
   children = elm_box_children_get(actions);
   assert(children && !strcmp(elm_object_text_get(children->data), "Stop alarm"));
   evas_object_smart_callback_call(children->data, "clicked", NULL);
   eina_list_free(children);
   assert(!app.alarm_ringing && !app.alarm_popup && !app.alarm_player);
   assert(app.config->alarm_deadline == 0);

   /* A restored, overdue deadline also triggers; dismissal stops playback. */
   app.config->alarm_deadline = ecore_time_unix_get() - 10;
   ecore_timer_add(0.3, _eternity_test_alarm_wait, NULL);
   ecore_main_loop_begin();
   assert(app.alarm_ringing && app.alarm_popup);

   popup = app.alarm_popup;
   evas_object_del(popup);
   assert(!app.alarm_ringing && !app.config->alarm_deadline && !app.alarm_player);

   /* A scheduled alarm rings while a future countdown stays armed. */
   eternity_alarm_start(&app, 120);

   future_timer = app.config->alarm_deadline;
   app.config->scheduled_deadline = ecore_time_unix_get() - 1;
   ecore_timer_add(0.3, _eternity_test_alarm_wait, NULL);
   ecore_main_loop_begin();
   assert(app.alarm_ringing && app.alarm_sources == 2 && app.alarm_popup);
   evas_object_del(app.alarm_popup);
   assert(!app.alarm_ringing && !app.config->scheduled_deadline);
   assert(app.config->alarm_deadline == future_timer);

   /* Simultaneous deadlines share one alert and stop together. */
   app.config->alarm_deadline = app.config->scheduled_deadline = ecore_time_unix_get() - 1;
   ecore_timer_add(0.3, _eternity_test_alarm_wait, NULL);
   ecore_main_loop_begin();
   assert(app.alarm_sources == 3 && app.alarm_popup);
   eternity_alarm_stop(&app);
   assert(app.alarm_sources == 2 && app.alarm_popup); /* Timer cancellation preserves the alarm. */
   eternity_alarm_schedule_cancel(&app);
   assert(!app.alarm_popup && !app.alarm_ringing && !app.alarm_player);
   eternity_ui_shutdown(&app);
   eternity_config_free(app.config);
   _eternity_test_translations();
   eternity_config_shutdown();
   elm_shutdown();

   return 0;
}
