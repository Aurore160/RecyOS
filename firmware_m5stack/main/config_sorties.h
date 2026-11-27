#pragma once
/* Cablage des entrees/sorties de securite du StamPLC (valeurs [PROPOSITION] a valider par le CTO au montage). */
#define AW_RELAIS_VENTILATEUR_NUM  1     /* DO1 : ventilateur (decision du 17/11 : commande par le firmware seul, d'apres le BME680) */
#define AW_RELAIS_CONTACTEUR_NUM   4     /* DO4 : contacteur de puissance */
/* Contacteur : 1 = relais EXCITE quand la puissance est autorisee, repos (hors tension) = puissance coupee : securite positive (perte d'alimentation = coupure).
 * Sans effet tant que SEC_CONTACTEUR_PRESENT = 0 : DO4 n'est alors jamais touchee. */
#ifndef DO4_EXCITE_POUR_ALIMENTER
#define DO4_EXCITE_POUR_ALIMENTER  1
#endif
/* Bouton d'arret d'urgence sur DI1 : 1 = DI1 a l'etat "signal present" quand le circuit est FERME (bouton relache, cable intact), 0 = l'inverse.
 * Circuit ouvert, entree illisible ou bus en defaut = urgence. Sans effet tant que SEC_BOUTON_URGENCE_PRESENT = 0. */
#ifndef DI1_PRESENT_QUAND_FERME
#define DI1_PRESENT_QUAND_FERME    1
#endif
