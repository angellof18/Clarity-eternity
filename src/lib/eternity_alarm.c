
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eternity_compat.h"
#include "eternity.h"
#include "eternity_clock.h"

static void
_eternity_alarm_status_update(Eternity *app);

static void
_eternity_alarm_sound_button_update(Eternity *app)
{
   const char *style, *label;
   unsigned int count;
   const Eternity_Theme_Info *themes;
   unsigned int i;

   if (!app->alarm_sound_button) return;

   style = app->alarm_preview ? "eternity/stop" : "eternity/play";
   if (strcmp(elm_object_style_get(app->alarm_sound_button), style))
      elm_object_style_set(app->alarm_sound_button, style);
   label = app->config->theme;

   themes = eternity_themes_get(&count);

   for (i = 0; i < count; i++)
      if (!strcmp(label, themes[i].name))
         {
            label = _(themes[i].label);
            break;
         }

   elm_object_text_set(app->alarm_sound_button, app->alarm_preview ? _("Stop preview")
                                                : app->alarm_audio_failed
                                                    ? _("Sound unavailable • retry")
                                                    : eina_slstr_printf(_("Test %s sound"), label));
   elm_object_disabled_set(app->alarm_sound_button, app->alarm_ringing);
}

static void
_eternity_alarm_audio_stop(Eternity *app)
{
   if (app->alarm_player)
      {
         ecore_exe_kill(app->alarm_player);
         ecore_exe_free(app->alarm_player);
         app->alarm_player = NULL;
      }

   app->alarm_preview = EINA_FALSE;
   _eternity_alarm_sound_button_update(app);
}

static Eina_Bool
_eternity_alarm_audio_ended(void *data, int type EINA_UNUSED, void *event)
{
   Eternity *app = data;
   Ecore_Exe_Event_Del *ended = event;

   if (ended->exe == app->alarm_player)
      {
         app->alarm_player = NULL;
         app->alarm_preview = EINA_FALSE;
         app->alarm_audio_failed = ended->exit_code != 0 || ended->signalled;
         _eternity_alarm_status_update(app);
      }

   return ECORE_CALLBACK_PASS_ON;
}

/* Quote each argument for Ecore's command parser, including custom theme paths. */
static char *
_eternity_alarm_quote(const char *text)
{
   char *quoted = malloc(strlen(text) * 4 + 3);
   char *out;

   if (!quoted) return NULL;

   out = quoted;
   *out++ = '\'';

   for (; *text; text++)
      if (*text == '\'')
         {
            memcpy(out, "'\\''", 4);
            out += 4;
         }
      else *out++ = *text;
   *out++ = '\'';
   *out = 0;

   return quoted;
}

static Eina_Bool
_eternity_alarm_audio_play(Eternity *app)
{
   char *path, *extension, *file;

   if (app->alarm_player) return EINA_TRUE;

   path = strdup(app->theme_path);
   if (!path) return EINA_FALSE;

   extension = strrchr(path, '.');
   if (!extension)
      {
         free(path);

         return EINA_FALSE;
      }

   strcpy(extension, ".wav");

   file = _eternity_alarm_quote(path);
   if (file)
      app->alarm_player = ecore_exe_run(eina_slstr_printf("evaw %s", file), app);
   free(file);
   free(path);

   return app->alarm_player != NULL;
}

#define ETERNITY_ALARM_TIMER 1u
#define ETERNITY_ALARM_SCHEDULED 2u

