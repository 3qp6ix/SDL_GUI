#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stdint.h>

typedef struct SDL_Surface SDL_Surface;
typedef struct SDL_Rect SDL_Rect;

void clear_surface(SDL_Surface* surface,uint32_t color);
void fill_rect(SDL_Rect rect,uint32_t color,SDL_Surface* surface);

#endif