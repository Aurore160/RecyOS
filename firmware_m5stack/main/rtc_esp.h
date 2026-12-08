#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "rx8130.h"

/* RTC RX8130CE (0x32) sur le bus I2C partage. Appeler depuis une tache (acces bloquant), jamais depuis une section critique ni une interruption. */
void rtc_esp_init(void);                         /* lit l'etat de la puce au demarrage et le journalise (heure perdue si VLF) */
rtc_etat_t rtc_esp_lire(uint64_t *epoch_s);      /* heure UTC ; *epoch_s n'est ecrit que si RTC_OK */
bool rtc_esp_regler(uint64_t epoch_s);           /* regle puis relit pour verifier */
