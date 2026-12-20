// Faster lossless decoding of the room's PNG textures (MIT; Wuffs itself is Apache-2.0).
#pragma once
#include <SDL.h>
#include <string>
// An 8-bit RGB or RGBA PNG without tRNS as an RGB24 / RGBA32 surface, byte for byte what the
// SDL_image path produces; nullptr for every other file or on any failure (callers fall back).
SDL_Surface* slotDecodePng(const std::string& path);
