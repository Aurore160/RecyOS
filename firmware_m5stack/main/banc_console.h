#pragma once
#include "esp_err.h"
/* Console de banc : voir config_banc.h. Sans effet si RECYSTATION_BANC_CONSOLE vaut 0. */
esp_err_t banc_console_demarrer(void);
