/* T2 : PCF8574T (RX des JSN, presence RCWL-0516, relais).
 *  1. cherche le PCF8574 (0x20..0x27 / 0x38..0x3F) ;
 *  2. ecrit l'octet de repos 0xF1 (relais a 1 = repos, RX des JSN a 0) et le relit ;
 *  3. verifie que P1, P2, P3 (RX des JSN) suivent bien ce qu'on ecrit : sert a detecter un RX tire a 0 par une charge ;
 *  4. lit P0 (RCWL-0516) toutes les 100 ms et signale les changements (agiter la main devant le capteur).
 * SECURITE : P4..P7 (relais) ne sont JAMAIS ecrits a 0.
 *
 * BROCHAGE (GPIO.EXT du StamPLC ; PCF8574T : numeros P0..P7 du module, entre parentheses les broches de la puce nue SO16) :
 *   GPIO.EXT 7 (G15) = SCL -> SCL ; GPIO.EXT 8 (G13) = SDA -> SDA ; GND commun
 *   VCC du PCF8574T : 3,3 V du module AMS1117-3.3 (alimente par GPIO.EXT 6 = 5V_OUT) ; A0, A1, A2 a la masse (0x20)
 *   P0 (4)  <- sortie OUT du RCWL-0516 (RCWL alimente en 5V_OUT)            [facultatif pour ce test]
 *   P1 (5)  -> RX du JSN n.1 ; P2 (6) -> RX du JSN n.2 ; P3 (7) -> RX du JSN n.3   [facultatifs]
 *   P4..P7 (9, 10, 11, 12) -> IN1..IN4 du module relais 12 V : LAISSER DEBRANCHES pour ce test.
 */
#include <stdio.h>
#include "banc_commun.h"

static void essai_rx(int num, uint8_t bit)
{
    uint8_t v = 0;
    banc_pcf_ecrire(bit);  banc_attendre_ms(5); banc_pcf_lire(&v);
    bool haut_ok = (v & bit) != 0;
    banc_pcf_ecrire(0);    banc_attendre_ms(5); banc_pcf_lire(&v);
    bool bas_ok = (v & bit) == 0;
    printf("  P%d (RX du JSN %d) : ecrit 1 -> lit %s ; ecrit 0 -> lit %s  => %s\n", num, num, haut_ok ? "1" : "0", bas_ok ? "0" : "1",
           (haut_ok && bas_ok) ? "OK" : (!haut_ok ? "KO : reste a 0 (charge sur la ligne ? le PCF8574 ne fournit que ~100 uA a l'etat haut)" : "KO : reste a 1"));
}

void app_main(void)
{
    printf("\n=== T2 PCF8574T ===\n");
    printf("BROCHAGE : SCL = GPIO.EXT 7 (G15) ; SDA = GPIO.EXT 8 (G13) ; VCC 3,3 V (AMS1117) ; A0-A2 a la masse ;\n"
           "           P0 <- RCWL-0516 OUT ; P1, P2, P3 -> RX des JSN 1, 2, 3 ; P4..P7 -> relais : DEBRANCHES.\n");
    banc_g3_haut();
    banc_bus_init();
    while (!banc_pcf_detecter()) {
        printf("PCF8574 introuvable (0x20..0x27, 0x38..0x3F) : lancer d'abord T1, verifier alimentation 3,3 V et A0-A2.\n");
        banc_attendre_ms(2000);
    }
    printf("PCF8574 trouve a l'adresse 0x%02X%s\n", g_pcf_addr, g_pcf_addr == 0x20 ? " (conforme : PCF8574T, A0-A2 a la masse)" : " (DIFFERENT de 0x20 attendu)");

    uint8_t v = 0; char s[9];
    banc_pcf_ecrire(0x00);                 /* force 0xF1 : repos */
    banc_pcf_lire(&v); banc_binaire(v, s);
    printf("Repos ecrit 0xF1 (11110001), relu : 0x%02X (P7..P0 = %s)\n", v, s);
    if ((v & 0xF0) != 0xF0) printf("  ! P4..P7 ne lisent pas 1 : une entree du module relais tire la ligne a 0 ? (relais possiblement excites)\n");

    printf("Test des 3 RX des JSN (impulsion de quelques ms sur chaque ligne) :\n");
    essai_rx(1, PCF_BIT_RX1);
    essai_rx(2, PCF_BIT_RX2);
    essai_rx(3, PCF_BIT_RX3);
    banc_pcf_ecrire(0x00);
    printf("Retour au repos 0xF1.\n\nLecture de P0 (RCWL-0516) : bouger devant le capteur. Sans capteur branche, P0 reste a 1 (rappel interne du PCF8574) : ce n est pas une presence.\n");

    int dernier = -1; uint32_t n = 0;
    for (;;) {
        banc_pcf_ecrire(0x00);            /* garde P0 a 1 pour pouvoir le lire */
        if (banc_pcf_lire(&v) != ESP_OK) { printf("erreur de lecture I2C\n"); banc_attendre_ms(500); continue; }
        int p0 = v & 1;
        if (p0 != dernier) { banc_binaire(v, s); printf("[%6lu ms] P0 = %d (%s)  octet=%s\n", (unsigned long)(esp_timer_get_time() / 1000), p0, p0 ? "PRESENCE" : "repos", s); dernier = p0; }
        if (++n % 100 == 0) { banc_binaire(v, s); printf("  ... vivant, octet = %s\n", s); }
        banc_attendre_ms(100);
    }
}
