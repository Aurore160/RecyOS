#pragma once
/* Console de banc (25/11) : commandes tapees sur le port serie du moniteur (UART0, COM12) pour essayer le materiel SANS CM5 : relais, chariot, M18, DI, niveaux.
 * ATTENTION : elle CONTOURNE la securite (urgence, garde des verins, mode, heartbeat du CM5). Strictement pour le banc, a 0 dans tout firmware livre.
 * 1 = active (un avertissement s'affiche au demarrage), 0 = absente du binaire. */
/* Firmware livre : `idf.py -DRECYSTATION_LIVRAISON=1 build` (ou outils\build_livraison.ps1) passe cette valeur a 0 sans toucher au fichier. */
#ifndef RECYSTATION_BANC_CONSOLE
#define RECYSTATION_BANC_CONSOLE 1
#endif