static void
_eternity_alarm_status_update(Eternity *app)
{
   char text[160];
   int seconds;
   Eina_Bool active;
   struct tm local;
   time_t deadline;
   const char *message;

   if (app->alarm_status)
      {
         if (app->alarm_sources & ETERNITY_ALARM_TIMER)
            snprintf(text, sizeof(text), "%s", _("Timer finished"));
         else if (app->config->alarm_deadline > 0)
            {
               seconds = fmax(0, ceil(app->config->alarm_deadline - ecore_time_unix_get()));
               snprintf(text, sizeof(text), _("Time remaining: %02d:%02d:%02d"), seconds / 3600,
                        (seconds / 60) % 60, seconds % 60);
            }
         else snprintf(text, sizeof(text), "%s", _("Set a countdown timer"));
         elm_object_text_set(app->alarm_status, text);

         active = app->config->alarm_deadline > 0;
         eternity_theme_button_active_set(evas_object_data_get(app->win, "start-timer"), active);
         elm_object_disabled_set(app->alarm_hours, active);
         elm_object_disabled_set(app->alarm_minutes, active);
         elm_object_disabled_set(app->alarm_seconds, active);
      }

   if (app->scheduled_status)
      {
         if (app->alarm_sources & ETERNITY_ALARM_SCHEDULED)
            snprintf(text, sizeof(text), "%s", _("Your alarm is ringing"));
         else if (app->config->scheduled_deadline > 0)
            {
               deadline = (time_t)app->config->scheduled_deadline;
               if (eternity_localtime(&deadline, &local))
                  strftime(text, sizeof(text),
                           app->config->hour12 ? _("Next alarm: %a %d %b, %I:%M %p %Z")
                                               : _("Next alarm: %a %d %b, %H:%M %Z"),
                           &local);
               else snprintf(text, sizeof(text), "%s", _("Alarm is set"));
            }
         else snprintf(text, sizeof(text), "%s",
                  app->config->hour12 ? _("Choose a time • local time, 12-hour clock")
                                      : _("Choose a time • local time, 24-hour clock"));
         elm_object_text_set(app->scheduled_status, text);

         active = app->config->scheduled_deadline > 0;
         eternity_theme_button_active_set(evas_object_data_get(app->win, "start-scheduled"), active);
         elm_object_disabled_set(app->scheduled_hours, active);
         if (evas_object_data_get(app->scheduled_hours, "pm-button"))
            elm_object_disabled_set(evas_object_data_get(app->scheduled_hours, "pm-button"), active);
         elm_object_disabled_set(app->scheduled_minutes, active);
      }

   if (app->alarm_message)
      {
         message = app->alarm_sources == 3 ? _("Your alarm and timer have finished.")
                   : app->alarm_sources & ETERNITY_ALARM_SCHEDULED
                       ? _("It is time for your alarm.")
                       : _("Your countdown has finished.");
         elm_object_text_set(
             app->alarm_message,
             app->alarm_audio_failed
                 ? eina_slstr_printf(_("%s<br/>Sound unavailable; check your audio output."),
                                     message)
                 : message);
      }

   _eternity_alarm_sound_button_update(app);
}

void
eternity_alarm_sound_preview(Eternity *app)
{
   if (app->alarm_ringing) return;
   if (app->alarm_preview) _eternity_alarm_audio_stop(app);
   else
      {
         app->alarm_audio_failed = EINA_FALSE;
         app->alarm_preview = EINA_TRUE;
         if (!_eternity_alarm_audio_play(app))
            {
               app->alarm_preview = EINA_FALSE;
               app->alarm_audio_failed = EINA_TRUE;
            }
      }

   _eternity_alarm_status_update(app);
}

static void
_eternity_alarm_sound_preview_clicked(void *data, Evas_Object *object EINA_UNUSED,
                                      void *info EINA_UNUSED)
{
   eternity_alarm_sound_preview(data);
}

static void
_eternity_alarm_cancel(Eternity *app, unsigned int sources)
{
   Evas_Object *popup;

   if (sources & ETERNITY_ALARM_TIMER) app->config->alarm_deadline = 0;
   if (sources & ETERNITY_ALARM_SCHEDULED) app->config->scheduled_deadline = 0;
   app->alarm_sources &= ~sources;
   app->alarm_ringing = app->alarm_sources != 0;
   if (!app->alarm_ringing)
      {
         elm_win_urgent_set(app->win, EINA_FALSE);
         elm_layout_signal_emit(app->frame, "eternity,alarm,quiet", "eternity");
         _eternity_alarm_audio_stop(app);
         if (app->alarm_popup)
            {
               popup = app->alarm_popup;
               app->alarm_popup = app->alarm_message = NULL;
               evas_object_del(popup);
            }
      }

   _eternity_alarm_status_update(app);
   eternity_ui_save(app);
}

