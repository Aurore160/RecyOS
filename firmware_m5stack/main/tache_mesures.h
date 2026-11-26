#pragma once
#include <stdint.h>
#include "esp_err.h"
#include "rapport.h"
/* Deux taches de mesure, separees de la tache logique (100 ms, securite) car la mesure JSN est bloquante (jusqu'a ~270 ms par bac) :
 *  - presence : RCWL-0516, toutes les 100 ms, filtree (presence.c) ; priorite 4 ;
 *  - niveau   : UN bac JSN par periode de 500 ms, a tour de role ; priorite 3. Les deux sont sous la priorite de la tache logique (5).
 * La tache logique lit l'instantane par tache_mesures_remplir() et publie les bacs occupes par un cycle (tache_mesures_bloque()). */
esp_err_t tache_mesures_demarrer(void);
/* Bacs occupes par un tri ou un compactage : bit 0 plastique, 1 papier, 2 non recyclable. Appelee par la tache logique a chaque pas. */
void tache_mesures_bloque(uint8_t masque);
/* Ecrit presence et niveaux dans le rapport. */
void tache_mesures_remplir(rapport_mesures_t *r, uint32_t now_ms);
/* Copie de l'instantane des mesures (console de banc). */
#include "mesures.h"
void tache_mesures_instantane(mesures_t *out);
