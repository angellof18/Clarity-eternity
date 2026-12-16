#include "eternity.h"
#include <stdio.h>
#include <string.h>

int
main(int argc, char **argv)
{
   Eternity app;
   int result;

   setlocale(LC_ALL, "");
   bindtextdomain(ETERNITY_GETTEXT_DOMAIN, ETERNITY_LOCALE_DIR);
   bind_textdomain_codeset(ETERNITY_GETTEXT_DOMAIN, "UTF-8");
   textdomain(ETERNITY_GETTEXT_DOMAIN);

   if (argc > 1 && (!strcmp(argv[1], "--help") || !strcmp(argv[1], "--version")))
      {
         printf(
             _("Eternity %s\nUsage: eternity\nETERNITY_THEME_DIR overrides the installed themes directory.\n"),
             ETERNITY_VERSION);

         return 0;
      }

   if (!elm_init(argc, argv)) return 1;

   elm_policy_set(ELM_POLICY_QUIT, ELM_POLICY_QUIT_LAST_WINDOW_CLOSED);

   app = (Eternity){ 0 };
   result = 1;
   if (!eternity_config_init()) goto shutdown;
   app.config = eternity_config_load();
   if (app.config && eternity_ui_add(&app))
      {
         elm_run();
         eternity_ui_shutdown(&app);

         result = 0;
      }

   eternity_config_free(app.config);
   eternity_config_shutdown();
shutdown:
   elm_shutdown();

   return result;
}
