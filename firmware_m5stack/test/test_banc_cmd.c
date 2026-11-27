#include <stdio.h>
#include "banc_cmd.h"
static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("ECHEC ligne %d : %s\n", __LINE__, #c); } } while (0)
#define T(l, ty) do { banc_cmd_t x = banc_analyser(l); CHECK(x.type == (ty)); } while (0)
int main(void)
{
    T(NULL, BANC_VIDE); T("", BANC_VIDE); T("   \t ", BANC_VIDE);
    T("aide", BANC_AIDE); T("?", BANC_AIDE); T("  AIDE  ", BANC_AIDE); T("etat", BANC_ETAT); T("di", BANC_DI); T("m18", BANC_M18);
    T("niveau", BANC_NIVEAU); T("zero", BANC_ZERO); T("arreter", BANC_ARRETER); T("homing", BANC_HOMING); T("redemarrer", BANC_REDEMARRER);
    T("etat 1", BANC_ARGUMENT); T("homing now", BANC_ARGUMENT);
    T("bonjour", BANC_INCONNU); T("etatx", BANC_INCONNU); T("abcdefghijklmnopqrstuvwxyz", BANC_INCONNU);
    { banc_cmd_t c = banc_analyser("relais 2 1"); CHECK(c.type == BANC_RELAIS && c.a == 2 && c.b == 1); }
    { banc_cmd_t c = banc_analyser("RELAIS 3 0"); CHECK(c.type == BANC_RELAIS && c.a == 3 && c.b == 0); }
    T("relais 4 1", BANC_ARGUMENT);              /* DO4 : contacteur, refuse */
    T("relais 0 1", BANC_ARGUMENT); T("relais 2 2", BANC_ARGUMENT); T("relais 2", BANC_ARGUMENT); T("relais", BANC_ARGUMENT);
    T("relais 2 1 1", BANC_ARGUMENT); T("relais a 1", BANC_ARGUMENT); T("relais 2 1x", BANC_ARGUMENT); T("relais 2 -1", BANC_ARGUMENT);
    { banc_cmd_t c = banc_analyser("deplacer 150"); CHECK(c.type == BANC_DEPLACER && c.a == 150); }
    { banc_cmd_t c = banc_analyser("deplacer 0"); CHECK(c.type == BANC_DEPLACER && c.a == 0); }
    { banc_cmd_t c = banc_analyser("deplacer 920"); CHECK(c.type == BANC_DEPLACER && c.a == 920); }
    T("deplacer 921", BANC_ARGUMENT); T("deplacer -5", BANC_ARGUMENT); T("deplacer", BANC_ARGUMENT); T("deplacer 1.5", BANC_ARGUMENT);
    T("deplacer 99999999999999999999", BANC_ARGUMENT); T("deplacer 10 20", BANC_ARGUMENT);
    { banc_cmd_t c = banc_analyser("vitesse 20"); CHECK(c.type == BANC_VITESSE && c.a == 20); }
    T("vitesse 0", BANC_ARGUMENT); T("vitesse 101", BANC_ARGUMENT); T("vitesse", BANC_ARGUMENT);
    { banc_cmd_t c = banc_analyser("heure"); CHECK(c.type == BANC_HEURE && c.a == 0); }
    { banc_cmd_t c = banc_analyser("heure 20261126 1000"); CHECK(c.type == BANC_HEURE && c.a == 20261126 && c.b == 1000); }
    T("heure 20261126", BANC_ARGUMENT); T("heure 20261126 2360", BANC_ARGUMENT); T("heure 20261126 1060", BANC_ARGUMENT); T("heure 19991231 1000", BANC_ARGUMENT);
    T("heure 21000101 0000", BANC_ARGUMENT); T("heure abc def", BANC_ARGUMENT); T("heure 20261126 1000 5", BANC_ARGUMENT); T("heure 20261126 -1", BANC_ARGUMENT);
    { banc_cmd_t c = banc_analyser("servo 90"); CHECK(c.type == BANC_SERVO && c.a == 90); }
    { banc_cmd_t c = banc_analyser("SERVO 0"); CHECK(c.type == BANC_SERVO && c.a == 0); }
    T("servo 91", BANC_ARGUMENT); T("servo -1", BANC_ARGUMENT); T("servo", BANC_ARGUMENT); T("servo 45 45", BANC_ARGUMENT); T("servo abc", BANC_ARGUMENT);
    { banc_cmd_t c = banc_analyser("essai 1 50 3000"); CHECK(c.type == BANC_ESSAI && c.a == 1 && c.b == 50 && c.c == 3000); }
    { banc_cmd_t c = banc_analyser("ESSAI 4 -1 5000"); CHECK(c.type == BANC_ESSAI && c.a == 4 && c.b == -1 && c.c == 5000); }
    { banc_cmd_t c = banc_analyser("essai 3 0 0"); CHECK(c.type == BANC_ESSAI && c.a == 3 && c.b == 0 && c.c == 0); }
    { banc_cmd_t c = banc_analyser("essai 2 91 1000"); CHECK(c.type == BANC_ESSAI && c.b == 91); }          /* hors regles : c'est la logique qui refuse (INVALID) */
    { banc_cmd_t c = banc_analyser("essai 0 1 1000"); CHECK(c.type == BANC_ESSAI && c.a == 0); }
    T("essai 5 1 1000", BANC_ARGUMENT); T("essai -1 1 1000", BANC_ARGUMENT); T("essai 1 50", BANC_ARGUMENT); T("essai 1", BANC_ARGUMENT); T("essai", BANC_ARGUMENT);
    T("essai 1 50 3000 1", BANC_ARGUMENT); T("essai 1 x 3000", BANC_ARGUMENT); T("essai 1 50 -1", BANC_ARGUMENT); T("essai 1 50 100001", BANC_ARGUMENT);
    T("essai 1 100001 1000", BANC_ARGUMENT); T("essai 1 -100001 1000", BANC_ARGUMENT); T("essai 1 5.5 1000", BANC_ARGUMENT);
    { banc_cmd_t c = banc_analyser("mode 3"); CHECK(c.type == BANC_MODE && c.a == 3); }
    T("mode 0", BANC_ARGUMENT); T("mode 4", BANC_ARGUMENT); T("mode", BANC_ARGUMENT); T("mode 1 2", BANC_ARGUMENT); T("mode x", BANC_ARGUMENT);
    { banc_cmd_t c = banc_analyser("cm5 1"); CHECK(c.type == BANC_CM5 && c.a == 1); }
    { banc_cmd_t c = banc_analyser("cm5 0"); CHECK(c.type == BANC_CM5 && c.a == 0); }
    { banc_cmd_t c = banc_analyser("led 255 0 128"); CHECK(c.type == BANC_LED && c.a == 255 && c.b == 0 && c.c == 128); }
    T("led 0 0 0", BANC_LED); T("led 255 255 255", BANC_LED);
    T("led 256 0 0", BANC_ARGUMENT); T("led 0 -1 0", BANC_ARGUMENT); T("led 0 0", BANC_ARGUMENT); T("led", BANC_ARGUMENT); T("led 1 2 3 4", BANC_ARGUMENT); T("led a b c", BANC_ARGUMENT);
    { banc_cmd_t c = banc_analyser("verin 1 1"); CHECK(c.type == BANC_VERIN && c.a == 1 && c.b == 1); }
    { banc_cmd_t c = banc_analyser("verin 2 -1"); CHECK(c.type == BANC_VERIN && c.a == 2 && c.b == -1); }
    { banc_cmd_t c = banc_analyser("verin 2 0"); CHECK(c.type == BANC_VERIN && c.a == 2 && c.b == 0); }
    T("verin 0 1", BANC_ARGUMENT); T("verin 3 1", BANC_ARGUMENT); T("verin 1 2", BANC_ARGUMENT); T("verin 1", BANC_ARGUMENT); T("verin", BANC_ARGUMENT); T("verin 1 1 1", BANC_ARGUMENT); T("verin a b", BANC_ARGUMENT);
    T("abort", BANC_ABORT); T("urgence", BANC_URGENCE); T("reprise", BANC_REPRISE);
    T("abort 1", BANC_ARGUMENT); T("urgence 0", BANC_ARGUMENT); T("reprise x", BANC_ARGUMENT);
    T("cm5 2", BANC_ARGUMENT); T("cm5", BANC_ARGUMENT); T("cm5 1 1", BANC_ARGUMENT);
    printf("test_banc_cmd : %d verifications, %d echec(s)\n", checks, fails);
    return fails ? 1 : 0;
}
