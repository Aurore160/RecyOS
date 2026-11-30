/* T3 : UN SEUL JSN-SR04M-2 a la fois, sur le montage reel (RX du capteur par le PCF8574T, TX du capteur sur G40 via 1N4148 + pont 1k/2k).
 * Choisir le capteur testé avec BANC_CAPTEUR (1, 2 ou 3) : seul son RX est declenche, les autres RX restent a 0.
 * Mesure le delai et la largeur de l'echo, calcule la distance (343 m/s) et rend une synthese (valides / min / mediane / max).
 * A lancer avec UN mur plat en face du capteur ; refaire a 30, 50, 60, 70 puis 90 cm pour trancher la portee (fiche : 200 a 600 mm).
 *
 * BROCHAGE DU CAPTEUR TESTE (carte JSN-SR04M-2 : reperes 5V, RX, TX, GND ; mode impulsion suppose) :
 *   5V  <- GPIO.EXT 6 (5V_OUT, 4,76 V)
 *   GND <- GND du connecteur
 *   RX           <- P1 du PCF8574T pour le capteur 1 (P2 pour le 2, P3 pour le 3)
 *   TX           -> anode d'une 1N4148 ; cathode -> 1 kohm -> G40 (GPIO.EXT 15) ; G40 -> 2 kohm -> GND   (pont 2/3 : ~2,7 V attendus)
 * BROCHAGE DU PCF8574T : SCL = GPIO.EXT 7 (G15), SDA = GPIO.EXT 8 (G13), VCC = 3,3 V du module AMS1117 (alimente en 5V_OUT),
 *   A0-A2 a la masse (0x20), P4..P7 (relais) debranches. Les 2 autres JSN peuvent rester debranches ou branches : ils ne sont pas declenches.
 * Reglage : BANC_PAUSE_MS (essayer 60, valeur supposee par le firmware). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "banc_commun.h"

#define BANC_CAPTEUR        1       /* capteur teste : 1, 2 ou 3 (un seul a la fois ; son RX = P1, P2 ou P3) */
#if BANC_CAPTEUR < 1 || BANC_CAPTEUR > 3
#error "BANC_CAPTEUR doit valoir 1, 2 ou 3 : un seul capteur est teste a la fois"
#endif
#define BANC_PAUSE_MS       100     /* pause entre deux mesures (le firmware suppose 60 ms : a tester) */
#define BANC_ECHANTILLONS   5
#define PIN_TX            40
#define DEBUT_MAX_US        20000   /* meme valeur que config_jsn.h */
#define FIN_MAX_US          30000

enum { M_OK = 0, M_PAS_DE_DEBUT = 1, M_PAS_DE_FIN = 2 };
typedef struct { int statut; int64_t rx_us, latence_us, largeur_us; } mesure_t;

static mesure_t mesurer(uint8_t bit)
{
    mesure_t m = { 0 };
    int64_t t1, t2, r, f;
    banc_pcf_ecrire(bit);  t1 = esp_timer_get_time();     /* RX haut des la fin de l'ecriture */
    banc_pcf_ecrire(0);    t2 = esp_timer_get_time();     /* RX bas */
    m.rx_us = t2 - t1;                                   /* largeur estimee de l'impulsion */
    int64_t lim = t2 + DEBUT_MAX_US;
    while (!gpio_get_level(PIN_TX)) { if (esp_timer_get_time() > lim) { m.statut = M_PAS_DE_DEBUT; return m; } }
    r = esp_timer_get_time();
    m.latence_us = r - t1;
    lim = r + FIN_MAX_US;
    while (gpio_get_level(PIN_TX)) { if (esp_timer_get_time() > lim) { m.statut = M_PAS_DE_FIN; return m; } }
    f = esp_timer_get_time();
    m.largeur_us = f - r;
    return m;
}

