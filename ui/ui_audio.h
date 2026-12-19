#ifndef UI_AUDIO_H
#define UI_AUDIO_H

#include <SDL3/SDL.h>
#include <stdbool.h>

typedef enum {
    SFX_STEP = 0,
    SFX_PUSH,
    SFX_WIN,
    SFX_COUNT
} SoundEffect;

typedef struct {
    SDL_AudioStream *stream;
    SDL_AudioSpec spec;
    Uint8  *buffers[SFX_COUNT];
    Uint32  lengths[SFX_COUNT];
    bool    muted;
} AudioBank;

int  ui_audio_init(AudioBank *audio);
void ui_audio_play(AudioBank *audio, SoundEffect sfx);
void ui_audio_toggle_mute(AudioBank *audio);
void ui_audio_destroy(AudioBank *audio);


#endif 
