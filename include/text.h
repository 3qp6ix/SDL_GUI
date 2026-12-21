#ifndef TEXT_H
#define TEXT_H

#include <stdint.h>

#define GLYPH_CAPACITY 128
#define WRAP 0b00000001
#define CLIP 0b00000010
#define CENTER_X 0b00000100
#define CENTER_Y 0b00001000

typedef struct {
    uint8_t w,h,i,offset_y;
    uint8_t* bitmap;
} GLYPH;

typedef struct {
    uint8_t HOW_MANY;
    uint8_t LINE_HEIGHT;
    GLYPH glyphs[GLYPH_CAPACITY];
} FONT_DATA;

extern FONT_DATA* DEFAULT_FONT;

typedef struct {
    int x,y;
    size_t w,h;
} RECT;

typedef struct {
    char* buffer;
    FONT_DATA* font;
    uint16_t font_size;
    uint32_t color;
    uint8_t FLAGS;
    RECT rect;
    size_t scroll_y;
    size_t text_w,text_h;
} TEXT;

typedef struct SDL_Surface SDL_Surface;

void DESTROY_FONT_DATA(FONT_DATA* f_data);
FONT_DATA* GET_FONT_DATA(const char* filepath);
void DRAW_TEXT(TEXT* text,SDL_Surface* surface);
void SET_TEXT_DIMENSIONS(TEXT* text);

#endif