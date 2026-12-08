#pragma once
#include <stdbool.h>

/* LED RGB du StamPLC (PI4IOE5V6408 0x43, P6 rouge / P5 vert / P4 bleu). Ecriture par lecture-modification-ecriture : les autres broches de la puce
 * (retro-eclairage du LCD en P7) ne sont pas touchees. Rend false si le bus echoue (la logique re-essaie au pas suivant). */
bool led_esp_appliquer(bool rouge, bool vert, bool bleu);