static int cmp_i(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static void cycle_capteur(int num, uint8_t bit)
{
    int dist[BANC_ECHANTILLONS], n = 0, sans_debut = 0, sans_fin = 0;
    int tx_haut_repos = 0;
    printf("Capteur %d (RX sur P%d) :\n", num, num);
    for (int i = 0; i < BANC_ECHANTILLONS; i++) {
        if (gpio_get_level(PIN_TX)) tx_haut_repos++;
        mesure_t m = mesurer(bit);
        if (m.statut == M_OK) {
            int mm = (int)(m.largeur_us * 0.1715 + 0.5);   /* 343 m/s : mm = us x 0,343 / 2 */
            dist[n++] = mm;
            printf("  #%d TX %5lld us, delai %5lld us, impulsion RX ~%lld us  =>  %d mm%s\n", i + 1, (long long)m.largeur_us, (long long)m.latence_us,
                   (long long)m.rx_us, mm, (mm < 200 || mm > 600) ? "   (hors plage fiche 200-600 mm)" : "");
        } else if (m.statut == M_PAS_DE_DEBUT) { sans_debut++; printf("  #%d PAS DE SIGNAL SUR TX (rien en %d ms)\n", i + 1, DEBUT_MAX_US / 1000); }
        else { sans_fin++; printf("  #%d signal TX qui ne finit pas (> %d ms)\n", i + 1, FIN_MAX_US / 1000); }
        banc_attendre_ms(BANC_PAUSE_MS);
    }
    if (n) {
        qsort(dist, n, sizeof dist[0], cmp_i);
        printf("  SYNTHESE capteur %d : %d/%d valides, min %d, mediane %d, max %d mm\n", num, n, BANC_ECHANTILLONS, dist[0], dist[n / 2], dist[n - 1]);
    } else {
        printf("  SYNTHESE capteur %d : AUCUNE mesure valide (%d sans echo, %d echo sans fin)\n", num, sans_debut, sans_fin);
    }
    if (tx_haut_repos) printf("  ! TX deja a 1 au repos (%d fois) : mode serie du module, ou niveau de repos different (a mesurer au multimetre).\n", tx_haut_repos);
}

void app_main(void)
{
    static const uint8_t k_bit[4] = { 0, PCF_BIT_RX1, PCF_BIT_RX2, PCF_BIT_RX3 };
    printf("\n=== T3 JSN-SR04M-2 : capteur %d seul (RX = P%d, TX sur G%d, pause %d ms) ===\n", BANC_CAPTEUR, BANC_CAPTEUR, PIN_TX, BANC_PAUSE_MS);
    printf("BROCHAGE : capteur 5V <- GPIO.EXT 6 (5V_OUT) ; GND <- GND ; RX <- P%d du PCF8574T ;\n"
           "           TX -> 1N4148 (anode cote capteur) -> 1 kohm -> G%d (GPIO.EXT 15), G%d -> 2 kohm -> GND ;\n"
           "           PCF8574T : SCL = GPIO.EXT 7 (G15), SDA = GPIO.EXT 8 (G13), VCC 3,3 V (AMS1117), A0-A2 a la masse ; relais debranches.\n",
           BANC_CAPTEUR, PIN_TX, PIN_TX);
    banc_g3_haut();
    banc_bus_init();
    while (!banc_pcf_detecter()) { printf("PCF8574 introuvable : lancer T1 puis T2 d'abord.\n"); banc_attendre_ms(2000); }
    printf("PCF8574 a 0x%02X. Repos 0xF1 ecrit (relais jamais excites). Seul P%d sera declenche.\n", g_pcf_addr, BANC_CAPTEUR);
    banc_pcf_ecrire(0);

    gpio_config_t c = { .pin_bit_mask = 1ULL << PIN_TX, .mode = GPIO_MODE_INPUT };   /* pas de pull : le 2 k du pont tient la ligne */
    gpio_config(&c);
    banc_attendre_ms(10);
    printf("Niveau de G%d au repos : %d (attendu 0 : tenu par le pont 1k/2k)\n", PIN_TX, gpio_get_level(PIN_TX));
    printf("Mur plat en face du capteur. Notez la distance reelle au metre.\n");

    for (;;) {
        cycle_capteur(BANC_CAPTEUR, k_bit[BANC_CAPTEUR]);
        printf("--- tour termine ---\n");
        banc_attendre_ms(1500);
    }
}
