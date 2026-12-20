#ifndef UI_H
#define UI_H

#include "raylib.h"

/* Palette */
#define COULEUR_FOND     ((Color){255, 244, 230, 255})
#define COULEUR_CARTE    ((Color){255, 252, 247, 255})
#define COULEUR_SURVOL   ((Color){255, 246, 235, 255})
#define COULEUR_OMBRE    ((Color){120, 80, 50, 28})
#define COULEUR_TEXTE    ((Color){92, 64, 51, 255})
#define COULEUR_DISCRET  ((Color){170, 145, 125, 255})
#define COULEUR_ACCENT   ((Color){224, 138, 96, 255})
#define COULEUR_ACCENT_H ((Color){206, 118, 76, 255})
#define COULEUR_SAUGE    ((Color){143, 177, 135, 255})
#define COULEUR_PISTE    ((Color){240, 224, 205, 255})
#define COULEUR_ROSE     ((Color){200, 100, 100, 255})

/* Police : a appeler apres InitWindow, et ui_fermer avant CloseWindow */
void ui_initialiser(void);
void ui_fermer(void);

/* Texte */
void  ui_texte(const char *texte, float x, float y, float taille, Color couleur);
float ui_largeur_texte(const char *texte, float taille);
void  ui_texte_ajuste(const char *texte, float x, float y, float taille, float largeur_max, Color couleur);
float ui_texte_fin(const char *texte, float x, float y, float taille, float largeur_max, Color couleur);

/* Formes */
void ui_rectangle_arrondi(Rectangle zone, float rayon, Color couleur);
void ui_carte(Rectangle zone, float rayon, Color couleur);
bool ui_survol(Rectangle zone);

/* Icones */
void ui_icone_coche(Vector2 centre);
void ui_icone_plus(Vector2 centre);
void ui_icone_croix(Vector2 centre, Color couleur);
void ui_icone_tasse(float x, float y);
void ui_icone_calendrier(Vector2 centre, Color couleur, Color fond);

#endif
