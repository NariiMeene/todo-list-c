#include "calendrier.h"

#include <ctype.h>
#include <stdio.h>
#include <time.h>

#include "ui.h"

#define MARGE_INTERNE 12
#define HAUTEUR_JOUR 36
#define LARGEUR_FLECHE 34
#define LARGEUR_PILULE 100
#define RAYON_JOUR 16.0f

static const char *MOIS_LONGS[12] = {"janvier", "février", "mars",      "avril",   "mai",      "juin",
                                     "juillet", "août",    "septembre", "octobre", "novembre", "décembre"};
static const char *MOIS_COURTS[12] = {"janv.", "févr.", "mars", "avr.", "mai",  "juin",
                                      "juil.", "août",  "sept.", "oct.", "nov.", "déc."};
static const char *JOURS_LONGS[7] = {"Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi"};
static const char *INITIALES[7] = {"L", "M", "M", "J", "V", "S", "D"};

/* ---------- Dates ---------- */

int date_encoder(int annee, int mois, int jour) {
    return annee * 10000 + mois * 100 + jour;
}

static struct tm tm_de_date(int date) {
    struct tm t = {0};
    t.tm_year = date / 10000 - 1900;
    t.tm_mon = (date / 100) % 100 - 1;
    t.tm_mday = date % 100;
    t.tm_hour = 12; /* midi : evite les soucis d'heure d'ete */
    t.tm_isdst = -1;
    return t;
}

