# 🅿️  Park_x

Simulateur de parking réaliste développé en C avec le paquet SDL2 pour gérer l'interface graphique.

---

## 📁 STRUCTURE DES FICHIERS

```
park_x/
├── main.c          # Point d'entrée, boucle principale, rendu graphique
├── logic.c         # Logique de simulation, IA des véhicules, navigation
├── logic.h         # Prototypes des fonctions de logique
├── map.c           # Génération de la carte et des places de parking
├── config.h        # Constantes globales (dimensions, couleurs)
├── structs.h       # Définitions des structures de données
├── sound.c         # Gestion audio (effets sonores)
├── sound.h         # Prototypes audio
├── display.c       # Fonctions d'affichage (non utilisé actuellement)
├── display.h       # Prototypes d'affichage
├── utils.c         # Fonctions utilitaires
├── utils.h         # Prototypes utilitaires
├── vehicle.c       # Fonctions spécifiques aux véhicules
├── Makefile        # Script de compilation
├── assets/
│   └── cars/       # Sprites PNG des voitures
│       ├── car_pink.png
│       ├── car_yellow.png
│       ├── car_blue.png
│       └── car_red.png
└── music/          # Dossier pour fichiers audio (optionnel)
```

---

## 📄 DESCRIPTION DÉTAILLÉE DES FICHIERS

### 🔷 config.h - Configuration Globale

```c
// Dimensions de la fenêtre
#define SCREEN_W 1600      // Largeur en pixels
#define SCREEN_H 900       // Hauteur en pixels
#define TILE_SIZE 36       // Taille d'une tuile (zoom)
#define MAP_W 44           // Largeur de la carte en tuiles
#define MAP_H 25           // Hauteur de la carte en tuiles

// Nombre de sprites de voitures
#define NUM_CAR_SPRITES 4
#define CAR_SPRITE_SIZE 50

// Couleurs (format hexadécimal)
#define COLOR_GRASS    0x4A7C59  // Herbe verte
#define COLOR_ROAD     0x3A3D40  // Asphalte gris foncé
#define COLOR_MARKING  0xFFFFFF  // Marquages blancs
// etc.
```

**Rôle** : Centralise toutes les constantes du projet pour faciliter les modifications.

---

### 🔷 structs.h - Structures de Données

#### Structure VEHICULE
```c
typedef struct voiture {
    int id;                  // Identifiant unique
    float x, y;              // Position actuelle (en tuiles, float pour fluidité)
    int target_x, target_y;  // Position cible
    
    TypeVehicule type;       // STANDARD, SUV, SPORT, POLICE
    EtatVehicule etat;       // État actuel (voir enum ci-dessous)
    SDL_Color couleur;       // Couleur de fallback
    int sprite_index;        // Index du sprite PNG (0-3)
    float current_angle;     // Angle actuel de rotation (degrés)
    float target_angle;      // Angle cible pour rotation progressive
    
    int timer_stationnement; // Temps restant de stationnement
    int duree_totale;        // Durée totale prévue
    float montant_a_payer;   // Prix calculé selon le temps
    Uint32 temps_entree;     // Timestamp d'entrée (ms)
    Uint32 temps_sortie;     // Timestamp de sortie (ms)
    
    char message[64];        // Bulle de texte affichée
    int message_timer;       // Durée d'affichage du message
    int timer_paiement;      // Compte à rebours paiement
    
    int place_assigned;      // Index de la place assignée (-1 si aucune)
    int position_file;       // Position dans la file d'attente
    int etape_navigation;    // Étape du parcours de navigation
    int blocage_timer;       // Détection de blocage
    float last_x, last_y;    // Position précédente (pour blocage)
    int est_manuel;          // 1 = contrôlé par le joueur
    
    struct voiture *next;    // Liste chaînée
} VEHICULE;
```

#### États du véhicule (EtatVehicule)
```c
typedef enum {
    EN_ATTENTE_EXT,      // 0 - Attend dehors
    ATTENTE_BARRIERE_IN, // 1 - Attend ouverture barrière entrée
    ENTREE_SAS,          // 2 - Passe la barrière d'entrée
    RECHERCHE_PLACE,     // 3 - Se dirige vers sa place réservée
    GARE,                // 4 - Stationné (immobile)
    VERS_SORTIE,         // 5 - Quitte la place vers la sortie
    FILE_ATTENTE_SORTIE, // 6 - En file pour la borne de paiement
    ATTENTE_PAIEMENT,    // 7 - À la borne, paie
    SORTIE_SAS,          // 8 - Passe la barrière de sortie
    PARTI,               // 9 - A quitté le parking (supprimé)
    RECYCLAGE            // 10 - Demi-tour (parking plein)
} EtatVehicule;
```

#### Structure PLACE
```c
typedef struct {
    int x, y;           // Position de la place
    int occupee;        // 1 si une voiture est garée dessus
    int reservee;       // 1 si une voiture s'y dirige
    int id_vehicule;    // ID du véhicule associé
} PLACE;
```

