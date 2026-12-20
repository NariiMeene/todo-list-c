# To-Do List en C

Application de gestion de tâches avec interface graphique, écrite en C avec la bibliothèque [raylib](https://www.raylib.com). Les tâches sont sauvegardées automatiquement et retrouvées à chaque lancement.

## Fonctionnalités

- Ajouter, terminer et supprimer des tâches
- Filtres : toutes, à faire, terminées
- Barre de progression et défilement fluide
- Suppression des tâches terminées en un clic
- Sauvegarde automatique dans `taches.txt`

## Prérequis

- Un compilateur C (`gcc`)
- [raylib](https://www.raylib.com) (sous Windows, l'installateur officiel inclut aussi le compilateur)

## Compilation et exécution

```bash
make
./todo
```

Sous Windows, sans `make` :

```bash
gcc src/main.c src/taches.c src/ui.c -o todo.exe -lraylib -lopengl32 -lgdi32 -lwinmm
todo.exe
```

## Structure

```
todo-c/
├── src/
│   ├── main.c      Boucle principale, gestion des événements, dessin
│   ├── taches.c    Liste de tâches et sauvegarde (sans dépendance graphique)
│   ├── taches.h
│   ├── ui.c        Police, formes, icônes et palette de couleurs
│   └── ui.h
├── Makefile
└── README.md
```

Le code est séparé en trois parties : la logique des tâches (`taches`), les composants graphiques (`ui`) et l'application (`main`). La logique ne dépend pas de raylib.

## Notions mises en pratique

- Structures (`struct`) et énumérations
- Allocation dynamique (`malloc`, `realloc`, `free`)
- Lecture et écriture de fichiers
- Programmation modulaire (fichiers `.c` et `.h`)
- Interface graphique et gestion d'événements

## Auteur

Narimene BERKANI
