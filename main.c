#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "raylib.h"
#include "taches.h"
#include "ui.h"

/* ---------- Constantes ---------- */

#define FICHIER_TACHES "taches.txt"
#define MAX_SAISIE 80

#define LARGEUR_FENETRE 480
#define HAUTEUR_FENETRE 720
#define MARGE 30
#define LARGEUR_CONTENU (LARGEUR_FENETRE - 2 * MARGE)

#define HAUTEUR_CARTE 58
#define ESPACE_CARTES 10
#define PAS_CARTE (HAUTEUR_CARTE + ESPACE_CARTES)
#define LARGEUR_CROIX 48

#define VITESSE_DEFILEMENT 40.0f
#define LISSAGE_DEFILEMENT 0.25f
#define LISSAGE_PROGRESSION 0.15f
#define DELAI_PREMIER_EFFACEMENT 0.45f
#define DELAI_EFFACEMENT_REPETE 0.04f

/* Mise en page (coordonnees fixes de la fenetre) */
static const Rectangle ZONE_PROGRESSION = {MARGE, 112, LARGEUR_CONTENU, 68};
static const Rectangle ZONE_CHAMP       = {MARGE, 196, LARGEUR_CONTENU - 62, 50};
static const Rectangle ZONE_BOUTON      = {LARGEUR_FENETRE - MARGE - 50, 196, 50, 50};
static const Rectangle ZONE_LISTE       = {MARGE, 318, LARGEUR_CONTENU, 332};
static const Rectangle ZONE_EFFACER     = {LARGEUR_FENETRE - MARGE - 170, 668, 170, 34};

static const char *NOMS_FILTRES[] = {"Toutes", "À faire", "Terminées"};

/* ---------- Etat de l'application ---------- */

typedef struct {
    ListeTaches liste;
    char saisie[MAX_SAISIE + 1];
    int longueur_saisie;
    Filtre filtre;
    float defilement;
    float defilement_cible;
    float progression;
    float delai_effacement;
    bool curseur_main;
    bool erreur_sauvegarde;
} Application;

/* ---------- Geometrie ---------- */

static Rectangle zone_onglet(int index) {
    float largeur = (LARGEUR_CONTENU - 16) / 3.0f;
    return (Rectangle){MARGE + (float) index * (largeur + 8), 264, largeur, 36};
}

static Rectangle zone_tache(int rang, float defilement) {
    return (Rectangle){ZONE_LISTE.x, ZONE_LISTE.y + (float) rang * PAS_CARTE - defilement,
                       ZONE_LISTE.width, HAUTEUR_CARTE};
}

static Rectangle zone_croix(Rectangle carte) {
    return (Rectangle){carte.x + carte.width - LARGEUR_CROIX, carte.y, LARGEUR_CROIX, carte.height};
}

/* ---------- Saisie de texte ---------- */

static bool caractere_accepte(int caractere) {
    return caractere >= 32 && caractere <= 255 && !(caractere >= 127 && caractere < 160);
}

static bool saisie_vide(const char *saisie) {
    return saisie[strspn(saisie, " ")] == '\0';
}

static void ajouter_caractere(Application *app, int caractere) {
    int taille = 0;
    const char *utf8 = CodepointToUTF8(caractere, &taille);
    if (app->longueur_saisie + taille > MAX_SAISIE) {
        return;
    }
    memcpy(app->saisie + app->longueur_saisie, utf8, (size_t) taille);
    app->longueur_saisie += taille;
    app->saisie[app->longueur_saisie] = '\0';
}

static void effacer_caractere(Application *app) {
    if (app->longueur_saisie == 0) {
        return;
    }
    app->longueur_saisie--;
    while (app->longueur_saisie > 0 && ((unsigned char) app->saisie[app->longueur_saisie] & 0xC0) == 0x80) {
        app->longueur_saisie--; /* reculer jusqu'au debut du caractere UTF-8 */
    }
    app->saisie[app->longueur_saisie] = '\0';
}

/* Retour arriere maintenu : repetition automatique apres un court delai. */
static void gerer_retour_arriere(Application *app) {
    if (!IsKeyDown(KEY_BACKSPACE)) {
        return;
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        effacer_caractere(app);
        app->delai_effacement = DELAI_PREMIER_EFFACEMENT;
        return;
    }
    app->delai_effacement -= GetFrameTime();
    if (app->delai_effacement <= 0.0f) {
        effacer_caractere(app);
        app->delai_effacement = DELAI_EFFACEMENT_REPETE;
    }
}