#### Structure BARRIERE
```c
typedef struct {
    int x, y;           // Position
    int est_ouverte;    // 0 = fermée, 1 = ouverte
    int timer;          // Temps avant fermeture automatique
} BARRIERE;
```

#### Structure STATS
```c
typedef struct {
    float recette_totale;      // Argent gagné
    int voitures_garées;       // Nombre actuellement garées
    int places_libres;         // Nombre de places disponibles
    int places_reservees;      // Nombre de places en attente
    int vehicules_total;       // Tous les véhicules actifs
    int vehicules_sortis;      // Compteur de sorties
    int file_attente_sortie;   // Véhicules en attente de paiement
} STATS;
```

---

### 🔷 main.c - Point d'Entrée Principal

#### Fonctions principales

| Fonction | Description |
|----------|-------------|
| `main()` | Initialisation SDL, boucle principale, nettoyage |
| `load_car_sprites()` | Charge les 4 PNG des voitures |
| `free_car_sprites()` | Libère les textures |
| `draw_text()` | Affiche du texte avec TTF |
| `draw_detailed_gate()` | Dessine une barrière (ouverte/fermée) |
| `draw_detailed_car()` | Dessine un véhicule avec rotation |
| `draw_place_status()` | Dessine une place (libre/réservée/occupée) |
| `draw_beautiful_map()` | Dessine la carte complète avec décorations |
| `draw_tree()` | Dessine un arbre décoratif |

#### Boucle principale (simplifiée)
```c
while(running) {
    // 1. Gestion des événements (clavier, souris)
    while(SDL_PollEvent(&e)) { ... }
    
    // 2. Mise à jour de la logique selon le mode
    if(game_state == 1) {        // Mode Fluide/Surchargé
        spawn_car(...);          // Créer de nouvelles voitures
        update_logic(...);       // Mettre à jour tous les véhicules
    } else if(game_state == 2) { // Mode Manuel
        update_logic_manuel(...);
    }
    
    // 3. Rendu graphique
    draw_beautiful_map(...);     // Carte + places
    // Dessiner tous les véhicules
    for(v = liste; v; v = v->next) {
        draw_detailed_car(ren, v);
    }
    
    // 4. Affichage HUD
    draw_text(...);
    
    SDL_RenderPresent(ren);
    SDL_Delay(16);  // ~60 FPS
}
```

---

### 🔷 logic.c - Logique de Simulation

#### Constantes importantes
```c
#define BORNE_PAIEMENT_X (MAP_W - 5)  // Position X de la caisse
#define BORNE_PAIEMENT_Y (MAP_H / 2)  // Sur la route principale
#define SORTIE_X (MAP_W - 2)          // Sortie du parking
#define ROUTE_PRINCIPALE_Y (MAP_H / 2) // Y de la route horizontale

int connecteurs[] = {8, 18, 28, 38};   // Allées verticales
```

#### Fonctions principales

| Fonction | Description |
|----------|-------------|
| `spawn_car()` | Crée un nouveau véhicule automatique |
| `spawn_car_manuel()` | Crée le véhicule du joueur |
| `update_logic()` | Met à jour TOUS les véhicules (IA) |
| `update_logic_manuel()` | Met à jour le véhicule du joueur |
| `trouver_place_libre()` | Trouve une place disponible aléatoire |
| `check_collision()` | Vérifie les collisions entre véhicules |
| `deplacer_vers()` | Déplace un véhicule vers une cible |
| `naviguer_vers_place()` | Navigation intelligente vers une place |
| `naviguer_vers_sortie()` | Navigation vers la borne de paiement |
| `deplacer_manuel()` | Gère le déplacement clavier du joueur |

#### Machine à états du véhicule
```
[EN_ATTENTE_EXT] → [ATTENTE_BARRIERE_IN] → [ENTREE_SAS]
                                               ↓
                                      [RECHERCHE_PLACE]
                                               ↓
                                           [GARE]
                                               ↓
                                        [VERS_SORTIE]
                                               ↓
                                   [FILE_ATTENTE_SORTIE]
                                               ↓
                                     [ATTENTE_PAIEMENT]
                                               ↓
                                        [SORTIE_SAS]
                                               ↓
                                          [PARTI]
```

---

### 🔷 map.c - Génération de Carte

#### Grilles de données
```c
int grille[MAP_H][MAP_W];  // Type de terrain
// 0 = Herbe
// 1 = Route/Asphalte
// 2 = Place de parking
// 3 = Trottoir

int decor[MAP_H][MAP_W];   // Décorations
// 0 = Rien
// 5 = Arbre
```

#### Fonction init_map()
1. Remplit tout d'herbe (0)
2. Crée la zone de parking (asphalte)
3. Trace la route principale horizontale
4. Ajoute les allées horizontales et verticales
5. Place les places de parking entre les allées
6. Ajoute les arbres décoratifs

---

### 🔷 sound.c - Gestion Audio

