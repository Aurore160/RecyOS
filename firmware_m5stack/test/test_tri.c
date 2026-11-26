#include <stdio.h>
#include <assert.h>
#include "tri.h"
#include "config_tri.h"

int main(void)
{
    tri_t t; tri_init(&t); uint32_t now = 0;
    assert(tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now) == TRI_REFUSE_NON_REFERENCE);
    tri_set_reference(&t, true);
    assert(tri_demarrer(&t, TRI_BAC_AUCUN, false, now) == TRI_REFUSE_BAC);
    assert(tri_demarrer(&t, (tri_bac_t)4, false, now) == TRI_REFUSE_BAC);
    assert(tri_demarrer(&t, TRI_BAC_PAPIER, true, now) == TRI_REFUSE_URGENCE);
    assert(tri_demarrer(&t, TRI_BAC_PAPIER, false, now) == TRI_OK);
    assert(tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now) == TRI_REFUSE_OCCUPE);

    tri_sortie_t s = tri_pas(&t, now, false, false);
    assert(s.deplacer && s.cible_mm == TRI_X_BAC_PAPIER_MM);
    now += 3000; s = tri_pas(&t, now, true, false);          /* arrive */
    assert(t.etat == TRI_OUVERTURE_FOND);
    s = tri_pas(&t, now, false, false);
    assert(s.servo && s.servo_deg == TRI_SERVO_ANGLE_OUVERT_DEG);
    now += TRI_SERVO_DUREE_MOUVEMENT_MS; tri_pas(&t, now, false, false);
    assert(t.etat == TRI_CHUTE);
    now += TRI_DUREE_CHUTE_MS; tri_pas(&t, now, false, false);
    assert(t.etat == TRI_FERMETURE_FOND);
    s = tri_pas(&t, now, false, false);
    assert(s.servo && s.servo_deg == TRI_SERVO_ANGLE_FERME_DEG);
    now += TRI_SERVO_DUREE_MOUVEMENT_MS; tri_pas(&t, now, false, false);
    assert(t.etat == TRI_RETOUR);
    s = tri_pas(&t, now, false, false);
    assert(s.deplacer && s.cible_mm == TRI_X_OUVERTURE_MM);
    now += 3000; tri_pas(&t, now, true, false);
    assert(t.etat == TRI_REPOS);

    /* urgence en cours de route */
    assert(tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now) == TRI_OK);
    s = tri_pas(&t, now + 100, false, true);
    assert(s.arreter && t.etat == TRI_DEFAUT);
    assert(tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now) == TRI_REFUSE_OCCUPE);

    /* delai depasse */
    tri_init(&t); tri_set_reference(&t, true); now = 0;
    tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now);
    s = tri_pas(&t, now + TRI_DELAI_DEPLACEMENT_MS + 1, false, false);
    assert(s.arreter && t.etat == TRI_DEFAUT);

    /* C1 : sortie de TRI_DEFAUT ; la reference est perdue ; un fond laisse ouvert est referme avant tout nouveau tri */
    tri_init(&t); tri_set_reference(&t, true); now = 0;
    tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now);
    now += 1000; tri_pas(&t, now, true, false);                       /* arrive : ouverture du fond */
    assert(t.etat == TRI_OUVERTURE_FOND);
    s = tri_pas(&t, now + 50, false, true);                           /* urgence fond ouvert */
    assert(s.arreter && t.etat == TRI_DEFAUT && t.fond_a_fermer && !t.reference);
    assert(tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now) == TRI_REFUSE_OCCUPE);
    now += 5000; tri_reinitialiser(&t, now);                          /* HOME ou ABORT_CYCLE */
    assert(t.etat == TRI_REPOS && !t.reference && t.fond_a_fermer);
    tri_set_reference(&t, true);                                      /* HOME termine */
    assert(tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now) == TRI_REFUSE_OCCUPE);   /* fond pas encore ferme */
    s = tri_pas(&t, now + 10, false, true);                           /* urgence active : aucun ordre servo */
    assert(!s.servo && t.fond_a_fermer);
    s = tri_pas(&t, now + 10, false, false);
    assert(s.servo && s.servo_deg == TRI_SERVO_ANGLE_FERME_DEG && t.fond_a_fermer);
    tri_pas(&t, now + TRI_SERVO_DUREE_MOUVEMENT_MS, false, false);
    assert(!t.fond_a_fermer);
    assert(tri_demarrer(&t, TRI_BAC_PLASTIQUE, false, now + 700) == TRI_OK);

    /* delai depasse pendant un deplacement : reference perdue, fond deja ferme : rien a refermer */
    tri_init(&t); tri_set_reference(&t, true); now = 0;
    tri_demarrer(&t, TRI_BAC_PAPIER, false, now);
    tri_pas(&t, now + TRI_DELAI_DEPLACEMENT_MS + 1, false, false);
    assert(t.etat == TRI_DEFAUT && !t.reference && !t.fond_a_fermer);
    tri_reinitialiser(&t, now + 20000);
    assert(t.etat == TRI_REPOS && tri_demarrer(&t, TRI_BAC_PAPIER, false, now + 20000) == TRI_REFUSE_NON_REFERENCE);
    puts("test_tri OK");
    return 0;
}
