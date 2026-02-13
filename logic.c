/*
 * logic.c - Logique du simulateur
 * Projet ESIEA - Marco
 * 
 * Ce fichier gere toute l'IA des vehicules:
 * - navigation vers les places
 * - gestion des files d'attente
 * - paiement et sortie
 */

#include "structs.h"
#include "sound.h"
#include <string.h>
#include <math.h>

extern SoundManager* get_sounds(void);
extern int grille[MAP_H][MAP_W];
extern BARRIERE b_entree;
extern BARRIERE b_sortie;

// positions importantes
#define BORNE_X (MAP_W - 5)
#define BORNE_Y (MAP_H / 2)
#define SORTIE_X (MAP_W - 2)
#define ROUTE_Y (MAP_H / 2)
#define TEMPS_PAIEMENT 120

// allees du parking
#define ALLEE_HAUT 7
#define ALLEE_BAS (MAP_H - 7)

// connecteurs verticaux
int connecteurs[] = {8, 18, 28, 38};
#define NB_CONN 4


// verifie si x est un connecteur
int est_connecteur(int x) {
   for(int i = 0; i < NB_CONN; i++) {
       if(abs(connecteurs[i] - x) <= 1) return 1;
   }
   return 0;
}

// trouve le connecteur le plus proche de target_x
int conn_proche(int tx) {
    int best = connecteurs[0];
    int min_d = abs(tx - connecteurs[0]);
    
    for(int i = 1; i < NB_CONN; i++) {
        int d = abs(tx - connecteurs[i]);
        if(d < min_d) {
            min_d = d;
            best = connecteurs[i];
        }
    }
    return best;
}


// detection collision avec autres vehicules
int check_collision(VEHICULE *me, float nx, float ny, VEHICULE *liste) {
    // limites de la carte
    if(nx < -1 || nx > MAP_W + 2) return 1;
    if(ny < 0 || ny >= MAP_H) return 1;
    
    VEHICULE *other = liste;
    while(other) {
        if(other != me && other->etat != PARTI && other->etat != RECYCLAGE) {
            float dx = nx - other->x;
            float dy = ny - other->y;
            float dist = sqrtf(dx*dx + dy*dy);
            
            // distance de securite selon l'etat
            float safe = 1.2f;
            
            if(me->etat != GARE && other->etat != GARE) safe = 1.0f;
            if(me->etat == SORTIE_SAS || other->etat == SORTIE_SAS) safe = 0.5f;
            if(other->etat == GARE) safe = 0.6f;
            if(me->etat == FILE_ATTENTE_SORTIE && other->etat == FILE_ATTENTE_SORTIE) 
                safe = 0.8f;
            
            if(dist < safe) return 1;
        }
        other = other->next;
    }
    return 0;
}


// verifie si borne occupee
int borne_occupee(VEHICULE *liste, VEHICULE *me) {
    VEHICULE *v = liste;
    while(v) {
        if(v != me && v->etat == ATTENTE_PAIEMENT) return 1;
        v = v->next;
    }
    return 0;
}


// trouve une place libre au hasard
int trouver_place_libre(PLACE places[], int nb) {
    int libres[500];
    int count = 0;
    
    for(int i = 0; i < nb; i++) {
        if(!places[i].occupee && !places[i].reservee) {
            libres[count++] = i;
        }
    }
    
    if(count == 0) return -1;
    return libres[rand() % count];
}


// deplace vers une cible
void deplacer_vers(VEHICULE *v, int tx, int ty, float speed, VEHICULE *liste) {
    float dx = tx - v->x;
    float dy = ty - v->y;
    float dist = sqrtf(dx*dx + dy*dy);
    
    if(dist > 0.1f) {
        float nx = v->x + (dx / dist) * speed;
        float ny = v->y + (dy / dist) * speed;
        
        if(!check_collision(v, nx, ny, liste)) {
            v->x = nx;
            v->y = ny;
        }
    }
    
    v->target_x = tx;
    v->target_y = ty;
}


