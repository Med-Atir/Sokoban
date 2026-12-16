# Sokoban — Jeu de Puzzle en C17 & SDL3

Jeu de réflexion **Sokoban** développé en langage **C (norme C17)** avec interface graphique **SDL3**, chargement des cartes et persistance des records via **fichiers texte (`.txt`)**.

### Fonctionnalités principales du projet
- **Gameplay complet :** Déplacements sur grille, poussée de caisses, détection de victoire, détection des blocages irréversibles (*deadlocks*) et réinitialisation rapide (*Reset*).
- **Historique de coups :** Système **Undo / Redo** basé sur une pile dynamique (`MvtPile`).
- **Solveur BFS :** Calcul d'indice en cours de partie (*Hint*) et génération de la **solution optimale** (débloquée une fois le niveau gagné).
- **Niveaux, Records & Replay (`.txt`) :** Chargement des cartes depuis `assets/levels/`, sauvegarde des meilleurs scores par niveau et lecteur pas-à-pas de **Replay** via `data/scores.txt`.
- **Audio & Interface SDL3 :** Rendu 2D centré avec mise à l'échelle automatique (thème unique), HUD en jeu (pas, poussées, chrono, quotas) et effets sonores.

---

## 1. Architecture et Arborescence du Dépôt

Le projet est découpé en **3 couches indépendantes** (`core/`, `storage/`, `ui/`). Le membre responsable de chaque fichier est indiqué devant son nom :

```text
Sokoban/
├── [Mohammed] CMakeLists.txt                # Configuration de compilation (C17 + SDL3)
├── [Mohammed] main.c                        # Point d'entrée et boucle principale
├── externals/                               # Bibliothèques externes (DO NOT TOUCH)
│   └── SDL/                                 # Moteur graphique et événements SDL3
├── core/                                    # Moteur pur C — Zéro dépendance SDL3
│   ├── [Kholoud]  grid.h / grid.c           # Matrice du plateau, clonage et libération mémoire
│   ├── [Kholoud]  rules.h / rules.c         # Règles de déplacement, victoire et deadlocks
│   ├── [Mohammed] stack.h / stack.c         # Pile dynamique (Undo / Redo / export des coups)
│   ├── [Mohammed] bfs.h / bfs.c             # File dynamique et solveur BFS (Hint & Solution optimale)
│   └── [Mohammed] game.h / game.c           # Orchestration globale de la partie (GameState)
├── storage/                                 # Persistance Fichiers (.txt) — Zéro dépendance SDL3
│   └── [Saousan]  storage.h / storage.c     # Chargement des niveaux (.txt) & scores/replays
├── ui/                                      # Interface graphique et audio (SDL3)
│   ├── [Douae]    assets.h / assets.c       # Chargement des textures et polices (thème unique)
│   ├── [Douae]    ui_board.h / ui_board.c   # Affichage du plateau et contrôles clavier
│   ├── [Houssein] ui_hud.h / ui_hud.c       # Affichage en jeu (pas, poussées, chrono, quotas)
│   ├── [Houssein] ui_menus.h / ui_menus.c   # Menus, sélection de niveau, Scores et lecteur Replay
│   └── [Houssein] ui_audio.h / ui_audio.c # Gestion des effets sonores
├── assets/                                  # Ressources statiques du jeu
│   ├── [Kholoud & Saousan] levels/          # Cartes de niveaux (level_01.txt, level_02.txt, ...)
│   ├── [Douae]             img/             # Sprites du jeu
│   ├── [Houssein]          fonts/           # Polices de caractères (.ttf)
│   └── [Houssein]          sfx/             # Sons (.wav / .ogg)
└── data/                                    # Données générées pendant le jeu
    └── [Saousan]           scores.txt       # Meilleurs scores et séquences de replay par niveau
```

### Règles d'architecture à respecter impérativement
1. **Découplage strict :** Aucun `#include <SDL3/...>` n'est autorisé dans `core/` ni dans `storage/`. Le moteur doit pouvoir compiler et se tester seul dans le terminal.
2. **Encapsulation des fichiers :** Seul `storage/storage.c` manipule directement `fopen` / `fscanf` / `fprintf` pour les cartes et les records. Les autres modules passent uniquement par les fonctions de `storage.h`.
3. **Séparation lecture/écriture :** Les fichiers dans `ui/` lisent l'état du jeu (`const GameState*`) pour dessiner à l'écran et transmettent les actions au moteur ; ils ne modifient jamais directement la grille ni `data/scores.txt`.
4. **Cloisonnement des fichiers :** Chaque membre travaille uniquement dans les fichiers attribués à son rôle. Le dossier `externals/SDL/` ne doit jamais être modifié.

