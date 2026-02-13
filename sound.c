/*
 * sound.c - Implementation du systeme audio
 * Projet ESIEA - Marco
 * 
 * Gere le chargement des fichiers audio et la lecture des sons/musiques
 */

#include "sound.h"
#include <string.h>

// genere un bip simple si pas de fichier audio
static Mix_Chunk* generer_bip(int freq, int duree_ms, int vol) {
    int sr = 44100;
    int samples = (sr * duree_ms) / 1000;
    int buf_size = samples * 2;
    
    Uint8 *buf = malloc(buf_size);
    if(!buf) return NULL;
    
    Sint16 *ptr = (Sint16*)buf;
    for(int i = 0; i < samples; i++) {
        double t = (double)i / sr;
        double wave = sin(2.0 * M_PI * freq * t);
        
        // envelope pour eviter les clics
        double env = 1.0;
        int fade = samples / 10;
        if(i < fade) env = (double)i / fade;
        else if(i > samples - fade) env = (double)(samples - i) / fade;
        
        ptr[i] = (Sint16)(wave * env * vol * 256);
    }
    
    Mix_Chunk *chunk = Mix_QuickLoad_RAW(buf, buf_size);
    return chunk;
}

// genere un son de moteur synthetique
static Mix_Chunk* generer_moteur(int duree_ms) {
    int sr = 44100;
    int samples = (sr * duree_ms) / 1000;
    int buf_size = samples * 2;
    
    Uint8 *buf = malloc(buf_size);
    if(!buf) return NULL;
    
    Sint16 *ptr = (Sint16*)buf;
    for(int i = 0; i < samples; i++) {
        double t = (double)i / sr;
        
        // mix de frequences pour le moteur
        double wave = 0.3 * sin(2.0 * M_PI * 80 * t);
        wave += 0.2 * sin(2.0 * M_PI * 160 * t);
        wave += 0.15 * sin(2.0 * M_PI * 240 * t);
        wave += 0.05 * ((rand() % 1000) / 500.0 - 1.0);  // bruit
        
        ptr[i] = (Sint16)(wave * 6000);
    }
    
    return Mix_QuickLoad_RAW(buf, buf_size);
}

// genere son de barriere
static Mix_Chunk* generer_barriere(void) {
    int sr = 44100;
    int duree = 300;
    int samples = (sr * duree) / 1000;
    int buf_size = samples * 2;
    
    Uint8 *buf = malloc(buf_size);
    if(!buf) return NULL;
    
    Sint16 *ptr = (Sint16*)buf;
    for(int i = 0; i < samples; i++) {
        double t = (double)i / sr;
        double freq = 200 + 400 * t / 0.3;
        double wave = 0.5 * sin(2.0 * M_PI * freq * t);
        wave += 0.2 * sin(2.0 * M_PI * 1200 * t) * exp(-t * 20);
        double env = exp(-t * 5);
        ptr[i] = (Sint16)(wave * env * 12000);
    }
    
    return Mix_QuickLoad_RAW(buf, buf_size);
}

// genere klaxon
static Mix_Chunk* generer_klaxon(void) {
    int sr = 44100;
    int duree = 350;
    int samples = (sr * duree) / 1000;
    int buf_size = samples * 2;
    
    Uint8 *buf = malloc(buf_size);
    if(!buf) return NULL;
    
    Sint16 *ptr = (Sint16*)buf;
    for(int i = 0; i < samples; i++) {
        double t = (double)i / sr;
        double wave = 0.5 * sin(2.0 * M_PI * 400 * t);
        wave += 0.5 * sin(2.0 * M_PI * 500 * t);
        
        double env = 1.0;
        int fade = samples / 15;
        if(i < fade) env = (double)i / fade;
        if(i > samples - fade) env = (double)(samples - i) / fade;
        
        ptr[i] = (Sint16)(wave * env * 10000);
    }
    
    return Mix_QuickLoad_RAW(buf, buf_size);
}

// essaie de charger un fichier audio, retourne NULL si echec
static Mix_Chunk* charger_son(const char *chemin) {
    FILE *f = fopen(chemin, "r");
    if(!f) return NULL;
    fclose(f);
    
    Mix_Chunk *son = Mix_LoadWAV(chemin);
    if(son) {
        printf("  [OK] %s\n", chemin);
    }
    return son;
}

// essaie de charger une musique
static Mix_Music* charger_musique(const char *chemin) {
    FILE *f = fopen(chemin, "r");
    if(!f) return NULL;
    fclose(f);
    
    Mix_Music *mus = Mix_LoadMUS(chemin);
    if(mus) {
        printf("  [OK] %s\n", chemin);
    }
    return mus;
}