// navigation vers une place
void naviguer_vers_place(VEHICULE *v, float speed, VEHICULE *liste, int px, int py) {
    int conn = conn_proche(px);
    
    // etapes de navigation
    switch(v->etape_navigation) {
    case 0:  // aller vers le connecteur sur la route principale
        if(fabsf(v->x - conn) < 0.5f) {
            v->etape_navigation = 1;
        } else {
            deplacer_vers(v, conn, ROUTE_Y, speed, liste);
        }
        break;
        
    case 1:  // monter/descendre vers la rangee
        if(fabsf(v->y - py) < 0.5f) {
            v->etape_navigation = 2;
        } else {
            deplacer_vers(v, conn, py, speed, liste);
        }
        break;
        
    case 2:  // aller vers la place
        deplacer_vers(v, px, py, speed, liste);
        break;
    }
}


// navigation vers sortie
void naviguer_vers_sortie(VEHICULE *v, float speed, VEHICULE *liste) {
    int conn = conn_proche((int)v->x);
    
    // d'abord rejoindre la route principale
    if(fabsf(v->y - ROUTE_Y) > 0.5f) {
        deplacer_vers(v, conn, ROUTE_Y, speed, liste);
    }
    // ensuite aller vers la borne
    else {
        deplacer_vers(v, BORNE_X - 2, ROUTE_Y, speed, liste);
    }
}


// spawn d'un nouveau vehicule
void spawn_car(VEHICULE **liste, int mode_charge, int occ, int total) {
    float taux = (float)occ / total * 100;
    
    // compter vehicules actifs
    int en_mvt = 0, a_entree = 0;
    VEHICULE *v = *liste;
    while(v) {
        if(v->etat != GARE && v->etat != PARTI && v->etat != ATTENTE_PAIEMENT)
            en_mvt++;
        if(v->x < 10) a_entree++;
        v = v->next;
    }
    
    // conditions selon le mode
    if(mode_charge) {
        // Mode surchargé: beaucoup de vehicules, collisions possibles
        if(a_entree >= 2) return;
        if(en_mvt >= 10) return;
        if(taux >= 90.0f) return;
        if(taux >= 80.0f && rand() % 3 != 0) return;
    } else {
        // Mode fluide: peu de vehicules, pas de collision possible
        // Max 1 vehicule a l'entree
        if(a_entree >= 1) return;
        // Max 3 vehicules en mouvement simultanement
        if(en_mvt >= 3) return;
        // Taux d'occupation max 40%
        if(taux >= 40.0f) return;
        // Spawn moins frequent
        if(rand() % 3 != 0) return;
    }
    
    // creer le vehicule
    VEHICULE *n = malloc(sizeof(VEHICULE));
    if(!n) return;
    
    n->id = 1000 + (rand() % 9000);
    n->x = 0.0f;
    n->y = (float)ROUTE_Y;
    n->target_x = 3;
    n->target_y = ROUTE_Y;
    n->etat = EN_ATTENTE_EXT;
    n->place_assigned = -1;
    n->position_file = -1;
    n->etape_navigation = 0;
    n->est_manuel = 0;
    n->sprite_index = rand() % NUM_CAR_SPRITES;
    n->current_angle = 90.0f;
    n->target_angle = 90.0f;
    
    // type aleatoire
    int r = rand() % 100;
    if(r < 5) n->type = TYPE_POLICE;
    else if(r < 25) n->type = TYPE_SPORT;
    else if(r < 55) n->type = TYPE_SUV;
    else n->type = TYPE_STANDARD;
    
    // couleur selon type
    switch(n->type) {
        case TYPE_POLICE:
            n->couleur = (SDL_Color){30, 60, 120, 255};
            break;
        case TYPE_SPORT:
            n->couleur = (SDL_Color){220, 50, 50, 255};
            break;
        case TYPE_SUV:
            n->couleur = (SDL_Color){60, 60, 60, 255};
            break;
        default:
            n->couleur = (SDL_Color){100, 100, 200, 255};
    }
    
    // duree de stationnement (plus court en fluide pour eviter accumulation)
    n->duree_totale = mode_charge ? (180 + rand() % 300) : (80 + rand() % 150);
    n->timer_stationnement = n->duree_totale;
    
    n->montant_a_payer = 0;
    n->temps_entree = 0;
    n->temps_sortie = 0;
    n->timer_paiement = 0;
    strcpy(n->message, "");
    n->message_timer = 0;
    n->panne_timer = 0;
    n->blocage_timer = 0;
    n->last_x = 0;
    n->last_y = (float)ROUTE_Y;
    
    n->next = *liste;
    *liste = n;
}


