#include "eternity.h"
#include <string.h>
#include <stdint.h>

static void
_eternity_popup_resize(void *data, Evas *evas, Evas_Object *obj, void *info);

static void
_eternity_popup_size_job(void *data)
{
   Evas_Object *popup = data;

   evas_object_data_del(popup, "size-job");
   _eternity_popup_resize(popup, NULL, NULL, NULL);
}

static void
_eternity_popup_size_changed(void *data, Evas *evas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
                             void *info EINA_UNUSED)
{
   Evas_Object *popup = data;
   Ecore_Job *job;

   if (evas_object_data_get(popup, "deleting") || evas_object_data_get(popup, "sizing")
       || evas_object_data_get(popup, "size-job"))
      return;

   job = ecore_job_add(_eternity_popup_size_job, popup);
   evas_object_data_set(popup, "size-job", job);
}

void
eternity_popup_close(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   evas_object_del(data);
}

static void
_eternity_popup_key(void *data, Evas *evas EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *info)
{
   Evas_Event_Key_Down *event = info;

   if (!strcmp(event->keyname, "Escape"))
      {
         event->event_flags |= EVAS_EVENT_FLAG_ON_HOLD;
         evas_object_del(data);
      }
}

Evas_Object *
eternity_popup_label_add(Evas_Object *box, const char *text)
{
   Evas_Object *label = elm_label_add(box);

   elm_object_style_set(label, "eternity");
   elm_label_line_wrap_set(label, ELM_WRAP_WORD);
   elm_label_wrap_width_set(label, ELM_SCALE_SIZE(280));
   elm_object_text_set(label, text);
   evas_object_size_hint_weight_set(label, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(label, EVAS_HINT_FILL, 0.5);
   elm_box_pack_end(box, label);
   evas_object_show(label);

   return label;
}

Evas_Object *
eternity_popup_button_add(Evas_Object *popup, const char *label, Evas_Smart_Cb cb, void *data)
{
   Evas_Object *box = evas_object_data_get(popup, "actions");
   Evas_Object *button = elm_button_add(box);
   const char *style = "eternity";

   const struct
   {
      const char *label, *style;
   } styles[]
       = { { N_("Add clock…"), "eternity/add" },      { N_("Add clock"), "eternity/add" },
           { N_("About Eternity"), "eternity/info" }, { N_("Quit"), "eternity/power" },
           { N_("Digital"), "eternity/digital" },     { N_("Analogue"), "eternity/analogue" },
           { N_("Atelier"), "eternity/leaf" },
           { N_("24-hour"), "eternity/clock" },       { N_("12-hour"), "eternity/clock" },
           { N_("Close"), "eternity/close" },         { N_("Cancel"), "eternity/close" },
           { N_("Stop alarm"), "eternity/stop" } };

   unsigned int i;

   for (i = 0; i < EINA_C_ARRAY_LENGTH(styles); i++)
      if (!strcmp(label, _(styles[i].label)))
         {
            style = styles[i].style;
            break;
         }

   elm_object_style_set(button, style);
   elm_object_text_set(button, label);
   evas_object_size_hint_weight_set(button, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(button, EVAS_HINT_FILL, 0.5);
   evas_object_smart_callback_add(button, "clicked", cb, data);
   elm_box_pack_end(box, button);
   evas_object_show(button);

   return button;
}

static void
_eternity_popup_deleted(void *data, Evas *evas EINA_UNUSED, Evas_Object *obj,
                        void *info EINA_UNUSED)
{
   Eternity *app = data;
   Ecore_Job *job = evas_object_data_get(obj, "size-job");

   evas_object_data_set(obj, "deleting", (void *)1);
   if (job) ecore_job_del(job);
   evas_object_event_callback_del_full(app->win, EVAS_CALLBACK_RESIZE, _eternity_popup_resize, obj);
   if (app->frame) elm_object_focus_set(app->frame, EINA_TRUE);
}

Evas_Object *
eternity_popup_add(Eternity *app, const char *title, Eina_Bool menu)
{
   Evas_Object *popup = elm_notify_add(app->win);
   Evas_Object *frame, *root, *body, *actions, *viewport, *spacer, *scroller;

   elm_object_theme_set(popup, app->theme);
   elm_object_style_set(popup, "eternity");
   { Eina_Bool native = app->config->theme && !strcmp(app->config->theme, "clarity");
      double a = (menu && !native) ? 0.0 : 0.5;
      elm_notify_align_set(popup, a, a); }
   elm_notify_allow_events_set(popup, EINA_FALSE);
   evas_object_smart_callback_add(popup, "block,clicked", eternity_popup_close, popup);
   evas_object_event_callback_add(popup, EVAS_CALLBACK_KEY_DOWN, _eternity_popup_key, popup);
   evas_object_event_callback_add(popup, EVAS_CALLBACK_DEL, _eternity_popup_deleted, app);

   frame = elm_layout_add(popup);
   elm_layout_file_set(frame, app->theme_path, menu ? "eternity/menu" : "eternity/popup");
   elm_object_part_text_set(frame, "eternity.title", title);

   root = elm_box_add(frame);
   elm_box_padding_set(root, 0, ELM_SCALE_SIZE(10));
   evas_object_size_hint_weight_set(root, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(root, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_object_part_content_set(frame, "eternity.content", root);
   evas_object_show(root);

   body = elm_box_add(root);
   elm_box_padding_set(body, 0, ELM_SCALE_SIZE(6));
   evas_object_size_hint_weight_set(body, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(body, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_box_pack_end(root, body);
   evas_object_show(body);

   actions = elm_box_add(root);
   elm_box_horizontal_set(actions, !menu);
   elm_box_padding_set(actions, ELM_SCALE_SIZE(8), ELM_SCALE_SIZE(3));
   evas_object_size_hint_weight_set(actions, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(actions, EVAS_HINT_FILL, 0.5);
   elm_box_pack_end(root, actions);
   evas_object_show(actions);
   evas_object_data_set(popup, "body", body);
   evas_object_data_set(popup, "actions", actions);
   evas_object_data_set(popup, "frame", frame);
   evas_object_data_set(popup, "app", app);
   evas_object_data_set(popup, "menu", (void *)(uintptr_t)menu);
   evas_object_event_callback_add(body, EVAS_CALLBACK_CHANGED_SIZE_HINTS,
                                  _eternity_popup_size_changed, popup);
   evas_object_event_callback_add(actions, EVAS_CALLBACK_CHANGED_SIZE_HINTS,
                                  _eternity_popup_size_changed, popup);

   viewport = elm_table_add(popup);
   spacer = evas_object_rectangle_add(evas_object_evas_get(popup));
   evas_object_color_set(spacer, 0, 0, 0, 0);
   evas_object_pass_events_set(spacer, EINA_TRUE);
   elm_table_pack(viewport, spacer, 0, 0, 1, 1);
   evas_object_show(spacer);

   scroller = elm_scroller_add(viewport);
   elm_object_style_set(scroller, "eternity");
   elm_scroller_policy_set(scroller, ELM_SCROLLER_POLICY_OFF, ELM_SCROLLER_POLICY_AUTO);
   evas_object_size_hint_weight_set(scroller, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(scroller, EVAS_HINT_FILL, EVAS_HINT_FILL);
   evas_object_size_hint_weight_set(frame, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(frame, EVAS_HINT_FILL, 0);
   elm_object_content_set(scroller, frame);
   elm_table_pack(viewport, scroller, 0, 0, 1, 1);
   evas_object_show(frame);
   evas_object_show(scroller);
   evas_object_data_set(popup, "viewport", spacer);
   elm_object_content_set(popup, viewport);
   evas_object_event_callback_add(app->win, EVAS_CALLBACK_RESIZE, _eternity_popup_resize, popup);
   elm_object_focus_allow_set(popup, EINA_TRUE);
   elm_object_focus_set(popup, EINA_TRUE);

   return popup;
}

static void
_eternity_popup_resize(void *data, Evas *evas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
                       void *info EINA_UNUSED)
{
   Evas_Object *popup = data;
   Eternity *app = evas_object_data_get(popup, "app");
   Evas_Object *frame = evas_object_data_get(popup, "frame");
   Evas_Object *spacer = evas_object_data_get(popup, "viewport");
   Eina_Bool menu = !!evas_object_data_get(popup, "menu");
   int width, height, min_w, min_h;
   Evas_Object *body = evas_object_data_get(popup, "body");
   Evas_Object *actions = evas_object_data_get(popup, "actions");
   Evas_Object *root;

   evas_object_data_set(popup, "sizing", (void *)1);
   elm_box_recalculate(body);
   elm_box_recalculate(actions);

   root = elm_object_part_content_get(frame, "eternity.content");
   elm_box_recalculate(root);
   evas_smart_objects_calculate(evas_object_evas_get(frame));
   elm_layout_sizing_eval(frame);
   edje_object_size_min_calc(elm_layout_edje_get(frame), &min_w, &min_h);
   evas_object_geometry_get(app->win, NULL, NULL, &width, &height);

   width = MAX(1, width - ELM_SCALE_SIZE(menu ? 24 : 16));
   height = MAX(1, height - ELM_SCALE_SIZE(menu ? 56 : 16));
   evas_object_size_hint_min_set(spacer, MIN(width, min_w + ELM_SCALE_SIZE(8)),
                                 MIN(height, min_h + ELM_SCALE_SIZE(8)));
   evas_object_data_del(popup, "sizing");
}

void
eternity_popup_show(Evas_Object *popup)
{
   _eternity_popup_resize(popup, NULL, NULL, NULL);
   evas_object_show(popup);
   elm_object_focus_set(popup, EINA_TRUE);
}
