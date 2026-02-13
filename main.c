#include "structs.h"
#include "sound.h"

BARRIERE b_entree = {3, 12, 0, 0}; 
BARRIERE b_sortie = {MAP_W - 3, 12, 0, 0};
TTF_Font *font = NULL;
SoundManager sounds;

// Sprites des voitures (4 sprites sans fond blanc)
SDL_Texture *car_sprites[NUM_CAR_SPRITES];
const char *car_sprite_paths[NUM_CAR_SPRITES] = {
    "assets/cars/car_pink.png",
    "assets/cars/car_yellow.png", 
    "assets/cars/car_blue.png",
    "assets/cars/car_red.png"
};

// Rendre sounds accessible depuis logic.c
SoundManager* get_sounds(void) { return &sounds; }

// Déclaration externe de grille et decor (définis dans map.c)
extern int grille[MAP_H][MAP_W];
extern int decor[MAP_H][MAP_W];

// Prototypes
void init_map(PLACE places[], int *nb_places);
void spawn_car(VEHICULE **liste, int mode_charge, int nb_places_occupees, int nb_places_total);
void update_logic(VEHICULE **liste, PLACE places[], int nb_places, STATS *stats, int mode_charge);
void spawn_car_manuel(VEHICULE **liste);
VEHICULE* trouver_vehicule_manuel(VEHICULE *liste);
void deplacer_manuel(VEHICULE *v, int direction, VEHICULE *liste);
void update_logic_manuel(VEHICULE *v, PLACE places[], int nb_places, STATS *stats);

// Fonction pour charger tous les sprites de voitures
int load_car_sprites(SDL_Renderer *ren) {
    int flags = IMG_INIT_PNG;
    if(!(IMG_Init(flags) & flags)) {
        printf("SDL_image init failed: %s\n", IMG_GetError());
        return 0;
    }
    
    for(int i = 0; i < NUM_CAR_SPRITES; i++) {
        SDL_Surface *surface = IMG_Load(car_sprite_paths[i]);
        if(!surface) {
            printf("Failed to load %s: %s\n", car_sprite_paths[i], IMG_GetError());
            // Créer une texture de remplacement colorée
            surface = SDL_CreateRGBSurface(0, CAR_SPRITE_SIZE, CAR_SPRITE_SIZE, 32, 0, 0, 0, 0);
            SDL_FillRect(surface, NULL, SDL_MapRGB(surface->format, 100 + i*30, 50, 50));
        }
        
        // Redimensionner si nécessaire
        SDL_Surface *scaled = SDL_CreateRGBSurface(0, CAR_SPRITE_SIZE, CAR_SPRITE_SIZE * 1.5, 32,
            surface->format->Rmask, surface->format->Gmask, 
            surface->format->Bmask, surface->format->Amask);
        SDL_BlitScaled(surface, NULL, scaled, NULL);
        
        car_sprites[i] = SDL_CreateTextureFromSurface(ren, scaled);
        SDL_SetTextureBlendMode(car_sprites[i], SDL_BLENDMODE_BLEND);
        
        SDL_FreeSurface(surface);
        SDL_FreeSurface(scaled);
        
        if(car_sprites[i]) {
            printf("✓ Sprite %d chargé: %s\n", i, car_sprite_paths[i]);
        }
    }
    
    return 1;
}

// Fonction pour libérer les sprites
void free_car_sprites() {
    for(int i = 0; i < NUM_CAR_SPRITES; i++) {
        if(car_sprites[i]) {
            SDL_DestroyTexture(car_sprites[i]);
            car_sprites[i] = NULL;
        }
    }
    IMG_Quit();
}

void set_color_hex(SDL_Renderer *ren, int hex, int alpha) {
    SDL_SetRenderDrawColor(ren, (hex >> 16) & 0xFF, (hex >> 8) & 0xFF, hex & 0xFF, alpha);
}

void draw_rect(SDL_Renderer *ren, int x, int y, int w, int h, int color_hex) {
    set_color_hex(ren, color_hex, 255);
    SDL_Rect r = {x * TILE_SIZE, y * TILE_SIZE, w, h};
    SDL_RenderFillRect(ren, &r);
}

// Fonction pour écrire du texte à l'écran
void draw_text(SDL_Renderer *ren, int x, int y, const char *text, int is_hud) {
    if(!font) return;
    SDL_Color color = {255, 255, 255, 255};
    SDL_Surface *surf = TTF_RenderText_Solid(font, text, color);
    if(surf) {
        SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
        SDL_Rect dst = {x, y, surf->w, surf->h};
        
        // Fond noir pour lisibilité (sauf pour le HUD)
        if(!is_hud) {
            set_color_hex(ren, 0x000000, 180);
            SDL_Rect bg = {x-2, y-2, surf->w+4, surf->h+4};
            SDL_RenderFillRect(ren, &bg);
        }
        
        SDL_RenderCopy(ren, tex, NULL, &dst);
        SDL_DestroyTexture(tex);
        SDL_FreeSurface(surf);
    }
}

void draw_detailed_gate(SDL_Renderer *ren, int x, int y, int ouverte) {
    // Socle mécanique
    SDL_Rect socle = {x * TILE_SIZE, (y-1) * TILE_SIZE + 5, TILE_SIZE, TILE_SIZE + 5};
    set_color_hex(ren, COLOR_GATE_MECH, 255); 
    SDL_RenderFillRect(ren, &socle);
    
    // Barrière
    if(!ouverte) {
        SDL_Rect barre = {(x) * TILE_SIZE + 8, y * TILE_SIZE, 6, TILE_SIZE + 5};
        set_color_hex(ren, COLOR_BARRIER_R, 255); 
        SDL_RenderFillRect(ren, &barre);
    } else {
        SDL_Rect barre = {(x) * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, 6};
        set_color_hex(ren, 0x2ECC71, 255); // Vert quand ouvert
        SDL_RenderFillRect(ren, &barre);
    }
}

