# Sokoban — Jeu de Puzzle en C17 & SDL3

Jeu de réflexion **Sokoban** développé en langage **C (norme C17)** avec interface graphique **SDL3 + SDL3_ttf**, chargement des cartes et persistance des records via **fichiers texte (`.txt`)**.

### Fonctionnalités principales du projet
- **Gameplay complet :** Déplacements sur grille, poussée de caisses, détection de victoire, détection des blocages irréversibles (*deadlocks*) et réinitialisation rapide (*Reset*).
- **Historique de coups :** Système **Undo / Redo** basé sur une pile dynamique (`Pile` / `filo`).
- **Solveur BFS :** Calcul d'indice en cours de partie (*Hint*) et génération de la **solution optimale** (débloquée une fois le niveau gagné).
- **Niveaux, Records & Replay (`.txt`) :** Chargement des cartes depuis `assets/levels/`, sauvegarde des meilleurs scores par niveau et lecteur pas-à-pas de **Replay** via `data/scores.txt`.
- **Audio & Interface SDL3 :** Rendu 2D centré avec mise à l'échelle automatique (thème unique), HUD en jeu (pas, poussées, chrono, quotas) avec polices TrueType (`SDL3_ttf`) et effets sonores.

---

## 1. Architecture et Arborescence du Dépôt

Le projet est découpé en **3 couches indépendantes** (`core/`, `storage/`, `ui/`). Le membre responsable de chaque fichier est indiqué devant son nom :

```text
Sokoban/
├── [Mohammed] CMakeLists.txt                # Configuration de compilation (C17 + SDL3 + SDL3_ttf)
├── [Mohammed] main.c                        # Point d'entrée et boucle principale
├── externals/                               # Bibliothèques externes (DO NOT TOUCH)
│   ├── SDL/                                 # Moteur graphique et événements SDL3
│   └── SDL_ttf/                             # Rendu de polices TrueType (.ttf) pour SDL3
├── core/                                    # Moteur pur C — Zéro dépendance SDL3
│   ├── [Kholoud]  grid.h / grid.c           # Matrice du plateau, clonage et libération mémoire
│   ├── [Kholoud]  rules.h / rules.c         # Règles de déplacement, victoire et deadlocks
│   ├── [Mohammed] stack.h / stack.c         # Pile dynamique (Undo / Redo / export des coups)
│   ├── [Mohammed] bfs.h / bfs.c             # File dynamique et solveur BFS (Hint & Solution optimale)
│   └── [Mohammed] game.h / game.c           # Orchestration globale de la partie (Game_State)
├── storage/                                 # Persistance Fichiers (.txt) — Zéro dépendance SDL3
│   └── [Saousan]  storage.h / storage.c     # Chargement des niveaux (.txt) & scores/replays
├── ui/                                      # Interface graphique et audio (SDL3 / SDL3_ttf)
│   ├── [Douae]    assets.h / assets.c       # Chargement des textures (.bmp) et polices (.ttf)
│   ├── [Douae]    ui_board.h / ui_board.c   # Affichage du plateau et contrôles clavier
│   ├── [Houssein] ui_hud.h / ui_hud.c       # Affichage en jeu (pas, poussées, chrono, quotas)
│   ├── [Houssein] ui_menus.h / ui_menus.c   # Menus, sélection de niveau, Scores et lecteur Replay
│   └── [Houssein] ui_audio.h / ui_audio.c # Gestion des effets sonores (.wav)
├── assets/                                  # Ressources statiques du jeu
│   ├── [Kholoud & Saousan] levels/          # Cartes de niveaux (level_01.txt, level_02.txt, ...) — level_01/02 redessinés et level_06 à level_10 ajoutés par Claude (Claude Code)
│   ├── [Douae]             img/             # Sprites du jeu (.bmp)
│   ├── [Houssein]          fonts/           # Polices de caractères (.ttf)
│   └── [Houssein]          sfx/             # Sons (.wav)
└── data/                                    # Données générées pendant le jeu
    └── [Saousan]           scores.txt       # Meilleurs scores et séquences de replay par niveau
```

