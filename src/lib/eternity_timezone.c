#include "eternity.h"
#include "eternity_clock.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* The zone table contains names intended for selection, without duplicate aliases,
 * leap-second trees or metadata files. Keep ownership for the dialog's lifetime. */
static Eina_List *
_eternity_timezone_names_get(void)
{
   Eina_List *zones = NULL;
   FILE *file = eternity_clock_zone_table_open();
   char line[1024];
   char *save, *zone;

   if (file)
      {
         while (fgets(line, sizeof(line), file))
            {
               if (line[0] == '#') continue;

               zone = strtok_r(line, "\t", &save);
               if (zone) zone = strtok_r(NULL, "\t", &save);
               if (zone) zone = strtok_r(NULL, "\t\r\n", &save);
               if (zone && eternity_clock_zone_valid(zone))
                  zones = eina_list_append(zones, strdup(zone));
            }

         fclose(file);
      }

   zones = eina_list_sort(zones, 0, EINA_COMPARE_CB(strcmp));
   zones = eina_list_prepend(zones, strdup("UTC"));

   return eina_list_prepend(zones, strdup("local"));
}

static char *
_eternity_timezone_text_get(void *data, Evas_Object *obj EINA_UNUSED, const char *part EINA_UNUSED)
{
   return strdup(data);
}

static void
_eternity_timezone_selected(void *data, Evas_Object *obj EINA_UNUSED, void *info)
{
   Evas_Object *popup = data;
   const char *zone = elm_object_item_data_get(info);
   const char *old = evas_object_data_get(popup, "selected-zone");
   Evas_Object *selected;
   char *safe;

   eina_stringshare_del(old);
   evas_object_data_set(popup, "selected-zone", (void *)eina_stringshare_add(zone));

   selected = evas_object_data_get(popup, "selected");
   safe = elm_entry_utf8_to_markup(zone);
   elm_object_text_set(selected, safe);
   free(safe);
   elm_object_disabled_set(evas_object_data_get(popup, "add"), EINA_FALSE);
}

static Eina_Bool
_eternity_timezone_matches(const char *zone, const char *query)
{
   if (!query || !query[0]) return EINA_TRUE;

   for (; *zone; zone++)
      if (!strncasecmp(zone, query, strlen(query))) return EINA_TRUE;

   return EINA_FALSE;
}

static void
_eternity_timezone_filter(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   Evas_Object *popup = data;
   Evas_Object *list = evas_object_data_get(popup, "zones");
   Evas_Object *search = evas_object_data_get(popup, "search");
   char *query = elm_entry_markup_to_utf8(elm_entry_entry_get(search));
   Elm_Genlist_Item_Class *klass = elm_genlist_item_class_new();
   Eina_List *l;
   char *zone;
   unsigned int count;
   Elm_Object_Item *item;
   const char *chosen;

   klass->item_style = "eternity";
   klass->func.text_get = _eternity_timezone_text_get;
   elm_genlist_clear(list);

   count = 0;

   EINA_LIST_FOREACH (evas_object_data_get(popup, "zone-names"), l, zone)
      {
         if (!_eternity_timezone_matches(zone, query)) continue;

         item = elm_genlist_item_append(list, klass, zone, NULL, ELM_GENLIST_ITEM_NONE,
                                        _eternity_timezone_selected, popup);
         chosen = evas_object_data_get(popup, "selected-zone");
         if (chosen && !strcmp(chosen, zone)) elm_genlist_item_selected_set(item, EINA_TRUE);
         count++;
      }

   elm_genlist_item_class_free(klass);
   elm_object_text_set(evas_object_data_get(popup, "error"),
                       count ? "" : _("No timezones match. Try a continent or city."));
   free(query);
}

static void
_eternity_timezone_deleted(void *data, Evas *evas EINA_UNUSED, Evas_Object *obj,
                           void *info EINA_UNUSED)
{
   Eternity *app = data;
   Eina_List *zones = evas_object_data_get(obj, "zone-names");
   char *zone;

   EINA_LIST_FREE (zones, zone)
      free(zone);
   eina_stringshare_del(evas_object_data_get(obj, "selected-zone"));
   app->dialog = NULL;
}

static void
_eternity_timezone_add(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   Eternity *app = data;
   Evas_Object *entry = evas_object_data_get(app->dialog, "label");
   char *label = elm_entry_markup_to_utf8(elm_entry_entry_get(entry));
   const char *zone = evas_object_data_get(app->dialog, "selected-zone");

   if (zone && eternity_config_clock_add(app->config, label && label[0] ? label : zone, zone))
      {
         evas_object_del(app->dialog);
         eternity_ui_clocks_rebuild(app);
         eternity_ui_save(app);
      }
   else
      elm_object_text_set(evas_object_data_get(app->dialog, "error"),
                          _("Select a timezone first."));
   free(label);
}

