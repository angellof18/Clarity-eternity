#ifndef ETERNITY_ANALOGUE_H
#define ETERNITY_ANALOGUE_H
#include <Elementary.h>
Evas_Object *
eternity_analogue_add(Evas_Object *parent, const char *theme);
void
eternity_analogue_update(Evas_Object *object, const double angles[3]);
#endif
