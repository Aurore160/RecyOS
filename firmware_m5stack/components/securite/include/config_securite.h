#pragma once
/*
 * Parametres de securite. Chaque valeur porte son statut :
 *   [SPEC]  = decision ecrite (specification CM5 v0.6, decisions P1 a P8, Option B v0.14) ;
 *   [SUPPOSE] = valeur supposee, a mesurer au banc ;
 *   [PROPOSITION] = choix de conception de ce module, a valider par le CTO.
 * Toutes les durees sont en millisecondes. Chaque macro peut etre surchargee avant l'inclusion (tests).
 */

/* ---- Liaison avec le CM5 (spec v0.6 section 5, decision P1/P4) ---- */
#ifndef SEC_CM5_SILENCE_MS
#define SEC_CM5_SILENCE_MS          5000UL      /* [SPEC] silence declare apres 5 s sans heartbeat */
#endif
#ifndef SEC_CM5_DEMARRAGE_MS
#define SEC_CM5_DEMARRAGE_MS        120000UL    /* [PROPOSITION 23/11] delai de demarrage du CM5 : 120 s en attendant la mesure (la spec v0.6 dit 90 s, valeur supposee). Un CM5 plus lent que ce delai est reinitialise en boucle : 3 resets puis 30 min de pause (verifie en simulation). OUVERT : mesurer le demarrage reel, heartbeat de RecyOS compris. */
#endif
#ifndef SEC_CM5_DEMARRAGE_INITIAL_MS
#define SEC_CM5_DEMARRAGE_INITIAL_MS 120000UL   /* [PROPOSITION] meme delai a la mise sous tension du StamPLC (le CM5 demarre aussi) ; OUVERT, voir ci-dessus */
#endif
#ifndef SEC_CM5_RESETS_MAX
#define SEC_CM5_RESETS_MAX          3           /* [SPEC] 3 resets au plus ... */
#endif
#ifndef SEC_CM5_FENETRE_RESETS_MS
#define SEC_CM5_FENETRE_RESETS_MS   600000UL    /* [SPEC] ... en 10 minutes */
#endif
#ifndef SEC_CM5_PAUSE_MS
#define SEC_CM5_PAUSE_MS            1800000UL   /* [SPEC] puis pause de 30 minutes */
#endif
#ifndef SEC_CM5_RESET_IMPULSION_MS
#define SEC_CM5_RESET_IMPULSION_MS  500UL       /* [SUPPOSE] duree de l'impulsion sur G41, a mesurer (essai 1 Option B) */
#endif

/* ---- Arret d'urgence (decisions P2, P3 ; Option B decision D1) ---- */
#ifndef SEC_BOUTON_URGENCE_PRESENT
#define SEC_BOUTON_URGENCE_PRESENT  0           /* [SPEC D1] pilote sans arret d'urgence : DI1 ignoree. Mettre 1 des que le bouton est cable. */
#endif
#ifndef SEC_CONTACTEUR_PRESENT
#define SEC_CONTACTEUR_PRESENT      0           /* [SPEC D1] pas de contacteur : DO4 n'est pas commandee */
#endif

/* ---- Modes (spec v0.6 section 5 et 10) ---- */
#ifndef SEC_VIDAGE_MAX_MS
#define SEC_VIDAGE_MAX_MS           1800000UL   /* [SUPPOSE] 30 min */
#endif
#ifndef SEC_MAINTENANCE_INACTIVITE_MS
#define SEC_MAINTENANCE_INACTIVITE_MS 900000UL  /* [SUPPOSE] 15 min d'inactivite */
#endif

/* ---- Verins YH8-523D (Option B v0.14, chapitre 4 ; decision D6) ---- */
#ifndef SEC_VERIN_PAUSE_INVERSION_MS
#define SEC_VERIN_PAUSE_INVERSION_MS 300UL      /* [SPEC] arret, attente environ 300 ms, inversion */
#endif
#ifndef SEC_VERIN_MARCHE_MAX_MS
#define SEC_VERIN_MARCHE_MAX_MS     60000UL     /* [SUPPOSE] 60 s par sens pour 300 mm (course = hypothese D6) */
#endif
#ifndef SEC_VERIN_FENETRE_MS
#define SEC_VERIN_FENETRE_MS        1200000UL   /* [SPEC D6] fenetre glissante de 20 min ... */
#endif
/* ---- Compactage (spec CM5 v0.6 regle 6 : 3 cycles au plus par sequence ; pilote : 2, decision CTO du 17/11) ---- */
#ifndef SEC_COMPACTION_CYCLES_MAX
#define SEC_COMPACTION_CYCLES_MAX   2U          /* [DECISION CTO 17/11, pilote] plafond StamPLC ; la spec CM5 fixe 3 au maximum */
#endif
/* Course de chaque verin (duree d'une sortie complete, d'un fin de course interne a l'autre, P7), A MESURER AU BANC au chronometre :
 * verin alimente seul, de la position rentree a la position sortie. 0 = NON MESUREE : START_COMPACTION est refuse (SEC_ACK_INVALID).
 * La duree reelle de marche du compactage s'en deduit (plan_compactage.h) : course + marge, ramenee au budget de 120 s si besoin. */