void
eternity_alarm_stop(Eternity *app)
{
   _eternity_alarm_cancel(app, ETERNITY_ALARM_TIMER);
}

void
eternity_alarm_schedule_cancel(Eternity *app)
{
   _eternity_alarm_cancel(app, ETERNITY_ALARM_SCHEDULED);
}

static void
_eternity_alarm_stop_clicked(void *data, Evas_Object *object EINA_UNUSED, void *info EINA_UNUSED)
{
   eternity_alarm_stop(data);
}

static void
_eternity_alarm_dismiss_clicked(void *data, Evas_Object *object EINA_UNUSED, void *info EINA_UNUSED)
{
   Eternity *app = data;

   _eternity_alarm_cancel(app, app->alarm_sources);
}

static void
_eternity_alarm_popup_deleted(void *data, Evas *evas EINA_UNUSED, Evas_Object *object EINA_UNUSED,
                              void *info EINA_UNUSED)
{
   Eternity *app = data;

   if (!app->alarm_popup) return;

   app->alarm_popup = app->alarm_message = NULL;
   _eternity_alarm_cancel(app, app->alarm_sources);
}

static Eina_Bool
_eternity_alarm_tick(void *data)
{
   Eternity *app = data;
   double now = ecore_time_unix_get();
   unsigned int due = 0;
   Evas_Object *body, *frame;

   if (app->config->alarm_deadline > 0 && now >= app->config->alarm_deadline)
      due |= ETERNITY_ALARM_TIMER;
   if (app->config->scheduled_deadline > 0 && now >= app->config->scheduled_deadline)
      due |= ETERNITY_ALARM_SCHEDULED;
   if (due & ~app->alarm_sources)
      {
         if (app->alarm_preview) _eternity_alarm_audio_stop(app);
         app->alarm_sources |= due;
         app->alarm_ringing = EINA_TRUE;
         app->alarm_repeat = 0;
         if (app->dialog) evas_object_del(app->dialog);
         if (app->menu) evas_object_del(app->menu);
         if (app->about) evas_object_del(app->about);
         if (!app->alarm_popup)
            {
               app->alarm_popup = eternity_popup_add(app, _("Alarm Clock"), EINA_FALSE);

               body = evas_object_data_get(app->alarm_popup, "body");
               app->alarm_message = eternity_popup_label_add(body, "");
               eternity_popup_button_add(app->alarm_popup, _("Stop alarm"),
                                         _eternity_alarm_dismiss_clicked, app);
               evas_object_event_callback_add(app->alarm_popup, EVAS_CALLBACK_DEL,
                                              _eternity_alarm_popup_deleted, app);
               frame = evas_object_data_get(app->alarm_popup, "frame");
               elm_layout_signal_emit(frame, "eternity,alarm,ring", "eternity");
               _eternity_alarm_status_update(app);
               eternity_popup_show(app->alarm_popup);
            }

         elm_layout_signal_emit(app->frame, "eternity,alarm,ring", "eternity");
         elm_win_urgent_set(app->win, EINA_TRUE);
         /* Native-decoration theme: a window restored by the app can come back unpainted,
          * so a minimized window is left alone and only its task button flashes. */
         if (!(eternity_theme_native_get(app) && elm_win_iconified_get(app->win)))
            {
               elm_win_iconified_set(app->win, EINA_FALSE);
               elm_win_raise(app->win);
            }
      }

   if (app->alarm_ringing && now >= app->alarm_repeat)
      {
         app->alarm_audio_failed = !_eternity_alarm_audio_play(app);
         app->alarm_repeat = now + 3;
      }

   _eternity_alarm_status_update(app);

   return ECORE_CALLBACK_RENEW;
}

void
eternity_alarm_start(Eternity *app, int seconds)
{
   if (seconds < 1 || seconds > 359999) return;

   eternity_alarm_stop(app);
   app->config->timer_seconds = seconds;
   app->config->alarm_deadline = ecore_time_unix_get() + seconds;
   _eternity_alarm_status_update(app);
   eternity_ui_save(app);
}

