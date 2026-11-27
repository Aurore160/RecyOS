#pragma once
/* LM75B du StamPLC K141 (0x48) : temperature de la carte. */
#ifndef LM75B_ADRESSE
#define LM75B_ADRESSE             0x48     /* [VERIFIE le 25/11 : balayage T1] */
#endif
#define LM75B_REG_TEMPERATURE     0x00
#define LM75B_REG_CONFIG          0x01
#define LM75B_PLAUSIBLE_MIN_C     (-55.0f) /* plage du composant */
#define LM75B_PLAUSIBLE_MAX_C     125.0f
#define LM75B_PERIODE_MS          1000     /* [PROPOSITION] la temperature de la carte varie lentement */
#define LM75B_PEREMPTION_MS       5000u    /* [PROPOSITION] valeur plus ancienne : invalide */
