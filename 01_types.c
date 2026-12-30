/* Leçon Types : quand les nombres debordent (ATmega328P, int sur 16 bits). */
#include "uart.h"

int main(void) {
    uart_init();
    printf("tailles : char %u, int %u, long %u, float %u, pointeur %u\n",
           sizeof(char), sizeof(int), sizeof(long), sizeof(float), sizeof(void *));

    volatile uint8_t a = 250;
    a += 10;
    printf("uint8_t 250 + 10 = %u\n", a);

    volatile uint16_t secondes = 100;
    uint32_t faux = secondes * 1000;                  /* calcule sur 16 bits, PUIS elargi */
    uint32_t juste = (uint32_t)secondes * 1000;
    printf("100 x 1000 : faux %lu, juste %lu\n", faux, juste);

    volatile int16_t t = -5; volatile uint16_t seuil = 10;
    if ((int16_t)t < (int16_t)seuil) printf("-5 < 10 en signe : vrai\n");
    if (!(t < seuil)) printf("-5 < 10 avec un unsigned : faux, car -5 devient %u\n", (uint16_t)t);

    volatile float x = 0.1f; float s = 0;
    for (uint8_t i = 0; i < 100; i++) s += x;
    printf("cent fois 0.1 = 10 ? %s\n", s == 10.0f ? "oui" : "non");
    return 0;
}
