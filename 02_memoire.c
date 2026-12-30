/* Leçon Memoire : mesurer la pile reellement utilisee, en peignant la SRAM. */
#include <string.h>
#include "uart.h"

extern uint8_t _end;                                  /* fin des variables, fournie par l'editeur de liens */
#define PEINTURE 0xC5

static void peindre(void) {
    uint8_t *p = &_end;
    while (p < (uint8_t *)SP - 8) *p++ = PEINTURE;
}
static uint16_t jamais_touche(void) {
    const uint8_t *p = &_end;
    uint16_t n = 0;
    while (p <= (uint8_t *)RAMEND && *p == PEINTURE) { p++; n++; }
    return n;
}
static uint8_t recursive(uint8_t n) {
    volatile uint8_t tampon[20];
    memset((void *)tampon, n, sizeof tampon);
    return n ? recursive(n - 1) + tampon[3] : 0;
}

int main(void) {
    uart_init();
    peindre();
    printf("variables : %u octets, SRAM totale 2048\n", (uint16_t)&_end - RAMSTART);
    printf("pile jamais touchee apres printf : %u octets\n", jamais_touche());
    recursive(10);
    printf("apres recursion de profondeur 10 : %u octets\n", jamais_touche());
    recursive(40);
    printf("apres recursion de profondeur 40 : %u octets\n", jamais_touche());
    return 0;
}
