#pragma once
/* AW9523B (I2C 0x59) du StamPLC K141 : 8 DI et 4 relais DO1 a DO4. Affectation [VERIFIE spec StamPLC v3.3, annexe A, lignes 1 et 2] :
 * DO1 a DO4 = P0_0 a P0_3 (RLY_DRV1 a 4) ; DI1 a DI4 = P0_4 a P0_7, DI5 a DI8 = P1_4 a P1_7. */
#ifndef I2C_ADRESSE_AW9523B
#define I2C_ADRESSE_AW9523B      0x59
#endif
/* Les trois reglages suivants dependent du schema interne du K141, que la spec ne donne pas : A VERIFIER AU BANC AVANT DE BRANCHER UNE CHARGE.
 *  - RELAIS_ACTIF_HAUT : 1 = la broche P0_x a 1 excite le relais (RLY_DRV). Au repos (reset de la puce) les broches sont des entrees : relais coupes.
 *  - P0_PUSH_PULL : 1 = port 0 en push-pull (registre CTL bit 4) ; 0 = drain ouvert (defaut de la puce). Un relais qui attend un niveau haut en veut un.
 *  - DI_INVERSEES : 1 = un signal present sur la DI (optocoupleur passant) lit 0 sur la broche, donc le masque est inverse pour rendre 1 = actif. */
#ifndef AW9523B_RELAIS_ACTIF_HAUT
#define AW9523B_RELAIS_ACTIF_HAUT 1
#endif
#ifndef AW9523B_P0_PUSH_PULL
#define AW9523B_P0_PUSH_PULL      1
#endif
/* Intervalle minimum entre deux changements d'etat d'un meme relais (protege les contacts d'un battement). [PROPOSITION, a confirmer avec la fiche du relais]
 * Seule une EXCITATION trop proche du dernier changement est refusee ; une coupure n'est jamais retardee (securite). 0 = pas de limite. */
#ifndef AW9523B_RELAIS_INTERVALLE_MIN_MS
#define AW9523B_RELAIS_INTERVALLE_MIN_MS 1000u
#endif
#ifndef AW9523B_DI_INVERSEES
/* 26/11 : lecture A VIDE (aucune DI branchee) = 0xFF avec la valeur 1 : le repos lisait "signal present" sur les 8 voies, donc la polarite etait fausse.
 * Mise a 0 : le repos doit lire 0x00. A CONFIRMER avec un vrai signal 5 a 36 V sur une DI (voir le message du 26/11). */
#define AW9523B_DI_INVERSEES      0
#endif
