#ifndef ETERNITY_H
#define ETERNITY_H
#include <Elementary.h>
#include "eternity_build.h"
#include "eternity_intl.h"
#include "eternity_config.h"

typedef struct
{
   const char *name, *label, *icon;
} Eternity_Theme_Info;

const Eternity_Theme_Info *
eternity_themes_get(unsigned int *count);

typedef struct
{
   Eternity_Config *config;
   Evas_Object *win, *frame, *box, *menu, *about, *dialog;
   Evas_Object *root, *scroller, *tabs[3], *world;
   Eina_Bool alarms_view, alarm_ringing, motion_active;
   unsigned int alarm_sources;
   Eina_Bool alarm_preview, alarm_audio_failed;
   Evas_Object *alarm_sound_button;
   Evas_Object *scheduled_status, *scheduled_hours, *scheduled_minutes, *alarm_message;
   Evas_Object *alarm_status, *alarm_hours, *alarm_minutes, *alarm_seconds, *alarm_popup;
   Ecore_Timer *alarm_timer;
   Ecore_Exe *alarm_player;
   Ecore_Event_Handler *alarm_player_handler;
   double alarm_repeat;
   Ecore_Timer *timer;
   Evas_Object *tab_content;
   unsigned int tab_target;
   Eina_Bool tab_transition, tab_rebuilding;
   Eina_List *clocks;
   char *theme_path;
   Elm_Theme *theme;
} Eternity;

void
eternity_alarm_sound_preview(Eternity *app);
void
eternity_alarm_view_add(Eternity *app);
Eina_Bool
eternity_alarm_schedule(Eternity *app, int hour, int minute);
void
eternity_alarm_schedule_cancel(Eternity *app);
void
eternity_alarm_start(Eternity *app, int seconds);
void
eternity_alarm_stop(Eternity *app);
void
eternity_alarm_init(Eternity *app);
void
eternity_alarm_shutdown(Eternity *app);
Eina_Bool
eternity_ui_add(Eternity *app);
void
eternity_ui_shutdown(Eternity *app);
void
eternity_ui_view_set(Eternity *app, Eina_Bool world);
void
eternity_ui_clocks_rebuild(Eternity *app);
void
eternity_ui_clock_add_show(void *data, Evas_Object *obj, void *info);
void
eternity_ui_quit(void *data, Evas_Object *obj, void *info);
void
eternity_ui_save(Eternity *app);
void
eternity_popup_show(Evas_Object *popup);
Evas_Object *
eternity_popup_add(Eternity *app, const char *title, Eina_Bool menu);
Evas_Object *
eternity_popup_button_add(Evas_Object *popup, const char *label, Evas_Smart_Cb cb, void *data);
Evas_Object *
eternity_popup_label_add(Evas_Object *box, const char *text);
void
eternity_popup_close(void *data, Evas_Object *obj, void *info);
void
eternity_mode_set(Eternity *app, Eina_Bool analogue);
void eternity_hour12_set(Eternity *app, Eina_Bool hour12);
void eternity_alarm_hour_format_update(Eternity *app);
void
eternity_menu_show(Eternity *app);
void
eternity_about_show(void *data, Evas_Object *obj, void *info);
char *
eternity_theme_path_get(const char *name);
void
eternity_theme_shadow_geometry_update(void *data, Evas *canvas, Evas_Object *frame, void *event);
void
eternity_theme_window_state_update(void *data, Evas_Object *window, void *event);
Eina_Bool
eternity_theme_set(Eternity *app, const char *name);
void eternity_color_classes_sync(Eternity *app);
Eina_Bool eternity_theme_native_get(Eternity *app);
void eternity_theme_button_active_set(Evas_Object *button, Eina_Bool active);
#endif
