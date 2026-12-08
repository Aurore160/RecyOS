#include "mesures.h"

_Static_assert(RAPPORT_NB_BACS == CAPTEUR_NIVEAU_NB_BACS, "nombre de bacs different entre rapport et capteurs");

void mesures_init(mesures_t *m)
{
    m->energie = (ina226_mesure_t){0};
    m->carte = (lm75b_mesure_t){0};
    m->air = (bme680_mesure_t){0};
    m->incl = (mpu6050_mesure_t){0};
    presence_init(&m->filtre);
    m->presence.valide = false; m->presence.presente = false;
    for (int i = 0; i < RAPPORT_NB_BACS; i++) {
        niveau_init(&m->bac[i]);
        m->niveau[i].valide = false; m->niveau[i].distance_mm = 0; m->niveau[i].pct = 0.0f; m->niveau[i].vide = false;
        m->niveau_ms[i] = 0; m->niveau_fait[i] = false;
    }
    m->curseur = 0;
}

void mesures_presence_pas(mesures_t *m, const capteur_presence_ops_t *ops, uint32_t now_ms)
{
    m->presence = presence_pas(&m->filtre, ops, now_ms);
}

void mesures_presence_invalider(mesures_t *m)
{
    presence_init(&m->filtre);
    m->presence.valide = false; m->presence.presente = false;
}

int mesures_niveau_pas(mesures_t *m, const capteur_niveau_ops_t *ops, float temp_c, bool temp_valide,
                       uint8_t bloque_masque, uint32_t now_ms)
{
    const int i = niveau_bac_suivant(&m->curseur);
    m->niveau[i] = niveau_cycle(&m->bac[i], i, ops, temp_c, temp_valide, (bloque_masque >> i) & 1u);
    m->niveau_ms[i] = now_ms; m->niveau_fait[i] = true;
    return i;
}

void mesures_remplir(const mesures_t *m, rapport_mesures_t *r, uint32_t now_ms)
{
    r->presence_valide = m->presence.valide;
    r->presence = m->presence.valide && m->presence.presente;
    for (int i = 0; i < RAPPORT_NB_BACS; i++) {
        const bool frais = m->niveau_fait[i] && (uint32_t)(now_ms - m->niveau_ms[i]) <= MESURES_PEREMPTION_MS;
        r->niveau[i].valide = frais && m->niveau[i].valide;
        r->niveau[i].pct = r->niveau[i].valide ? m->niveau[i].pct : 0.0f;
    }
    const bool recente = ina226_recente(&m->energie, now_ms);       /* valeur trop ancienne = invalide, jamais rendue comme actuelle */
    r->tension_valide = recente && m->energie.tension_valide;
    r->tension_v = r->tension_valide ? m->energie.tension_v : 0.0f;
    r->courant_valide = recente && m->energie.courant_valide;
    r->courant_a = r->courant_valide ? m->energie.courant_a : 0.0f;
    /* bits de defaut : seulement apres le delai de grace du demarrage (les puces sont initialisees par leurs taches) ; une lecture ratee isolee ne les leve pas
     * tant que la valeur n'est pas perimee. Le courant inconnu faute de shunt (INA226_R_SHUNT_MOHM = 0) n'est PAS un defaut. */
    /* BME680 et MPU6050 : capteurs optionnels (emplacement inconnu). Absents ou perimes : bit de valid_mask a 0, PAS un defaut. */
    r->temperature_valide = bme680_recente(&m->air, now_ms) && m->air.valide;
    r->temperature_c = r->temperature_valide ? m->air.temperature_c : 0.0f;
    r->humidite_valide = r->temperature_valide;
    r->humidite_pct = r->humidite_valide ? m->air.humidite_pct : 0.0f;
    r->inclinaison_valide = mpu6050_recente(&m->incl, now_ms) && m->incl.valide;
    r->inclinaison_deg = r->inclinaison_valide ? m->incl.inclinaison_deg : 0.0f;
    if (now_ms >= MESURES_DEFAUT_DELAI_MS) {
        if (!recente || !m->energie.tension_valide) r->fault_flags |= RAPPORT_DEFAUT_ENERGIE;
        if (!lm75b_recente(&m->carte, now_ms) || !m->carte.valide) r->fault_flags |= RAPPORT_DEFAUT_CARTE;
    }
}

void mesures_energie_pas(mesures_t *m, const ina226_ops_t *ops, uint32_t now_ms) { (void)ina226_lire(ops, &m->energie, now_ms); }
void mesures_energie_invalider(mesures_t *m) { m->energie.tension_valide = false; m->energie.courant_valide = false; }
void mesures_publier_energie(mesures_t *dst, const mesures_t *src) { dst->energie = src->energie; }
void mesures_carte_pas(mesures_t *m, const lm75b_ops_t *ops, uint32_t now_ms) { (void)lm75b_lire(ops, &m->carte, now_ms); }
void mesures_carte_invalider(mesures_t *m) { m->carte.valide = false; }
void mesures_publier_carte(mesures_t *dst, const mesures_t *src) { dst->carte = src->carte; }

void mesures_air_invalider(mesures_t *m) { m->air.valide = false; }
void mesures_publier_air(mesures_t *dst, const mesures_t *src) { dst->air = src->air; }
void mesures_incl_invalider(mesures_t *m) { m->incl.valide = false; }
void mesures_publier_incl(mesures_t *dst, const mesures_t *src) { dst->incl = src->incl; }
bool mesures_air_temperature(const mesures_t *m, uint32_t now_ms, float *t)
{
    if (!bme680_recente(&m->air, now_ms) || !m->air.valide) return false;
    *t = m->air.temperature_c; return true;
}
bool mesures_air_humidite(const mesures_t *m, uint32_t now_ms, float *h)
{
    if (!bme680_recente(&m->air, now_ms) || !m->air.valide) return false;
    *h = m->air.humidite_pct; return true;
}

void mesures_publier_presence(mesures_t *dst, const mesures_t *src) { dst->presence = src->presence; }

void mesures_publier_niveau(mesures_t *dst, const mesures_t *src, int i)
{
    if (i < 0 || i >= RAPPORT_NB_BACS) return;
    dst->niveau[i] = src->niveau[i]; dst->niveau_ms[i] = src->niveau_ms[i]; dst->niveau_fait[i] = src->niveau_fait[i];
}

uint8_t mesures_bloque_masque(const logique_activite_t *a)
{
    uint8_t b = 0;
    if (a->tri_bac >= TRI_BAC_PLASTIQUE && a->tri_bac <= TRI_BAC_NON_RECYCLABLE) b |= (uint8_t)(1u << ((int)a->tri_bac - 1));
    if (a->compactage_bac >= 1 && a->compactage_bac <= 3) b |= (uint8_t)(1u << (a->compactage_bac - 1));
    return b;
}
