/* Leçon Partage : tampon circulaire un producteur, un consommateur, teste avec deux vrais fils d'execution. */
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

#define N 64                                          /* puissance de 2 */
typedef struct { uint32_t t[N]; atomic_uint ecrit, lu; } Tampon;

static int poser(Tampon *b, uint32_t v) {             /* appele par l'interruption */
    unsigned e = atomic_load_explicit(&b->ecrit, memory_order_relaxed);
    if (e - atomic_load_explicit(&b->lu, memory_order_acquire) == N) return 0;     /* plein */
    b->t[e % N] = v;
    atomic_store_explicit(&b->ecrit, e + 1, memory_order_release);                 /* publier APRES avoir ecrit */
    return 1;
}
static int prendre(Tampon *b, uint32_t *v) {          /* appele par la boucle principale */
    unsigned l = atomic_load_explicit(&b->lu, memory_order_relaxed);
    if (l == atomic_load_explicit(&b->ecrit, memory_order_acquire)) return 0;      /* vide */
    *v = b->t[l % N];
    atomic_store_explicit(&b->lu, l + 1, memory_order_release);
    return 1;
}

static Tampon b;
#define TOTAL 5000000u
static void *producteur(void *p) { (void)p; for (uint32_t i = 0; i < TOTAL;) if (poser(&b, i)) i++; return 0; }

int main(void) {
    pthread_t f; pthread_create(&f, 0, producteur, 0);
    uint32_t v, attendu = 0, erreurs = 0;
    while (attendu < TOTAL) if (prendre(&b, &v)) erreurs += v != attendu++;
    pthread_join(f, 0);
    printf("%u valeurs passees d'un fil a l'autre, %u erreur\n", attendu, erreurs);
    return 0;
}
