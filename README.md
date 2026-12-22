# SDL for Asteria

This branch is a modified version of [SDL 3.2.28](https://github.com/libsdl-org/SDL/tree/release-3.2.28).
The D3D12 backend tracks buffer bindings with a hash set, reserves descriptor
heaps per draw or dispatch, and recognizes existing SDR swapchains on Proton.

Configure with `-DASTERIA_GPU_TIMING_DIAGNOSTICS=ON` to enable two optional probes.
Set `ASTERIA_GPU_TIMINGS_CSV` to a file path and insert `asteria.gpu.*` debug labels
for GPU timestamps. To observe CPU reclamation stages, register a process-lifetime
observer as described in [SDL_asteria_reclamation.h](include/SDL3/SDL_asteria_reclamation.h).
Both probes are compiled out by default.

## Upstream SDL

Simple DirectMedia Layer (SDL for short) is a cross-platform library
designed to make it easy to write multi-media software, such as games
and emulators.

You can find the latest release and additional information at:
https://www.libsdl.org/

Installation instructions and a quick introduction is available in
[INSTALL.md](INSTALL.md)

This library is distributed under the terms of the zlib license,
available in [LICENSE.txt](LICENSE.txt).

Enjoy!

Sam Lantinga (slouken@libsdl.org)
