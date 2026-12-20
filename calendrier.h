#ifndef CALENDRIER_H
#define CALENDRIER_H

#include <stddef.h>

#include "raylib.h"

/* Les dates sont codees en entier AAAAMMJJ (ex. 20261220). 0 = aucune date. */

typedef struct {
    int annee;      /* annee affichee */
    int mois;       /* mois affiche, de 1 a 12 */
    int aujourdhui; /* date du jour */
    int selection;  /* jour selectionne */
} Calendrier;

/* Pastille sous chaque jour du mois affiche */
#define JOUR_VIDE 0
#define JOUR_A_FAIRE 1
#define JOUR_TERMINE 2

/* Dates */
int  date_aujourdhui(void);
int  date_encoder(int annee, int mois, int jour);
int  date_ajouter_jours(int date, int jours);
int  jours_dans_mois(int annee, int mois);
void date_formater(int date, int aujourdhui, char *tampon, size_t taille);      /* "Aujourd'hui", "20 déc." */
void date_formater_long(int date, char *tampon, size_t taille);                 /* "Dimanche 20 décembre" */

/* Widget calendrier */
void calendrier_initialiser(Calendrier *cal);
void calendrier_gerer(Calendrier *cal, Rectangle zone, bool *curseur_main);
void calendrier_dessiner(const Calendrier *cal, Rectangle zone, const int etats[32]); /* etats[1..31] */

#endif
