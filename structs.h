/*
 * structs.h - Structures de donnees
 * Projet ESIEA - Simulateur de parking
 */

#ifndef STRUCTS_H
#define STRUCTS_H

#include "config.h"

// Types de vehicules disponibles
typedef enum { 
    TYPE_STANDARD, 
    TYPE_SUV, 
    TYPE_SPORT, 
    TYPE_POLICE 
} TypeVehicule;

// Etats possibles d'un vehicule dans le parking
typedef enum {
    EN_ATTENTE_EXT,       // attend dehors
    ATTENTE_BARRIERE_IN,  // devant la barriere d'entree
    ENTREE_SAS,           // en train d'entrer
    RECHERCHE_PLACE,      // cherche sa place
    GARE,                 // stationne
    VERS_SORTIE,          // va vers la sortie
    FILE_ATTENTE_SORTIE,  // dans la file de sortie
    ATTENTE_PAIEMENT,     // a la borne
    SORTIE_SAS,           // en train de sortir
    PARTI,                // a quitte le parking
    RECYCLAGE             // fait demi-tour
} EtatVehicule;

// Structure principale d'un vehicule
typedef struct voiture {
    int id;
    float x, y;              // position actuelle
    int target_x, target_y;  // destination
    
    TypeVehicule type;
    EtatVehicule etat;
    SDL_Color couleur;
    
    int sprite_index;       // quel sprite utiliser (0-3)
    float current_angle;    // angle actuel en degres
    float target_angle;     // angle vise
    
    // gestion du temps
    int timer_stationnement;
    int duree_totale;
    float montant_a_payer;
    Uint32 temps_entree;
    Uint32 temps_sortie;
    
    // affichage
    char message[64];
    int message_timer;
    int panne_timer;
    int timer_paiement;
    
    // navigation
    int place_assigned;
    int position_file;
    int etape_navigation;
    int blocage_timer;
    float last_x, last_y;
    int est_manuel;        // 1 si joueur controle

    struct voiture *next;  // liste chainee
} VEHICULE;

// Place de parking
typedef struct {
    int x, y;
    int occupee;
    int reservee;
    int id_vehicule;
} PLACE;

// Barriere d'entree/sortie
typedef struct {
    int x, y;
    int est_ouverte;
    int timer;
} BARRIERE;

// Statistiques du parking
typedef struct {
    float recette_totale;
    int voitures_garees;
    int places_libres;
    int places_reservees;
    int vehicules_total;
    int vehicules_sortis;
    int file_attente_sortie;
} STATS;

// variables globales des barrieres
extern BARRIERE b_entree;
extern BARRIERE b_sortie;

#endif