void draw_detailed_car(SDL_Renderer *ren, VEHICULE *v) {
    // Vérifier que la voiture est dans les limites visibles
    if(v->x < -5 || v->x > MAP_W + 5 || v->y < -5 || v->y > MAP_H + 5) {
        return;
    }
    
    int px = (int)(v->x * TILE_SIZE);
    int py = (int)(v->y * TILE_SIZE);
    int car_w = TILE_SIZE - 4;  // Largeur voiture
    int car_h = TILE_SIZE + 10; // Hauteur voiture (un peu plus longue)
    
    // CORRECTION: Calculer l'angle basé sur le MOUVEMENT RÉEL (pas la cible)
    // Utiliser la différence entre position actuelle et précédente
    float move_dx = v->x - v->last_x;
    float move_dy = v->y - v->last_y;
    float move_dist = sqrtf(move_dx * move_dx + move_dy * move_dy);
    
    // Ne changer l'angle QUE si le véhicule bouge vraiment
    if(move_dist > 0.01f) {
        // Déterminer la direction dominante
        if(fabsf(move_dx) > fabsf(move_dy) * 2.0f) {
            // Mouvement CLAIREMENT horizontal
            v->target_angle = (move_dx > 0) ? 90.0f : 270.0f;
        } else if(fabsf(move_dy) > fabsf(move_dx) * 2.0f) {
            // Mouvement CLAIREMENT vertical
            v->target_angle = (move_dy > 0) ? 180.0f : 0.0f;
        }
        // Si diagonal ou ambigu, garder l'angle actuel (pas de rotation)
    }
    
    // Si garé, face vers le haut
    if(v->etat == GARE) {
        v->target_angle = 0.0f;
    }
    
    // Rotation PROGRESSIVE vers l'angle cible
    float angle_diff = v->target_angle - v->current_angle;
    
    // Gérer le wrap-around (ex: 350° -> 10°)
    if(angle_diff > 180.0f) angle_diff -= 360.0f;
    if(angle_diff < -180.0f) angle_diff += 360.0f;
    
    // Vitesse de rotation (degrés par frame) - rotation douce
    float rotation_speed = 5.0f;
    if(fabsf(angle_diff) > rotation_speed) {
        v->current_angle += (angle_diff > 0) ? rotation_speed : -rotation_speed;
    } else {
        v->current_angle = v->target_angle;
    }
    
    // Normaliser l'angle entre 0 et 360
    while(v->current_angle < 0) v->current_angle += 360.0f;
    while(v->current_angle >= 360.0f) v->current_angle -= 360.0f;
    
    // Obtenir le sprite approprié
    int sprite_idx = v->sprite_index % NUM_CAR_SPRITES;
    SDL_Texture *sprite = car_sprites[sprite_idx];
    
    if(sprite) {
        // Ombre sous la voiture
        SDL_SetRenderDrawColor(ren, 20, 20, 20, 80);
        SDL_Rect shadow = {px + 3, py + 5, car_w, car_h - 6};
        SDL_RenderFillRect(ren, &shadow);
        
        // Dessiner le sprite avec rotation progressive
        SDL_Rect dest = {px - 2, py - 4, car_w + 4, car_h};
        SDL_Point center = {(car_w + 4) / 2, car_h / 2};
        
        SDL_RenderCopyEx(ren, sprite, NULL, &dest, (double)v->current_angle, &center, SDL_FLIP_NONE);
        
        // Véhicule manuel = contour doré brillant
        if(v->est_manuel) {
            SDL_SetRenderDrawColor(ren, 255, 215, 0, 255);
            SDL_Rect border1 = {px - 3, py - 5, car_w + 6, car_h + 2};
            SDL_RenderDrawRect(ren, &border1);
            SDL_SetRenderDrawColor(ren, 255, 180, 0, 255);
            SDL_Rect border2 = {px - 4, py - 6, car_w + 8, car_h + 4};
            SDL_RenderDrawRect(ren, &border2);
        }
    } else {
        // Fallback: dessiner un rectangle coloré simple
        SDL_SetRenderDrawColor(ren, v->couleur.r, v->couleur.g, v->couleur.b, 255);
        SDL_Rect fallback = {px, py, car_w, car_h - 8};
        SDL_RenderFillRect(ren, &fallback);
    }

    // ===== MESSAGE SI PRÉSENT =====
    if(v->message[0] != '\0' && v->message_timer > 0) {
        draw_text(ren, px - 10, py - 28, v->message, 0);
    }
    
    // ===== INDICATEUR D'ÉTAT (plus visible) =====
    int ind_x = px + car_w - 8;
    int ind_y = py + car_h - 12;
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 200);
    SDL_Rect ind_bg = {ind_x - 1, ind_y - 1, 10, 10};
    SDL_RenderFillRect(ren, &ind_bg);
    
    switch(v->etat) {
        case GARE: SDL_SetRenderDrawColor(ren, 50, 220, 50, 255); break;
        case ATTENTE_PAIEMENT: SDL_SetRenderDrawColor(ren, 255, 220, 0, 255); break;
        case EN_ATTENTE_EXT: SDL_SetRenderDrawColor(ren, 255, 140, 0, 255); break;
        case FILE_ATTENTE_SORTIE: SDL_SetRenderDrawColor(ren, 255, 80, 150, 255); break;
        case RECHERCHE_PLACE: SDL_SetRenderDrawColor(ren, 255, 165, 0, 255); break;
        default: SDL_SetRenderDrawColor(ren, 80, 140, 220, 255);
    }
    SDL_Rect indicator = {ind_x, ind_y, 8, 8};
    SDL_RenderFillRect(ren, &indicator);
}

