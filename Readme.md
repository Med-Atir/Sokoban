# Sokoban — Jeu de Puzzle en C17, SDL3 & SQLite3

Jeu de réflexion **Sokoban** développé en langage **C (norme C17)** avec interface graphique **SDL3**, chargement des cartes par **fichiers texte (`.txt`)** et persistance des données joueurs via **SQLite3**.

### Fonctionnalités principales du projet
- **Gameplay complet :** Déplacements sur grille, poussée de caisses, détection de victoire, détection des blocages irréversibles (*deadlocks*) et réinitialisation rapide (*Reset*).
- **Historique de coups :** Système **Undo / Redo** illimité ou avec quotas, basé sur une pile dynamique.
- **Intelligence Artificielle (Solveur BFS) :** Calcul d'indice en cours de partie (*Hint*) et génération de la **solution optimale** (débloquée une fois le niveau gagné).
- **Profils, Sauvegardes & Classements (SQLite3) :** Identification par Nom/Prénom, sauvegarde/reprise de partie en cours, tableau des meilleurs scores par niveau et lecteur pas-à-pas de **Replay**.
- **Éditeur de niveaux & Personnalisation :** Création, validation et export de cartes personnalisées (`.txt`), effets sonores et changement de thèmes graphiques.

---

## 1. Architecture et Arborescence du Dépôt

Le projet est découpé en **3 couches indépendantes** (`core/`, `storage/`, `ui/`). Le membre responsable de chaque fichier est indiqué directement devant son nom :

```text
Sokoban/
├── [Mohammed] CMakeLists.txt                # Configuration de compilation (C17 + SDL3 + SQLite3)
├── [Mohammed] main.c                        # Point d'entrée et boucle principale
├── externals/                               # Bibliothèques externes (DO NOT TOUCH)
│   ├── SDL/                                 # Moteur graphique et événements SDL3
│   └── SqLite/                              # Moteur de base de données SQLite3 (sqlite3.c / sqlite3.h)
├── core/                                    # Moteur pur C — Zéro dépendance SDL3 / SQLite3
│   ├── [Kholoud]  grid.h / grid.c           # Matrice du plateau, clonage et libération mémoire
│   ├── [Kholoud]  rules.h / rules.c         # Règles de déplacement, victoire, deadlocks et validation
│   ├── [Mohammed] stack.h / stack.c         # Pile dynamique (Undo / Redo / export des coups)
│   ├── [Mohammed] bfs.h / bfs.c             # File dynamique et solveur BFS (Hint & Solution optimale)
│   └── [Mohammed] game.h / game.c           # Orchestration globale de la partie (GameState)
├── storage/                                 # Persistance SQLite3 & Fichiers — Zéro dépendance SDL3
│   └── [Saousan]  storage.h / storage.c     # Base SQLite3 (profils, saves, scores) & cartes .txt
├── ui/                                      # Interface graphique et audio (SDL3)
│   ├── [Douae]    assets.h / assets.c       # Chargement des textures, polices, sons et thèmes
│   ├── [Douae]    ui_board.h / ui_board.c   # Affichage du plateau, animations et contrôles clavier
│   ├── [Houssein] ui_hud.h / ui_hud.c       # Affichage en jeu (pas, poussées, chrono, quotas)
│   ├── [Houssein] ui_menus.h / ui_menus.c   # Menus, saisie joueur, Top Scores et lecteur Replay
│   ├── [Houssein] ui_editor.h / ui_editor.c # Interface de l'éditeur de niveaux
│   └── [Houssein] ui_audio.h / ui_audio.c   # Gestion des effets sonores
├── assets/                                  # Ressources statiques du jeu
│   ├── [Kholoud & Saousan] levels/          # Cartes de niveaux (.txt)
│   ├── [Douae]             img/             # Sprites et thèmes visuels
│   ├── [Houssein]          fonts/           # Polices de caractères (.ttf)
│   └── [Houssein]          sfx/             # Sons (.wav / .ogg)
└── data/                                    # Données générées pendant le jeu
    └── [Saousan]           sokoban.db       # Base de données SQLite3 (joueurs, sauvegardes, scores)
```

