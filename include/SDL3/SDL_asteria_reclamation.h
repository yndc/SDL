/* Shared by the SDL D3D12 backend and the C++ renderer. No ownership
   crosses this boundary. The callback lives for the process lifetime and records
   only when the calling thread has an active engine frame observation. */
#ifndef ASTERIA_SDL_RECLAMATION_PROFILE_H
#define ASTERIA_SDL_RECLAMATION_PROFILE_H

#include <SDL3/SDL_stdinc.h>

enum ASTERIA_ReclaimStage {
    ASTERIA_RECLAIM_LOCK, ASTERIA_RECLAIM_EVENT, ASTERIA_RECLAIM_WAIT,
    ASTERIA_RECLAIM_RESET, ASTERIA_RECLAIM_DESCRIPTORS, ASTERIA_RECLAIM_UNIFORMS,
    ASTERIA_RECLAIM_REFERENCES, ASTERIA_RECLAIM_DESTROYS, ASTERIA_RECLAIM_DISPOSE_LOCK,
    ASTERIA_RECLAIM_BUFFER_FREE, ASTERIA_RECLAIM_TEXTURE_FREE, ASTERIA_RECLAIM_COUNT
};
typedef struct ASTERIA_ReclaimObserver {
    bool (*active)(void);
    void (*record)(int stage, Uint64 ns);
} ASTERIA_ReclaimObserver;
#define ASTERIA_RECLAIM_PROPERTY "asteria.diagnostics.reclamation"

#endif
