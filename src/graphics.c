#include "graphics.h"
#include "SDL2/SDL_surface.h"

uint32_t map_color(SDL_Surface* surface,uint32_t ARGB){     
    return SDL_MapRGBA(
        surface->format,
        (ARGB >> 16) & 0xff,
        (ARGB >> 8)  & 0xff,
        ARGB         & 0xff,
        (ARGB >> 24) & 0xff 
    );
}

void clear_surface(SDL_Surface* surface,uint32_t color){
    if(!surface) return;
    SDL_FillRect(surface,NULL,map_color(surface,color));
}

void fill_rect(SDL_Rect rect,uint32_t color,SDL_Surface* surface){
    if(!surface) return;
    SDL_FillRect(
        surface,
        &rect,
        map_color(surface,color)
    );
}