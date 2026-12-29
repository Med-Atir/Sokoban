#include "ui/ui_audio.h"
#include <SDL3/SDL.h>

/*
 * ui_audio_init : charge les 5 sons .wav (pas, poussée, blocage, victoire,
 * clic) et ouvre un flux audio par son, avec le format de son fichier.
 * Comme chaque son a son propre flux, un nouveau son ne coupe pas les autres.
 * Retour : 1 si au moins un son est prêt, 0 sinon (le jeu reste jouable sans son).
 */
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

    return ready > 0;
}
/*
 * ui_audio_play : joue le son sfx depuis le début (son flux est vidé puis
 * rempli). Ne fait rien si le son est coupé (muted) ou n'a pas pu être chargé.
 */
void ui_audio_play(AudioBank *audio, SoundEffect sfx) {
    if (audio != NULL && !audio->muted && sfx >= 0 && sfx < SFX_COUNT) {
        if (audio->streams[sfx] != NULL && audio->buffers[sfx] != NULL && audio->lengths[sfx] > 0) {
            SDL_ClearAudioStream(audio->streams[sfx]);
            SDL_PutAudioStreamData(audio->streams[sfx], audio->buffers[sfx], audio->lengths[sfx]);
        }
    }
}
/*
 * ui_audio_toggle_mute : active ou désactive le son ; en coupant le son, les
 * sons en cours sont arrêtés tout de suite.
 */
void ui_audio_toggle_mute(AudioBank *audio) {
    if (audio != NULL) {
        audio->muted = !audio->muted;
        for (int i = 0; audio->muted && i < SFX_COUNT; ++i) { 
            if (audio->streams[i] != NULL)
                SDL_ClearAudioStream(audio->streams[i]);
        }
    }
}

/*
 * ui_audio_destroy : ferme tous les flux audio et libère les données des sons.
 */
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
