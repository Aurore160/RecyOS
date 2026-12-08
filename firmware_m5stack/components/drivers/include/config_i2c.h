#pragma once
/*
 * Bus I2C partage du StamPLC K141 (GPIO.EXT = bus interne). Valeurs [VERIFIE spec StamPLC v3.3 / cablage v0.33] sauf mention.
 * Puces sur ce bus : INA226 0x40, LM75B 0x48, RX8130CE (RTC) 0x32, PI4IOE5V6408 0x43, AW9523B 0x59 (DI et relais DO1 a DO4),
 * PCF8574T (module externe : radar, RX des JSN, relais des verins).
 */
#ifndef I2C_PIN_SDA
#define I2C_PIN_SDA              13
#endif
#ifndef I2C_PIN_SCL
#define I2C_PIN_SCL              15
#endif
#ifndef I2C_PIN_RESET_PUCES
#define I2C_PIN_RESET_PUCES      3      /* G3 : reset des puces I2C et du LCD ; DOIT etre a 1 avant de parler aux puces (consigne M5Stack) */
#endif
#ifndef I2C_FREQUENCE_HZ
#define I2C_FREQUENCE_HZ         100000 /* [PROPOSITION] 100 kHz : bus long (module externe), fils non blindes ; a monter apres mesure */
#endif
#ifndef I2C_TIMEOUT_MS
#define I2C_TIMEOUT_MS           50     /* [PROPOSITION] duree maximale d'une transaction : evite qu'une tache reste bloquee sur un bus fige */
#endif
#ifndef I2C_VERROU_ATTENTE_MS
#define I2C_VERROU_ATTENTE_MS    200    /* [PROPOSITION] attente maximale du verrou du bus (le detenteur en garde au plus ~2 transactions) */
#endif
#ifndef I2C_ADRESSE_PCF8574
#define I2C_ADRESSE_PCF8574      0x20   /* [VERIFIE le 25/11, point P18 clos] 0x20 confirmee par balayage banc_test/t1_i2c (A0, A1, A2 a la masse ; 0x38 si PCF8574A) */
#endif
#ifndef I2C_ECHECS_AVANT_DEFAUT
#define I2C_ECHECS_AVANT_DEFAUT  3      /* [PROPOSITION] operations consecutives en echec avant de declarer le bus en defaut */
#endif
#define I2C_RECUP_IMPULSIONS_MAX 9      /* [SPEC I2C] au plus 9 impulsions SCL pour liberer un esclave qui tient SDA a 0 */
#define I2C_RECUP_DEMI_PERIODE_US 5     /* ~100 kHz */
