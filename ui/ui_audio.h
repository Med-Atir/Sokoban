#ifndef UI_AUDIO_H
#define UI_AUDIO_H

#include <SDL3/SDL.h>
#include <stdbool.h>

typedef enum {
    SFX_STEP = 0,   /* Pas simple */
    SFX_PUSH,       /* Poussée de caisse valide */
    SFX_BLOCKED,    /* Mouvement ou poussée impossible (mur/blocage) */
    SFX_WIN,        /* Niveau réussi */
    SFX_CLICK,      /* Clic dans les menus */
    SFX_COUNT       /* Toujours en dernier : donne automatiquement le nombre total de sons ! */
} SoundEffect;

typedef struct {
    SDL_AudioStream *streams[SFX_COUNT]; /* Correction : Claude (Claude Code) - un flux par son : un son ne coupe plus les autres */
    SDL_AudioSpec    specs[SFX_COUNT];   /* Correction : Claude (Claude Code) - le format propre a chaque .wav */
    Uint8  *buffers[SFX_COUNT];
    Uint32  lengths[SFX_COUNT];
    bool    muted;
} AudioBank;

int  ui_audio_init(AudioBank *audio);
void ui_audio_play(AudioBank *audio, SoundEffect sfx);
void ui_audio_toggle_mute(AudioBank *audio);
void ui_audio_destroy(AudioBank *audio);


#endif 
