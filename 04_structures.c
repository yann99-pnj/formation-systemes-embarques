/* Leçon Structures : trous de memoire et ordre des octets (a compiler sur PC). */
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>

struct Naive  { uint8_t id; uint32_t date; uint8_t etat; uint16_t mesure; };
struct Rangee { uint32_t date; uint16_t mesure; uint8_t id; uint8_t etat; };

/* Serialiser a la main : le seul format qui ne depend d'aucune machine */
static void ecrire32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = v >> (24 - 8 * i); }
static uint32_t lire32(const uint8_t *p) { uint32_t v = 0; for (int i = 0; i < 4; i++) v = v << 8 | p[i]; return v; }

int main(void) {
    printf("contenu utile : 8 octets\n");
    printf("naive  : %zu octets (date a l'adresse +%zu)\n", sizeof(struct Naive), offsetof(struct Naive, date));
    printf("rangee : %zu octets\n", sizeof(struct Rangee));
    uint32_t v = 0x12345678;
    uint8_t *p = (uint8_t *)&v;
    printf("0x12345678 en memoire sur ce PC : %02x %02x %02x %02x (petit bout d'abord)\n", p[0], p[1], p[2], p[3]);
    uint8_t t[4];
    ecrire32(t, v);
    printf("serialise a la main : %02x %02x %02x %02x, relu : 0x%x\n", t[0], t[1], t[2], t[3], (unsigned)lire32(t));
    return 0;
}