---

## 2. Répartition des Rôles

### Mohammed : Noyau du jeu, Structures dynamiques & Solveur (`core/` & racine)
- **Fichiers :** `game.h/.c`, `stack.h/.c`, `bfs.h/.c`, `main.c`, `CMakeLists.txt`
- **Responsabilités :**
    - Structure centrale **`GameState`**, gestion des états de partie (**`GameStatus`** : en cours, pause, victoire, blocage), chronomètre, progression entre niveaux et boucle principale (`main.c`).
    - Pile dynamique **`MvtPile`** (`MvtCellule`), mécanisme complet **Undo / Redo** avec gestion des quotas et export de l'historique en chaîne de coups (`stack_to_string`).
    - File dynamique **`BfsFile`** (`BfsCellule`), table des états visités (`Visited`) et solveur **BFS** pour le calcul d'indice (*Hint*) et de la solution optimale (`bfs_solve`, `get_hint`).
    - Configuration de la compilation commune (`CMakeLists.txt` liant uniquement SDL3) et vérification mémoire (Valgrind / ASan).

### Kholoud : Moteur de grille & Règles du jeu (`core/`)
- **Fichiers :** `grid.h/.c`, `rules.h/.c`
- **Responsabilités :**
    - Allocation dynamique, clonage (`grid_clone`) et libération mémoire (`grid_free`) de la matrice **`Grid`** (`Cases**`), ainsi que gestion de **`Position`** et **`Directions`**.
    - Règles de déplacement et de collision (`rules_move`) : murs, poussée d'une seule caisse, transitions `PLAYER_ON_TARGET` / `BOX_ON_TARGET`, et exécution d'une séquence de mouvements (`rules_apply_sequence`).
    - Détection de victoire (`grid_won`) et des blocages irréversibles (`grid_lost` / *deadlocks*).

### Saousan : Chargement des niveaux & Scores/Replays `.txt` (`storage/`)
- **Fichiers :** `storage.h/.c`
- **Responsabilités :**
    - Comptage (`storage_count_levels`) et chargement (`storage_load_level`) des cartes séquentielles `assets/levels/level_01.txt`, `level_02.txt`, ... vers une `Grid*` (utilisant uniquement le C standard `<stdio.h>` pour rester compatible Linux et Windows).
    - Lecture (`storage_load_score`) et sauvegarde/mise à jour (`storage_save_score`) des meilleurs scores et de la chaîne `replay_moves` dans `data/scores.txt` (permet aussi de savoir si un niveau est déjà terminé pour débloquer la solution optimale).
    - Libération mémoire de `replay_moves` (`storage_free_score`).

### Douae : Interface graphique — Plateau & Contrôles clavier (`ui/`)
- **Fichiers :** `ui_board.h/.c`, `assets.h/.c`
- **Responsabilités :**
    - Initialisation de la fenêtre et du moteur de rendu **SDL3**, et chargement des ressources (sprites du thème unique et polices).
    - Mise à l'échelle et centrage automatique de la **`Grid`** à l'écran quelle que soit la taille du niveau (y compris lors du redimensionnement de la fenêtre).
    - Rendu instantané case par case du plateau, orientation du sprite joueur selon **`Directions`** et affichage visuel de l'indice (*Hint*).
    - Capture des contrôles clavier en jeu (déplacements, Undo, Redo, Reset, Hint, Pause) transmis au moteur.