int date_aujourdhui(void) {
    time_t maintenant = time(NULL);
    struct tm *t = localtime(&maintenant);
    return date_encoder(t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
}

int date_ajouter_jours(int date, int jours) {
    struct tm t = tm_de_date(date);
    t.tm_mday += jours;
    mktime(&t); /* normalise (passage au mois / a l'annee suivants) */
    return date_encoder(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
}

int jours_dans_mois(int annee, int mois) {
    static const int jours[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mois == 2 && ((annee % 4 == 0 && annee % 100 != 0) || annee % 400 == 0)) {
        return 29;
    }
    return jours[mois - 1];
}

/* 0 = dimanche ... 6 = samedi */
static int jour_semaine(int date) {
    struct tm t = tm_de_date(date);
    mktime(&t);
    return t.tm_wday;
}

/* Colonne du 1er du mois : 0 = lundi ... 6 = dimanche */
static int decalage_premier_jour(int annee, int mois) {
    return (jour_semaine(date_encoder(annee, mois, 1)) + 6) % 7;
}

void date_formater(int date, int aujourdhui, char *tampon, size_t taille) {
    if (date == aujourdhui) {
        snprintf(tampon, taille, "Aujourd'hui");
    } else if (date == date_ajouter_jours(aujourdhui, 1)) {
        snprintf(tampon, taille, "Demain");
    } else if (date == date_ajouter_jours(aujourdhui, -1)) {
        snprintf(tampon, taille, "Hier");
    } else if (date / 10000 != aujourdhui / 10000) {
        snprintf(tampon, taille, "%d %s %d", date % 100, MOIS_COURTS[(date / 100) % 100 - 1], date / 10000);
    } else {
        snprintf(tampon, taille, "%d %s", date % 100, MOIS_COURTS[(date / 100) % 100 - 1]);
    }
}

void date_formater_long(int date, char *tampon, size_t taille) {
    snprintf(tampon, taille, "%s %d %s", JOURS_LONGS[jour_semaine(date)], date % 100,
             MOIS_LONGS[(date / 100) % 100 - 1]);
}

/* ---------- Geometrie ---------- */

static Rectangle zone_suivant(Rectangle zone) {
    return (Rectangle){zone.x + zone.width - 14 - LARGEUR_FLECHE, zone.y + 14, LARGEUR_FLECHE, 34};
}

static Rectangle zone_precedent(Rectangle zone) {
    Rectangle suivant = zone_suivant(zone);
    suivant.x -= LARGEUR_FLECHE + 6;
    return suivant;
}

static Rectangle zone_pilule(Rectangle zone) {
    Rectangle precedent = zone_precedent(zone);
    return (Rectangle){precedent.x - 10 - LARGEUR_PILULE, zone.y + 16, LARGEUR_PILULE, 30};
}

static Rectangle zone_jour(Rectangle zone, const Calendrier *cal, int jour) {
    float largeur = (zone.width - 2 * MARGE_INTERNE) / 7.0f;
    int index = decalage_premier_jour(cal->annee, cal->mois) + jour - 1;
    return (Rectangle){zone.x + MARGE_INTERNE + (float) (index % 7) * largeur,
                       zone.y + 92 + (float) (index / 7) * HAUTEUR_JOUR, largeur, HAUTEUR_JOUR};
}

/* ---------- Mise a jour ---------- */

void calendrier_initialiser(Calendrier *cal) {
    cal->aujourdhui = date_aujourdhui();
    cal->annee = cal->aujourdhui / 10000;
    cal->mois = (cal->aujourdhui / 100) % 100;
    cal->selection = cal->aujourdhui;
}

static void mois_precedent(Calendrier *cal) {
    if (--cal->mois < 1) {
        cal->mois = 12;
        cal->annee--;
    }
}

static void mois_suivant(Calendrier *cal) {
    if (++cal->mois > 12) {
        cal->mois = 1;
        cal->annee++;
    }
}

void calendrier_gerer(Calendrier *cal, Rectangle zone, bool *curseur_main) {
    bool clic = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    if (ui_survol(zone_precedent(zone))) {
        *curseur_main = true;
        if (clic) {
            mois_precedent(cal);
        }
    }
    if (ui_survol(zone_suivant(zone))) {
        *curseur_main = true;
        if (clic) {
            mois_suivant(cal);
        }
    }
    if (ui_survol(zone_pilule(zone))) {
        *curseur_main = true;
        if (clic) {
            cal->annee = cal->aujourdhui / 10000;
            cal->mois = (cal->aujourdhui / 100) % 100;
            cal->selection = cal->aujourdhui;
        }
    }

    int nombre = jours_dans_mois(cal->annee, cal->mois);
    for (int jour = 1; jour <= nombre; jour++) {
        if (!ui_survol(zone_jour(zone, cal, jour))) {
            continue;
        }
        *curseur_main = true;
        if (clic) {
            cal->selection = date_encoder(cal->annee, cal->mois, jour);
        }
    }
}

/* ---------- Dessin ---------- */

static void dessiner_chevron(Rectangle zone, bool vers_la_droite) {
    float sens = vers_la_droite ? -1.0f : 1.0f;
    Vector2 centre = {zone.x + zone.width / 2, zone.y + zone.height / 2};
    Vector2 haut = {centre.x + 3 * sens, centre.y - 7};
    Vector2 pointe = {centre.x - 4 * sens, centre.y};
    Vector2 bas = {centre.x + 3 * sens, centre.y + 7};
    DrawLineEx(haut, pointe, 2.4f, COULEUR_TEXTE);
    DrawLineEx(pointe, bas, 2.4f, COULEUR_TEXTE);
}

static void dessiner_jour(const Calendrier *cal, Rectangle cellule, int jour, int etat) {
    int date = date_encoder(cal->annee, cal->mois, jour);
    bool est_aujourdhui = date == cal->aujourdhui;
    bool est_selection = date == cal->selection;
    Vector2 centre = {cellule.x + cellule.width / 2, cellule.y + cellule.height / 2};

    if (est_aujourdhui) {
        DrawCircleV(centre, RAYON_JOUR, COULEUR_ACCENT);
    } else if (est_selection || ui_survol(cellule)) {
        DrawCircleV(centre, RAYON_JOUR, COULEUR_PISTE);
    }
    if (est_selection) {
        DrawRing(centre, RAYON_JOUR - 1.5f, RAYON_JOUR + 1.0f, 0, 360, 40,
                 est_aujourdhui ? COULEUR_ACCENT_H : COULEUR_ACCENT);
    }

    char texte[8];
    snprintf(texte, sizeof(texte), "%d", jour);
    ui_texte(texte, centre.x - ui_largeur_texte(texte, 18) / 2, centre.y - 12, 18,
             est_aujourdhui ? WHITE : COULEUR_TEXTE);

    if (etat != JOUR_VIDE) {
        Color pastille = est_aujourdhui ? WHITE : (etat == JOUR_TERMINE ? COULEUR_SAUGE : COULEUR_ACCENT);
        DrawCircleV((Vector2){centre.x, centre.y + 10}, 2.5f, pastille);
    }
}

void calendrier_dessiner(const Calendrier *cal, Rectangle zone, const int etats[32]) {
    ui_carte(zone, 18, COULEUR_CARTE);

    /* Titre : "Décembre 2026" */
    char titre[40];
    snprintf(titre, sizeof(titre), "%s %d", MOIS_LONGS[cal->mois - 1], cal->annee);
    titre[0] = (char) toupper((unsigned char) titre[0]); /* 1re lettre toujours ASCII */
    ui_texte(titre, zone.x + 20, zone.y + 18, 22, COULEUR_TEXTE);

    /* Bouton "Aujourd'hui" */
    Rectangle pilule = zone_pilule(zone);
    ui_rectangle_arrondi(pilule, 15, ui_survol(pilule) ? COULEUR_PISTE : COULEUR_FOND);
    ui_texte("Aujourd'hui", pilule.x + (pilule.width - ui_largeur_texte("Aujourd'hui", 15)) / 2, pilule.y + 6, 15,
             COULEUR_ACCENT_H);

    /* Fleches de navigation */
    Rectangle precedent = zone_precedent(zone);
    Rectangle suivant = zone_suivant(zone);
    if (ui_survol(precedent)) {
        ui_rectangle_arrondi(precedent, 17, COULEUR_PISTE);
    }
    if (ui_survol(suivant)) {
        ui_rectangle_arrondi(suivant, 17, COULEUR_PISTE);
    }
    dessiner_chevron(precedent, false);
    dessiner_chevron(suivant, true);

    /* Initiales des jours */
    float largeur = (zone.width - 2 * MARGE_INTERNE) / 7.0f;
    for (int i = 0; i < 7; i++) {
        float x = zone.x + MARGE_INTERNE + (float) i * largeur + (largeur - ui_largeur_texte(INITIALES[i], 14)) / 2;
        ui_texte(INITIALES[i], x, zone.y + 62, 14, COULEUR_DISCRET);
    }

    /* Jours du mois */
    int nombre = jours_dans_mois(cal->annee, cal->mois);
    for (int jour = 1; jour <= nombre; jour++) {
        dessiner_jour(cal, zone_jour(zone, cal, jour), jour, etats[jour]);
    }
}
