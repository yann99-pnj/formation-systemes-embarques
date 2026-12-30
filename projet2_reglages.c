/* Projet 2 : sauver des reglages sans jamais les perdre, meme si le courant coupe au pire moment. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

typedef struct { uint32_t numero; int16_t kp, ki; uint8_t vitesse, reserve[3]; } Reglages;     /* 12 octets */
typedef struct { Reglages r; uint16_t crc; } Page;

/* --- Memoire EEPROM simulee : ecrit octet par octet, et le courant peut couper --- */
static uint8_t eeprom[256]; static long avant_coupure = -1; static jmp_buf noir;
static void ee_octet(int a, uint8_t v) {
    if (avant_coupure == 0) { eeprom[a] = rand(); longjmp(noir, 1); }     /* coupe : l'octet en cours est abime */
    if (avant_coupure > 0) avant_coupure--;
    eeprom[a] = v;
}
static void ee_ecrire(int a, const void *s, int n) { for (int i = 0; i < n; i++) ee_octet(a + i, ((const uint8_t *)s)[i]); }

static uint16_t crc16(const void *p, int n) {
    const uint8_t *d = p; uint16_t c = 0xFFFF;
    while (n--) { c ^= (uint16_t)(*d++ << 8); for (int i = 0; i < 8; i++) c = c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1; }
    return c;
}

/* --- Version naive : une seule copie --- */
static void naive_sauver(const Reglages *r) { ee_ecrire(0, r, sizeof *r); }
static int naive_lire(Reglages *r) { memcpy(r, eeprom, sizeof *r); return 1; }

/* --- Version sure : deux pages, on ecrit toujours dans la plus ancienne --- */
enum { ADR_A = 64, ADR_B = 128 };
static int page_lire(int a, Page *p) { memcpy(p, eeprom + a, sizeof *p); return crc16(&p->r, sizeof p->r) == p->crc; }
static int sur_lire(Reglages *r) {
    Page a, b; int va = page_lire(ADR_A, &a), vb = page_lire(ADR_B, &b);
    if (!va && !vb) return 0;                                              /* premiere mise en route */
    *r = (!vb || (va && (int32_t)(a.r.numero - b.r.numero) > 0)) ? a.r : b.r;
    return 1;
}
static void sur_sauver(Reglages r) {
    Page a, b, n; int va = page_lire(ADR_A, &a), vb = page_lire(ADR_B, &b);
    int cible = !va ? ADR_A : !vb ? ADR_B : (int32_t)(a.r.numero - b.r.numero) > 0 ? ADR_B : ADR_A;
    Reglages actuel; r.numero = sur_lire(&actuel) ? actuel.numero + 1 : 1;
    memset(&n, 0, sizeof n); n.r = r; n.crc = crc16(&n.r, sizeof n.r);
    ee_ecrire(cible, &n, sizeof n);
}

static int coherent(const Reglages *r) { return r->ki == r->kp * 3 && r->vitesse == (uint8_t)(r->kp * 7); }
static Reglages fabrique(int k) { Reglages r = {0}; r.kp = k; r.ki = k * 3; r.vitesse = k * 7; return r; }

int main(void) {
    enum { ESSAIS = 200000 };
    static volatile long naif_perdu, sur_perdu, sur_ancien, sur_nouveau, i;
    srand(1);
    for (i = 0; i < ESSAIS; i++) {
        static Reglages r, lu; static int k; k = 1 + rand() % 1000;
        avant_coupure = -1; r = fabrique(k); naive_sauver(&r); sur_sauver(r);          /* etat de depart sain */
        r = fabrique(k + 1);
        avant_coupure = rand() % 12; if (!setjmp(noir)) naive_sauver(&r);
        if (!naive_lire(&lu) || !coherent(&lu)) naif_perdu++;
        avant_coupure = rand() % 16; if (!setjmp(noir)) sur_sauver(r);
        if (!sur_lire(&lu) || !coherent(&lu)) sur_perdu++;
        else if (lu.kp == k) sur_ancien++; else sur_nouveau++;
    }
    printf("%d coupures de courant pendant une sauvegarde\n", ESSAIS);
    printf("une seule copie : %ld fois des reglages melanges (%.0f %%)\n", naif_perdu, 100.0 * naif_perdu / ESSAIS);
    printf("deux pages + CRC : %ld perte, %ld fois l'ancien reglage, %ld fois le nouveau\n", sur_perdu, sur_ancien, sur_nouveau);
    printf("usure : 100000 ecritures par page, 2 pages, 20 sauvegardes par jour : %d ans\n", 200000 / 20 / 365);
    return 0;
}
