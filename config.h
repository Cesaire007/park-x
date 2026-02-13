/*
 * config.h - Configuration du simulateur de parking
 * Projet ESIEA 2024-2025
 * 
 * Ce fichier contient toutes les constantes utilisées dans le projet.
 * Modifier ces valeurs permet d'ajuster le comportement du simulateur.
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

// ==== DIMENSIONS ECRAN ====
#define SCREEN_W 1600
#define SCREEN_H 900
#define TILE_SIZE 36       // taille d'une case en pixels
#define MAP_W 44           // nb de cases en largeur
#define MAP_H 25           // nb de cases en hauteur

// ==== SPRITES VOITURES ====
#define NUM_CAR_SPRITES 4
#define CAR_SPRITE_SIZE 50

// ==== PALETTE DE COULEURS ====
// couleurs principales du parking
#define COLOR_GRASS     0x4A7C59
#define COLOR_ROAD      0x3A3D40
#define COLOR_SIDEWALK  0xA0A0A0
#define COLOR_MARKING   0xFFFFFF

// couleurs des places
#define COLOR_SLOT      0x2ECC71   // vert - libre
#define COLOR_SLOT_RES  0xF39C12   // orange - reservee
#define COLOR_SLOT_OCC  0xE74C3C   // rouge - occupee

// couleurs interface
#define COLOR_GATE_MECH 0x7F8C8D
#define COLOR_BARRIER_R 0xE74C3C
#define COLOR_BARRIER_G 0x27AE60

// chemin police
#define FONT_PATH "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

#endif
