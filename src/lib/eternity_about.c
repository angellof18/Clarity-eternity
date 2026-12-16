#include "eternity.h"

static void
_eternity_about_deleted(void *data, Evas *evas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
                        void *info EINA_UNUSED)
{
   Eternity *app = data;

   app->about = NULL;
}

void
eternity_about_show(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   Eternity *app = data;
   Evas_Object *hero, *body, *frame, *close;

   if (app->about)
      {
         evas_object_raise(app->about);

         return;
      }

   if (app->menu) evas_object_del(app->menu);
   if (app->dialog) evas_object_del(app->dialog);
   app->about = eternity_popup_add(app, _("About Eternity"), EINA_FALSE);
   evas_object_event_callback_add(app->about, EVAS_CALLBACK_DEL, _eternity_about_deleted, app);

   frame = evas_object_data_get(app->about, "frame");
   close = elm_button_add(frame);
   elm_object_style_set(close, "eternity/header_close");
   elm_object_text_set(close, _("Close"));
   elm_object_tooltip_text_set(close, _("Close"));
   evas_object_smart_callback_add(close, "clicked", eternity_popup_close, app->about);
   elm_object_part_content_set(frame, "eternity.close", close);
   elm_layout_signal_emit(frame, "eternity,close,show", "eternity");
   evas_object_show(close);

   hero = elm_layout_add(app->about);
   elm_layout_file_set(hero, app->theme_path, "eternity/about");
   elm_object_part_text_set(hero, "eternity.version", ETERNITY_VERSION);
   elm_object_part_text_set(hero, "description", _("A little time, everywhere."));
   elm_object_part_text_set(hero, "credits", _("Built with Enlightenment Foundation Libraries"));
   evas_object_size_hint_min_set(hero, ELM_SCALE_SIZE(300), ELM_SCALE_SIZE(200));

   body = evas_object_data_get(app->about, "body");
   elm_box_pack_end(body, hero);
   evas_object_show(hero);
   eternity_popup_label_add(body, _("© 2026. Enlightenment Development Team."));
   eternity_popup_show(app->about);
}