Eina_Bool
eternity_alarm_schedule(Eternity *app, int hour, int minute)
{
   time_t deadline = eternity_clock_alarm_next((time_t)ecore_time_unix_get(), hour, minute);

   if (deadline == (time_t)-1) return EINA_FALSE;

   eternity_alarm_schedule_cancel(app);
   app->config->scheduled_hour = hour;
   app->config->scheduled_minute = minute;
   app->config->scheduled_deadline = (double)deadline;
   _eternity_alarm_status_update(app);
   eternity_ui_save(app);

   return EINA_TRUE;
}

static void
_eternity_alarm_start_clicked(void *data, Evas_Object *object EINA_UNUSED, void *info EINA_UNUSED)
{
   Eternity *app = data;
   int seconds = (int)elm_spinner_value_get(app->alarm_hours) * 3600
                 + (int)elm_spinner_value_get(app->alarm_minutes) * 60
                 + (int)elm_spinner_value_get(app->alarm_seconds);

   if (seconds) eternity_alarm_start(app, seconds);
   else elm_object_text_set(app->alarm_status, _("Choose a duration greater than zero"));
}

/* 12/24-hour alarm hour. In 12-hour mode the spinner shows 1-12 and an AM/PM button follows it;
 * the value handed to the scheduler is always 0-23. State lives in evas data on the spinner. */
static int
_eternity_alarm_scheduled_hour_get(Eternity *app)
{
   int value = (int)elm_spinner_value_get(app->scheduled_hours);

   if (!evas_object_data_get(app->scheduled_hours, "mode12")) return value;

   return value % 12 + (evas_object_data_get(app->scheduled_hours, "pm") ? 12 : 0);
}

static void
_eternity_alarm_pm_clicked(void *data, Evas_Object *object, void *info EINA_UNUSED)
{
   Eternity *app = data;
   Eina_Bool pm = !evas_object_data_get(app->scheduled_hours, "pm");

   evas_object_data_set(app->scheduled_hours, "pm", pm ? (void *)1 : NULL);
   elm_object_text_set(object, pm ? "PM" : "AM");
}

void
eternity_alarm_hour_format_update(Eternity *app)
{
   Evas_Object *hours = app->scheduled_hours, *button, *box;
   Eina_Bool want = !!app->config->hour12;
   int hour;

   if (!hours) return;
   box = evas_object_data_get(hours, "time-box");
   if (!box) return;
   button = evas_object_data_get(hours, "pm-button");
   if (!!evas_object_data_get(hours, "mode12") == want) return;

   hour = _eternity_alarm_scheduled_hour_get(app); /* read under the current (old) mode */
   if (want)
      {
         if (!button)
            {
               button = elm_button_add(box);
               elm_object_style_set(button, "eternity");
               evas_object_size_hint_min_set(button, ELM_SCALE_SIZE(64), 0);
               evas_object_size_hint_weight_set(button, EVAS_HINT_EXPAND, 0);
               evas_object_size_hint_align_set(button, EVAS_HINT_FILL, 0.5);
               evas_object_smart_callback_add(button, "clicked", _eternity_alarm_pm_clicked, app);
               evas_object_data_set(hours, "pm-button", button);
            }
         elm_spinner_min_max_set(hours, 1, 12);
         evas_object_data_set(hours, "mode12", (void *)1);
         evas_object_data_set(hours, "pm", hour >= 12 ? (void *)1 : NULL);
         elm_spinner_value_set(hours, hour % 12 ? hour % 12 : 12);
         elm_object_disabled_set(button, elm_object_disabled_get(hours));
         elm_box_pack_end(box, button);
         evas_object_show(button);
         elm_object_text_set(button, hour >= 12 ? "PM" : "AM");
      }
   else
      {
         evas_object_data_del(hours, "mode12");
         evas_object_data_del(hours, "pm");
         elm_spinner_min_max_set(hours, 0, 23);
         elm_spinner_value_set(hours, hour);
         if (button)
            {
               elm_box_unpack(box, button);
               evas_object_hide(button);
            }
      }
}

static void
_eternity_alarm_schedule_clicked(void *data, Evas_Object *object EINA_UNUSED,
                                 void *info EINA_UNUSED)
{
   Eternity *app = data;

   if (!eternity_alarm_schedule(app, _eternity_alarm_scheduled_hour_get(app),
                                (int)elm_spinner_value_get(app->scheduled_minutes)))
      elm_object_text_set(app->scheduled_status, _("Unable to set this alarm time"));
}

