#include "taches.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAPACITE_INITIALE 8
#define TAILLE_LIGNE (TAILLE_TITRE + 16)

bool liste_initialiser(ListeTaches *liste) {
    liste->elements = malloc(CAPACITE_INITIALE * sizeof(Tache));
    liste->nombre = 0;
    liste->capacite = liste->elements != NULL ? CAPACITE_INITIALE : 0;
    return liste->elements != NULL;
}

void liste_liberer(ListeTaches *liste) {
    free(liste->elements);
    liste->elements = NULL;
    liste->nombre = 0;
    liste->capacite = 0;
}

bool liste_ajouter(ListeTaches *liste, const char *titre, bool terminee, int echeance) {
    if (liste->nombre == liste->capacite) {
        Tache *agrandi = realloc(liste->elements, (size_t) liste->capacite * 2 * sizeof(Tache));
        if (agrandi == NULL) {
            return false;
        }
        liste->elements = agrandi;
        liste->capacite *= 2;
    }
    Tache *tache = &liste->elements[liste->nombre];
    snprintf(tache->titre, TAILLE_TITRE, "%s", titre);
    tache->terminee = terminee;
    tache->echeance = echeance;
    liste->nombre++;
    return true;
}

void liste_supprimer(ListeTaches *liste, int index) {
    if (index < 0 || index >= liste->nombre) {
        return;
    }
    memmove(&liste->elements[index], &liste->elements[index + 1],
            (size_t) (liste->nombre - index - 1) * sizeof(Tache));
    liste->nombre--;
}

void liste_supprimer_terminees(ListeTaches *liste) {
    int ecriture = 0;
    for (int i = 0; i < liste->nombre; i++) {
        if (!liste->elements[i].terminee) {
            liste->elements[ecriture++] = liste->elements[i];
        }
    }
    liste->nombre = ecriture;
}

int liste_compter_terminees(const ListeTaches *liste) {
    int total = 0;
    for (int i = 0; i < liste->nombre; i++) {
        if (liste->elements[i].terminee) {
            total++;
        }
    }
    return total;
}

bool tache_est_visible(const Tache *tache, Filtre filtre) {
    switch (filtre) {
    case FILTRE_A_FAIRE:    return !tache->terminee;
    case FILTRE_TERMINEES:  return tache->terminee;
    default:                return true;
    }
}

int liste_compter_visibles(const ListeTaches *liste, Filtre filtre) {
    int total = 0;
    for (int i = 0; i < liste->nombre; i++) {
        if (tache_est_visible(&liste->elements[i], filtre)) {
            total++;
        }
    }
    return total;
}

/* Reconnait une date "AAAAMMJJ;" au debut du texte. Retourne la date, ou 0 si absente. */
static int lire_echeance(const char *texte) {
    for (int i = 0; i < 8; i++) {
        if (texte[i] < '0' || texte[i] > '9') {
            return 0;
        }
    }
    if (texte[8] != ';') {
        return 0;
    }
    int date = atoi(texte);
    int mois = (date / 100) % 100;
    int jour = date % 100;
    if (date < 19000101 || mois < 1 || mois > 12 || jour < 1 || jour > 31) {
        return 0;
    }
    return date;
}

bool liste_sauvegarder(const ListeTaches *liste, const char *chemin) {
    FILE *fichier = fopen(chemin, "w");
    if (fichier == NULL) {
        return false;
    }
    for (int i = 0; i < liste->nombre; i++) {
        const Tache *tache = &liste->elements[i];
        if (tache->echeance != 0) {
            fprintf(fichier, "%d;%08d;%s\n", tache->terminee ? 1 : 0, tache->echeance, tache->titre);
        } else {
            fprintf(fichier, "%d;%s\n", tache->terminee ? 1 : 0, tache->titre);
        }
    }
    return fclose(fichier) == 0;
}

void liste_charger(ListeTaches *liste, const char *chemin) {
    FILE *fichier = fopen(chemin, "r");
    if (fichier == NULL) {
        return; /* Premier lancement : le fichier n'existe pas encore. */
    }
    char ligne[TAILLE_LIGNE];
    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        if (strchr(ligne, '\n') == NULL && !feof(fichier)) {
            /* Ligne trop longue : on ignore la suite pour ne pas la lire comme une nouvelle tache. */
            int c;
            while ((c = fgetc(fichier)) != '\n' && c != EOF) { }
        }
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if ((ligne[0] == '0' || ligne[0] == '1') && ligne[1] == ';' && ligne[2] != '\0') {
            const char *titre = ligne + 2;
            int echeance = lire_echeance(titre);
            if (echeance != 0) {
                titre += 9; /* "AAAAMMJJ;" */
            }
            if (titre[0] != '\0') {
                liste_ajouter(liste, titre, ligne[0] == '1', echeance);
            }
        }
    }
    fclose(fichier);
}
