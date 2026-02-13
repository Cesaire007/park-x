/*
 * logic.h - Prototypes des fonctions de logique
 * Projet ESIEA
 */

#ifndef LOGIC_H
#define LOGIC_H

#include "structs.h"

// creation vehicules
void spawn_car(VEHICULE **liste, int mode, int occ, int total);
void spawn_car_manuel(VEHICULE **liste);

// mise a jour
void update_logic(VEHICULE **liste, PLACE places[], int nb, STATS *stats, int mode);
void update_logic_manuel(VEHICULE *v, PLACE places[], int nb, STATS *stats);

// recherche
VEHICULE* trouver_vehicule_manuel(VEHICULE *liste);
int trouver_place_libre(PLACE places[], int nb);

// deplacement
void deplacer_manuel(VEHICULE *v, int dir, VEHICULE *liste);
int check_collision(VEHICULE *me, float nx, float ny, VEHICULE *liste);

#endif
