/*
 * sound.h - Gestion audio du jeu
 * Projet ESIEA
 */

#ifndef SOUND_H
#define SOUND_H

#include "config.h"

typedef struct {
    // effets sonores
    Mix_Chunk *menu_click;
    Mix_Chunk *car_enter;
    Mix_Chunk *car_park;
    Mix_Chunk *car_leave;
    Mix_Chunk *payment;
    Mix_Chunk *barrier;
    Mix_Chunk *horn;
    Mix_Chunk *engine_loop;
    
    // musiques de fond
    Mix_Music *menu_music;
    Mix_Music *game_music;
    
    int initialized;
    int music_playing;  // 0=rien, 1=menu, 2=jeu
} SoundManager;

// fonctions principales
int sound_init(SoundManager *sm);
void sound_cleanup(SoundManager *sm);
void sound_play(Mix_Chunk *sound);
void sound_play_loop(Mix_Chunk *sound, int channel);
void sound_stop_channel(int channel);

// musiques
void sound_play_menu_music(SoundManager *sm);
void sound_play_game_music(SoundManager *sm);
void sound_stop_music(void);

// volumes
void sound_set_volume(int vol);
void sound_set_music_volume(int vol);

#endif