/* ---------- Mise a jour (un module par zone de l'ecran) ---------- */

/* Retourne vrai si une tache a ete ajoutee. */
static bool gerer_ajout(Application *app) {
    int caractere;
    while ((caractere = GetCharPressed()) > 0) {
        if (caractere_accepte(caractere)) {
            ajouter_caractere(app, caractere);
        }
    }
    gerer_retour_arriere(app);

    bool valider = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    if (ui_survol(ZONE_BOUTON)) {
        app->curseur_main = true;
        valider = valider || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    }
    if (!valider || saisie_vide(app->saisie)) {
        return false;
    }
    if (!liste_ajouter(&app->liste, app->saisie, false)) {
        return false;
    }
    app->saisie[0] = '\0';
    app->longueur_saisie = 0;
    if (app->filtre == FILTRE_TERMINEES) {
        app->filtre = FILTRE_TOUTES; /* une nouvelle tache n'est jamais terminee : on la rend visible */
    }
    return true;
}

static void gerer_filtres(Application *app) {
    for (int i = 0; i < 3; i++) {
        if (!ui_survol(zone_onglet(i))) {
            continue;
        }
        app->curseur_main = true;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            app->filtre = (Filtre) i;
            app->defilement_cible = 0.0f;
        }
    }
}

static void gerer_defilement(Application *app) {
    float contenu = (float) liste_compter_visibles(&app->liste, app->filtre) * PAS_CARTE;
    float maximum = fmaxf(0.0f, contenu - ZONE_LISTE.height);

    if (ui_survol(ZONE_LISTE)) {
        app->defilement_cible -= GetMouseWheelMove() * VITESSE_DEFILEMENT;
    }
    app->defilement_cible = fminf(fmaxf(app->defilement_cible, 0.0f), maximum);
    app->defilement += (app->defilement_cible - app->defilement) * LISSAGE_DEFILEMENT;
}

/* Retourne vrai si une tache a ete terminee, rouverte ou supprimee. */
static bool gerer_clics_taches(Application *app) {
    if (!ui_survol(ZONE_LISTE)) {
        return false;
    }
    int rang = 0;
    for (int i = 0; i < app->liste.nombre; i++) {
        if (!tache_est_visible(&app->liste.elements[i], app->filtre)) {
            continue;
        }
        Rectangle carte = zone_tache(rang++, app->defilement);
        if (!ui_survol(carte)) {
            continue;
        }
        app->curseur_main = true;
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            return false;
        }
        if (ui_survol(zone_croix(carte))) {
            liste_supprimer(&app->liste, i);
        } else {
            app->liste.elements[i].terminee = !app->liste.elements[i].terminee;
        }
        return true;
    }
    return false;
}

static bool gerer_effacement_terminees(Application *app) {
    if (liste_compter_terminees(&app->liste) == 0 || !ui_survol(ZONE_EFFACER)) {
        return false;
    }
    app->curseur_main = true;
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return false;
    }
    liste_supprimer_terminees(&app->liste);
    return true;
}