### Règles d'architecture à respecter impérativement
1. **Découplage strict :** Aucun `#include <SDL3/...>` ni `#include <SDL3_ttf/...>` n'est autorisé dans `core/` ni dans `storage/`. Le moteur doit pouvoir compiler et se tester seul dans le terminal.
2. **Encapsulation des fichiers :** Seul `storage/storage.c` manipule directement `fopen` / `fscanf` / `fprintf` pour les cartes et les records. Les autres modules passent uniquement par les fonctions de `storage.h`.
3. **Séparation lecture/écriture :** Les fichiers dans `ui/` lisent l'état du jeu (`const Game_State*`) pour dessiner à l'écran et transmettent les actions au moteur ; ils ne modifient jamais directement la grille ni `data/scores.txt`.
4. **Cloisonnement des fichiers :** Chaque membre travaille uniquement dans les fichiers attribués à son rôle. Les dossiers `externals/SDL/` et `externals/SDL_ttf/` ne doivent jamais être modifiés.
5. **Dépendances et formats d'assets :** `CMakeLists.txt` lie `SDL3::SDL3` et `SDL3_ttf::SDL3_ttf` (sans `SDL3_image` ni `SDL3_mixer`). Utiliser impérativement :
  - **`.bmp`** pour les sprites (`assets/img/`),
  - **`.ttf`** pour les polices (`assets/fonts/`, chargées via `SDL3_ttf`),
  - **`.wav`** pour les effets sonores (`assets/sfx/`).
    *(Note build : `SDLTTF_VENDORED ON` nécessite FreeType dans `externals/SDL_ttf/external/freetype`. Sinon, passer `SDLTTF_VENDORED` à `OFF` et installer `freetype-devel` sur Fedora ou `libfreetype-dev` sur Ubuntu/Debian/Mint.)*

---

## 2. Répartition des Rôles

### Mohammed : Noyau du jeu, Structures dynamiques & Solveur (`core/` & racine)
- **Fichiers :** `game.h/.c`, `stack.h/.c`, `bfs.h/.c`, `main.c`, `CMakeLists.txt`
- **Responsabilités :**
  - Structure centrale **`Game_State`**, gestion des états de partie (**`GameStatus`** : en cours, pause, victoire, blocage), chronomètre, chargement/destruction d'une partie (`game_init(level)` / `game_destroy`) et boucle principale (`main.c`).
  - Pile dynamique **`Pile`** (`filo`, `MvtCellule`), mécanisme complet **Undo / Redo** avec gestion des quotas et export de l'historique en chaîne de coups (`to_string` / `game_replay`).
  - File dynamique **`BfsFile`** (`fifo`, `BfsCellule`), table des états visités (`Visited`) et solveur **BFS** pour le calcul d'indice (*Hint*) et de la solution optimale (`optimal`, `bfs_hint`). <!-- Correction : Claude (Claude Code) - noms alignes sur le code -->
  - Configuration de la compilation commune (`CMakeLists.txt`) et vérification mémoire (Valgrind / ASan).

### Kholoud : Moteur de grille & Règles du jeu (`core/`)
- **Fichiers :** `grid.h/.c`, `rules.h/.c`
- **Responsabilités :**
  - Allocation dynamique (`grid_init`), clonage (`grid_clone`), recherche du joueur (`grid_find_player`) et libération mémoire (`grid_free`) de la matrice **`Grid`** (`Cases** matrice`), ainsi que gestion de **`Position`** et **`Directions`**.
  - Règles de déplacement et de collision (`rules_can_move`, `rules_move`) : murs, poussée d'une seule caisse, transitions `PLAYER_TARGET` / `BOX_TARGET`, et exécution d'une séquence de mouvements (`rules_apply_sequence`).
  - Détection de victoire (`rules_won`) et des blocages irréversibles (`rules_lost` / *deadlocks*).

### Saousan : Chargement des niveaux & Scores/Replays `.txt` (`storage/`)
- **Fichiers :** `storage.h/.c`
- **Responsabilités :**
  - Comptage (`storage_count_levels`) et chargement (`storage_load_level`) des cartes séquentielles `assets/levels/level_01.txt`, `level_02.txt`, ... vers une `Grid*` (C standard `<stdio.h>` uniquement pour rester compatible Linux et Windows).
  - Lecture (`storage_load_score`) et sauvegarde/mise à jour (`storage_save_score`) des meilleurs scores et de la chaîne `replay_moves` dans `data/scores.txt` (permet aussi de savoir si un niveau est déjà terminé pour débloquer la solution optimale).
  - Libération mémoire de `replay_moves` (`storage_free_score`).