### Règles d'architecture à respecter impérativement
1. **Découplage strict :** Aucun `#include <SDL3/...>` n'est autorisé dans `core/` ni dans `storage/`. Le moteur doit pouvoir compiler et se tester seul dans le terminal.
2. **Encapsulation de SQLite3 :** Seul `storage/storage.c` inclut `"sqlite3.h"` et exécute des requêtes SQL. Les autres modules (`core/` et `ui/`) manipulent uniquement des structures C (`Profile`, `Saved`, `Score`) via les fonctions de `storage.h`.
3. **Séparation lecture/écriture :** Les fichiers dans `ui/` lisent l'état du jeu (`const GameState*`) pour dessiner à l'écran et transmettent les actions au moteur ; ils ne modifient jamais directement la grille ni la base de données.
4. **Cloisonnement des fichiers :** Chaque membre travaille uniquement dans les fichiers attribués à son rôle. Le dossier `externals/` ne doit jamais être modifié.

---

## 2. Répartition des Rôles

### Mohammed : Noyau du jeu, Structures dynamiques & Solveur (`core/` & racine)
- **Fichiers :** `game.h/.c`, `stack.h/.c`, `bfs.h/.c`, `main.c`, `CMakeLists.txt`
- **Parties de la conception :**
    - Structure centrale **`GameState`**, gestion des états de partie (**`GameStatus`** : en cours, pause, victoire, blocage), chronomètre, progression entre niveaux et boucle principale (`main.c`).
    - Pile dynamique **`MvtPile`** (`MvtCellule`) et mécanisme complet **Undo / Redo** avec gestion des quotas et conversion de l'historique en chaîne de coups (`to_string`).
    - File dynamique **`BfsFile`** (`BfsCellule`), gestion des états déjà visités et algorithme de parcours en largeur (**BFS**) pour le calcul d'indice (*Hint*) et du chemin optimal.
    - Centralisation des en-têtes (`.h`), configuration de la compilation commune (`CMakeLists.txt` liant SDL3 et SQLite3) et vérification mémoire (Valgrind / ASan).

