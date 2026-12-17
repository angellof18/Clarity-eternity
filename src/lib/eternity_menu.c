#include "eternity.h"
#include <string.h>

static void
_eternity_menu_deleted(void *data, Evas *evas EINA_UNUSED, Evas_Object *obj EINA_UNUSED,
                       void *info EINA_UNUSED)
{
   Eternity *app = data;

   app->menu = NULL;
}

static void
_eternity_menu_add(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   Eternity *app = data;

   evas_object_del(app->menu);
   eternity_ui_clock_add_show(app, NULL, NULL);
}

static void
_eternity_menu_about(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   Eternity *app = data;

   evas_object_del(app->menu);
   eternity_about_show(app, NULL, NULL);
}

static void
_eternity_menu_theme(void *data, Evas_Object *obj, void *info EINA_UNUSED)
{
   const char *name = evas_object_data_get(obj, "theme-name");

   eternity_theme_set(data, name);
}

static void
_eternity_menu_digital(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   eternity_mode_set(data, EINA_FALSE);
}

static void
_eternity_menu_analogue(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   eternity_mode_set(data, EINA_TRUE);
}

static void
_eternity_menu_hour24(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   eternity_hour12_set(data, EINA_FALSE);
}

static void
_eternity_menu_hour12(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   eternity_hour12_set(data, EINA_TRUE);
}

static void
_eternity_menu_choice(Eternity *app, const char *text, Evas_Smart_Cb cb, Eina_Bool selected)
{
   Evas_Object *button = eternity_popup_button_add(app->menu, text, cb, app);

   if (selected) elm_object_signal_emit(button, "eternity,selected", "eternity");
}

void
eternity_menu_show(Eternity *app)
{
   Evas_Object *actions, *theme_table, *theme_group = NULL;
   unsigned int count;
   const Eternity_Theme_Info *themes;
   unsigned int i;
   Evas_Object *button;

   if (app->menu)
      {
         evas_object_del(app->menu);

         return;
      }

   if (app->dialog || app->about) return;

   app->menu = eternity_popup_add(app, _("Settings"), EINA_TRUE);
   evas_object_event_callback_add(app->menu, EVAS_CALLBACK_DEL, _eternity_menu_deleted, app);
   eternity_popup_button_add(app->menu, _("Add clock…"), _eternity_menu_add, app);

   /* Section labels live with the actions to preserve reading and keyboard order. */
   actions = evas_object_data_get(app->menu, "actions");
   eternity_popup_label_add(actions, _("Theme"));

   theme_table = elm_table_add(actions);
   elm_table_homogeneous_set(theme_table, EINA_TRUE);
   elm_table_padding_set(theme_table, ELM_SCALE_SIZE(10), ELM_SCALE_SIZE(3));
   evas_object_size_hint_weight_set(theme_table, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(theme_table, EVAS_HINT_FILL, 0.5);
   evas_object_data_set(app->menu, "theme-table", theme_table);
   elm_box_pack_end(actions, theme_table);
   evas_object_show(theme_table);
   themes = eternity_themes_get(&count);
   for (i = 0; i < count; i++)
      {
         button = elm_radio_add(theme_table);
         elm_object_theme_set(button, app->theme);
         elm_object_text_set(button, _(themes[i].label));
         elm_radio_state_value_set(button, i);
         if (theme_group) elm_radio_group_add(button, theme_group);
         else theme_group = button;
         evas_object_size_hint_weight_set(button, EVAS_HINT_EXPAND, 0);
         evas_object_size_hint_align_set(button, 0, 0.5);
         elm_table_pack(theme_table, button, i % 2, i / 2, 1, 1);
         evas_object_data_set(button, "theme-name", themes[i].name);
         if (!strcmp(app->config->theme, themes[i].name))
            elm_radio_value_set(theme_group, i);
         evas_object_smart_callback_add(button, "changed", _eternity_menu_theme, app);
         evas_object_show(button);
      }

   eternity_popup_label_add(actions, _("Clock display"));
   _eternity_menu_choice(app, _("Digital"), _eternity_menu_digital, !app->config->analogue);
   _eternity_menu_choice(app, _("Analogue"), _eternity_menu_analogue, app->config->analogue);
   eternity_popup_label_add(actions, _("Time format"));
   _eternity_menu_choice(app, _("24-hour"), _eternity_menu_hour24, !app->config->hour12);
   _eternity_menu_choice(app, _("12-hour"), _eternity_menu_hour12, app->config->hour12);
   eternity_popup_label_add(actions, _("Application"));
   eternity_popup_button_add(app->menu, _("About Eternity"), _eternity_menu_about, app);
   eternity_popup_button_add(app->menu, _("Quit"), eternity_ui_quit, app);
   eternity_popup_show(app->menu);
   elm_object_focus_set(app->menu, EINA_TRUE);
}