// Fonction pour dessiner un arbre décoratif
void draw_tree(SDL_Renderer *ren, int x, int y) {
    int px = x * TILE_SIZE;
    int py = y * TILE_SIZE;
    int s = TILE_SIZE;
    
    // Ombre
    SDL_SetRenderDrawColor(ren, 30, 50, 30, 80);
    SDL_Rect shadow = {px + 4, py + s - 6, s - 6, 6};
    SDL_RenderFillRect(ren, &shadow);
    
    // Tronc
    SDL_SetRenderDrawColor(ren, 101, 67, 33, 255); // Marron
    SDL_Rect trunk = {px + s/2 - 2, py + s/2, 5, s/2};
    SDL_RenderFillRect(ren, &trunk);
    
    // Feuillage (plusieurs cercles simulés)
    SDL_SetRenderDrawColor(ren, 34, 120, 34, 255); // Vert forêt
    SDL_Rect leaves1 = {px + 2, py + 2, s - 4, s/2 + 2};
    SDL_RenderFillRect(ren, &leaves1);
    
    SDL_SetRenderDrawColor(ren, 50, 150, 50, 255); // Vert plus clair
    SDL_Rect leaves2 = {px + 4, py + 4, s - 8, s/3};
    SDL_RenderFillRect(ren, &leaves2);
    
    // Reflet
    SDL_SetRenderDrawColor(ren, 80, 180, 80, 150);
    SDL_Rect highlight = {px + 5, py + 3, 4, 4};
    SDL_RenderFillRect(ren, &highlight);
}