### Kholoud : Moteur de grille & Règles du jeu (`core/`)
- **Fichiers :** `grid.h/.c`, `rules.h/.c`
- **Parties de la conception :**
    - Allocation dynamique, clonage (`grid_clone`) et libération mémoire de la matrice **`Grid`** (`Cases**`), ainsi que gestion de **`Position`** et **`Directions`**.
    - Règles de déplacement et de collision (murs, poussée d'une seule caisse, transitions d'états superposés `PLAYER_ON_TARGET` et `BOX_ON_TARGET`, exécution d'une séquence de mouvements).
    - Détection de victoire (`grid_won`), détection des situations de blocage irréversible (`grid_lost` / *deadlocks*), réinitialisation d'un niveau (*Reset*) et validation structurelle des grilles issues de l'éditeur.

### Saousan : Base de données SQLite3, Niveaux & Classements (`storage/`)
- **Fichiers :** `storage.h/.c`
- **Parties de la conception :**
    - Initialisation, création automatique des tables et fermeture propre de la base **SQLite3** (`data/sokoban.db`) à l'aide de requêtes préparées (`sqlite3_prepare_v2`).
    - Gestion de la table **`Profile`** (identification par nom et prénom) et de la table **`Saved`** (sauvegarde/reprise d'une partie en cours avec sérialisation `grid_state`).
    - Gestion de la table **`Score`** : enregistrement, mise à jour si le record est battu, classement trié par niveau (`ORDER BY best_steps ASC, best_time ASC`), suivi des niveaux terminés (pour débloquer la solution optimale) et stockage de `replay_moves`.
    - Scan du dossier `assets/levels/` (niveaux de base et personnalisés), chargement des cartes (`.txt`) et export des niveaux créés depuis l'éditeur vers de nouveaux fichiers `.txt`.

### Douae : Interface graphique — Plateau, Animations & Contrôles en jeu (`ui/`)
- **Fichiers :** `ui_board.h/.c`, `assets.h/.c`
- **Parties de la conception :**
    - Initialisation de la fenêtre et du moteur de rendu **SDL3**, et gestion des ressources graphiques (textures des murs, sols, cibles, caisses, joueur et thèmes visuels).
    - Mise à l'échelle et centrage automatique de la **`Grid`** à l'écran quelle que soit la taille du niveau (y compris lors du redimensionnement de la fenêtre).
    - Rendu du plateau, orientation du sprite joueur selon **`Directions`**, affichage visuel de l'indice (*Hint*) et animations fluides de déplacement entre deux cases.
    - Capture des contrôles clavier en jeu (déplacements, raccourcis Undo, Redo, Reset, Hint, Pause) traduits vers le moteur.

### Houssein : Interface graphique — Menus, HUD, Audio & Éditeur (`ui/`)
- **Fichiers :** `ui_menus.h/.c`, `ui_hud.h/.c`, `ui_editor.h/.c`, `ui_audio.h/.c`
- **Parties de la conception :**
    - Rendu de texte (**SDL3_ttf** / SDL3) et affichage du **HUD en jeu** (compteurs de pas et poussées, chronomètre, quotas d'Undos et Hints restants).
    - Écrans de navigation et gestion des événements souris/saisie : formulaire Nom/Prénom au démarrage, sélection de niveau, sélecteur de thème, écran d'aide/commandes, menu Pause, écran de Victoire et tableau des Top Scores.
    - Lecteur pas-à-pas (lecture, pause, vitesse) pour visualiser le **Replay** d'un record et la **Solution optimale** après victoire.
    - Intégration des effets sonores (pas, poussée, victoire) et interface graphique complète de l'**Éditeur de niveaux** (palette d'éléments, choix des dimensions, test et sauvegarde).

---

## 2.5 Répartition des Types (`struct` et `enum` du Diagramme de Classes)

**Règle d'or — Définition unique :** Chaque `struct` et chaque `enum` du projet n'est défini **qu'une seule fois**, dans le fichier `.h` de son propriétaire indiqué ci-dessous. Les autres membres utilisent ces types uniquement en incluant le `.h` correspondant, **sans jamais les redéfinir**.

| Responsable | Fichier de définition | Type | Nature | Champs / Valeurs principaux |
| :--- | :--- | :--- | :--- | :--- |
| **Kholoud** | `core/grid.h` | `Cases` | `enum` | `WALL`, `PLAYER`, `FLOOR`, `BOX`, `TARGET`, `PLAYER_ON_TARGET`, `BOX_ON_TARGET` |
| **Kholoud** | `core/grid.h` | `Directions` | `enum` | `UP`, `DOWN`, `LEFT`, `RIGHT` *(+ `DIR_NONE` conseillé pour l'absence d'indice)* |
| **Kholoud** | `core/grid.h` | `Position` | `struct` | `row`, `col` |
| **Kholoud** | `core/grid.h` | `Grid` | `struct` | `rows`, `cols`, `nb_targets`, `box_on_targets`, matrice `Cases**` |
| **Mohammed** | `core/stack.h` | `MvtCellule` | `struct` | `dir` (`Directions`), `pos` (`Position`), `pushed_box` (`bool`), `suivant` |
| **Mohammed** | `core/stack.h` | `MvtPile` | `struct` | `taille`, pointeur vers le sommet (`MvtCellule*`) |
| **Mohammed** | `core/bfs.h` | `BfsCellule` | `struct` | `grid` (`Grid*`), `pos`/`dir`, `chemin` (`char*`), `profond`, `suivant` |
| **Mohammed** | `core/bfs.h` | `BfsFile` | `struct` | `taille`, `head` (`BfsCellule*`), `tail` (`BfsCellule*`) |
| **Mohammed** | `core/game.h` | `GameStatus` | `enum` | `PLAYING`, `PAUSE`, `WON`, `LOST` |
| **Mohammed** | `core/game.h` | `GameState` | `struct` | `level`, `time`, `undo_remaining`, `hint_remaining`, `steps`, `pushes`, `profile_id`, `grid`, `player_pos`, `player_dir`, `status`, piles Undo/Redo |
| **Saousan** | `storage/storage.h` | `Profile` | `struct` | `id`, `nom`, `prenom` *(ou `username`)*, `created_at` |
| **Saousan** | `storage/storage.h` | `Saved` | `struct` | `profile_id`, `level_id`, `grid_state`, `steps`, `pushes`, `time`, `hint_remaining`, `undo_remaining` |
| **Saousan** | `storage/storage.h` | `Score` | `struct` | `id`, `profile_id`, `level_id`, `best_steps`, `best_pushes`, `best_time`, `replay_moves` |
| **Douae** | `ui/assets.h` | *Types UI internes* | `struct` | Structures purement graphiques SDL3 (`Assets`, `Theme`, textures) — réutilise `Grid`, `Directions`, `GameState` |
| **Houssein** | `ui/ui_*.h` | *Types UI internes* | `struct` | Structures d'écrans/audio/éditeur (`EditorState`, `AudioBank`) — réutilise `GameState`, `Profile`, `Saved`, `Score` |

### Ordre de création des fichiers `.h` (pour débloquer tout le monde)
1. **Kholoud** pose `core/grid.h` en premier (`Cases`, `Directions`, `Position`, `Grid`), car tous les autres modules en dépendent.
2. **Mohammed** (`stack.h`, `bfs.h`, `game.h`) et **Saousan** (`storage.h`) posent leurs structures immédiatement après en incluant `"core/grid.h"`.
3. **Douae** et **Houssein** incluent `"core/game.h"` et `"storage/storage.h"` pour brancher l'interface SDL3.

## 3. Communication entre les Modules (Appels de fonctions & `#include`)

### Comment inclure les fichiers des autres membres
Le fichier `CMakeLists.txt` configure la racine `Sokoban/` comme dossier d'inclusion global. **Tous les `#include` vers un autre module doivent partir de la racine du projet**, jamais avec `../` :

```c
#include "core/grid.h"
#include "core/rules.h"
#include "core/game.h"
#include "storage/storage.h"
#include "ui/ui_board.h"
```

**Sens autorisé des dépendances :**
`ui/` $\rightarrow$ peut appeler `core/` et `storage/` | `storage/` $\rightarrow$ peut appeler `core/` (et `sqlite3.h`) | `core/` $\rightarrow$ **n'appelle jamais** `ui/` ni `sqlite3.h`.

---

### Qui appelle quoi (Interactions entre les 5 rôles)

- **Mohammed (`game.c`, `bfs.c`, `main.c`) appelle :**
    - **Vers Kholoud (`#include "core/grid.h"`, `"core/rules.h"`) :**
        - Dans `bfs.c` : appelle `grid_clone()` pour dupliquer un état sans modifier la partie en cours, `rules_move()` pour tester les 4 directions, `grid_won()` pour détecter la solution, `grid_lost()` pour éliminer les impasses, et `grid_free()` pour libérer les états explorés.
        - Dans `game.c` : appelle `rules_move()`, `rules_apply_sequence()` (Redo / Replay), `grid_won()`, `grid_lost()` et `grid_free()`.
    - **Vers Saousan (`#include "storage/storage.h"`) :**
        - Dans `main.c` : appelle `storage_init_db("data/sokoban.db")` au lancement et `storage_close_db()` à la fermeture.
        - Dans `game.c` : appelle `storage_load_level()` au démarrage/reset d'un niveau, `storage_save_game()` / `storage_load_game()` pour la sauvegarde en cours dans SQLite3, et `storage_update_score()` lors d'une victoire (en lui transmettant `replay_moves` généré par `stack_to_string()`).
    - **Vers Douae & Houssein (`#include "ui/..."`) :**
        - Dans `main.c` : appelle `assets_init()` / `assets_free()`, puis délègue l'affichage et les événements à `ui_board_*`, `ui_hud_*`, `ui_menus_*` et `ui_editor_*` selon l'écran actif.

- **Kholoud (`grid.c`, `rules.c`) appelle :**
    - **Aucun fichier d'un autre rôle.** C'est le socle indépendant du projet (uniquement C standard `<stdlib.h>`, `<stdbool.h>`). Tous les autres rôles utilisent ses types (`Grid`, `Cases`, `Position`, `Directions`) et ses fonctions.

- **Saousan (`storage.c`) appelle :**
    - **Vers SQLite3 (`#include "sqlite3.h"`) :**
        - Ouvre la connexion, exécute les requêtes `CREATE TABLE IF NOT EXISTS`, `SELECT`, `INSERT` et `UPDATE` via des requêtes préparées (`sqlite3_prepare_v2`, `sqlite3_bind_*`, `sqlite3_step`, `sqlite3_finalize`).
    - **Vers Kholoud (`#include "core/grid.h"`) :**
        - Appelle `grid_create(rows, cols)` lors du chargement d'un fichier niveau `.txt` ou d'une sauvegarde SQLite3, remplit les cases `Cases`, lit les dimensions et cases d'un `const Grid*` pour sérialiser `grid_state` ou exporter un niveau, et appelle `grid_free()` en cas d'erreur.

- **Douae (`ui_board.c`, `assets.c`) appelle :**
    - **Vers Mohammed (`#include "core/game.h"`) :**
        - Lit `const GameState*` (`grid`, `player_dir`, `hint_dir`, `status`) pour dessiner le plateau et l'indice.
        - Traduit les touches clavier en appels directs vers le moteur : `game_move()`, `game_undo()`, `game_redo()`, `game_reset()` et `game_request_hint()`.
    - **Vers Kholoud (`#include "core/grid.h"`) :**
        - Lit `grid->rows`, `grid->cols` et les cases pour calculer l'échelle d'affichage, centrer la carte et animer les déplacements entre deux `Position`.
    - **Vers Houssein (`#include "ui/ui_audio.h"`) :**
        - Appelle `ui_audio_play()` (bruit de pas ou de poussée) juste après un `game_move()` réussi.

- **Houssein (`ui_menus.c`, `ui_hud.c`, `ui_editor.c`, `ui_audio.c`) appelle :**
    - **Vers Mohammed (`#include "core/game.h"`) :**
        - Dans `ui_hud.c` : lit `const GameState*` (`steps`, `pushes`, `elapsed_time`, `undo_remaining`, `hint_remaining`).
        - Dans `ui_menus.c` : appelle `game_start_level()`, `game_resume_saved()`, `game_get_optimal_solution()` (après victoire) et `game_step_replay()` pour animer les replays.
    - **Vers Kholoud (`#include "core/grid.h"`, `"core/rules.h"`) :**
        - Dans `ui_editor.c` : appelle `grid_create()` pour initialiser une grille vierge, `rules_validate_grid()` avant d'autoriser la sauvegarde, et `grid_free()` à la fermeture de l'éditeur.
    - **Vers Saousan (`#include "storage/storage.h"`) :**
        - Dans `ui_menus.c` : appelle `storage_load_or_create_profile()`, `storage_list_levels()`, `storage_is_level_completed()` et `storage_get_top_scores()`.
        - Dans `ui_editor.c` : appelle `storage_save_custom_level()` pour enregistrer une carte créée dans `assets/levels/`.
    - **Vers Douae (`#include "ui/assets.h"`, `"ui/ui_board.h"`) :**
        - Utilise les polices/textures chargées par `assets.h` et appelle `ui_board_render()` pour afficher l'aperçu dans l'éditeur et le lecteur de replay.

### Méthode pour travailler en parallèle sans se bloquer
Chaque membre écrit et pousse en premier **ses prototypes dans ses fichiers `.h`** accompagnés de fonctions vides (*stubs*) dans ses `.c`. Ainsi, dès le début, chacun peut inclure les `.h` des autres et compiler tout le projet sans attendre que l'implémentation interne des autres rôles soit terminée.

---

## 4. Format des Données (Fichiers Niveaux & Base SQLite3)

### 1. Cartes de niveaux (`assets/levels/level_01.txt`)
Représentation standard ASCII : `#` (Mur), `@` (Joueur), `$` (Caisse), `.` (Cible), `*` (Caisse sur cible), `+` (Joueur sur cible), `' '` (Sol).

### 2. Base de données SQLite3 (`data/sokoban.db`)
Créée automatiquement au démarrage par `storage_init_db()` avec 3 tables :

```sql
CREATE TABLE IF NOT EXISTS Profile (
    id         INTEGER PRIMARY KEY AUTOINCREMENT,
    nom        TEXT NOT NULL,
    prenom     TEXT NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    UNIQUE(nom, prenom)
);

CREATE TABLE IF NOT EXISTS Saved (
    profile_id     INTEGER PRIMARY KEY,
    level_id       INTEGER NOT NULL,
    grid_state     TEXT NOT NULL,
    steps          INTEGER NOT NULL,
    pushes         INTEGER NOT NULL,
    elapsed_time   INTEGER NOT NULL,
    undo_remaining INTEGER NOT NULL,
    hint_remaining INTEGER NOT NULL,
    FOREIGN KEY (profile_id) REFERENCES Profile(id)
);

CREATE TABLE IF NOT EXISTS Score (
    profile_id   INTEGER NOT NULL,
    level_id     INTEGER NOT NULL,
    best_steps   INTEGER NOT NULL,
    best_pushes  INTEGER NOT NULL,
    best_time    INTEGER NOT NULL,
    replay_moves TEXT NOT NULL,
    PRIMARY KEY (profile_id, level_id),
    FOREIGN KEY (profile_id) REFERENCES Profile(id)
);
```

---

## 5. Workflow Git (Travail sur la branche `working`)

La branche `master` est réservée aux versions stables et validées. **Tout le développement de l'équipe se fait uniquement sur la branche `working`.**

### 1. Installation initiale (ONLY ONE TIME, ALL OF YOU SKIP THIS IF YOU'VE ALREADY DONE IT ONE AND ONLY ONE TIME)
```bash
git clone [https://github.com/Med-Atir/Sokoban.git](https://github.com/Med-Atir/Sokoban.git)
cd Sokoban
git checkout working
```
*(Vérifiez avec `git branch` que `* working` est bien sélectionné.)*

### 2. Avant chaque session de travail (EVERYTIME YOU WANT TO CODE, EVEN IF YOU CLOSED YOUR WORK FOR A SHORT TIME MAKE SURE YOU REDO IT AFTER YOUR CAME BACK)
Récupérez toujours les dernières modifications de l'équipe avant de coder :
```bash
git pull origin working
```

### 3. Envoyer votre travail (EVERYTIME BEFORE CLOSING WORK MAKE SURE YOU PUSH IT SO OTHERS CAN ACCES IT)
Ajoutez **uniquement** les fichiers de votre rôle, faites un commit clair et poussez sur `working` :
```bash
git add chemin/vers/votre_fichier.c chemin/vers/votre_fichier.h
git commit -m "feat(role): description courte de la fonctionnalité"
git push origin working
```
*(Si `git push` est refusé parce qu'un membre vient de pousser juste avant vous, exécutez `git pull --rebase origin working` puis `git push origin working`.)*

---

## 6. Compilation du Projet (IF YOU WANT TO TEST THINGS, MAKE SURE YOU TEST THING TIME TO TIME)

Depuis la racine du dossier `Sokoban/` :

```bash
cmake -B build
cmake --build build
./build/Sokoban
```

*(Pensez à compiler régulièrement pour vérifier qu'il n'y a aucun warning ni erreur d'édition de liens entre les modules.)*