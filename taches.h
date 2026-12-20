#ifndef TACHES_H
#define TACHES_H

#include <stdbool.h>

#define TAILLE_TITRE 100

typedef struct {
    char titre[TAILLE_TITRE];
    bool terminee;
    int echeance; /* date au format AAAAMMJJ (ex. 20261220), 0 = pas de date */
} Tache;

typedef struct {
    Tache *elements;
    int nombre;
    int capacite;
} ListeTaches;

typedef enum {
    FILTRE_TOUTES,
    FILTRE_A_FAIRE,
    FILTRE_TERMINEES
} Filtre;

/* Gestion de la liste */
bool liste_initialiser(ListeTaches *liste);
void liste_liberer(ListeTaches *liste);
bool liste_ajouter(ListeTaches *liste, const char *titre, bool terminee, int echeance);
void liste_supprimer(ListeTaches *liste, int index);
void liste_supprimer_terminees(ListeTaches *liste);

/* Statistiques */
int  liste_compter_terminees(const ListeTaches *liste);
int  liste_compter_visibles(const ListeTaches *liste, Filtre filtre);
bool tache_est_visible(const Tache *tache, Filtre filtre);

/* Persistance (une tache par ligne : "0;titre", "1;titre" ou "0;AAAAMMJJ;titre") */
bool liste_sauvegarder(const ListeTaches *liste, const char *chemin);
void liste_charger(ListeTaches *liste, const char *chemin);

#endif
