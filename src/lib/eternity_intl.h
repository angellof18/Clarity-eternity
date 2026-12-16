#ifndef ETERNITY_INTL_H
#define ETERNITY_INTL_H

#include "eternity_build.h"
#include <libintl.h>
#include <locale.h>

#define _(text) dgettext(ETERNITY_GETTEXT_DOMAIN, text)
#define N_(text) text

#endif
