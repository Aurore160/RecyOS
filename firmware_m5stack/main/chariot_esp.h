#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "chariot.h"

/* Chariot Nema 23 (STEP G1, DIR G4, EN G5) : branche chariot.c (profil, homing) sur une minuterie GPTimer (1 MHz, une impulsion STEP par alarme) et sur le M18 (DI6 de l'AW9523B).
 * Non compile dans l'environnement de redaction : a compiler et essayer au banc (T5, T7). Moteur absent = aucune consequence (les impulsions partent dans le vide). */
esp_err_t chariot_esp_init(void);
/* Operations pour logique_ops_t (appelees par la tache logique). */
void chariot_op_deplacer(int32_t cible_mm);
/* Essai de maintenance (TEST_ACTUATOR) : deplacement relatif a vitesse reduite ; false = refuse, rien ne bouge. */
bool chariot_op_deplacer_relatif(int32_t delta_mm, uint32_t vitesse_mm_s, bool borne);
void chariot_op_arreter(void);
bool chariot_op_arrive(void);
void chariot_op_homing_lancer(void);
/* Resultat du homing, a consommer par la tache logique puis acquitter. */
chariot_homing_t chariot_esp_homing_etat(void);
void chariot_esp_homing_acquitter(void);
/* Banc (console) : origine manuelle, vitesse reduite, etat, lecture directe du M18. */
bool chariot_esp_zero(void);
void chariot_esp_vitesse(uint32_t mm_s);
void chariot_esp_etat(int32_t *pos_mm, uint32_t *vitesse_mm_s, bool *en_mouvement, chariot_homing_t *homing);
bool chariot_esp_m18(bool *actif);
bool chariot_esp_deplacer(int32_t cible_mm);    /* false : refuse (homing en cours, pilote absent) */
bool chariot_esp_homing(void);                  /* false : impossible (pilote absent, M18 illisible) */
