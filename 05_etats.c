/* Leçon Machines a etats : une barriere de parking, testee sur PC. */
#include <stdio.h>

typedef enum { FERMEE, OUVERTURE, OUVERTE, FERMETURE, DEFAUT, N_ETATS } Etat;
typedef struct { int badge, haut, bas, voiture; } Entrees;
static const char *NOM[N_ETATS] = {"FERMEE", "OUVERTURE", "OUVERTE", "FERMETURE", "DEFAUT"};

typedef struct { Etat etat; unsigned depuis; int moteur; } Barriere;   /* moteur : +1 monte, -1 descend */

/* Appelee toutes les 100 ms. Aucune attente, aucun acces au materiel. */
static void pas(Barriere *b, Entrees e) {
    Etat avant = b->etat;
    b->depuis++;
    switch (b->etat) {
    case FERMEE:    if (e.badge) b->etat = OUVERTURE; break;
    case OUVERTURE: if (e.haut) b->etat = OUVERTE; else if (b->depuis > 50) b->etat = DEFAUT; break;
    case OUVERTE:   if (e.voiture) b->depuis = 0; else if (b->depuis > 30) b->etat = FERMETURE; break;
    case FERMETURE:
        if (e.voiture || e.badge) b->etat = OUVERTURE;                     /* securite d'abord */
        else if (e.bas) b->etat = FERMEE;
        else if (b->depuis > 50) b->etat = DEFAUT;
        break;
    default: break;                                                        /* DEFAUT : on n'en sort que par un humain */
    }
    if (b->etat != avant) b->depuis = 0;
    b->moteur = b->etat == OUVERTURE ? 1 : b->etat == FERMETURE ? -1 : 0;
}

int main(void) {
    Barriere b = {FERMEE, 0, 0};
    double position = 0; int bloquee = 0;                                  /* le monde simule */
    Etat avant = N_ETATS;
    for (int t = 0; t < 420; t++) {
        Entrees e = {t == 10 || t == 250, position >= 1, position <= 0, (t > 30 && t < 60) || (t > 98 && t < 110)};
        bloquee = t > 255;
        pas(&b, e);
        if (!bloquee) position += b.moteur * 0.05;
        if (position > 1) position = 1;
        if (position < 0) position = 0;
        if (b.etat != avant) printf("t=%5.1f s  %-10s  position %3.0f %%\n", t / 10.0, NOM[b.etat], position * 100);
        avant = b.etat;
    }
    return 0;
}
