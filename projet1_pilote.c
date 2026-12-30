/* Projet 1 : pilote de capteur portable. Le meme code tourne sur la carte et, ici, face a un capteur simule. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* --- La frontiere avec le materiel : trois fonctions, et rien d'autre --- */
typedef struct {
    int (*ecrire)(uint8_t adr, const uint8_t *d, int n);        /* 0 = bien passe */
    int (*lire)(uint8_t adr, uint8_t reg, uint8_t *d, int n);
    void (*attendre_ms)(unsigned ms);
} Bus;

/* --- Le pilote : ne connait que la notice du capteur --- */
typedef enum { OK, ERR_BUS, ERR_ABSENT, ERR_CRC, ERR_PLAGE } Statut;
static const char *TEXTE[] = {"ok", "bus muet", "mauvais capteur", "controle faux", "valeur impossible"};
enum { ADR = 0x40, REG_ID = 0x0F, REG_CTRL = 0x20, REG_DATA = 0x28, ID_ATTENDU = 0xBC };

static uint8_t crc8(const uint8_t *d, int n) {
    uint8_t c = 0xFF;
    while (n--) { c ^= *d++; for (int i = 0; i < 8; i++) c = c & 0x80 ? (c << 1) ^ 0x31 : c << 1; }
    return c;
}

Statut capteur_init(const Bus *b) {
    uint8_t id, cmd[2] = {REG_CTRL, 0x81};
    if (b->lire(ADR, REG_ID, &id, 1)) return ERR_BUS;
    if (id != ID_ATTENDU) return ERR_ABSENT;
    if (b->ecrire(ADR, cmd, 2)) return ERR_BUS;
    b->attendre_ms(15);                                          /* temps de demarrage de la notice */
    return OK;
}

Statut capteur_lire(const Bus *b, int16_t *centidegres) {        /* 3 essais, puis on avoue l'echec */
    Statut s = ERR_BUS;
    for (int essai = 0; essai < 3; essai++) {
        uint8_t d[3];
        if (essai) b->attendre_ms(2);
        if (b->lire(ADR, REG_DATA, d, 3)) { s = ERR_BUS; continue; }
        if (crc8(d, 2) != d[2]) { s = ERR_CRC; continue; }
        int16_t v = (int16_t)(d[0] << 8 | d[1]);
        if (v < -4000 || v > 12500) { s = ERR_PLAGE; continue; }
        *centidegres = v;
        return OK;
    }
    return s;                                                    /* *centidegres n'est pas modifie */
}

/* --- Le faux capteur, avec ses pannes --- */
static int panne_bus, panne_bit, debranche, mesure = 2150; static unsigned temps;
static int f_ecrire(uint8_t a, const uint8_t *d, int n) { (void)a; (void)d; (void)n; return debranche; }
static int f_lire(uint8_t a, uint8_t r, uint8_t *d, int n) {
    (void)a;
    if (debranche || rand() % 100 < panne_bus) return 1;
    if (r == REG_ID) { d[0] = ID_ATTENDU; return 0; }
    uint8_t t[3] = {mesure >> 8 & 0xFF, mesure & 0xFF, 0}; t[2] = crc8(t, 2);
    if (rand() % 100 < panne_bit) t[rand() % 3] ^= 1 << rand() % 8;
    for (int i = 0; i < n; i++) d[i] = t[i];
    return 0;
}
static void f_attendre(unsigned ms) { temps += ms; }

int main(void) {
    Bus b = {f_ecrire, f_lire, f_attendre};
    printf("initialisation : %s\n", TEXTE[capteur_init(&b)]);
    struct { const char *nom; int bus, bit; } cas[] = {{"ligne propre", 0, 0}, {"10 % de coupures", 10, 0}, {"10 % de bits faux", 0, 10}, {"30 % des deux", 30, 30}};
    for (int k = 0; k < 4; k++) {
        int bons = 0, faux = 0, echecs = 0;
        panne_bus = cas[k].bus; panne_bit = cas[k].bit;
        for (int i = 0; i < 100000; i++) {
            int16_t v; mesure = 2000 + rand() % 500;
            if (capteur_lire(&b, &v) != OK) echecs++; else if (v == mesure) bons++; else faux++;
        }
        printf("%-18s : %6d bonnes, %d fausses acceptees, %d echecs avoues\n", cas[k].nom, bons, faux, echecs);
    }
    panne_bus = panne_bit = 0; mesure = 20000; int16_t v = -1;
    printf("capteur fou (200 degres) : %s\n", TEXTE[capteur_lire(&b, &v)]);
    debranche = 1;
    printf("fil arrache : %s, derniere valeur intacte : %s\n", TEXTE[capteur_lire(&b, &v)], v == -1 ? "oui" : "non");
    return 0;
}
