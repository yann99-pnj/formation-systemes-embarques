/* Leçon Virgule fixe : le meme filtre en float et en entiers, chronometres. */
#include "uart.h"

static float filtre_f(float y, float x) { return y + 0.1f * (x - y); }

/* Q8 : la valeur est multipliee par 256. 0,1 devient 26/256 = 0,1016 */
static int16_t filtre_q8(int16_t y, int16_t x) { return y + (int16_t)(((int32_t)26 * (x - y)) >> 8); }
/* alpha = 1/8 : une simple soustraction et un decalage */
static int16_t filtre_dec(int16_t y, int16_t x) { return y + ((x - y) >> 3); }

int main(void) {
    uart_init();
    TCCR1B = (1 << CS10);
    volatile float yf = 0, xf = 100;
    volatile int16_t yq = 0, xq = 100 * 256 / 2, yd = 0;       /* demi-echelle pour tenir sur 16 bits */
    uint16_t cf, cq, cd;
    TCNT1 = 0; yf = filtre_f(yf, xf); cf = TCNT1;
    TCNT1 = 0; yq = filtre_q8(yq, xq); cq = TCNT1;
    TCNT1 = 0; yd = filtre_dec(yd, xq); cd = TCNT1;
    printf("cycles : float %u, Q8 %u, decalage %u\n", cf, cq, cd);
    for (uint8_t i = 1; i < 30; i++) { yf = filtre_f(yf, xf); yq = filtre_q8(yq, xq); }
    printf("apres 30 pas : float %d.%02d, Q8 %d.%02d\n", (int)yf, (int)(yf * 100) % 100,
           yq / 128, (int)((yq % 128) * 100L / 128));
    return 0;
}
