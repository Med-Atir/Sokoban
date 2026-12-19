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

    audio->stream = NULL;
    audio->muted = false;

     for(int i = 0; i < SFX_COUNT; ++i) {
        audio->buffers[i] = NULL;
        audio->lengths[i] = 0;
    }

    for (int i = 0; i < SFX_COUNT; ++i) {
        if (SDL_LoadWAV(tableau_chemin[i], &audio->spec, &audio->buffers[i], &audio->lengths[i])) {
            if (audio->stream == NULL) {
                audio->stream = SDL_OpenAudioDeviceStream(
                    SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio->spec, NULL, NULL
                );
                if (audio->stream != NULL) {
                    SDL_ResumeAudioStreamDevice(audio->stream);
                }
            }
        }
    }

    return 1;
}
void ui_audio_play(AudioBank *audio, SoundEffect sfx) {
    if (audio != NULL && !audio->muted && audio->stream != NULL ){
        if (sfx >= 0 && sfx < SFX_COUNT && audio->buffers[sfx] != NULL && audio->lengths[sfx] > 0) {
            SDL_ClearAudioStream(audio->stream);
            SDL_PutAudioStreamData(audio->stream, audio->buffers[sfx], audio->lengths[sfx]);
        }
    }
}
void ui_audio_toggle_mute(AudioBank *audio) {
    if (audio != NULL) {
        audio->muted = !audio->muted;
        if (audio->muted && audio->stream != NULL) {
            SDL_ClearAudioStream(audio->stream);
        }
    }
}

void ui_audio_destroy(AudioBank *audio) {
    if (audio != NULL) {
        if (audio->stream != NULL) {
            SDL_DestroyAudioStream(audio->stream);
            audio->stream = NULL;
        }
        for (int i = 0; i < SFX_COUNT; ++i) {
            if (audio->buffers[i] != NULL) {
                SDL_free(audio->buffers[i]);
                audio->buffers[i] = NULL;
                audio->lengths[i] = 0;
            }
        }
    }
}
