#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "garde_verin.h"

/* Traduit l'ordre de la garde (sens de chaque verin) en octet de relais du PCF8574T (bits 4 a 7, voir config_verins.h). Module sans materiel : testable sur PC.
 * Rend false (et *octet = repos, tout coupe) si l'ordre est incoherent : un numero de sens inconnu, ou deux verins en marche a la fois. La garde ne le produit
 * jamais ; ce controle est une seconde barriere avant d'exciter un relais. Les deux relais d'une paire ne sont jamais excites ensemble. */
bool verins_relais_octet(const verin_sens_t sens[GARDE_NB_VERINS], uint8_t *octet);
