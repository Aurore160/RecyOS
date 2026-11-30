#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Duree de marche d'un cycle de compactage (sortie puis rentree) pour un verin dont la course est connue.
 * Module sans materiel. Les verins n'ont aucun signal de position (D6) mais des fins de course internes (P7) :
 *   - dans le sens "rentree" (et "sortie" a pleine course), marcher plus longtemps que la course est sans danger ;
 *   - s'arreter trop tot ne l'est pas (verin a mi-course, position inconnue au cycle suivant).
 * Regle :
 *   1. COMPLET : sortie = rentree = course + marge (5 %, 2 s au moins), si chaque sens tient dans la marche continue maximale
 *      et si l'aller-retour tient dans le budget utile (budget de 120 s moins la reserve de 10 s = 110 s). Course <= 52,3 s.
 *   2. PARTIEL sinon : la sortie est raccourcie a 52,38 s (budget utile / 2,1), la rentree dure 10 % de plus (57,6 s) et
 *      va jusqu'au fin de course de rentree : la position de depart est retrouvee a chaque cycle.
 * Dans les deux cas : rentree <= 60 s (marche continue max de la garde) et sortie + rentree <= 110 s. */

typedef struct {
    bool valide;                /* course connue et acceptee ; sinon aucun compactage */
    bool complet;               /* sortie a pleine course ; faux = sortie partielle */
    uint32_t sortie_ms;
    uint32_t retour_ms;
} plan_compactage_t;

plan_compactage_t plan_compactage(uint32_t course_ms);
static inline uint32_t plan_compactage_duree_ms(const plan_compactage_t *p) { return p->valide ? p->sortie_ms + p->retour_ms : 0; }