// spawn vehicule manuel (joueur)
void spawn_car_manuel(VEHICULE **liste) {
    VEHICULE *n = malloc(sizeof(VEHICULE));
    if(!n) return;
    
    n->id = 9000 + (rand() % 1000);
    n->x = 1.0f;
    n->y = (float)ROUTE_Y;
    n->target_x = (int)n->x;
    n->target_y = (int)n->y;
    n->etat = EN_ATTENTE_EXT;
    n->place_assigned = -1;
    n->position_file = -1;
    n->etape_navigation = 0;
    n->current_angle = 90.0f;
    n->target_angle = 90.0f;
    
    n->type = TYPE_SPORT;
    n->couleur = (SDL_Color){255, 200, 50, 255};  // jaune dore
    n->sprite_index = 3;  // voiture rouge
    n->est_manuel = 1;
    
    n->duree_totale = 999999;
    n->timer_stationnement = n->duree_totale;
    n->montant_a_payer = 0;
    n->temps_entree = SDL_GetTicks();
    n->temps_sortie = 0;
    n->timer_paiement = 0;
    strcpy(n->message, "Bienvenue!");
    n->message_timer = 120;
    n->panne_timer = 0;
    n->blocage_timer = 0;
    n->last_x = n->x;
    n->last_y = n->y;
    
    n->next = *liste;
    *liste = n;
}


// trouve le vehicule manuel
VEHICULE* trouver_vehicule_manuel(VEHICULE *liste) {
    while(liste) {
        if(liste->est_manuel && liste->etat != PARTI) return liste;
        liste = liste->next;
    }
    return NULL;
}


// verifie si le joueur est sur une place
int verifier_place_manuel(VEHICULE *v, PLACE places[], int nb) {
    for(int i = 0; i < nb; i++) {
        if(!places[i].occupee && !places[i].reservee) {
            float dx = fabsf(v->x - places[i].x);
            float dy = fabsf(v->y - places[i].y);
            if(dx < 0.5f && dy < 0.5f) return i;
        }
    }
    return -1;
}


// deplacement manuel (joueur)
void deplacer_manuel(VEHICULE *v, int dir, VEHICULE *liste) {
    if(!v || v->etat == ATTENTE_PAIEMENT) return;
    
    float speed = 0.15f;
    float nx = v->x, ny = v->y;
    
    switch(dir) {
        case 0: ny -= speed; break;  // haut
        case 1: ny += speed; break;  // bas
        case 2: nx -= speed; break;  // gauche
        case 3: nx += speed; break;  // droite
    }
    
    // verifier limites
    if(nx < 0) nx = 0;
    if(nx > MAP_W - 1) nx = MAP_W - 1;
    if(ny < 1) ny = 1;
    if(ny > MAP_H - 2) ny = MAP_H - 2;
    
    // verifier collision
    if(!check_collision(v, nx, ny, liste)) {
        v->x = nx;
        v->y = ny;
        v->target_x = (int)nx;
        v->target_y = (int)ny;
    }
}


