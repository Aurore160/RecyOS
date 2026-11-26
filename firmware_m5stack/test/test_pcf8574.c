#include <stdio.h>
#include <assert.h>
#include "pcf8574_miroir.h"

/* Puce simulee : memorise l'octet envoye ; P0 renvoie `radar`, les autres broches renvoient ce qui a ete ecrit. */
static uint8_t sortie; static bool radar, panne_ecrire, panne_lire; static int nb_ecrit, verrous, profondeur, max_prof;
static uint8_t journal[64];
static bool f_ecrire(uint8_t o) { if (panne_ecrire) return false; sortie = o; if (nb_ecrit < 64) journal[nb_ecrit] = o; nb_ecrit++; return true; }
static bool f_lire(uint8_t *o) { if (panne_lire) return false; *o = (uint8_t)((sortie & ~1u) | ((sortie & 1u) && radar ? 1u : 0u)); return true; }
static void f_verr(void) { verrous++; profondeur++; if (profondeur > max_prof) max_prof = profondeur; }
static void f_deverr(void) { profondeur--; }
static const pcf8574_ops_t ops = { f_ecrire, f_lire, f_verr, f_deverr };

int main(void)
{
    pcf8574_t p;
    /* non initialise : tout echoue, rien n'est ecrit */
    bool b = true;
    assert(!pcf8574_lire_presence(pcf8574_global(), &b) && !pcf8574_ecrire_relais(pcf8574_global(), 0x10) && nb_ecrit == 0);

    /* init : premiere action = repos (relais a 1, RX JSN a 0, P0 a 1) */
    assert(pcf8574_init(&p, &ops) && nb_ecrit == 1 && journal[0] == 0xF1 && pcf8574_relais(&p) == 0xF0);
    assert(!pcf8574_init(&p, 0));

    /* relais : seuls P4 a P7 changent, P0 reste a 1, P1 a P3 inchanges */
    assert(pcf8574_init(&p, &ops));
    assert(pcf8574_ecrire_relais(&p, 0xA0 | 0x0E));                   /* bits bas ignores : les RX JSN restent a 0 */
    assert(sortie == 0xA1 && pcf8574_relais(&p) == 0xA0);

    /* CAS DU POINT C2 : la lecture de presence ne change jamais les relais et renvoie le miroir tel quel */
    for (int i = 0; i < 20; i++) {
        radar = (i % 2) == 0; bool r = !radar;
        assert(pcf8574_lire_presence(&p, &r) && r == radar);
        assert((sortie & 0xF0) == 0xA0 && (sortie & 1));
    }
    /* un ordre de relais apres une lecture part du miroir a jour, pas d'une copie perimee */
    assert(pcf8574_ecrire_relais(&p, 0xF0));                          /* arret : tout au repos */
    assert(pcf8574_lire_presence(&p, &b));
    assert((sortie & 0xF0) == 0xF0);
    /* aucune ecriture de toute la serie n'a re-excite un relais apres l'arret */
    for (int i = 0; i < nb_ecrit && i < 64; i++) (void)journal[i];
    int apres_arret = 0; for (int i = 0; i < nb_ecrit && i < 64; i++) if (journal[i] == 0xF1) apres_arret = i;
    for (int i = apres_arret; i < nb_ecrit && i < 64; i++) assert((journal[i] & 0xF0) == 0xF0);

    /* ecriture en echec : miroir inchange, defaut_bus leve, puis repris */
    assert(pcf8574_ecrire_relais(&p, 0x50) && pcf8574_relais(&p) == 0x50);
    panne_ecrire = true;
    assert(!pcf8574_ecrire_relais(&p, 0xF0) && pcf8574_relais(&p) == 0x50 && p.defaut_bus);
    bool r2 = true; assert(!pcf8574_lire_presence(&p, &r2));
    panne_ecrire = false;
    assert(pcf8574_ecrire_relais(&p, 0xF0) && !p.defaut_bus);

    /* lecture en echec : presence invalide, jamais "personne" */
    panne_lire = true; r2 = false;
    assert(!pcf8574_lire_presence(&p, &r2) && p.defaut_bus);
    panne_lire = false;
    assert(!pcf8574_lire_presence(&p, 0));

    /* verrou : pris et rendu a chaque operation, jamais imbrique, rendu aussi en cas d'echec */
    assert(profondeur == 0 && verrous > 10 && max_prof == 1);

    /* RX JSN (P1 a P3) : memes regles, via le meme miroir ; relais et P0 inchanges ; RX JSN a 0 au repos */
    assert(pcf8574_init(&p, &ops) && pcf8574_ecrire_relais(&p, 0x60));
    assert(sortie == (0x60 | 0x01));                                                /* les 3 RX des JSN a 0 (0xFF les aurait tenus a 1) */
    assert(pcf8574_ecrire_bits(&p, 0x04, 0x04));                                    /* RX JSN papier a 1 */
    assert(sortie == (0x60 | 0x04 | 0x01));
    assert(pcf8574_ecrire_bits(&p, 0x04, 0x00) && sortie == (0x60 | 0x01));
    assert(pcf8574_ecrire_bits(&p, 0x02, 0x02) && pcf8574_ecrire_relais(&p, 0xF0)); /* un ordre de relais ne change pas le RX JSN */
    assert(sortie == (0xF0 | 0x02 | 0x01));
    assert(pcf8574_ecrire_bits(&p, 0x02, 0x00) && sortie == 0xF1);
    assert(!pcf8574_ecrire_bits(&p, 0x01, 0x00));                                   /* P0 refuse */
    assert(!pcf8574_ecrire_bits(&p, 0x00, 0x00));                                   /* masque vide refuse */
    assert(!pcf8574_ecrire_bits(&p, 0x10 | 0x01, 0x00));                            /* masque contenant P0 refuse */


    /* ops sans verrou (PC) : accepte */
    static const pcf8574_ops_t nus = { f_ecrire, f_lire, 0, 0 };
    pcf8574_t q; assert(pcf8574_init(&q, &nus) && pcf8574_ecrire_relais(&q, 0x30) && pcf8574_relais(&q) == 0x30);
    puts("test_pcf8574 OK");
    return 0;
}
