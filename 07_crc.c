/* Leçon Integrite : somme simple contre CRC-16 devant des erreurs de memoire. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t somme(const uint8_t *d, int n) { uint8_t s = 0; while (n--) s += *d++; return s; }
static uint16_t crc16(const uint8_t *d, int n) {      /* CCITT, polynome 0x1021 */
    uint16_t c = 0xFFFF;
    while (n--) { c ^= (uint16_t)(*d++ << 8); for (int i = 0; i < 8; i++) c = c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1; }
    return c;
}

int main(void) {
    enum { L = 32, ESSAIS = 1000000 };
    uint8_t d[L], x[L];
    const char *nom[] = {"1 bit inverse", "2 bits inverses", "2 octets echanges", "4 octets au hasard"};
    srand(1);
    printf("%-20s  rates par la somme   rates par le CRC-16   (sur %d)\n", "erreur", ESSAIS);
    for (int type = 0; type < 4; type++) {
        long rs = 0, rc = 0;
        for (int e = 0; e < ESSAIS; e++) {
            for (int i = 0; i < L; i++) d[i] = rand() >> 7;
            memcpy(x, d, L);
            int a = rand() % L, b = (a + 1 + rand() % (L - 1)) % L;
            if (type == 0) x[a] ^= 1 << rand() % 8;
            if (type == 1) { x[a] ^= 1 << rand() % 8; x[b] ^= 1 << rand() % 8; }
            if (type == 2) { x[a] = d[b]; x[b] = d[a]; }
            if (type == 3) for (int i = 0; i < 4; i++) x[(a + i) % L] = rand() >> 7;
            if (!memcmp(x, d, L)) continue;
            rs += somme(x, L) == somme(d, L); rc += crc16(x, L) == crc16(d, L);
        }
        printf("%-20s  %10ld           %10ld\n", nom[type], rs, rc);
    }
    return 0;
}