// mise a jour logique principale
void update_logic(VEHICULE **liste, PLACE places[], int nb_places, STATS *stats, int mode_charge) {
    VEHICULE *v = *liste;
    VEHICULE *prev = NULL;
    
    // vitesse selon le mode
    float speed = mode_charge ? 0.12f : 0.08f;
    
    // calculer occupation
    int occ = 0;
    for(int i = 0; i < nb_places; i++) {
        if(places[i].occupee) occ++;
    }
    float taux = (float)occ / nb_places * 100;
    
    // reset stats
    stats->places_libres = 0;
    stats->places_reservees = 0;
    stats->vehicules_total = 0;
    stats->voitures_garees = 0;
    stats->file_attente_sortie = 0;
    
    // compter
    VEHICULE *tmp = *liste;
    while(tmp) {
        stats->vehicules_total++;
        if(tmp->etat == GARE) stats->voitures_garees++;
        if(tmp->etat == FILE_ATTENTE_SORTIE || tmp->etat == ATTENTE_PAIEMENT || tmp->etat == VERS_SORTIE)
            stats->file_attente_sortie++;
        tmp = tmp->next;
    }
    
    for(int i = 0; i < nb_places; i++) {
        if(!places[i].occupee && !places[i].reservee) stats->places_libres++;
        else if(places[i].reservee && !places[i].occupee) stats->places_reservees++;
    }
    
    // gestion barrieres
    if(b_entree.est_ouverte) {
        b_entree.timer++;
        if(b_entree.timer > 30) {
            b_entree.est_ouverte = 0;
            b_entree.timer = 0;
        }
    }
    if(b_sortie.est_ouverte) {
        b_sortie.timer++;
        if(b_sortie.timer > 35) {
            b_sortie.est_ouverte = 0;
            b_sortie.timer = 0;
        }
    }
    
    // boucle sur les vehicules
    while(v) {
        if(v->est_manuel) {
            prev = v;
            v = v->next;
            continue;
        }
        
        if(v->message_timer > 0) v->message_timer--;
        if(v->panne_timer > 0) v->panne_timer--;
        
        if(v->panne_timer > 0) {
            prev = v;
            v = v->next;
            continue;
        }
        
        // sauvegarder position avant mouvement
        float sx = v->x, sy = v->y;
        
        // detection blocage
        if(v->etat == RECHERCHE_PLACE || v->etat == VERS_SORTIE) {
            float mvt = fabsf(v->x - v->last_x) + fabsf(v->y - v->last_y);
            if(mvt < 0.01f) {
                v->blocage_timer++;
                if(v->blocage_timer > 300 && v->etat == RECHERCHE_PLACE && v->place_assigned != -1) {
                    // reassigner une place
                    places[v->place_assigned].reservee = 0;
                    int np = trouver_place_libre(places, nb_places);
                    if(np != -1) {
                        places[np].reservee = 1;
                        places[np].id_vehicule = v->id;
                        v->place_assigned = np;
                        v->target_x = places[np].x;
                        v->target_y = places[np].y;
                        v->etape_navigation = 0;
                    }
                    v->blocage_timer = 0;
                }
            } else {
                v->blocage_timer = 0;
            }
        }
        
        // machine a etats
        switch(v->etat) {
            case EN_ATTENTE_EXT: {
                float d = fabsf(v->x - v->target_x) + fabsf(v->y - v->target_y);
                if(d < 0.3f) {
                    int limite = mode_charge ? 85 : 55;
                    if(taux > limite) {
                        strcpy(v->message, "COMPLET");
                        v->message_timer = 60;
                        v->etat = PARTI;
                    } else {
                        v->etat = ATTENTE_BARRIERE_IN;
                        strcpy(v->message, "Ticket...");
                        v->message_timer = 80;
                        v->temps_entree = SDL_GetTicks();
                        
                        SoundManager *sm = get_sounds();
                        if(sm && sm->car_enter) sound_play(sm->car_enter);
                    }
                } else {
                    deplacer_vers(v, v->target_x, v->target_y, speed, *liste);
                }
                break;
            }
            
            case ATTENTE_BARRIERE_IN:
                if(!b_entree.est_ouverte) {
                    b_entree.est_ouverte = 1;
                    b_entree.timer = 0;
                    SoundManager *sm = get_sounds();
                    if(sm && sm->barrier) sound_play(sm->barrier);
                }
                if(b_entree.timer > 10) {
                    v->etat = ENTREE_SAS;
                    v->target_x = 7;
                    v->target_y = ROUTE_Y;
                }
                break;
                
            case ENTREE_SAS: {
                float d = fabsf(v->x - v->target_x) + fabsf(v->y - v->target_y);
                if(d < 0.3f) {
                    int idx = trouver_place_libre(places, nb_places);
                    if(idx != -1) {
                        places[idx].reservee = 1;
                        places[idx].id_vehicule = v->id;
                        v->place_assigned = idx;
                        v->target_x = places[idx].x;
                        v->target_y = places[idx].y;
                        v->etat = RECHERCHE_PLACE;
                        v->etape_navigation = 0;
                    } else {
                        v->etat = PARTI;
                        strcpy(v->message, "Pas de place!");
                        v->message_timer = 60;
                    }
                } else {
                    deplacer_vers(v, v->target_x, v->target_y, speed, *liste);
                }
                break;
            }
            
            case RECHERCHE_PLACE: {
                if(v->place_assigned == -1) {
                    v->etat = PARTI;
                    break;
                }
                int px = places[v->place_assigned].x;
                int py = places[v->place_assigned].y;
                float d = fabsf(v->x - px) + fabsf(v->y - py);
                
                if(d < 0.5f) {
                    v->x = px;
                    v->y = py;
                    places[v->place_assigned].occupee = 1;
                    places[v->place_assigned].reservee = 0;
                    v->etat = GARE;
                    strcpy(v->message, "");
                    
                    SoundManager *sm = get_sounds();
                    if(sm && sm->car_park) sound_play(sm->car_park);
                } else {
                    naviguer_vers_place(v, speed, *liste, px, py);
                }
                break;
            }
            
            case GARE:
                if(v->timer_stationnement > 0) {
                    v->timer_stationnement--;
                } else {
                    if(v->place_assigned != -1) {
                        places[v->place_assigned].occupee = 0;
                        places[v->place_assigned].reservee = 0;
                        places[v->place_assigned].id_vehicule = 0;
                    }
                    v->etat = VERS_SORTIE;
                    v->temps_sortie = SDL_GetTicks();
                    v->etape_navigation = 0;
                    
                    SoundManager *sm = get_sounds();
                    if(sm && sm->car_leave) sound_play(sm->car_leave);
                }
                break;
                
            case VERS_SORTIE: {
                float dx = fabsf(v->x - (BORNE_X - 2));
                float dy = fabsf(v->y - ROUTE_Y);
                if(dx < 0.5f && dy < 0.5f) {
                    if(!borne_occupee(*liste, v)) {
                        v->etat = FILE_ATTENTE_SORTIE;
                        v->target_x = BORNE_X;
                        v->target_y = ROUTE_Y;
                    }
                } else {
                    naviguer_vers_sortie(v, speed, *liste);
                }
                break;
            }
            
            case FILE_ATTENTE_SORTIE: {
                float d = fabsf(v->x - BORNE_X);
                if(d < 0.3f) {
                    v->etat = ATTENTE_PAIEMENT;
                    v->x = BORNE_X;
                    v->y = ROUTE_Y;
                    
                    float duree = (SDL_GetTicks() - v->temps_entree) / 1000.0f;
                    v->montant_a_payer = duree;
                    v->timer_paiement = TEMPS_PAIEMENT;
                    
                    SoundManager *sm = get_sounds();
                    if(sm && sm->payment) sound_play(sm->payment);
                    
                    char msg[64];
                    snprintf(msg, sizeof(msg), "%.2f EUR", v->montant_a_payer);
                    strcpy(v->message, msg);
                    v->message_timer = TEMPS_PAIEMENT;
                } else {
                    deplacer_vers(v, BORNE_X, ROUTE_Y, speed, *liste);
                }
                break;
            }
            
            case ATTENTE_PAIEMENT:
                if(v->timer_paiement > 0) {
                    v->timer_paiement--;
                    if(v->timer_paiement == TEMPS_PAIEMENT / 2) {
                        b_sortie.est_ouverte = 1;
                        b_sortie.timer = 0;
                        SoundManager *sm = get_sounds();
                        if(sm && sm->barrier) sound_play(sm->barrier);
                    }
                    if(v->timer_paiement < 40) {
                        strcpy(v->message, "Merci!");
                    }
                } else {
                    stats->recette_totale += v->montant_a_payer;
                    stats->vehicules_sortis++;
                    v->etat = SORTIE_SAS;
                    v->target_x = MAP_W + 5;
                    strcpy(v->message, "");
                    b_sortie.est_ouverte = 1;
                }
                break;
                
            case SORTIE_SAS:
                if(v->x > MAP_W + 2) {
                    v->etat = PARTI;
                } else {
                    v->x += speed * 2.5f;
                }
                break;
                
            case RECYCLAGE:
            case PARTI:
                break;
        }
        
        // sauvegarder pour calcul rotation
        v->last_x = sx;
        v->last_y = sy;
        
        // supprimer si parti
        if(v->etat == PARTI) {
            VEHICULE *tofree = v;
            if(prev) {
                prev->next = v->next;
                v = v->next;
            } else {
                *liste = v->next;
                v = *liste;
            }
            free(tofree);
        } else {
            prev = v;
            v = v->next;
        }
    }
}


