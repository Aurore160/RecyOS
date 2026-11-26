#pragma once
/*
 * INA226 du StamPLC K141 (0x40) : tension du bus d'alimentation et courant du StamPLC seul (decision P8 : pas de courant par moteur).
 * La tension se lit sans connaitre le shunt (1,25 mV par bit). Le courant se deduit de la tension aux bornes du shunt (2,5 uV par bit)
 * divisee par la resistance du shunt : ELLE N'EST PAS ENCORE CONFIRMEE.
 */
#ifndef INA226_ADRESSE
#define INA226_ADRESSE            0x40     /* [VERIFIE le 25/11 : balayage T1] */
#endif
/* Resistance du shunt en milliohms. 0 = INCONNUE : le courant est alors declare invalide (jamais invente). [OUVERT : a lire dans la fiche M5Stack du K141
 * ou a mesurer avec une charge connue] */
#ifndef INA226_R_SHUNT_MOHM
#define INA226_R_SHUNT_MOHM       0
#endif
#define INA226_REG_CONFIG         0x00
#define INA226_REG_SHUNT          0x01     /* tension du shunt, signee, 2,5 uV / bit */
#define INA226_REG_BUS            0x02     /* tension du bus, 1,25 mV / bit */
#define INA226_REG_ID_FABRICANT   0xFE
#define INA226_ID_FABRICANT       0x5449
#define INA226_CONFIG             0x4527   /* moyenne sur 16 mesures, 1,1 ms par voie, continu (tension du shunt et du bus) */
#define INA226_PERIODE_MS         500      /* [PROPOSITION] une lecture par periode de rapport */
#define INA226_PEREMPTION_MS      2000u    /* [PROPOSITION] valeur plus ancienne : invalide */