// Fonction pour dessiner toute la map de manière professionnelle
void draw_beautiful_map(SDL_Renderer *ren, PLACE places[], int nb_places) {
    // 1. FOND HERBE avec motif
    for(int y = 0; y < MAP_H; y++) {
        for(int x = 0; x < MAP_W; x++) {
            int px = x * TILE_SIZE;
            int py = y * TILE_SIZE;
            
            // Herbe avec variation de couleur
            if(grille[y][x] == 0) {
                // Alternance de verts pour texture
                int shade = ((x + y) % 3);
                if(shade == 0) {
                    SDL_SetRenderDrawColor(ren, 74, 124, 89, 255);
                } else if(shade == 1) {
                    SDL_SetRenderDrawColor(ren, 64, 114, 79, 255);
                } else {
                    SDL_SetRenderDrawColor(ren, 84, 134, 99, 255);
                }
                SDL_Rect grass = {px, py, TILE_SIZE, TILE_SIZE};
                SDL_RenderFillRect(ren, &grass);
                
                // Petits brins d'herbe décoratifs
                if((x * 7 + y * 13) % 11 == 0) {
                    SDL_SetRenderDrawColor(ren, 50, 100, 60, 180);
                    SDL_RenderDrawLine(ren, px + 5, py + TILE_SIZE - 2, px + 7, py + TILE_SIZE - 6);
                    SDL_RenderDrawLine(ren, px + 12, py + TILE_SIZE - 3, px + 14, py + TILE_SIZE - 7);
                }
            }
            // Route/Asphalte
            else if(grille[y][x] == 1) {
                // Asphalte gris foncé
                SDL_SetRenderDrawColor(ren, 58, 61, 64, 255);
                SDL_Rect road = {px, py, TILE_SIZE, TILE_SIZE};
                SDL_RenderFillRect(ren, &road);
                
                // Texture asphalte (petits points)
                if((x + y) % 4 == 0) {
                    SDL_SetRenderDrawColor(ren, 70, 73, 76, 255);
                    SDL_Rect texture = {px + 3, py + 3, 2, 2};
                    SDL_RenderFillRect(ren, &texture);
                }
            }
            // Place de parking
            else if(grille[y][x] == 2) {
                // Fond asphalte
                SDL_SetRenderDrawColor(ren, 55, 58, 61, 255);
                SDL_Rect slot_bg = {px, py, TILE_SIZE, TILE_SIZE};
                SDL_RenderFillRect(ren, &slot_bg);
            }
            // Trottoir
            else if(grille[y][x] == 3) {
                SDL_SetRenderDrawColor(ren, 160, 160, 160, 255);
                SDL_Rect sidewalk = {px, py, TILE_SIZE, TILE_SIZE};
                SDL_RenderFillRect(ren, &sidewalk);
                
                // Bordure
                SDL_SetRenderDrawColor(ren, 120, 120, 120, 255);
                SDL_Rect curb = {px, py + TILE_SIZE - 2, TILE_SIZE, 2};
                SDL_RenderFillRect(ren, &curb);
            }
        }
    }
    
    // 2. LIGNES DE MARQUAGE pour les allées principales
    SDL_SetRenderDrawColor(ren, 245, 245, 220, 200); // Beige/jaune clair
    int road_y = MAP_H / 2;
    
    // Ligne centrale de la route principale (pointillée)
    for(int x = 0; x < MAP_W; x += 3) {
        if(grille[road_y][x] == 1) {
            SDL_Rect dash = {x * TILE_SIZE + 4, road_y * TILE_SIZE - 1, TILE_SIZE * 2, 2};
            SDL_RenderFillRect(ren, &dash);
        }
    }
    
    // 3. DESSINER LES ARBRES du décor
    for(int y = 0; y < MAP_H; y++) {
        for(int x = 0; x < MAP_W; x++) {
            if(decor[y][x] == 5) {
                draw_tree(ren, x, y);
            }
        }
    }
    
    // 4. DESSINER LES PLACES avec marquages blancs style parking réel
    for(int i = 0; i < nb_places; i++) {
        PLACE p = places[i];
        int px = p.x * TILE_SIZE;
        int py = p.y * TILE_SIZE;
        
        // Lignes de marquage blanches (style image de parking)
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        
        // Ligne verticale gauche
        SDL_Rect left_line = {px - 1, py, 2, TILE_SIZE + 4};
        SDL_RenderFillRect(ren, &left_line);
        
        // Ligne verticale droite  
        SDL_Rect right_line = {px + TILE_SIZE - 1, py, 2, TILE_SIZE + 4};
        SDL_RenderFillRect(ren, &right_line);
        
        // Indicateur de couleur VISIBLE selon l'état
        if(p.occupee) {
            // Rouge occupé (voiture garée)
            SDL_SetRenderDrawColor(ren, 220, 60, 60, 180);
            SDL_Rect occ = {px + 2, py + 2, TILE_SIZE - 4, TILE_SIZE};
            SDL_RenderFillRect(ren, &occ);
        } else if(p.reservee) {
            // ORANGE RÉSERVÉ (voiture en route) - bien visible!
            SDL_SetRenderDrawColor(ren, 255, 165, 0, 200);
            SDL_Rect res = {px + 2, py + 2, TILE_SIZE - 4, TILE_SIZE};
            SDL_RenderFillRect(ren, &res);
            // Bordure orange plus foncée
            SDL_SetRenderDrawColor(ren, 255, 120, 0, 255);
            SDL_Rect res_border = {px + 2, py + 2, TILE_SIZE - 4, TILE_SIZE};
            SDL_RenderDrawRect(ren, &res_border);
        } else {
            // Vert libre (discret)
            SDL_SetRenderDrawColor(ren, 46, 180, 90, 100);
            SDL_Rect libre = {px + 2, py + 2, TILE_SIZE - 4, TILE_SIZE};
            SDL_RenderFillRect(ren, &libre);
        }
    }
    
    // 5. ZONE D'ENTRÉE avec panneau
    int entry_x = 0;
    int entry_y = road_y;
    
    // Panneau "ENTRÉE"
    SDL_SetRenderDrawColor(ren, 41, 128, 185, 255); // Bleu
    SDL_Rect entry_sign = {entry_x * TILE_SIZE, (entry_y - 2) * TILE_SIZE, TILE_SIZE * 3, TILE_SIZE};
    SDL_RenderFillRect(ren, &entry_sign);
    draw_text(ren, entry_x * TILE_SIZE + 8, (entry_y - 2) * TILE_SIZE + 4, "ENTREE", 0);
    
    // Flèches directionnelles sur la route d'entrée
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 200);
    for(int ax = 4; ax < 10; ax += 3) {
        // Flèche vers la droite
        SDL_RenderDrawLine(ren, ax * TILE_SIZE, entry_y * TILE_SIZE + TILE_SIZE/2, 
                          ax * TILE_SIZE + 10, entry_y * TILE_SIZE + TILE_SIZE/2);
        SDL_RenderDrawLine(ren, ax * TILE_SIZE + 8, entry_y * TILE_SIZE + TILE_SIZE/2 - 4, 
                          ax * TILE_SIZE + 12, entry_y * TILE_SIZE + TILE_SIZE/2);
        SDL_RenderDrawLine(ren, ax * TILE_SIZE + 8, entry_y * TILE_SIZE + TILE_SIZE/2 + 4, 
                          ax * TILE_SIZE + 12, entry_y * TILE_SIZE + TILE_SIZE/2);
    }
    
    // 6. ZONE DE SORTIE avec panneau
    int exit_x = MAP_W - 4;
    
    // Panneau "SORTIE"
    SDL_SetRenderDrawColor(ren, 231, 76, 60, 255); // Rouge
    SDL_Rect exit_sign = {(exit_x) * TILE_SIZE, (entry_y - 2) * TILE_SIZE, TILE_SIZE * 3, TILE_SIZE};
    SDL_RenderFillRect(ren, &exit_sign);
    draw_text(ren, exit_x * TILE_SIZE + 8, (entry_y - 2) * TILE_SIZE + 4, "SORTIE", 0);
    
    // 7. BORNE DE PAIEMENT
    SDL_SetRenderDrawColor(ren, 243, 156, 18, 255); // Orange
    SDL_Rect payment = {(MAP_W - 5) * TILE_SIZE, (entry_y + 2) * TILE_SIZE, TILE_SIZE * 2, TILE_SIZE};
    SDL_RenderFillRect(ren, &payment);
    SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
    SDL_Rect screen = {(MAP_W - 5) * TILE_SIZE + 4, (entry_y + 2) * TILE_SIZE + 4, TILE_SIZE * 2 - 8, TILE_SIZE - 8};
    SDL_RenderFillRect(ren, &screen);
    draw_text(ren, (MAP_W - 5) * TILE_SIZE + 6, (entry_y + 2) * TILE_SIZE + 5, "CAISSE", 0);
    
    // 8. SYMBOLE P au centre du parking
    int center_x = MAP_W / 2;
    int center_y = MAP_H / 2;
    if(grille[center_y - 3][center_x] == 1) {
        // Fond bleu du symbole P
        SDL_SetRenderDrawColor(ren, 30, 100, 180, 200);
        SDL_Rect p_bg = {(center_x - 1) * TILE_SIZE, (center_y - 4) * TILE_SIZE, TILE_SIZE * 3, TILE_SIZE * 2};
        SDL_RenderFillRect(ren, &p_bg);
        // Bordure blanche
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        SDL_RenderDrawRect(ren, &p_bg);
        // Lettre P
        draw_text(ren, center_x * TILE_SIZE - 2, (center_y - 4) * TILE_SIZE + 2, "P", 0);
    }
}

