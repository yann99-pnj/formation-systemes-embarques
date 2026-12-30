/* Liaison série minimale pour ATmega328P à 16 MHz : permet d'utiliser printf. */
#ifndef UART_H
#define UART_H
#include <avr/io.h>
#include <stdio.h>
static int uart_envoyer(char c, FILE *f) {
    (void)f;
    while (!(UCSR0A & (1 << UDRE0))) {}         /* attendre que le registre d'envoi soit libre */
    UDR0 = c;
    return 0;
}
static FILE uart_sortie = FDEV_SETUP_STREAM(uart_envoyer, NULL, _FDEV_SETUP_WRITE);
static inline void uart_init(void) {
    UBRR0 = 16;                                 /* 115200 bauds avec U2X : 16e6 / (8 x 17) */
    UCSR0A = (1 << U2X0);
    UCSR0B = (1 << TXEN0) | (1 << RXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);     /* 8 bits, sans parité, 1 bit d'arrêt */
    stdout = &uart_sortie;
}
#endif