// mise a jour pour le mode manuel
void update_logic_manuel(VEHICULE *v, PLACE places[], int nb_places, STATS *stats) {
    if(!v || !v->est_manuel) return;
    
    if(v->message_timer > 0) v->message_timer--;
    
    // verifier si sur une place
    if(v->etat != GARE && v->etat != VERS_SORTIE && v->etat != FILE_ATTENTE_SORTIE 
       && v->etat != ATTENTE_PAIEMENT && v->etat != SORTIE_SAS) {
        int idx = verifier_place_manuel(v, places, nb_places);
        if(idx != -1 && v->place_assigned == -1) {
            places[idx].occupee = 1;
            places[idx].id_vehicule = v->id;
            v->place_assigned = idx;
            v->x = places[idx].x;
            v->y = places[idx].y;
            v->etat = GARE;
            v->temps_entree = SDL_GetTicks();
            strcpy(v->message, "Gare!");
            v->message_timer = 90;
            
            SoundManager *sm = get_sounds();
            if(sm && sm->car_park) sound_play(sm->car_park);
        }
    }
    
    // si gare et bouge -> sortie
    if(v->etat == GARE && v->place_assigned != -1) {
        float d = fabsf(v->x - places[v->place_assigned].x) + fabsf(v->y - places[v->place_assigned].y);
        if(d > 0.3f) {
            places[v->place_assigned].occupee = 0;
            places[v->place_assigned].id_vehicule = 0;
            v->place_assigned = -1;
            v->etat = VERS_SORTIE;
            v->temps_sortie = SDL_GetTicks();
            strcpy(v->message, "Vers sortie ->");
            v->message_timer = 120;
        }
    }
    
    // arrivee borne
    if(v->etat == VERS_SORTIE || v->etat == FILE_ATTENTE_SORTIE) {
        if(fabsf(v->x - BORNE_X) < 1.0f && fabsf(v->y - ROUTE_Y) < 1.0f) {
            v->etat = ATTENTE_PAIEMENT;
            v->x = BORNE_X;
            v->y = ROUTE_Y;
            
            float duree = (v->temps_sortie - v->temps_entree) / 1000.0f;
            v->montant_a_payer = duree;
            v->timer_paiement = TEMPS_PAIEMENT;
            stats->recette_totale += v->montant_a_payer;
            
            char msg[64];
            snprintf(msg, sizeof(msg), "Paye: %.2f EUR", v->montant_a_payer);
            strcpy(v->message, msg);
            v->message_timer = TEMPS_PAIEMENT;
            
            b_sortie.est_ouverte = 1;
            b_sortie.timer = 0;
            
            SoundManager *sm = get_sounds();
            if(sm) {
                if(sm->payment) sound_play(sm->payment);
                if(sm->barrier) sound_play(sm->barrier);
            }
        }
    }
    
    // paiement termine
    if(v->etat == ATTENTE_PAIEMENT) {
        if(v->timer_paiement > 0) {
            v->timer_paiement--;
            if(v->timer_paiement < 60) strcpy(v->message, "Sortez!");
        } else {
            v->etat = SORTIE_SAS;
            strcpy(v->message, "Au revoir!");
            v->message_timer = 60;
        }
    }
    
    // sortie
    if(v->etat == SORTIE_SAS && v->x > MAP_W - 2) {
        v->etat = PARTI;
        stats->vehicules_sortis++;
    }
}