void draw_place_status(SDL_Renderer *ren, PLACE p) {
    int px = p.x * TILE_SIZE;
    int py = p.y * TILE_SIZE;
    
    // Cadre blanc
    set_color_hex(ren, 0xFFFFFF, 255);
    SDL_Rect frame = {px, py, TILE_SIZE-2, TILE_SIZE-2};
    SDL_RenderDrawRect(ren, &frame);
    
    // Intérieur coloré selon l'état
    if(p.occupee) {
        set_color_hex(ren, COLOR_SLOT_OCC, 180); // Rouge occupé
    } else if(p.reservee) {
        set_color_hex(ren, 0xFFA500, 180); // Orange réservé
    } else {
        set_color_hex(ren, COLOR_SLOT, 180); // Vert libre
    }
    
    SDL_Rect interior = {px+2, py+2, TILE_SIZE-6, TILE_SIZE-6};
    SDL_RenderFillRect(ren, &interior);
}

int main() {
    srand(time(NULL));
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
    TTF_Init();
    
    // Initialisation audio
    sound_init(&sounds);
    
    // jouer la musique du menu au demarrage
    sound_play_menu_music(&sounds);
    sound_set_volume(64); // Volume à 50%
    
    // Chargement police
    font = TTF_OpenFont(FONT_PATH, 14);
    if(!font) {
        font = TTF_OpenFont("/usr/share/fonts/truetype/freefont/FreeSansBold.ttf", 14);
        if(!font) font = TTF_OpenFont("arial.ttf", 14);
    }
    
    // Création fenêtre
    SDL_Window *win = SDL_CreateWindow(
        "ESIEA Parking Simulator - Mode: FLUIDE", 
        SDL_WINDOWPOS_CENTERED, 
        SDL_WINDOWPOS_CENTERED, 
        SCREEN_W, 
        SCREEN_H, 
        SDL_WINDOW_SHOWN
    );
    
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    
    // Charger les sprites de voitures PNG
    if(!load_car_sprites(ren)) {
        printf("⚠️ Certains sprites n'ont pas pu être chargés, utilisation du fallback\n");
    }
    
    // Initialisation structures
    PLACE places[500];
    int nb_places = 0;
    VEHICULE *liste = NULL;
    STATS stats = {0.0, 0, 0, 0, 0, 0, 0};
    int mode_charge = 0;
    int game_state = 0; // 0 = Menu, 1 = Jeu Auto, 2 = Mode Bonus Manuel
    int last_barrier_state_in = 0;  // Pour détecter ouverture barrière
    int last_barrier_state_out = 0;
    int last_game_state = -1; // Pour détecter changement d'état
    
    init_map(places, &nb_places);
    int running = 1;
    Uint32 last_spawn = 0;
    
    // Créer le dossier music s'il n'existe pas
    system("mkdir -p music");
    
    // Lancer la musique du menu
    sound_set_music_volume(48); // Volume musique à 37%
    sound_play_menu_music(&sounds);
    
    // Boucle principale
    while(running) {
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if(e.type == SDL_QUIT) running = 0;
            
            if(e.type == SDL_KEYDOWN) {
                if(game_state == 0) {
                    // Menu
                    if(e.key.keysym.sym == SDLK_1) { 
                        sound_play(sounds.menu_click);
                        mode_charge = 0; 
                        game_state = 1;
                        sound_stop_music();
                        sound_play_game_music(&sounds);
                        SDL_SetWindowTitle(win, "ESIEA Parking Simulator - Mode: FLUIDE");
                    }
                    if(e.key.keysym.sym == SDLK_2) { 
                        sound_play(sounds.menu_click);
                        mode_charge = 1; 
                        game_state = 1;
                        sound_stop_music();
                        sound_play_game_music(&sounds);
                        SDL_SetWindowTitle(win, "ESIEA Parking Simulator - Mode: SURCHARGE");
                    }
                    if(e.key.keysym.sym == SDLK_3) {
                        sound_play(sounds.menu_click);
                        mode_charge = 0;
                        game_state = 2;
                        sound_stop_music();
                        sound_play_game_music(&sounds);
                        SDL_SetWindowTitle(win, "ESIEA Parking Simulator - Mode: BONUS MANUEL");
                        // Créer le premier véhicule manuel
                        spawn_car_manuel(&liste);
                        sound_play(sounds.car_enter);
                    }
                    if(e.key.keysym.sym == SDLK_ESCAPE) running = 0;
                } else if(game_state == 2) {
                    // Mode Bonus Manuel - Contrôles
                    VEHICULE *v_manuel = trouver_vehicule_manuel(liste);
                    
                    if(e.key.keysym.sym == SDLK_ESCAPE) {
                        sound_play(sounds.menu_click);
                        // Retour menu et nettoyage
                        VEHICULE *v = liste;
                        while(v) {
                            VEHICULE *next = v->next;
                            free(v);
                            v = next;
                        }
                        liste = NULL;
                        stats.recette_totale = 0;
                        stats.vehicules_sortis = 0;
                        for(int i = 0; i < nb_places; i++) {
                            places[i].occupee = 0;
                            places[i].reservee = 0;
                            places[i].id_vehicule = 0;
                        }
                        game_state = 0;
                        sound_stop_music();
                        sound_play_menu_music(&sounds);
                    }
                    
                    // Klaxon avec H
                    if(e.key.keysym.sym == SDLK_h && v_manuel) {
                        sound_play(sounds.horn);
                    }
                    
                    // Contrôles directionnels
                    if(v_manuel) {
                        if(e.key.keysym.sym == SDLK_UP || e.key.keysym.sym == SDLK_KP_8) {
                            deplacer_manuel(v_manuel, 0, liste); // Haut
                        }
                        if(e.key.keysym.sym == SDLK_DOWN || e.key.keysym.sym == SDLK_KP_2) {
                            deplacer_manuel(v_manuel, 1, liste); // Bas
                        }
                        if(e.key.keysym.sym == SDLK_LEFT || e.key.keysym.sym == SDLK_KP_4) {
                            deplacer_manuel(v_manuel, 2, liste); // Gauche
                        }
                        if(e.key.keysym.sym == SDLK_RIGHT || e.key.keysym.sym == SDLK_KP_6) {
                            deplacer_manuel(v_manuel, 3, liste); // Droite
                        }
                    } else {
                        // Pas de véhicule manuel, en créer un nouveau
                        if(e.key.keysym.sym == SDLK_SPACE) {
                            spawn_car_manuel(&liste);
                            sound_play(sounds.car_enter);
                        }
                    }
                } else {
                    // En jeu automatique
                    if(e.key.keysym.sym == SDLK_ESCAPE) {
                        sound_play(sounds.menu_click);
                        game_state = 0;
                    }
                    if(e.key.keysym.sym == SDLK_SPACE) {
                        int places_occupees = 0;
                        for(int i = 0; i < nb_places; i++) {
                            if(places[i].occupee) places_occupees++;
                        }
                        spawn_car(&liste, mode_charge, places_occupees, nb_places);
                    }
                    if(e.key.keysym.sym == SDLK_r) {
                        sound_play(sounds.menu_click);
                        VEHICULE *v = liste;
                        while(v) {
                            VEHICULE *next = v->next;
                            free(v);
                            v = next;
                        }
                        liste = NULL;
                        stats.recette_totale = 0;
                        stats.vehicules_total = 0;
                        stats.vehicules_sortis = 0;
                        stats.file_attente_sortie = 0;
                        
                        for(int i = 0; i < nb_places; i++) {
                            places[i].occupee = 0;
                            places[i].reservee = 0;
                            places[i].id_vehicule = 0;
                        }
                    }
                }
            }
        }
        
        // Gestion de la musique selon l'état du jeu
        if(game_state != last_game_state) {
            if(game_state == 0) {
                // Retour au menu
                sound_play_menu_music(&sounds);
            } else if(game_state == 1 || game_state == 2) {
                // Entrée en jeu
                sound_play_game_music(&sounds);
            }
            last_game_state = game_state;
        }
        
        // Sons des barrières (en dehors des événements clavier)
        if(game_state == 1 || game_state == 2) {
            // Son d'ouverture de barrière entrée
            if(b_entree.est_ouverte && !last_barrier_state_in) {
                sound_play(sounds.barrier);
            }
            last_barrier_state_in = b_entree.est_ouverte;
            
            // Son d'ouverture de barrière sortie
            if(b_sortie.est_ouverte && !last_barrier_state_out) {
                sound_play(sounds.barrier);
            }
            last_barrier_state_out = b_sortie.est_ouverte;
        }

        // Rendu
        set_color_hex(ren, 0x000000, 255);
        SDL_RenderClear(ren);

        if(game_state == 0) {
            // --- ÉCRAN MENU ---
            set_color_hex(ren, 0x2C3E50, 255);
            SDL_RenderClear(ren);
            
            draw_text(ren, SCREEN_W/2 - 200, 80, "=== SIMULATEUR DE PARKING ESIEA ===", 1);
            draw_text(ren, SCREEN_W/2 - 180, 140, "CHOISISSEZ VOTRE MODE DE SIMULATION :", 1);
            
            draw_text(ren, SCREEN_W/2 - 150, 190, "[1] MODE FLUIDE", 1);
            draw_text(ren, SCREEN_W/2 - 130, 215, "    - Circulation calme et fluide", 1);
            draw_text(ren, SCREEN_W/2 - 130, 235, "    - Maximum 50% d'occupation", 1);
            
            draw_text(ren, SCREEN_W/2 - 150, 280, "[2] MODE SURCHARGE", 1);
            draw_text(ren, SCREEN_W/2 - 130, 305, "    - Circulation dense", 1);
            draw_text(ren, SCREEN_W/2 - 130, 325, "    - Objectif 80% d'occupation", 1);
            
            draw_text(ren, SCREEN_W/2 - 150, 370, "[3] MODE BONUS - CONDUITE MANUELLE", 1);
            draw_text(ren, SCREEN_W/2 - 130, 395, "    - Controlez votre vehicule!", 1);
            draw_text(ren, SCREEN_W/2 - 130, 415, "    - Fleches directionnelles pour bouger", 1);
            draw_text(ren, SCREEN_W/2 - 130, 435, "    - Garez-vous sur une place verte", 1);
            draw_text(ren, SCREEN_W/2 - 130, 455, "    - Payez a la sortie selon le temps", 1);
            
            draw_text(ren, SCREEN_W/2 - 150, 500, "[ESC] Quitter", 1);
            
           
        } 
        else if(game_state == 1) {
            // --- ÉCRAN JEU AUTOMATIQUE ---
            set_color_hex(ren, COLOR_GRASS, 255);
            SDL_RenderClear(ren);
            
            // Logique du jeu
            Uint32 current_time = SDL_GetTicks();
            
            // Calculer places occupées
            int places_occupees_compteur = 0;
            for(int i = 0; i < nb_places; i++) {
                if(places[i].occupee) places_occupees_compteur++;
            }
            
            // Spawn automatique adapté au mode
            int spawn_interval;
            if(mode_charge) {
                // En mode surchargé : spawn PLUS RAPIDE pour plus de circulation
                float taux = (float)places_occupees_compteur / nb_places * 100;
                if(taux < 50.0f) {
                    spawn_interval = 400;  // Plus rapide
                } else if(taux < 70.0f) {
                    spawn_interval = 600;  // Plus rapide
                } else if(taux < 85.0f) {
                    spawn_interval = 800;  // Plus rapide
                } else {
                    spawn_interval = 1500; // Ralentir quand proche du max
                }
            } else {
                // Mode fluide : spawn lent et régulier
                float taux = (float)places_occupees_compteur / nb_places * 100;
                if(taux < 30.0f) {
                    spawn_interval = 1200;
                } else if(taux < 45.0f) {
                    spawn_interval = 1800;
                } else {
                    spawn_interval = 2500;
                }
            }
            
            if((int)(current_time - last_spawn) > spawn_interval) {
                spawn_car(&liste, mode_charge, places_occupees_compteur, nb_places);
                last_spawn = current_time;
            }
            
            // Mettre à jour la logique
            update_logic(&liste, places, nb_places, &stats, mode_charge);
            
            // Dessiner la belle carte
            draw_beautiful_map(ren, places, nb_places);
            
            // Barrières et bornes
            draw_detailed_gate(ren, 3, MAP_H/2, b_entree.est_ouverte);
            draw_detailed_gate(ren, MAP_W - 3, MAP_H/2, b_sortie.est_ouverte);
            
            // Voitures
            VEHICULE *v = liste;
            int voiture_count = 0;
            while(v) {
                draw_detailed_car(ren, v);
                voiture_count++;
                v = v->next;
            }
            
            // Debug : afficher le nombre de voitures visibles
            if(voiture_count > 0) {
                char debug[64];
                snprintf(debug, sizeof(debug), "Voitures visibles: %d", voiture_count);
                draw_text(ren, SCREEN_W - 200, 70, debug, 1);
            }
            
            // Interface (HUD)
            float taux_occupation_pourcent = 0;
            if(nb_places > 0) {
                taux_occupation_pourcent = (float)(stats.voitures_garees + stats.places_reservees) / nb_places * 100;
            }
            
            char hud[256];
            snprintf(hud, sizeof(hud), 
                    "%s | Recette: %.2f EUR | Places: %d/%d (Libres: %d) | Vehicules: %d | File sortie: %d",
                    mode_charge ? "MODE: SURCHARGE" : "MODE: FLUIDE",
                    stats.recette_totale,
                    nb_places - stats.places_libres,
                    nb_places,
                    stats.places_libres,
                    stats.vehicules_total,
                    stats.file_attente_sortie);
            
            // Fond HUD
            set_color_hex(ren, 0x2C3E50, 220);
            SDL_Rect hud_bg = {0, 0, SCREEN_W, 30};
            SDL_RenderFillRect(ren, &hud_bg);
            
            draw_text(ren, 10, 5, hud, 1);
            
            // Barre de taux d'occupation
            int bar_width = 300;
            int bar_x = SCREEN_W - bar_width - 20;
            int bar_y = 40;
            
            set_color_hex(ren, 0x34495E, 255);
            SDL_Rect bar_bg = {bar_x, bar_y, bar_width, 20};
            SDL_RenderFillRect(ren, &bar_bg);
            
            int fill = (int)(bar_width * taux_occupation_pourcent / 100);
            if(taux_occupation_pourcent < 50) set_color_hex(ren, 0x27AE60, 255);
            else if(taux_occupation_pourcent < 75) set_color_hex(ren, 0xF39C12, 255);
            else set_color_hex(ren, 0xE74C3C, 255);
            
            SDL_Rect bar_fill = {bar_x, bar_y, fill, 20};
            SDL_RenderFillRect(ren, &bar_fill);
            
            char bar_text[32];
            snprintf(bar_text, sizeof(bar_text), "Occupation: %.1f%%", taux_occupation_pourcent);
            draw_text(ren, bar_x + 10, bar_y + 2, bar_text, 1);
            
            // Contrôles
            draw_text(ren, 10, SCREEN_H - 60, "[ESC] Menu | [ESPACE] Ajouter voiture | [R] Reset", 1);
            
            char mode_info[128];
            snprintf(mode_info, sizeof(mode_info), 
                    "Mode %s: %s", 
                    mode_charge ? "SURCHARGE" : "FLUIDE",
                    mode_charge ? "Parking maintenu a 80%+ d'occupation" : "Parking calme, max 50% occupation");
            draw_text(ren, 10, SCREEN_H - 30, mode_info, 1);
            
            // Alertes
            if(mode_charge && taux_occupation_pourcent > 80.0f) {
                set_color_hex(ren, 0xE74C3C, 200);
                SDL_Rect alert_bg = {SCREEN_W/2 - 150, 70, 300, 30};
                SDL_RenderFillRect(ren, &alert_bg);
                char alert_msg[64];
                snprintf(alert_msg, sizeof(alert_msg), "PARKING CHARGE (%.0f%%)", taux_occupation_pourcent);
                draw_text(ren, SCREEN_W/2 - 100, 75, alert_msg, 1);
            }
            
            if(stats.file_attente_sortie > 3) {
                set_color_hex(ren, 0xF39C12, 200);
                SDL_Rect queue_bg = {SCREEN_W/2 - 150, 110, 300, 30};
                SDL_RenderFillRect(ren, &queue_bg);
                char queue_msg[64];
                snprintf(queue_msg, sizeof(queue_msg), "File sortie: %d vehicules", stats.file_attente_sortie);
                draw_text(ren, SCREEN_W/2 - 100, 115, queue_msg, 1);
            }
        }
        else if(game_state == 2) {
            // --- MODE BONUS MANUEL ---
            // Utiliser draw_beautiful_map pour le même rendu que les autres modes
            draw_beautiful_map(ren, places, nb_places);
            
            // Mettre à jour le véhicule manuel
            VEHICULE *v_manuel = trouver_vehicule_manuel(liste);
            if(v_manuel) {
                update_logic_manuel(v_manuel, places, nb_places, &stats);
                
                // Si le véhicule est parti, permettre d'en créer un nouveau
                if(v_manuel->etat == PARTI) {
                    // Supprimer le véhicule parti
                    VEHICULE *prev_v = NULL;
                    VEHICULE *curr = liste;
                    while(curr) {
                        if(curr == v_manuel) {
                            if(prev_v) prev_v->next = curr->next;
                            else liste = curr->next;
                            free(curr);
                            break;
                        }
                        prev_v = curr;
                        curr = curr->next;
                    }
                }
            }
            
            // Barrières aux bonnes positions (adaptées à MAP_W)
            draw_detailed_gate(ren, b_entree.x, b_entree.y, b_entree.est_ouverte);
            draw_detailed_gate(ren, b_sortie.x, b_sortie.y, b_sortie.est_ouverte);
            
            // Panneau ENTREE (à gauche)
            set_color_hex(ren, 0x3498DB, 255);
            SDL_Rect entree_bg = {0, (MAP_H/2 - 1) * TILE_SIZE - 5, 70, 25};
            SDL_RenderFillRect(ren, &entree_bg);
            draw_text(ren, 5, (MAP_H/2 - 1) * TILE_SIZE, "ENTREE", 1);
            
            // Panneau SORTIE + CAISSE (à droite)
            int sortie_x = (MAP_W - 3) * TILE_SIZE;
            set_color_hex(ren, 0xE74C3C, 255);
            SDL_Rect sortie_bg = {sortie_x, (MAP_H/2 - 1) * TILE_SIZE - 5, 70, 25};
            SDL_RenderFillRect(ren, &sortie_bg);
            draw_text(ren, sortie_x + 5, (MAP_H/2 - 1) * TILE_SIZE, "SORTIE", 1);
            
            // Borne de paiement (juste avant la sortie)
            int borne_x = (MAP_W - 5) * TILE_SIZE;
            set_color_hex(ren, 0xF39C12, 255);
            SDL_Rect caisse_bg = {borne_x, (MAP_H/2 + 1) * TILE_SIZE, 60, 25};
            SDL_RenderFillRect(ren, &caisse_bg);
            draw_text(ren, borne_x + 5, (MAP_H/2 + 1) * TILE_SIZE + 3, "CAISSE", 1);
            
            // Message d'accueil à l'entrée
            draw_text(ren, b_entree.x * TILE_SIZE, (MAP_H/2 - 2) * TILE_SIZE, "BONJOUR, PRENEZ VOTRE TICKET!", 0);
            
            // Dessiner le véhicule manuel
            v_manuel = trouver_vehicule_manuel(liste);
            if(v_manuel) {
                draw_detailed_car(ren, v_manuel);
            }
            
            // HUD Mode Manuel
            char hud[256];
            snprintf(hud, sizeof(hud), 
                    "MODE BONUS MANUEL | Recette: %.2f EUR | Vehicules sortis: %d",
                    stats.recette_totale,
                    stats.vehicules_sortis);
            
            set_color_hex(ren, 0x8E44AD, 220); // Violet pour mode manuel
            SDL_Rect hud_bg = {0, 0, SCREEN_W, 30};
            SDL_RenderFillRect(ren, &hud_bg);
            draw_text(ren, 10, 5, hud, 1);
            
            // Instructions
            draw_text(ren, 10, SCREEN_H - 90, "=== CONTROLES ===", 1);
            draw_text(ren, 10, SCREEN_H - 70, "Fleches / Pave numerique: Deplacer | [H] Klaxon", 1);
            draw_text(ren, 10, SCREEN_H - 50, "Garez-vous sur une place VERTE, puis bougez pour sortir", 1);
            draw_text(ren, 10, SCREEN_H - 30, "[ESC] Menu | [ESPACE] Nouveau vehicule (si sorti)", 1);
            
            // Indicateur d'état du véhicule
            if(v_manuel) {
                char etat_msg[128];
                switch(v_manuel->etat) {
                    case EN_ATTENTE_EXT:
                    case ATTENTE_BARRIERE_IN:
                    case ENTREE_SAS:
                    case RECHERCHE_PLACE:
                        snprintf(etat_msg, sizeof(etat_msg), "Etat: CHERCHEZ UNE PLACE VERTE");
                        break;
                    case GARE:
                        snprintf(etat_msg, sizeof(etat_msg), "Etat: GARE! Bougez pour partir (%.1fs)", 
                                (SDL_GetTicks() - v_manuel->temps_entree) / 1000.0f);
                        break;
                    case VERS_SORTIE:
                    case FILE_ATTENTE_SORTIE:
                        snprintf(etat_msg, sizeof(etat_msg), "Etat: ALLEZ VERS LA BORNE PAIEMENT ->");
                        break;
                    case ATTENTE_PAIEMENT:
                        snprintf(etat_msg, sizeof(etat_msg), "Etat: PAIEMENT EN COURS... %.2f EUR", v_manuel->montant_a_payer);
                        break;
                    case SORTIE_SAS:
                        snprintf(etat_msg, sizeof(etat_msg), "Etat: SORTEZ DU PARKING ->");
                        break;
                    default:
                        snprintf(etat_msg, sizeof(etat_msg), "Etat: ---");
                }
                
                set_color_hex(ren, 0x2ECC71, 200);
                SDL_Rect etat_bg = {SCREEN_W/2 - 200, 40, 400, 25};
                SDL_RenderFillRect(ren, &etat_bg);
                draw_text(ren, SCREEN_W/2 - 180, 45, etat_msg, 1);
            } else {
                set_color_hex(ren, 0xE74C3C, 200);
                SDL_Rect no_car_bg = {SCREEN_W/2 - 150, 40, 300, 25};
                SDL_RenderFillRect(ren, &no_car_bg);
                draw_text(ren, SCREEN_W/2 - 130, 45, "Appuyez sur ESPACE pour un vehicule", 1);
            }
        }

        SDL_RenderPresent(ren);
        SDL_Delay(16); // ~60 FPS
    }

    // Nettoyage
    VEHICULE *v = liste;
    while(v) {
        VEHICULE *next = v->next;
        free(v);
        v = next;
    }
    
    sound_cleanup(&sounds);
    if(font) TTF_CloseFont(font);
    TTF_Quit();
    free_car_sprites();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    
    return 0;
}