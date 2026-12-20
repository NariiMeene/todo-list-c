#include "ui.h"

#include <string.h>

#define TAILLE_POLICE_CHARGEE 48
#define NB_CARACTERES 224 /* ASCII + Latin-1 (accents) */
#define MAX_TEXTE 128
#define DIVISEUR_ESPACEMENT 22.0f

static Font police;

static Font charger_police(void) {
    const char *chemins[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
    };
    int caracteres[NB_CARACTERES];
    for (int i = 0; i < NB_CARACTERES; i++) {
        caracteres[i] = 32 + i;
    }
    for (size_t i = 0; i < sizeof(chemins) / sizeof(chemins[0]); i++) {
        if (!FileExists(chemins[i])) {
            continue;
        }
        Font trouvee = LoadFontEx(chemins[i], TAILLE_POLICE_CHARGEE, caracteres, NB_CARACTERES);
        if (trouvee.texture.id != 0) {
            SetTextureFilter(trouvee.texture, TEXTURE_FILTER_BILINEAR);
            return trouvee;
        }
    }
    return GetFontDefault();
}

void ui_initialiser(void) {
    police = charger_police();
}

void ui_fermer(void) {
    UnloadFont(police);
}

/* ---------- Texte ---------- */

void ui_texte(const char *texte, float x, float y, float taille, Color couleur) {
    DrawTextEx(police, texte, (Vector2){x, y}, taille, taille / DIVISEUR_ESPACEMENT, couleur);
}

float ui_largeur_texte(const char *texte, float taille) {
    return MeasureTextEx(police, texte, taille, taille / DIVISEUR_ESPACEMENT).x;
}

/* Raccourcit le texte avec "..." s'il depasse la largeur disponible. */
void ui_texte_ajuste(const char *texte, float x, float y, float taille, float largeur_max, Color couleur) {
    if (ui_largeur_texte(texte, taille) <= largeur_max) {
        ui_texte(texte, x, y, taille, couleur);
        return;
    }
    char tampon[MAX_TEXTE];
    size_t n = strlen(texte);
    if (n > MAX_TEXTE - 4) {
        n = MAX_TEXTE - 4;
    }
    while (n > 0) {
        n--;
        while (n > 0 && ((unsigned char) texte[n] & 0xC0) == 0x80) {
            n--; /* ne jamais couper au milieu d'un caractere UTF-8 */
        }
        memcpy(tampon, texte, n);
        strcpy(tampon + n, "...");
        if (ui_largeur_texte(tampon, taille) <= largeur_max) {
            break;
        }
    }
    ui_texte(tampon, x, y, taille, couleur);
}

/* Affiche la fin du texte s'il est trop long (celle que l'on est en train de taper).
   Retourne l'abscisse de la fin du texte affiche, pour placer le curseur. */
float ui_texte_fin(const char *texte, float x, float y, float taille, float largeur_max, Color couleur) {
    size_t debut = 0;
    size_t longueur = strlen(texte);
    while (debut < longueur && ui_largeur_texte(texte + debut, taille) > largeur_max) {
        debut++;
        while (debut < longueur && ((unsigned char) texte[debut] & 0xC0) == 0x80) {
            debut++;
        }
    }
    ui_texte(texte + debut, x, y, taille, couleur);
    return x + ui_largeur_texte(texte + debut, taille);
}

/* ---------- Formes ---------- */

void ui_rectangle_arrondi(Rectangle zone, float rayon, Color couleur) {
    float petit_cote = zone.width < zone.height ? zone.width : zone.height;
    DrawRectangleRounded(zone, rayon * 2.0f / petit_cote, 12, couleur);
}

void ui_carte(Rectangle zone, float rayon, Color couleur) {
    Rectangle ombre = {zone.x, zone.y + 3, zone.width, zone.height};
    ui_rectangle_arrondi(ombre, rayon, COULEUR_OMBRE);
    ui_rectangle_arrondi(zone, rayon, couleur);
}

bool ui_survol(Rectangle zone) {
    return CheckCollisionPointRec(GetMousePosition(), zone);
}

/* ---------- Icones ---------- */

void ui_icone_coche(Vector2 centre) {
    Vector2 gauche = {centre.x - 5.0f, centre.y};
    Vector2 bas = {centre.x - 1.5f, centre.y + 4.0f};
    Vector2 droite = {centre.x + 6.0f, centre.y - 4.0f};
    DrawLineEx(gauche, bas, 2.5f, WHITE);
    DrawLineEx(bas, droite, 2.5f, WHITE);
}

void ui_icone_plus(Vector2 centre) {
    DrawLineEx((Vector2){centre.x - 8, centre.y}, (Vector2){centre.x + 8, centre.y}, 3.0f, WHITE);
    DrawLineEx((Vector2){centre.x, centre.y - 8}, (Vector2){centre.x, centre.y + 8}, 3.0f, WHITE);
}

void ui_icone_croix(Vector2 centre, Color couleur) {
    DrawLineEx((Vector2){centre.x - 5, centre.y - 5}, (Vector2){centre.x + 5, centre.y + 5}, 2.2f, couleur);
    DrawLineEx((Vector2){centre.x - 5, centre.y + 5}, (Vector2){centre.x + 5, centre.y - 5}, 2.2f, couleur);
}

void ui_icone_tasse(float x, float y) {
    ui_rectangle_arrondi((Rectangle){x, y + 10, 40, 34}, 10, COULEUR_ACCENT);
    DrawRing((Vector2){x + 42, y + 26}, 6, 10, -90, 90, 24, COULEUR_ACCENT);
    for (int i = 0; i < 2; i++) {
        float vx = x + 12 + (float) i * 14;
        DrawLineEx((Vector2){vx, y + 2}, (Vector2){vx + 4, y - 6}, 2.5f, COULEUR_DISCRET);
        DrawLineEx((Vector2){vx + 4, y - 6}, (Vector2){vx, y - 14}, 2.5f, COULEUR_DISCRET);
    }
}

void ui_icone_calendrier(Vector2 centre, Color couleur, Color fond) {
    ui_rectangle_arrondi((Rectangle){centre.x - 12, centre.y - 11, 24, 22}, 5, couleur);
    DrawLineEx((Vector2){centre.x - 6, centre.y - 15}, (Vector2){centre.x - 6, centre.y - 8}, 2.5f, couleur);
    DrawLineEx((Vector2){centre.x + 6, centre.y - 15}, (Vector2){centre.x + 6, centre.y - 8}, 2.5f, couleur);
    ui_rectangle_arrondi((Rectangle){centre.x - 9, centre.y - 4, 18, 12}, 2, fond);
    DrawCircleV((Vector2){centre.x, centre.y + 2}, 3, couleur);
}