### Houssein : Interface graphique — Menus, HUD, Replay & Audio (`ui/`)
- **Fichiers :** `ui_menus.h/.c`, `ui_hud.h/.c`, `ui_audio.h/.c`
- **Responsabilités :**
    - Affichage du **HUD en jeu** (pas, poussées, chronomètre, quotas d'Undos et Hints restants).
    - Écrans de navigation : menu principal, sélection de niveau, écran d'aide/commandes, menu Pause, écran de Victoire et tableau des meilleurs scores par niveau.
    - Lecteur pas-à-pas (lecture, pause, vitesse) pour visualiser le **Replay** d'un record et la **Solution optimale** après victoire.
    - Chargement et lecture des effets sonores (pas, poussée, victoire).

---

## 3. Répartition des Types (`struct` et `enum`)

**Règle d'or — Définition unique :** Chaque `struct` et chaque `enum` n'est défini **qu'une seule fois**, dans le fichier `.h` de son propriétaire. Les autres modules incluent ce `.h` sans jamais redéfinir le type.

| Responsable | Fichier | Type | Nature | Champs / Valeurs |
| :--- | :--- | :--- | :--- | :--- |
| **Kholoud** | `core/grid.h` | `Cases` | `enum` | `WALL`, `PLAYER`, `FLOOR`, `BOX`, `TARGET`, `PLAYER_ON_TARGET`, `BOX_ON_TARGET` |
| **Kholoud** | `core/grid.h` | `Directions` | `enum` | `UP`, `DOWN`, `LEFT`, `RIGHT`, `DIR_NONE` |
| **Kholoud** | `core/grid.h` | `Position` | `struct` | `row`, `col` |
| **Kholoud** | `core/grid.h` | `Grid` | `struct` | `rows`, `cols`, `nb_targets`, `box_on_targets`, `Cases** cells` |
| **Mohammed** | `core/stack.h` | `MvtCellule` | `struct` | `dir`, `pos`, `pushed_box`, `suivant` |
| **Mohammed** | `core/stack.h` | `MvtPile` | `struct` | `taille`, pointeur vers le sommet (`MvtCellule*`) |
| **Mohammed** | `core/bfs.h` | `BfsCellule` | `struct` | `grid`, `chemin`, `profond`, `suivant` |
| **Mohammed** | `core/bfs.h` | `BfsFile` | `typedef` | pointeur vers `fifo` (`taille`, `head`, `tail`) |
| **Mohammed** | `core/bfs.h` | `VisitedCel` / `Visited` | `struct` | table de hachage interne au solveur BFS (`tab`, `nb`, `max`) |
| **Mohammed** | `core/game.h` | `GameStatus` | `enum` | `PLAYING`, `PAUSE`, `WON`, `LOST` |
| **Mohammed** | `core/game.h` | `GameState` | `struct` | `level`, `time`, `undo_remaining`, `hint_remaining`, `steps`, `pushes`, `grid`, `player_pos`, `player_dir`, `hint_dir`, `status`, piles Undo/Redo |
| **Saousan** | `storage/storage.h` | `Score` | `struct` | `level_id` (`int`), `best_steps` (`int`), `best_pushes` (`int`), `best_time` (`double`), `replay_moves` (`char*`) |
| **Douae** | `ui/assets.h` | *Types UI internes* | `struct` | Textures et polices SDL3 (`Assets`) — réutilise `Grid`, `Directions`, `GameState` |
| **Houssein** | `ui/ui_audio.h` | *Types UI internes* | `struct` | Sons SDL3 (`AudioBank`) — réutilise `GameState`, `Score` |

### Ordre de création des fichiers `.h` (pour débloquer tout le monde)
1. **Kholoud** pousse `core/grid.h` (et les stubs `grid.c` / `rules.c`) en premier.
2. **Mohammed** (`stack.h`, `bfs.h`, `game.h`) et **Saousan** (`storage.h`) poussent leurs `.h` et stubs immédiatement après.
3. **Douae** et **Houssein** incluent `"core/game.h"` et `"storage/storage.h"` pour brancher l'interface SDL3.

---

## 4. Communication entre les Modules (`#include` & appels)

Le fichier `CMakeLists.txt` configure la racine `Sokoban/` comme dossier d'inclusion global. **Tous les `#include` vers un autre module partent de la racine**, jamais avec `../` :

```c
#include "core/grid.h"
#include "core/rules.h"
#include "core/game.h"
#include "storage/storage.h"
#include "ui/ui_board.h"
```

**Sens autorisé des dépendances :**
`ui/` → peut appeler `core/` et `storage/` | `storage/` → peut appeler `core/` | `core/` → **n'appelle jamais** `ui/`.

- **Mohammed (`game.c`, `bfs.c`, `main.c`) appelle :**
    - **Vers Kholoud (`core/grid.h`, `core/rules.h`) :** `grid_clone()`, `rules_move()`, `rules_apply_sequence()`, `grid_won()`, `grid_lost()`, `grid_free()`.
    - **Vers Saousan (`storage/storage.h`) :** `storage_count_levels()`, `storage_load_level()`, `storage_load_score()`, `storage_save_score()`, `storage_free_score()`.
    - **Vers Douae & Houssein (`ui/...`) :** `assets_init()`, `assets_free()`, `ui_board_*`, `ui_hud_*`, `ui_menus_*`, `ui_audio_*`.

- **Kholoud (`grid.c`, `rules.c`) appelle :**
    - **Aucun module externe** (C standard uniquement : `<stdlib.h>`, `<stdbool.h>`).

- **Saousan (`storage.c`) appelle :**
    - **Vers Kholoud (`core/grid.h`) :** `grid_create(rows, cols)` lors du chargement d'un `.txt`, et `grid_free()` en cas d'erreur.

- **Douae (`ui_board.c`, `assets.c`) appelle :**
    - **Vers Mohammed (`core/game.h`) :** lit `const GameState*` ; appelle `game_move()`, `game_undo()`, `game_redo()`, `game_reset()`, `game_request_hint()`.
    - **Vers Kholoud (`core/grid.h`) :** lit `grid->rows`, `grid->cols` et les cases pour centrer et dessiner le plateau.
    - **Vers Houssein (`ui/ui_audio.h`) :** appelle `ui_audio_play()` après un `game_move()` réussi.

- **Houssein (`ui_menus.c`, `ui_hud.c`, `ui_audio.c`) appelle :**
    - **Vers Mohammed (`core/game.h`) :** lit `const GameState*` dans `ui_hud.c` ; appelle `game_start_level()`, `game_get_optimal_solution()` et `game_step_replay()` dans `ui_menus.c`.
    - **Vers Saousan (`storage/storage.h`) :** appelle `storage_count_levels()`, `storage_load_score()` et `storage_free_score()`.
    - **Vers Douae (`ui/assets.h`, `ui/ui_board.h`) :** utilise les polices/textures de `assets.h` et `ui_board_render()` pour le lecteur de Replay / Solution optimale.

---

## 5. Format des Données (`.txt`)

### 1. Cartes de niveaux (`assets/levels/level_01.txt`, `level_02.txt`, ...)
Représentation ASCII standard : `#` (Mur), `@` (Joueur), `$` (Caisse), `.` (Cible), `*` (Caisse sur cible), `+` (Joueur sur cible), `' '` (Sol).

### 2. Convention des directions (`chemin` & `replay_moves`)
`'U'` (`UP`), `'D'` (`DOWN`), `'L'` (`LEFT`), `'R'` (`RIGHT`). La valeur `DIR_NONE` (représentée par `'N'` uniquement dans une conversion enum ↔ char) ne doit jamais être insérée dans une séquence de coups.

### 3. Fichier des records et replays (`data/scores.txt`)
Une ligne par niveau résolu, champs séparés par un espace :
```text
1 24 6 12.50 UURRDDLLUR
2 41 11 28.10 RRDLLUURDD
```
*(Champs : `level_id`, `best_steps`, `best_pushes`, `best_time`, `replay_moves`.)*

---

## 6. Workflow Git (branche `working`)

La branche `master` est réservée aux versions stables et validées. **Tout le développement se fait sur la branche `working`.**

### 1. Installation initiale (une seule fois)
```bash
git clone [https://github.com/Med-Atir/Sokoban.git](https://github.com/Med-Atir/Sokoban.git)
cd Sokoban
git checkout working
```
*(Vérifiez avec `git branch` que `* working` est sélectionné.)*

### 2. Avant chaque session de travail
```bash
git pull origin working
```

### 3. Envoyer votre travail
```bash
git add chemin/vers/votre_fichier.c chemin/vers/votre_fichier.h
git commit -m "feat(role): description courte de la fonctionnalité"
git push origin working
```
*(En cas de refus parce qu'un membre vient de pousser juste avant vous : `git pull --rebase origin working` puis `git push origin working`.)*