static void mettre_a_jour(Application *app) {
    app->curseur_main = false;

    bool modifie = gerer_ajout(app);
    gerer_filtres(app);
    gerer_defilement(app);
    modifie = gerer_clics_taches(app) || modifie;
    modifie = gerer_effacement_terminees(app) || modifie;

    if (modifie) {
        app->erreur_sauvegarde = !liste_sauvegarder(&app->liste, FICHIER_TACHES);
    }

    float cible = 0.0f;
    if (app->liste.nombre > 0) {
        cible = (float) liste_compter_terminees(&app->liste) / (float) app->liste.nombre;
    }
    app->progression += (cible - app->progression) * LISSAGE_PROGRESSION;

    SetMouseCursor(app->curseur_main ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
}

/* ---------- Dessin ---------- */

static void dessiner_entete(void) {
    ui_texte("Ma To-Do List", MARGE, 34, 38, COULEUR_TEXTE);
    ui_texte("Une chose à la fois.", MARGE, 80, 18, COULEUR_DISCRET);
    ui_icone_tasse(LARGEUR_FENETRE - MARGE - 58, 44);
}

static void dessiner_progression(const Application *app) {
    int total = app->liste.nombre;
    int terminees = liste_compter_terminees(&app->liste);

    char message[64];
    if (total == 0) {
        snprintf(message, sizeof(message), "Une page blanche, tout à écrire");
    } else if (terminees == total) {
        snprintf(message, sizeof(message), "Tout est fait, bravo !");
    } else {
        snprintf(message, sizeof(message), "%d sur %d terminées", terminees, total);
    }

    ui_carte(ZONE_PROGRESSION, 18, COULEUR_CARTE);
    ui_texte(message, ZONE_PROGRESSION.x + 20, ZONE_PROGRESSION.y + 12, 18, COULEUR_TEXTE);

    Rectangle piste = {ZONE_PROGRESSION.x + 20, ZONE_PROGRESSION.y + 44, ZONE_PROGRESSION.width - 40, 10};
    ui_rectangle_arrondi(piste, 5, COULEUR_PISTE);
    if (app->progression > 0.02f) {
        Rectangle rempli = {piste.x, piste.y, piste.width * app->progression, piste.height};
        ui_rectangle_arrondi(rempli, 5, COULEUR_SAUGE);
    }
}

static void dessiner_saisie(const Application *app) {
    ui_carte(ZONE_CHAMP, 16, COULEUR_CARTE);

    float x = ZONE_CHAMP.x + 18;
    float y = ZONE_CHAMP.y + 14;
    float fin = x;
    if (app->longueur_saisie == 0) {
        ui_texte("Ajouter une tâche...", x, y, 20, COULEUR_DISCRET);
    } else {
        fin = ui_texte_fin(app->saisie, x, y, 20, ZONE_CHAMP.width - 40, COULEUR_TEXTE);
    }

    bool curseur_visible = ((int) (GetTime() * 2.0)) % 2 == 0;
    if (curseur_visible) {
        DrawRectangle((int) fin + 2, (int) ZONE_CHAMP.y + 13, 2, 24, COULEUR_ACCENT);
    }

    Rectangle ombre = {ZONE_BOUTON.x, ZONE_BOUTON.y + 3, ZONE_BOUTON.width, ZONE_BOUTON.height};
    ui_rectangle_arrondi(ombre, 16, COULEUR_OMBRE);
    ui_rectangle_arrondi(ZONE_BOUTON, 16, ui_survol(ZONE_BOUTON) ? COULEUR_ACCENT_H : COULEUR_ACCENT);
    ui_icone_plus((Vector2){ZONE_BOUTON.x + 25, ZONE_BOUTON.y + 25});
}

static void dessiner_filtres(const Application *app) {
    for (int i = 0; i < 3; i++) {
        Rectangle zone = zone_onglet(i);
        bool actif = (int) app->filtre == i;
        Color fond = actif ? COULEUR_ACCENT : (ui_survol(zone) ? COULEUR_PISTE : COULEUR_FOND);
        ui_rectangle_arrondi(zone, 18, fond);

        float largeur = ui_largeur_texte(NOMS_FILTRES[i], 16);
        ui_texte(NOMS_FILTRES[i], zone.x + (zone.width - largeur) / 2, zone.y + 9, 16,
                 actif ? WHITE : COULEUR_DISCRET);
    }
}

static void dessiner_tache(const Tache *tache, Rectangle carte, bool survolee) {
    ui_carte(carte, 16, survolee ? COULEUR_SURVOL : COULEUR_CARTE);

    Vector2 pastille = {carte.x + 32, carte.y + carte.height / 2};
    if (tache->terminee) {
        DrawCircleV(pastille, 13, COULEUR_SAUGE);
        ui_icone_coche(pastille);
    } else {
        DrawCircleV(pastille, 13, COULEUR_ACCENT);
        DrawCircleV(pastille, 11, survolee ? COULEUR_SURVOL : COULEUR_CARTE);
    }

    float x = carte.x + 58;
    float y = carte.y + 17;
    float largeur_max = carte.width - 58 - 56;
    ui_texte_ajuste(tache->titre, x, y, 20, largeur_max, tache->terminee ? COULEUR_DISCRET : COULEUR_TEXTE);

    if (tache->terminee) {
        float largeur = fminf(ui_largeur_texte(tache->titre, 20), largeur_max);
        DrawLineEx((Vector2){x, y + 11}, (Vector2){x + largeur, y + 11}, 1.8f, COULEUR_DISCRET);
    }
    if (survolee) {
        Rectangle croix = zone_croix(carte);
        Vector2 centre = {croix.x + croix.width / 2, croix.y + croix.height / 2};
        ui_icone_croix(centre, ui_survol(croix) ? COULEUR_ROSE : COULEUR_DISCRET);
    }
}

static void dessiner_liste_vide(Filtre filtre) {
    const char *titre = filtre == FILTRE_TERMINEES ? "Rien de terminé pour l'instant" : "Rien à faire pour l'instant";
    const char *sous_titre = filtre == FILTRE_TERMINEES ? "Courage, ça arrive !" : "Profite, ou ajoute une tâche";
    ui_texte(titre, (LARGEUR_FENETRE - ui_largeur_texte(titre, 20)) / 2, ZONE_LISTE.y + 100, 20, COULEUR_TEXTE);
    ui_texte(sous_titre, (LARGEUR_FENETRE - ui_largeur_texte(sous_titre, 16)) / 2, ZONE_LISTE.y + 130, 16,
             COULEUR_DISCRET);
}

static void dessiner_liste(const Application *app) {
    BeginScissorMode((int) ZONE_LISTE.x - 6, (int) ZONE_LISTE.y - 2, (int) ZONE_LISTE.width + 12,
                     (int) ZONE_LISTE.height + 4);
    int rang = 0;
    for (int i = 0; i < app->liste.nombre; i++) {
        const Tache *tache = &app->liste.elements[i];
        if (!tache_est_visible(tache, app->filtre)) {
            continue;
        }
        Rectangle carte = zone_tache(rang++, app->defilement);
        bool hors_ecran = carte.y + carte.height < ZONE_LISTE.y - 10 || carte.y > ZONE_LISTE.y + ZONE_LISTE.height;
        if (!hors_ecran) {
            dessiner_tache(tache, carte, ui_survol(ZONE_LISTE) && ui_survol(carte));
        }
    }
    if (rang == 0) {
        dessiner_liste_vide(app->filtre);
    }
    EndScissorMode();
}

static void dessiner_pied(const Application *app) {
    int terminees = liste_compter_terminees(&app->liste);
    int restantes = app->liste.nombre - terminees;

    char message[48];
    snprintf(message, sizeof(message), restantes > 1 ? "%d tâches restantes" : "%d tâche restante", restantes);
    ui_texte(message, MARGE, 676, 16, COULEUR_DISCRET);

    if (app->erreur_sauvegarde) {
        ui_texte("Sauvegarde impossible", MARGE, 700, 14, COULEUR_ROSE);
    }
    if (terminees > 0) {
        ui_rectangle_arrondi(ZONE_EFFACER, 17, ui_survol(ZONE_EFFACER) ? COULEUR_PISTE : COULEUR_FOND);
        const char *libelle = "Effacer les terminées";
        float largeur = ui_largeur_texte(libelle, 15);
        ui_texte(libelle, ZONE_EFFACER.x + (ZONE_EFFACER.width - largeur) / 2, ZONE_EFFACER.y + 9, 15,
                 COULEUR_ROSE);
    }
}

static void dessiner(const Application *app) {
    ClearBackground(COULEUR_FOND);
    dessiner_entete();
    dessiner_progression(app);
    dessiner_saisie(app);
    dessiner_filtres(app);
    dessiner_liste(app);
    dessiner_pied(app);
}

/* ---------- Programme ---------- */

int main(void) {
    Application app = {.filtre = FILTRE_TOUTES};
    if (!liste_initialiser(&app.liste)) {
        fprintf(stderr, "Erreur : mémoire insuffisante.\n");
        return EXIT_FAILURE;
    }
    liste_charger(&app.liste, FICHIER_TACHES);

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(LARGEUR_FENETRE, HAUTEUR_FENETRE, "Ma To-Do List");
    SetTargetFPS(60);
    ui_initialiser();

    while (!WindowShouldClose()) {
        mettre_a_jour(&app);
        BeginDrawing();
        dessiner(&app);
        EndDrawing();
    }

    ui_fermer();
    CloseWindow();
    liste_liberer(&app.liste);
    return EXIT_SUCCESS;
}