int sound_init(SoundManager *sm) {
    memset(sm, 0, sizeof(SoundManager));
    
    // init SDL_mixer
    if(Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        printf("Erreur SDL_mixer: %s\n", Mix_GetError());
        return 0;
    }
    Mix_AllocateChannels(16);
    
    printf("\n=== Chargement audio ===\n");
    
    // essayer de charger les fichiers audio personnalises
    // sinon utiliser les sons generes
    
    // --- EFFETS SONORES ---
    sm->menu_click = charger_son("sounds/click.wav");
    if(!sm->menu_click) sm->menu_click = charger_son("sounds/click.mp3");
    if(!sm->menu_click) sm->menu_click = charger_son("sounds/click.ogg");
    if(!sm->menu_click) sm->menu_click = generer_bip(800, 100, 60);
    
    sm->car_enter = charger_son("sounds/enter.wav");
    if(!sm->car_enter) sm->car_enter = charger_son("sounds/enter.mp3");
    if(!sm->car_enter) sm->car_enter = generer_bip(600, 200, 50);
    
    sm->car_park = charger_son("sounds/park.wav");
    if(!sm->car_park) sm->car_park = charger_son("sounds/park.mp3");
    if(!sm->car_park) sm->car_park = generer_bip(500, 150, 40);
    
    sm->car_leave = charger_son("sounds/leave.wav");
    if(!sm->car_leave) sm->car_leave = charger_son("sounds/leave.mp3");
    if(!sm->car_leave) sm->car_leave = generer_bip(400, 150, 40);
    
    sm->payment = charger_son("sounds/payment.wav");
    if(!sm->payment) sm->payment = charger_son("sounds/payment.mp3");
    if(!sm->payment) sm->payment = generer_bip(1000, 300, 50);
    
    sm->barrier = charger_son("sounds/barrier.wav");
    if(!sm->barrier) sm->barrier = charger_son("sounds/barrier.mp3");
    if(!sm->barrier) sm->barrier = generer_barriere();
    
    sm->horn = charger_son("sounds/horn.wav");
    if(!sm->horn) sm->horn = charger_son("sounds/horn.mp3");
    if(!sm->horn) sm->horn = generer_klaxon();
    
    sm->engine_loop = charger_son("sounds/engine.wav");
    if(!sm->engine_loop) sm->engine_loop = charger_son("sounds/engine.mp3");
    if(!sm->engine_loop) sm->engine_loop = generer_moteur(2000);
    
    // --- MUSIQUES ---
    sm->menu_music = charger_musique("music/menu.mp3");
    if(!sm->menu_music) sm->menu_music = charger_musique("music/menu.wav");
    if(!sm->menu_music) sm->menu_music = charger_musique("music/menu.ogg");
    
    sm->game_music = charger_musique("music/game.mp3");
    if(!sm->game_music) sm->game_music = charger_musique("music/game.wav");
    if(!sm->game_music) sm->game_music = charger_musique("music/game.ogg");
    
    sm->initialized = 1;
    sm->music_playing = 0;
    
    printf("=== Audio pret ===\n\n");
    
    // afficher aide si musiques manquantes
    if(!sm->menu_music || !sm->game_music) {
        printf("CONSEIL: Placez vos fichiers audio dans:\n");
        printf("  music/menu.mp3  - musique du menu\n");
        printf("  music/game.mp3  - musique en jeu\n");
        printf("  sounds/click.wav, horn.wav, barrier.wav, engine.wav...\n\n");
    }
    
    return 1;
}


void sound_cleanup(SoundManager *sm) {
    if(!sm->initialized) return;
    
    if(sm->menu_click) Mix_FreeChunk(sm->menu_click);
    if(sm->car_enter) Mix_FreeChunk(sm->car_enter);
    if(sm->car_park) Mix_FreeChunk(sm->car_park);
    if(sm->car_leave) Mix_FreeChunk(sm->car_leave);
    if(sm->payment) Mix_FreeChunk(sm->payment);
    if(sm->barrier) Mix_FreeChunk(sm->barrier);
    if(sm->horn) Mix_FreeChunk(sm->horn);
    if(sm->engine_loop) Mix_FreeChunk(sm->engine_loop);
    
    if(sm->menu_music) Mix_FreeMusic(sm->menu_music);
    if(sm->game_music) Mix_FreeMusic(sm->game_music);
    
    Mix_CloseAudio();
    sm->initialized = 0;
}


void sound_play(Mix_Chunk *sound) {
    if(sound) Mix_PlayChannel(-1, sound, 0);
}

void sound_play_loop(Mix_Chunk *sound, int channel) {
    if(sound) Mix_PlayChannel(channel, sound, -1);
}

void sound_stop_channel(int channel) {
    Mix_HaltChannel(channel);
}

void sound_play_menu_music(SoundManager *sm) {
    if(!sm || !sm->initialized) return;
    if(sm->menu_music) {
        Mix_PlayMusic(sm->menu_music, -1);
        sm->music_playing = 1;
    }
}

void sound_play_game_music(SoundManager *sm) {
    if(!sm || !sm->initialized) return;
    if(sm->game_music) {
        Mix_PlayMusic(sm->game_music, -1);
        sm->music_playing = 2;
    }
}

void sound_stop_music(void) {
    Mix_HaltMusic();
}

void sound_set_volume(int vol) {
    Mix_Volume(-1, vol);
}

void sound_set_music_volume(int vol) {
    Mix_VolumeMusic(vol);
}