### Douae : Interface graphique — Plateau & Contrôles clavier (`ui/`)
- **Fichiers :** `ui_board.h/.c`, `assets.h/.c`
- **Responsabilités :**
  - Initialisation et libération des ressources graphiques (**SDL3 / SDL3_ttf** : sprites `.bmp` du thème unique et polices `.ttf`).
  - Mise à l'échelle et centrage automatique de la **`Grid`** à l'écran quelle que soit la taille du niveau (y compris lors du redimensionnement de la fenêtre).
  - Rendu instantané case par case du plateau, orientation du sprite joueur selon **`Directions`** (prévoir le sprite par défaut pour `DIR_NONE`) et affichage visuel de l'indice (*Hint*).
  - Capture des contrôles clavier en jeu (déplacements, Undo, Redo, Reset, Hint, Pause) transmis au moteur.

### Houssein : Interface graphique — Menus, HUD, Replay & Audio (`ui/`)
- **Fichiers :** `ui_menus.h/.c`, `ui_hud.h/.c`, `ui_audio.h/.c`
- **Responsabilités :**
  - Affichage du **HUD en jeu** (pas, poussées, chronomètre, quotas d'Undos et Hints restants).
  - Écrans de navigation : menu principal, sélection de niveau, menu Pause, écran de Victoire et tableau des meilleurs scores par niveau.
  - Lecteur pas-à-pas (lecture, pause) pour visualiser le **Replay** d'un record et la **Solution optimale** après victoire.
  - Chargement et lecture des effets sonores `.wav` (pas, poussée, victoire, undo, erreur).

---

## 3. Répartition des Types (`struct` et `enum`)

**Règle d'or — Définition unique :** Chaque `struct` et chaque `enum` n'est défini **qu'une seule fois**, dans le fichier `.h` de son propriétaire. Les autres modules incluent ce `.h` sans jamais redéfinir le type.

| Responsable | Fichier | Type | Nature | Champs / Valeurs |
| :--- | :--- | :--- | :--- | :--- |
| **Kholoud** | `core/grid.h` | `Cases` | `enum` | `WALL`, `BOX`, `PLAYER`, `FLOOR`, `TARGET`, `BOX_TARGET`, `PLAYER_TARGET` |
| **Kholoud** | `core/grid.h` | `Directions` | `enum` | `UP`, `DOWN`, `LEFT`, `RIGHT`, `DIR_NONE` |
| **Kholoud** | `core/grid.h` | `Position` | `struct` | `row`, `col` |
| **Kholoud** | `core/grid.h` | `Grid` | `struct` | `rows`, `cols`, `nb_targets`, `box_targets`, `Cases** matrice` |
| **Kholoud** | `core/rules.h` | *(aucun type requis)* | — | Réutilise `Grid`, `Position`, `Directions` |
| **Mohammed** | `core/stack.h` | `MvtCellule` | `struct` | `dir`, `pos`, `pushed_box`, `suivant` |
| **Mohammed** | `core/stack.h` | `filo` / `Pile` | `struct` / `typedef` | `pile` (`MvtCellule*`), `taille` (`int`) ; `Pile` = `filo*` |
| **Mohammed** | `core/bfs.h` | `BfsCellule` | `struct` | `grid`, `chemin`, `profond`, `suivant` |
| **Mohammed** | `core/bfs.h` | `fifo` / `BfsFile` | `struct` / `typedef` | `taille`, `head`, `tail` ; `BfsFile` = `fifo*` |
| **Mohammed** | `core/bfs.h` | `VisitedCel` / `Visited` | `struct` | Table de hachage interne au solveur BFS (`tab`, `nb`, `max`) |
| **Mohammed** | `core/game.h` | `GameStatus` | `enum` | `PLAYING`, `PAUSE`, `WON`, `LOST` |
| **Mohammed** | `core/game.h` | `Game_State` | `struct` | `level`, `undo_remaining`, `hint_remaining`, `steps`, `pushes`, `time`, `grid`, `player_position`, `status`, `redo_pile`, `undo_pile`, `player_dir`, `hint_dir` |
| **Saousan** | `storage/storage.h` | `Score` | `struct` | `level_id` (`int`), `best_steps` (`int`), `best_pushes` (`int`), `best_time` (`double`), `replay_moves` (`char*`) |
| **Douae** | `ui/assets.h` | `Assets` | `struct` | Textures des sprites (`.bmp`) et polices `TTF_Font*` (`SDL3_ttf`) |
| **Douae** | `ui/ui_board.h` | *(aucun type requis)* | — | Réutilise `Assets`, `Game_State`, `Grid`, `Directions`, `AudioBank` |
| **Houssein** | `ui/ui_hud.h` | *(aucun type requis)* | — | Réutilise `Assets`, `Game_State` |
| **Houssein** | `ui/ui_menus.h` | `AppScreen` *(opt.)* | `enum` | Écran actif (`SCREEN_MAIN`, `SCREEN_LEVELS`, `SCREEN_PLAY`, `SCREEN_HELP`, `SCREEN_PAUSE`, `SCREEN_VICTORY`, `SCREEN_SCORES`, `SCREEN_REPLAY`) |
| **Houssein** | `ui/ui_audio.h` | `SoundId` *(opt.)* / `AudioBank` | `enum` / `struct` | Sons SDL3 `.wav` (`SFX_STEP`, `SFX_PUSH`, `SFX_WIN`, `SFX_UNDO`, `SFX_ERROR`) |

### Ordre de création des fichiers `.h` (pour débloquer tout le monde)
1. **Kholoud** pousse `core/grid.h` et `core/rules.h` (avec les stubs `grid.c` / `rules.c`) en premier.
2. **Mohammed** (`stack.h`, `bfs.h`, `game.h`) et **Saousan** (`storage.h`) poussent leurs `.h` et stubs immédiatement après.
3. **Douae** et **Houssein** incluent `"core/game.h"` et `"storage/storage.h"` pour brancher l'interface SDL3.

---

## 4. Contrats des Fonctions Nécessaires (par fichier `.h`)

| Responsable | Fichier | Fonction / Prototype | Rôle | Statut |
| :--- | :--- | :--- | :--- | :--- |
| **Kholoud** | `core/grid.h` | `Grid* grid_init(int rows, int cols);` | Alloue la structure `Grid` et la matrice 2D `rows × cols` | Requis |
| **Kholoud** | `core/grid.h` | `Grid* grid_clone(const Grid* src);` | Copie profonde de la grille (indispensable pour BFS et Reset) | Requis |
| **Kholoud** | `core/grid.h` | `void grid_free(Grid* g);` | Libère chaque ligne, le tableau de pointeurs et la `Grid` (sans effet si `NULL`) | Requis |
| **Kholoud** | `core/grid.h` | `Position grid_find_player(const Grid* g);` | Retourne `(row, col)` du joueur (`PLAYER` ou `PLAYER_TARGET`), ou `(-1, -1)` si absent | Requis |
| **Kholoud** | `core/grid.h` | `Cases grid_get_case(const Grid* g, Position pos);` | Retourne la case à `pos` (`WALL` si `g == NULL` ou hors bornes) | Optionnel (utile) |
| **Kholoud** | `core/rules.h` | `int rules_in_bounds(const Grid* g, int row, int col);` | Vérifie que `(row, col)` est dans `[0, rows) × [0, cols)` | Requis |
| **Kholoud** | `core/rules.h` | `int rules_can_move(const Grid* g, Position pos, Directions dir);` | Indique si le déplacement / la poussée est valide sans modifier la grille | Requis |
| **Kholoud** | `core/rules.h` | `int rules_move(Grid* g, Position* player_pos, Directions dir, int* pushed_box);` | Applique le mouvement, met à jour `matrice`, `box_targets`, `player_pos` et `*pushed_box` (`0` ou `1`) | Requis |
| **Kholoud** | `core/rules.h` | `int rules_apply_sequence(Grid* g, Position* player_pos, const char* moves);` | Applique une chaîne `'U'/'D'/'L'/'R'` (replay / vérification) | Requis |
| **Kholoud** | `core/rules.h` | `int rules_won(const Grid* g);` | Retourne vrai si toutes les caisses sont sur des cibles | Requis |
| **Kholoud** | `core/rules.h` | `int rules_lost(const Grid* g);` | Détecte les *deadlocks* irréversibles (coins hors cible au minimum) | Requis |
| **Mohammed** | `core/stack.h` | `Pile pile_init(void);` | Alloue et initialise une pile vide | Requis |
| **Mohammed** | `core/stack.h` | `int pile_vide(Pile p);` | Retourne vrai si `p == NULL \|\| p->taille == 0` | Requis |
| **Mohammed** | `core/stack.h` | `int empiler(Pile p, Directions dir, Position pos, int pu_box);` | Empile un coup au sommet | Requis |
| **Mohammed** | `core/stack.h` | `void depiler(Pile p);` | Retire et libère le sommet (sans effet si vide) | Requis |
| **Mohammed** | `core/stack.h` | `void pile_clear(Pile p);` | Vide tous les nœuds sans libérer l'enveloppe `filo` | Requis |
| **Mohammed** | `core/stack.h` | `void pile_destroy(Pile p);` | Appelle `pile_clear(p)` puis libère `p` (sans effet si `NULL`) | Requis |
| **Mohammed** | `core/stack.h` | `char* to_string(Pile p);` | Retourne une chaîne `'U'/'D'/'L'/'R'` allouée dynamiquement (à `free`) | Requis |
| **Mohammed** | `core/stack.h` | `int pile_taille(const Pile p);` | Accesseur encapsulant `p->taille` (`0` si `NULL`) | Optionnel |
| **Mohammed** | `core/stack.h` | `const MvtCellule* pile_sommet(const Pile p);` | Lit le sommet avant `depiler()` pour `game_undo` / `game_redo` | Optionnel (utile) |
| **Mohammed** | `core/bfs.h` | `char* optimal(const Grid* grid);` | Retourne la solution optimale `'U'/'D'/'L'/'R'` (à `free`) ou `NULL` | Requis |
| **Mohammed** | `core/bfs.h` | `Directions bfs_hint(const Grid* grid);` | Retourne la première direction de la solution optimale | Requis |
| **Mohammed** | `core/bfs.h` | `bfs_init`, `bfs_vide`, `enfiler`, `defiler`, `bfs_destroy` | Opérations sur la file FIFO interne au BFS | Interne (`static` ou tests) |
| **Mohammed** | `core/bfs.h` | `visited_init`, `visited_countains`, `visited_insert`, `visited_destroy` | Opérations sur la table de hachage `Visited` | Interne (`static` ou tests) |
| **Mohammed** | `core/game.h` | `Game_State* game_init(int level);` | Alloue `Game_State`, charge `level` via `storage_load_level`, localise le joueur (`grid_find_player`), initialise piles et compteurs (`NULL` si échec ou joueur absent) | Requis |
| **Mohammed** | `core/game.h` | `void game_time_update(Game_State* game, double dt);` | Incrémente `game->time` lorsque `status == PLAYING` | Requis |
| **Mohammed** | `core/game.h` | `int game_move(Game_State* game, Directions dir);` | Valide et exécute un coup, empile l'ancienne position dans Undo, vide Redo, vérifie victoire/deadlock | Requis |
| **Mohammed** | `core/game.h` | `int game_undo(Game_State* game);` | Annule le dernier coup (si quota restant) et empile dans Redo | Requis |
| **Mohammed** | `core/game.h` | `int game_redo(Game_State* game);` | Rétablit le dernier coup annulé et empile dans Undo | Requis |
| **Mohammed** | `core/game.h` | `char* game_get_optimal_chemin(const Game_State* game);` | Retourne la solution optimale via `optimal()` (chaîne allouée dynamiquement, **à `free` par l'appelant**) | Requis |
| **Mohammed** | `core/game.h` | `int game_step_play(Game_State* state, const char* moves, int step_idx);` | Avance d'un coup pour le lecteur Replay / Solution optimale | Requis |
| **Mohammed** | `core/game.h` | `int game_best_save(const Game_State* game);` | Exporte `undo_pile` via `to_string()` (ou `game_replay`) et sauvegarde si nouveau record | Requis |
| **Mohammed** | `core/game.h` | `Directions game_hint(Game_State* game);` | Appelle `bfs_hint()` si quota > 0 et met à jour `hint_dir` | Requis |
| **Mohammed** | `core/game.h` | `int game_reset(Game_State* game);` | Recharge le niveau courant et remet à zéro les piles/compteurs | Requis |
| **Mohammed** | `core/game.h` | `void game_pause(Game_State* game);` | Bascule entre `PLAYING` et `PAUSE` | Requis |
| **Mohammed** | `core/game.h` | `char* game_replay(const Game_State* game);` | Retourne une chaîne `'U'/'D'/'L'/'R'` des coups effectués (allouée dynamiquement, **à `free` par l'appelant**) | Requis |
| **Mohammed** | `core/game.h` | `void game_destroy(Game_State* game);` | Libère la grille et les deux piles puis `game` (tolère les pointeurs internes `NULL`) | Requis |
| **Saousan** | `storage/storage.h` | `int storage_count_levels(void);` | Compte les fichiers `level_XX.txt` disponibles dans `assets/levels/` | Requis |
| **Saousan** | `storage/storage.h` | `Grid* storage_load_level(int level_id);` | Parse la carte ASCII `.txt` vers un `Grid*` via `grid_init()` | Requis |
| **Saousan** | `storage/storage.h` | `int storage_load_score(int level_id, Score* out_score);` | Charge le record d'un niveau (`1` si trouvé, `0` sinon) | Requis |
| **Saousan** | `storage/storage.h` | `int storage_save_score(const Score* score);` | Met à jour le record d'un niveau sans écraser les autres lignes | Requis |
| **Saousan** | `storage/storage.h` | `void storage_free_score(Score* score);` | Libère `score->replay_moves` et le remet à `NULL` | Requis |
| **Douae** | `ui/assets.h` | `int assets_init(Assets* assets, SDL_Renderer* renderer);` | Charge sprites `.bmp` et polices `.ttf` (`SDL3_ttf`) du thème unique | Requis |
| **Douae** | `ui/assets.h` | `void assets_free(Assets* assets);` | Détruit toutes les textures et polices chargées | Requis |
| **Douae** | `ui/ui_board.h` | `void ui_board_compute_layout(const Grid* grid, int win_w, int win_h, SDL_FRect* rect, float* tile_size);` | Calcule la mise à l'échelle et le centrage dynamique du plateau | Requis |
| **Douae** | `ui/ui_board.h` | `void ui_board_render(SDL_Renderer* r, const Assets* a, const Game_State* s, int win_w, int win_h);` | Dessine le plateau, le joueur orienté et l'indicateur *Hint* | Requis |
| **Douae** | `ui/ui_board.h` | `void ui_board_handle_event(const SDL_Event* e, Game_State* s, AudioBank* audio);` | Capte les entrées clavier en jeu et appelle `game_*` + `ui_audio_play` | Requis |
| **Houssein** | `ui/ui_hud.h` | `void ui_hud_update(HUD* hud, SDL_Renderer* r, const Game_State* s);` / `void ui_hud_render(const HUD* hud, SDL_Renderer* r);` | Dessine pas, poussées, chrono et quotas Undo/Hint | Requis |
| **Houssein** | `ui/ui_menus.h` | `void ui_MENU_MAIN(...)` / `ui_MENU_LEVELS(...)` / `ui_MENU_Play(...)` | Affiche Menu principal, Sélection de niveau et barre de jeu | Requis |
| **Houssein** | `ui/ui_menus.h` | `void ui_MENU_PAUSE(...)` / `ui_MENU_WIN(...)` / `ui_MENU_SCORES(...)` | Affiche Pause, Victoire (avec accès Solution optimale) et Records | Requis |
| **Houssein** | `ui/ui_menus.h` | `void ui_MENU_REPLAY(...);` / `void ui_menus_update_replay(...);` | Contrôles du lecteur pas-à-pas (lecture, pause) | Requis |
| **Houssein** | `ui/ui_menus.h` | `int ui_menus_handle_event(const SDL_Event* e, SDL_Renderer* r, MenuState* menu, Game_State** s, AudioBank* audio);` | Gère la navigation, le changement de niveau (`game_destroy` + `game_init`), le Replay et la Solution optimale | Requis |
| **Houssein** | `ui/ui_audio.h` | `int ui_audio_init(AudioBank* audio);` | Initialise l'audio SDL3 et charge les fichiers `.wav` de `assets/sfx/` | Requis |
| **Houssein** | `ui/ui_audio.h` | `void ui_audio_play(AudioBank* audio, SoundEffect sfx);` | Joue un effet sonore (pas, poussée, blocage, victoire, clic) | Requis |
| **Houssein** | `ui/ui_audio.h` | `void ui_audio_destroy(AudioBank* audio);` | Libère les buffers audio et ferme le périphérique | Requis |

<!-- Correction : Claude (Claude Code) - noms alignes sur le code -->

*(Notes importantes :*
- *Pour **changer de niveau**, détruire la partie courante avec `game_destroy(game)` puis initialiser le nouveau niveau avec `game = game_init(level)`.*
- *Les chaînes retournées par `game_get_optimal_chemin()` et `game_replay()` sont allouées sur le tas : l'appelant doit les libérer avec `free()`.*
- *Les fonctions utilitaires privées — par exemple `switch_str` dans `stack.c` — restent `static` dans leur fichier `.c` et ne doivent pas être déclarées dans les `.h`.)*

---

## 5. Communication entre les Modules (`#include` & appels)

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
  - **Vers Kholoud (`core/grid.h`, `core/rules.h`) :** `grid_find_player()`, `grid_clone()`, `grid_free()`, `rules_can_move()`, `rules_move()`, `rules_apply_sequence()`, `rules_won()`, `rules_lost()`.
  - **Vers Saousan (`storage/storage.h`) :** `storage_count_levels()`, `storage_load_level()`, `storage_load_score()`, `storage_save_score()`, `storage_free_score()`.
  - **Vers Douae & Houssein (`ui/...`) :** `assets_init()`, `assets_free()`, `ui_board_*`, `ui_hud_*`, `ui_menus_*`, `ui_audio_*`.

- **Kholoud (`grid.c`, `rules.c`) appelle :**
  - **Aucun module externe** (C standard uniquement : `<stdlib.h>`, `<stddef.h>`).

- **Saousan (`storage.c`) appelle :**
  - **Vers Kholoud (`core/grid.h`) :** `grid_init(rows, cols)` lors du chargement d'un `.txt`, et `grid_free()` en cas d'erreur.

- **Douae (`ui_board.c`, `assets.c`) appelle :**
  - **Vers Mohammed (`core/game.h`) :** lit `const Game_State*` ; appelle `game_move()`, `game_undo()`, `game_redo()`, `game_reset()`, `game_hint()`, `game_pause()`.
  - **Vers Kholoud (`core/grid.h`) :** lit `grid->rows`, `grid->cols` et `grid->matrice` pour centrer et dessiner le plateau.
  - **Vers Houssein (`ui/ui_audio.h`) :** appelle `ui_audio_play()` après un `game_move()` réussi.

- **Houssein (`ui_menus.c`, `ui_hud.c`, `ui_audio.c`) appelle :**
  - **Vers Mohammed (`core/game.h`) :** lit `const Game_State*` dans `ui_hud.c` ; appelle `game_destroy()`, `game_init()`, `game_get_optimal_chemin()` (en libérant la chaîne avec `free()`) et `game_step_play()` dans `ui_menus.c`.
  - **Vers Saousan (`storage/storage.h`) :** appelle `storage_count_levels()`, `storage_load_score()` et `storage_free_score()`.
  - **Vers Douae (`ui/assets.h`, `ui/ui_board.h`) :** utilise `Assets` et `ui_board_render()` pour le lecteur de Replay / Solution optimale.

---

## 6. Format des Données (`.txt`)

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

## 7. Workflow Git (branche `working`)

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
