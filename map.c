/*
 * map.c - Generation de la carte du parking
 * Projet ESIEA - Marco
 */

#include "structs.h"

// grille du terrain: 0=herbe, 1=route, 2=place, 3=trottoir
int grille[MAP_H][MAP_W];

// decorations: 0=rien, 5=arbre
int decor[MAP_H][MAP_W];


void init_map(PLACE places[], int *nb_places) {
    *nb_places = 0;
    
    // tout mettre en herbe au debut
    for(int y = 0; y < MAP_H; y++) {
        for(int x = 0; x < MAP_W; x++) {
            grille[y][x] = 0;
            decor[y][x] = 0;
        }
    }
    
    // zone parking (asphalte)
    int left = 3, right = MAP_W - 3;
    int top = 3, bottom = MAP_H - 3;
    
    for(int y = top; y <= bottom; y++) {
        for(int x = left; x <= right; x++) {
            grille[y][x] = 1;
        }
    }
    
    // route principale au milieu
    int route_y = MAP_H / 2;
    for(int x = 0; x < MAP_W; x++) {
        grille[route_y-1][x] = 1;
        grille[route_y][x] = 1;
        grille[route_y+1][x] = 1;
    }
    
    // allees horizontales
    int allee_h = top + 2;
    int allee_b = bottom - 2;
    for(int x = left; x <= right; x++) {
        grille[allee_h][x] = 1;
        grille[allee_b][x] = 1;
    }
    
    // allees verticales (connecteurs)
    int cols[] = {8, 18, 28, 38};
    int nb_cols = 4;
    for(int c = 0; c < nb_cols; c++) {
        int x = cols[c];
        if(x < MAP_W) {
            for(int y = top; y <= bottom; y++) {
                grille[y][x] = 1;
            }
        }
    }
    
    // fonction locale pour creer une rangee de places
    #define CREER_RANGEE(row_y) \
        for(int x = left + 2; x < right - 1; x += 2) { \
            int skip = 0; \
            for(int c = 0; c < nb_cols; c++) \
                if(cols[c] < MAP_W && abs(x - cols[c]) <= 1) skip = 1; \
            if(!skip && x < MAP_W && *nb_places < 500) { \
                grille[row_y][x] = 2; \
                places[*nb_places].x = x; \
                places[*nb_places].y = row_y; \
                places[*nb_places].occupee = 0; \
                places[*nb_places].reservee = 0; \
                places[*nb_places].id_vehicule = 0; \
                (*nb_places)++; \
            } \
        }
    
    // creer les rangees de places
    CREER_RANGEE(top + 1);
    CREER_RANGEE(allee_h + 1);
    CREER_RANGEE(route_y - 2);
    CREER_RANGEE(route_y + 2);
    CREER_RANGEE(allee_b - 1);
    CREER_RANGEE(bottom - 1);
    
    #undef CREER_RANGEE
    
    // arbres decoratifs aux coins
    decor[1][1] = 5;
    decor[1][MAP_W-2] = 5;
    decor[MAP_H-2][1] = 5;
    decor[MAP_H-2][MAP_W-2] = 5;
    
    // arbres en haut et en bas
    for(int x = 6; x < MAP_W - 6; x += 6) {
        if(grille[1][x] == 0) decor[1][x] = 5;
        if(grille[MAP_H-2][x] == 0) decor[MAP_H-2][x] = 5;
    }
    
    // arbres sur les cotes
    for(int y = 5; y < MAP_H - 5; y += 5) {
        if(grille[y][1] == 0) decor[y][1] = 5;
        if(grille[y][MAP_W-2] == 0) decor[y][MAP_W-2] = 5;
    }
    
    printf("Parking: %d places creees\n", *nb_places);
}
