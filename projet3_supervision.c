/* Projet 3 : commande de moteur sure. On injecte des pannes et on mesure la reaction. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

typedef enum { ARRET, MARCHE, RALENTI, SECURITE } Etat;
static const char *NOM[] = {"ARRET", "MARCHE", "RALENTI", "SECURITE"};
typedef struct { double vitesse, courant, temperature; int arret_urgence; unsigned age_ordre; double ordre; } Entrees;
typedef struct { Etat etat; double sortie; const char *cause; int n_courant, n_ecart, n_gele; double derniere; } Superviseur;

/* Toutes les 10 ms. Chaque surveillance a sa duree : un parasite ne doit pas arreter la machine. */
static void superviser(Superviseur *s, const Entrees *e) {
    s->n_courant = e->courant > 8 ? s->n_courant + 1 : 0;
    s->n_ecart   = s->sortie > 20 && e->vitesse < 0.25 * s->sortie ? s->n_ecart + 1 : 0;
    s->n_gele    = s->sortie > 5 && e->vitesse == s->derniere ? s->n_gele + 1 : 0;
    s->derniere  = e->vitesse;
    const char *grave = e->arret_urgence ? "arret d'urgence" : s->n_courant >= 5 ? "surintensite" :
                        s->n_ecart >= 50 ? "moteur bloque" : s->n_gele >= 20 ? "capteur de vitesse fige" :
                        !(e->temperature > -20 && e->temperature < 100) ? "temperature impossible ou trop haute" : 0;
    if (s->etat != SECURITE && grave) { s->etat = SECURITE; s->cause = grave; }
    if (s->etat == SECURITE) { s->sortie = 0; return; }                    /* verrouille jusqu'au rearmement */
    double vise = e->age_ordre > 30 ? 0 : e->ordre;                        /* 300 ms sans ordre : on s'arrete */
    s->etat = vise == 0 ? ARRET : e->temperature > 80 ? RALENTI : MARCHE;
    if (s->etat == RALENTI) vise *= 0.5;
    double pas = 2.0;                                                      /* rampe : pas de coup */
    s->sortie += vise > s->sortie + pas ? pas : vise < s->sortie - pas ? -pas : vise - s->sortie;
}

static void essai(const char *nom, int panne) {
    Superviseur s = {ARRET, 0, "", 0, 0, 0, -1};
    double v = 0, T = 40, dt = 0.01; int reaction = -1; Etat vu = ARRET;
    srand(1);
    for (int k = 0; k < 600; k++) {
        double t = k * dt; int actif = t >= 3;
        int bloque = panne == 2 && actif;
        v += dt * ((bloque ? 0 : s.sortie) - v) / (bloque ? 0.03 : 0.15);
        double i = 1 + fabs(s.sortie - v) * 0.06 + v * 0.02 + 0.1 * rand() / RAND_MAX;
        if (panne == 1 && actif) i = 15;
        if (panne == 6 && k == 300) i = 15;                                /* parasite d'une seule mesure */
        T += dt * (panne == 3 && actif ? 18 : 0);
        static double gele; if (t < 3) gele = v;
        Entrees e = {(panne == 4 && actif ? gele : v + 0.05 * rand() / RAND_MAX), i, panne == 5 && actif ? NAN : T, panne == 7 && actif, panne == 8 && actif ? (unsigned)(k - 300) : 0, 100};
        superviser(&s, &e);
        if (actif && reaction < 0 && s.etat != MARCHE) { reaction = k - 300; vu = s.etat; }
    }
    if (reaction < 0) printf("%-26s : aucune reaction, etat final %s\n", nom, NOM[s.etat]);
    else printf("%-26s : %-8s apres %4d ms, final %-8s %s\n", nom, NOM[vu], reaction * 10, NOM[s.etat], s.cause);
}

int main(void) {
    const char *noms[] = {"aucune panne", "court-circuit", "moteur bloque", "surchauffe lente", "capteur de vitesse fige",
                          "sonde coupee (NaN)", "parasite isole", "bouton d'urgence", "commande perdue"};
    for (int p = 0; p < 9; p++) essai(noms[p], p);
    return 0;
}
