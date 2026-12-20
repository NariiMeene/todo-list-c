# To-Do List en C

Application de gestion de tâches avec calendrier, écrite en C avec la bibliothèque [raylib](https://www.raylib.com). Les tâches sont sauvegardées automatiquement et retrouvées à chaque lancement.

## Fonctionnalités

- Ajouter, terminer et supprimer des tâches
- Filtres : toutes, à faire, terminées
- Barre de progression et défilement fluide
- Suppression des tâches terminées en un clic
- **Calendrier** : bouton dans l'en-tête pour basculer entre la liste et la vue mensuelle
  - le jour d'aujourd'hui est mis en évidence, avec un bouton « Aujourd'hui » pour y revenir
  - navigation de mois en mois, sélection d'un jour au clic
  - une tâche ajoutée depuis le calendrier prend la date du jour sélectionné
  - une pastille sous chaque jour indique s'il reste des tâches (orange) ou si tout est terminé (verte)
- Dates d'échéance affichées sur les tâches (« Aujourd'hui », « Demain », « 23 déc. »), en rouge si la tâche est en retard
- Sauvegarde automatique dans `taches.txt`

## Prérequis

- Un compilateur C (`gcc`)
- [raylib](https://www.raylib.com) (sous Windows, l'installateur officiel inclut aussi le compilateur)

## Compilation et exécution

Avec `make` (Linux, macOS, ou Windows avec w64devkit) :

```bash
make
./todo
```

Sous Windows, sans `make` :

```bash
gcc main.c taches.c ui.c calendrier.c -o todo.exe -lraylib -lopengl32 -lgdi32 -lwinmm
todo.exe
```

Si raylib n'est pas installée dans un dossier connu du compilateur, ajouter ses chemins :

```bash
gcc main.c taches.c ui.c calendrier.c -o todo.exe -I<dossier_raylib>/include -L<dossier_raylib>/lib -lraylib -lopengl32 -lgdi32 -lwinmm
```

> L'application ouvre une fenêtre : elle ne s'exécute pas dans un environnement sans écran (Codespace, serveur) sans bureau distant.

## Structure

```
todo-list-c/
├── main.c         Boucle principale, gestion des événements, dessin
├── taches.c       Liste de tâches et sauvegarde (sans dépendance graphique)
├── taches.h
├── calendrier.c   Dates et widget calendrier
├── calendrier.h
├── ui.c           Police, formes, icônes et palette de couleurs
├── ui.h
├── makefile
└── README.md
```

Le code est séparé en quatre parties : la logique des tâches (`taches`), le calendrier et les dates (`calendrier`), les composants graphiques (`ui`) et l'application (`main`). La logique des tâches ne dépend pas de raylib.

## Format de sauvegarde

Le fichier `taches.txt` contient une tâche par ligne :

```
0;Faire les courses                     tâche à faire, sans date
1;20261220;Envoyer la lettre à Caen     tâche terminée, avec date (AAAAMMJJ)
```

Le premier chiffre vaut `0` (à faire) ou `1` (terminée). Les anciens fichiers, sans dates, restent lisibles.

## Notions mises en pratique

- Structures (`struct`) et énumérations
- Allocation dynamique (`malloc`, `realloc`, `free`)
- Lecture et écriture de fichiers
- Manipulation de dates (`time.h`, `mktime`)
- Programmation modulaire (fichiers `.c` et `.h`)
- Interface graphique et gestion d'événements

## Auteur

Narimene BERKANI