static void
_eternity_alarm_schedule_cancel_clicked(void *data, Evas_Object *object EINA_UNUSED,
                                        void *info EINA_UNUSED)
{
   eternity_alarm_schedule_cancel(data);
}

static Evas_Object *
_eternity_alarm_spinner_add(Evas_Object *box, const char *format, int maximum, int value)
{
   Evas_Object *spinner = elm_spinner_add(box);

   elm_object_style_set(spinner, "eternity");
   elm_spinner_label_format_set(spinner, format);
   elm_spinner_min_max_set(spinner, 0, maximum);
   elm_spinner_step_set(spinner, 1);
   elm_spinner_editable_set(spinner, EINA_TRUE);
   elm_spinner_value_set(spinner, value);
   evas_object_size_hint_weight_set(spinner, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(spinner, EVAS_HINT_FILL, 0.5);
   elm_box_pack_end(box, spinner);
   evas_object_show(spinner);

   return spinner;
}

static Evas_Object *
_eternity_alarm_panel_add(Eternity *app, const char *title, Evas_Object **body)
{
   Evas_Object *panel = elm_layout_add(app->box);

   elm_layout_file_set(panel, app->theme_path, "eternity/popup");
   elm_object_part_text_set(panel, "eternity.title", title);
   *body = elm_box_add(panel);
   elm_box_padding_set(*body, 0, ELM_SCALE_SIZE(8));
   elm_box_align_set(*body, 0.5, 0);
   evas_object_size_hint_weight_set(*body, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(*body, EVAS_HINT_FILL, 0);
   elm_object_part_content_set(panel, "eternity.content", *body);
   evas_object_show(*body);
   evas_object_size_hint_weight_set(panel, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(panel, EVAS_HINT_FILL, 0);
   elm_box_pack_end(app->box, panel);
   evas_object_show(panel);

   return panel;
}

static void
_eternity_alarm_start_deleted(void *data, Evas *evas EINA_UNUSED, Evas_Object *obj,
                              void *info EINA_UNUSED)
{
   Eternity *app = data;
   const char *slot = evas_object_data_get(obj, "slot");

   if (slot && app->win && evas_object_data_get(app->win, slot) == obj)
      evas_object_data_del(app->win, slot);
}

static void
_eternity_alarm_actions_add(Eternity *app, Evas_Object *panel, Evas_Object *body,
                            Eina_Bool scheduled)
{
   Evas_Object *actions = elm_box_add(body);
   unsigned int i;
   Evas_Object *button;
   Evas_Smart_Cb callback;

   elm_box_horizontal_set(actions, EINA_TRUE);
   elm_box_homogeneous_set(actions, EINA_TRUE);
   elm_box_padding_set(actions, ELM_SCALE_SIZE(4), 0);
   evas_object_size_hint_weight_set(actions, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(actions, EVAS_HINT_FILL, 0.5);

   for (i = 0; i < 2; i++)
      {
         button = elm_button_add(actions);
         elm_object_style_set(button, i ? "eternity/stop" : "eternity/play");
         elm_object_text_set(button,
                             i ? _("Cancel") : (scheduled ? _("Set alarm") : _("Start timer")));
         evas_object_data_set(panel, i ? "stop" : "start", button);
         if (!i)
            {
               const char *slot = scheduled ? "start-scheduled" : "start-timer";

               evas_object_data_set(button, "slot", slot);
               evas_object_data_set(app->win, slot, button);
               evas_object_event_callback_add(button, EVAS_CALLBACK_DEL,
                                              _eternity_alarm_start_deleted, app);
               eternity_theme_button_active_set(button, scheduled
                                                ? app->config->scheduled_deadline > 0
                                                : app->config->alarm_deadline > 0);
            }
         evas_object_size_hint_weight_set(button, EVAS_HINT_EXPAND, 0);
         evas_object_size_hint_align_set(button, EVAS_HINT_FILL, 0.5);

         callback = scheduled ? (i ? _eternity_alarm_schedule_cancel_clicked
                                   : _eternity_alarm_schedule_clicked)
                              : (i ? _eternity_alarm_stop_clicked : _eternity_alarm_start_clicked);
         evas_object_smart_callback_add(button, "clicked", callback, app);
         elm_box_pack_end(actions, button);
         evas_object_show(button);
      }

   elm_box_pack_end(body, actions);
   evas_object_show(actions);
}

void
eternity_alarm_view_add(Eternity *app)
{
   Evas_Object *body;
   Evas_Object *panel = _eternity_alarm_panel_add(app, _("Alarm Clock"), &body);
   Evas_Object *time;
   int seconds;

   app->scheduled_status = eternity_popup_label_add(body, "");

   time = elm_box_add(body);
   elm_box_horizontal_set(time, EINA_TRUE);
   elm_box_homogeneous_set(time, EINA_TRUE);
   elm_box_padding_set(time, ELM_SCALE_SIZE(8), 0);
   evas_object_size_hint_weight_set(time, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(time, EVAS_HINT_FILL, 0.5);
   app->scheduled_hours
       = _eternity_alarm_spinner_add(time, _("%02.0f h"), 23, app->config->scheduled_hour);
   evas_object_data_set(app->scheduled_hours, "time-box", time);
   app->scheduled_minutes
       = _eternity_alarm_spinner_add(time, _("%02.0f m"), 59, app->config->scheduled_minute);
   eternity_alarm_hour_format_update(app);
   elm_box_pack_end(body, time);
   evas_object_show(time);
   _eternity_alarm_actions_add(app, panel, body, EINA_TRUE);

   app->alarm_sound_button = elm_button_add(body);
   elm_object_style_set(app->alarm_sound_button, "eternity/play");
   evas_object_size_hint_weight_set(app->alarm_sound_button, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(app->alarm_sound_button, EVAS_HINT_FILL, 0.5);
   evas_object_smart_callback_add(app->alarm_sound_button, "clicked",
                                  _eternity_alarm_sound_preview_clicked, app);
   elm_box_pack_end(body, app->alarm_sound_button);
   evas_object_show(app->alarm_sound_button);
   eternity_popup_label_add(body, _("Rings once at the next chosen local time."));
   evas_object_size_hint_min_set(panel, ELM_SCALE_SIZE(300), ELM_SCALE_SIZE(230));

   panel = _eternity_alarm_panel_add(app, _("Countdown"), &body);
   app->alarm_status = eternity_popup_label_add(body, "");

   seconds = app->config->timer_seconds;
   app->alarm_hours = _eternity_alarm_spinner_add(body, _("%02.0f hours"), 99, seconds / 3600);
   app->alarm_minutes
       = _eternity_alarm_spinner_add(body, _("%02.0f minutes"), 59, seconds / 60 % 60);
   app->alarm_seconds = _eternity_alarm_spinner_add(body, _("%02.0f seconds"), 59, seconds % 60);
   _eternity_alarm_actions_add(app, panel, body, EINA_FALSE);
   eternity_popup_label_add(body, _("Keep Eternity open to hear your alarms."));
   evas_object_size_hint_min_set(panel, ELM_SCALE_SIZE(300), ELM_SCALE_SIZE(280));
   _eternity_alarm_status_update(app);
}

void
eternity_alarm_init(Eternity *app)
{
   app->alarm_player_handler
       = ecore_event_handler_add(ECORE_EXE_EVENT_DEL, _eternity_alarm_audio_ended, app);
   app->alarm_timer = ecore_timer_add(0.1, _eternity_alarm_tick, app);
}

void
eternity_alarm_shutdown(Eternity *app)
{
   Evas_Object *popup;

   if (app->alarm_timer) ecore_timer_del(app->alarm_timer);
   if (app->alarm_player_handler) ecore_event_handler_del(app->alarm_player_handler);
   app->alarm_timer = NULL;
   app->alarm_player_handler = NULL;
   _eternity_alarm_audio_stop(app);
   if (app->alarm_popup)
      {
         popup = app->alarm_popup;
         app->alarm_popup = app->alarm_message = NULL;
         evas_object_del(popup);
      }
}