#ifndef SEC_VERIN_COURSE_PLASTIQUE_MS
#define SEC_VERIN_COURSE_PLASTIQUE_MS 60000UL   /* [MESURE CTO 30/11, confirmee apres redemarrage] 60 s de sortie = 35 cm (~5,8 mm/s), 60 s de rentree = 35 cm ; butee de sortie non atteinte (le vérin peut aller plus loin).
                                                 * Course UTILE retenue par le CTO : 350 mm (400 mm au plus ; 500 mm plus tard si le bac grandit) = 60 s. Plan obtenu (plan_compactage.h) : PARTIEL, sortie 52,4 s (~305 mm, dans les 300-400 mm voulus),
                                                 * rentree 57,6 s jusqu'a la butee de rentree. 350 mm ne tient pas dans le budget de 120 s / 20 min (60 s + 66 s). Pour 500 mm : mettre 86000 (meme plan tant que le budget ne change pas). */
#endif
#ifndef SEC_VERIN_COURSE_NON_RECYCLABLE_MS
#define SEC_VERIN_COURSE_NON_RECYCLABLE_MS 60000UL /* [MESURE CTO 30/11] sortie : 60 s = 35 cm (~5,8 mm/s) ; rentree : 60 s = 33 cm seulement (~5,5 mm/s, 2 cm restaient dehors). Meme course utile que le plastique : 350 mm = 60 s, plan PARTIEL (sortie 52,4 s ~305 mm, rentree 57,6 s ~317 mm : marge de rentree etroite, ~4 %, a verifier au cycle complet) */
#endif
#ifndef SEC_VERIN_COURSE_MAX_MS
#define SEC_VERIN_COURSE_MAX_MS     300000UL    /* [PROPOSITION] une course mesuree au-dela de 5 min est refusee (erreur de saisie probable) */
#endif
#ifndef SEC_COMPACTION_MARGE_PCT
#define SEC_COMPACTION_MARGE_PCT    5UL         /* [PROPOSITION] marge de marche au-dela de la course : les fins de course internes arretent le verin (P7), depasser est sans danger ; s'arreter trop tot ne l'est pas (course incomplete) */
#endif
#ifndef SEC_COMPACTION_MARGE_MIN_MS
#define SEC_COMPACTION_MARGE_MIN_MS 2000UL      /* [PROPOSITION] marge minimale */
#endif
#ifndef SEC_COMPACTION_RESERVE_MS
#define SEC_COMPACTION_RESERVE_MS   10000UL     /* [PROPOSITION] reserve gardee sur le budget de 120 s : le budget coupe le verin, un aller-retour qui l'epuise tout juste serait coupe avant la fin de la rentree */
#endif
#ifndef SEC_VERIN_PLASTIQUE
#define SEC_VERIN_PLASTIQUE         0           /* [CHOIX INTERNE] indice du verin du bac Plastique (le pilote de relais utilise le meme) */
#endif
#ifndef SEC_VERIN_NON_RECYCLABLE
#define SEC_VERIN_NON_RECYCLABLE    1           /* [CHOIX INTERNE] indice du verin du bac Non recyclable */
#endif
#ifndef SEC_VERIN_MARCHE_FENETRE_MS
#define SEC_VERIN_MARCHE_FENETRE_MS 120000UL    /* [SPEC D6] ... 120 s de marche par verin (rapport cyclique 10 % de l'etiquette) */
#endif

/* ---- Barre LED (DO2) et ports de charge USB (DO3), decisions CTO du 25/11 ---- */
#ifndef ECLAIRAGE_DUREE_MAX_MS
#define ECLAIRAGE_DUREE_MAX_MS      300000UL    /* [PROPOSITION] la barre s'eteint seule apres 5 min sans nouvel ordre du CM5 (CM5 qui oublie d'eteindre) ; OUVERT : valeur a confirmer */
#endif
#ifndef CHARGE_DUREE_MAX_MS
#define CHARGE_DUREE_MAX_MS         3600000UL   /* [PROPOSITION] plafond de securite de la charge USB : coupure au bout d'1 h sans nouvel ordre ; le CM5 decide de l'echeance reelle (points echanges) ; OUVERT */
#endif