```c
typedef struct {
    Mix_Chunk *car_enter;    // Son d'entrée
    Mix_Chunk *car_leave;    // Son de sortie
    Mix_Chunk *car_park;     // Son de stationnement
    Mix_Chunk *payment;      // Son de paiement
    Mix_Chunk *horn;         // Klaxon
    Mix_Chunk *barrier;      // Barrière
} SoundManager;
```

| Fonction | Description |
|----------|-------------|
| `sound_init()` | Initialise SDL_mixer |
| `sound_load()` | Charge un fichier audio |
| `sound_play()` | Joue un son |
| `sound_cleanup()` | Libère les ressources |

---

## 💥 SYSTÈME DE COLLISION

### Comment ça fonctionne

```c
int check_collision(VEHICULE *me, float next_x, float next_y, VEHICULE *liste) {
    // 1. Vérifier les limites de la carte
    if(next_x < -1 || next_x > MAP_W + 2 || ...) return 1;
    
    // 2. Parcourir tous les autres véhicules
    for(other = liste; other; other = other->next) {
        if(other == me) continue;  // Ignorer soi-même
        if(other->etat == PARTI) continue;  // Ignorer les partis
        
        // 3. Calculer la distance euclidienne
        float dx = next_x - other->x;
        float dy = next_y - other->y;
        float dist = sqrt(dx*dx + dy*dy);
        
        // 4. Comparer à la distance de sécurité
        float safe_dist = 1.2f;  // Par défaut
        
        // Ajuster selon les états
        if(me->etat == SORTIE_SAS) safe_dist = 0.5f;
        if(other->etat == GARE) safe_dist = 0.6f;
        if(both in FILE_ATTENTE) safe_dist = 0.8f;
        
        // 5. Si trop proche = collision
        if(dist < safe_dist) return 1;
    }
    return 0;  // Pas de collision
}
```

### Distances de sécurité

| Situation | Distance | Explication |
|-----------|----------|-------------|
| Par défaut | 1.2 tuiles | Espace confortable |
| Deux en mouvement | 1.0 tuile | Moins d'espace |
| En file d'attente | 0.8 tuile | Rapprochés |
| Véhicule garé | 0.6 tuile | Éviter de toucher |
| Sortie | 0.5 tuile | Priorité sortie |

### Utilisation dans deplacer_vers()
```c
void deplacer_vers(VEHICULE *v, int tx, int ty, float speed, VEHICULE *liste) {
    float dx = tx - v->x;
    float dy = ty - v->y;
    float dist = sqrt(dx*dx + dy*dy);
    
    if(dist > 0.1) {
        float next_x = v->x + (dx / dist) * speed;
        float next_y = v->y + (dy / dist) * speed;
        
        // VÉRIFIER COLLISION AVANT DE BOUGER
        if(!check_collision(v, next_x, next_y, liste)) {
            v->x = next_x;
            v->y = next_y;
        }
        // Si collision, le véhicule ne bouge pas (attend)
    }
}
```

---

## 🔄 SYSTÈME DE ROTATION

### Comment ça fonctionne (v13)

L'angle de rotation est calculé dans `draw_detailed_car()` :

```c
// 1. Calculer le mouvement vers la cible
float dx = v->target_x - v->x;
float dy = v->target_y - v->y;

// 2. Déterminer l'angle cible
if(mouvement horizontal dominant) → target_angle = 90° ou 270°
if(mouvement vertical dominant)   → target_angle = 0° ou 180°
if(diagonal)                      → target_angle = atan2(dy, dx)

// 3. Rotation progressive (6° par frame)
if(angle_diff > 6°) {
    current_angle += 6° vers la cible
} else {
    current_angle = target_angle
}
```

### Problème identifié
Les voitures tournent parfois en ligne droite parce que le calcul `target - position` varie légèrement à chaque frame, même sans changement de direction réel, oui c'est un peu problématque madame.

---

## 🎮 MODES DE JEU

### Mode Fluide (game_state == 1, mode_charge == 0)
- Spawn lent des véhicules
- Maximum 30% d'occupation
- Vitesse : 0.08 tuile/frame

### Mode Surchargé (game_state == 1, mode_charge == 1)
- Spawn rapide et fréquent
- Maximum 90% d'occupation
- Vitesse : 0.12 tuile/frame
- Génère des files d'attente à la sortie

### Mode Bonus Manuel (game_state == 2)
- Le joueur contrôle un véhicule
- Touches : Flèches ou pavé numérique
- Objectif : Se garer, puis sortir et payer

---

## 🔧 COMPILATION

```bash
# Dépendances (Ubuntu/Debian)
sudo apt install libsdl2-dev libsdl2-ttf-dev libsdl2-mixer-dev libsdl2-image-dev

# Compiler
make clean && make

# Exécuter
./parking_sim
```

---

## 📝 CONTRÔLES

| Touche | Action |
|--------|--------|
| ESC | Menu / Quitter |
| 1 | Mode Fluide |
| 2 | Mode Surchargé |
| 3 | Mode Bonus Manuel |
| ESPACE | Ajouter une voiture |
| R | Reset |
| H | Klaxon (mode manuel) |
| Flèches | Déplacer (mode manuel) |