static Evas_Object *
_eternity_timezone_entry_add(Evas_Object *box, const char *guide)
{
   Evas_Object *entry = elm_entry_add(box);

   elm_object_style_set(entry, "eternity");
   elm_entry_single_line_set(entry, EINA_TRUE);
   elm_object_part_text_set(entry, "guide", guide);
   evas_object_size_hint_weight_set(entry, EVAS_HINT_EXPAND, 0);
   evas_object_size_hint_align_set(entry, EVAS_HINT_FILL, 0.5);
   evas_object_size_hint_min_set(entry, ELM_SCALE_SIZE(280), ELM_SCALE_SIZE(34));
   elm_box_pack_end(box, entry);
   evas_object_show(entry);

   return entry;
}

void
eternity_ui_clock_add_show(void *data, Evas_Object *obj EINA_UNUSED, void *info EINA_UNUSED)
{
   Eternity *app = data;
   Evas_Object *body, *entry, *table, *spacer, *list, *selected, *error, *add;

   if (app->menu) evas_object_del(app->menu);
   if (app->about) evas_object_del(app->about);
   if (app->dialog)
      {
         evas_object_raise(app->dialog);

         return;
      }

   app->dialog = eternity_popup_add(app, _("Add clock"), EINA_FALSE);
   evas_object_event_callback_add(app->dialog, EVAS_CALLBACK_DEL, _eternity_timezone_deleted, app);

   body = evas_object_data_get(app->dialog, "body");
   eternity_popup_label_add(body, _("CLOCK NAME (OPTIONAL)"));

   entry = _eternity_timezone_entry_add(body, _("Use timezone name"));
   evas_object_data_set(app->dialog, "label", entry);
   eternity_popup_label_add(body, _("TIMEZONE"));

   entry = _eternity_timezone_entry_add(body, _("Search city or region…"));
   evas_object_data_set(app->dialog, "search", entry);

   table = elm_table_add(body);
   evas_object_size_hint_weight_set(table, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(table, EVAS_HINT_FILL, EVAS_HINT_FILL);

   spacer = evas_object_rectangle_add(evas_object_evas_get(body));
   evas_object_color_set(spacer, 0, 0, 0, 0);
   evas_object_pass_events_set(spacer, EINA_TRUE);
   evas_object_size_hint_min_set(spacer, ELM_SCALE_SIZE(280), ELM_SCALE_SIZE(126));
   elm_table_pack(table, spacer, 0, 0, 1, 1);
   evas_object_show(spacer);

   list = elm_genlist_add(table);
   elm_object_theme_set(list, app->theme);
   elm_object_style_set(list, "eternity");
   elm_genlist_mode_set(list, ELM_LIST_COMPRESS);
   elm_scroller_policy_set(list, ELM_SCROLLER_POLICY_OFF, ELM_SCROLLER_POLICY_AUTO);
   evas_object_size_hint_min_set(list, ELM_SCALE_SIZE(280), ELM_SCALE_SIZE(126));
   evas_object_size_hint_weight_set(list, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
   evas_object_size_hint_align_set(list, EVAS_HINT_FILL, EVAS_HINT_FILL);
   elm_table_pack(table, list, 0, 0, 1, 1);
   elm_box_pack_end(body, table);
   evas_object_show(table);
   evas_object_show(list);
   evas_object_data_set(app->dialog, "zones", list);

   selected = eternity_popup_label_add(body, _("Choose a timezone above"));
   evas_object_data_set(app->dialog, "selected", selected);

   error = eternity_popup_label_add(body, "");
   evas_object_data_set(app->dialog, "error", error);
   evas_object_data_set(app->dialog, "zone-names", _eternity_timezone_names_get());
   eternity_popup_button_add(app->dialog, _("Cancel"), eternity_popup_close, app->dialog);

   add = eternity_popup_button_add(app->dialog, _("Add clock"), _eternity_timezone_add, app);
   evas_object_data_set(app->dialog, "add", add);
   elm_object_disabled_set(add, EINA_TRUE);

   /* Also handle programmatic changes, useful for prefilled searches. */
   evas_object_smart_callback_add(entry, "changed", _eternity_timezone_filter, app->dialog);
   _eternity_timezone_filter(app->dialog, NULL, NULL);
   eternity_popup_show(app->dialog);
   elm_object_focus_set(entry, EINA_TRUE);
}
