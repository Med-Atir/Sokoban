#include "ui/ui_audio.h"
#include <SDL3/SDL.h>

int ui_audio_init(AudioBank *audio) {
    if (!audio) return 0;

    const char *tableau_chemin[] = {
        "assets/sfx/step.wav",
        "assets/sfx/push.wav",
        "assets/sfx/blocked.wav",
        "assets/sfx/win.wav",
        "assets/sfx/click.wav"
    };

    audio->muted = false;

     for(int i = 0; i < SFX_COUNT; ++i) {
        audio->streams[i] = NULL;
        audio->buffers[i] = NULL;
        audio->lengths[i] = 0;
    }

    /* Correction : Claude (Claude Code) - un flux par son, ouvert avec le format de son propre fichier */
    int ready = 0;
    for (int i = 0; i < SFX_COUNT; ++i) {
        if (SDL_LoadWAV(tableau_chemin[i], &audio->specs[i], &audio->buffers[i], &audio->lengths[i])) {
            audio->streams[i] = SDL_OpenAudioDeviceStream(
                SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio->specs[i], NULL, NULL
            );
            if (audio->streams[i] != NULL) {
                SDL_ResumeAudioStreamDevice(audio->streams[i]);
                ready++;
            }
        }
    }

    return ready > 0; /* Correction : Claude (Claude Code) - 0 si aucun son n'a pu etre prepare (le jeu reste jouable sans son) */
}
void ui_audio_play(AudioBank *audio, SoundEffect sfx) {
    if (audio != NULL && !audio->muted && sfx >= 0 && sfx < SFX_COUNT) {
        /* Correction : Claude (Claude Code) - on ne vide que le flux de ce son : les autres sons continuent */
        if (audio->streams[sfx] != NULL && audio->buffers[sfx] != NULL && audio->lengths[sfx] > 0) {
            SDL_ClearAudioStream(audio->streams[sfx]);
            SDL_PutAudioStreamData(audio->streams[sfx], audio->buffers[sfx], audio->lengths[sfx]);
        }
    }
}
void ui_audio_toggle_mute(AudioBank *audio) {
    if (audio != NULL) {
        audio->muted = !audio->muted;
        for (int i = 0; audio->muted && i < SFX_COUNT; ++i) { /* Correction : Claude (Claude Code) - tous les flux */
            if (audio->streams[i] != NULL)
                SDL_ClearAudioStream(audio->streams[i]);
        }
    }
}

void ui_audio_destroy(AudioBank *audio) {
    if (audio != NULL) {
        for (int i = 0; i < SFX_COUNT; ++i) {
            if (audio->streams[i] != NULL) { /* Correction : Claude (Claude Code) - tous les flux */
                SDL_DestroyAudioStream(audio->streams[i]);
                audio->streams[i] = NULL;
            }
            if (audio->buffers[i] != NULL) {
                SDL_free(audio->buffers[i]);
                audio->buffers[i] = NULL;
                audio->lengths[i] = 0;
            }
        }
    }
}
