#include "text.h"

#include "SDL2/SDL_surface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FONT_DATA* DEFAULT_FONT = NULL;

void DESTROY_FONT_DATA(FONT_DATA* f_data){
    if(!f_data) return;

    for(uint8_t i=0;i<GLYPH_CAPACITY;i++){
        free(f_data->glyphs[i].bitmap);
    }

    free(f_data);
};


FONT_DATA* GET_FONT_DATA(const char* filepath){
    if(!filepath) return NULL;
    FILE* f = fopen(filepath,"r");
    if(!f) return NULL;

    unsigned int A,B;
    if(fscanf(f,"%u %u",&A,&B)!=2) goto exit;
    if(!A || A>GLYPH_CAPACITY || !B) goto exit;

    FONT_DATA* f_data = calloc(1,sizeof(FONT_DATA));
    if(!f_data) goto exit;

    f_data->HOW_MANY = A;
    f_data->LINE_HEIGHT = B;

    uint8_t binary;
    char buffer[9];
    GLYPH* g;
    char c;
    for(unsigned int n=0;n<f_data->HOW_MANY;n++){
        if(fscanf(f," [%c]",&c)!=1) goto destroy_f_data;
        if((unsigned char)c>=GLYPH_CAPACITY) goto destroy_f_data;

        g = &f_data->glyphs[(unsigned char)c];
        if(g->bitmap) goto destroy_f_data;

        if(fscanf(f,"%u,%u,%hhu,%hhu",&A,&B,&g->i,&g->offset_y)!=4) goto destroy_f_data;
        if(!A || A>8 || !B) goto destroy_f_data;
        g->w = A; g->h = B;

        g->bitmap = malloc(g->h);
        if(!g->bitmap) goto destroy_f_data;

        for(uint8_t y=0;y<g->h;y++){
            if(fscanf(f,"%8s",buffer)!=1 || strlen(buffer)!=g->w || B>255) goto destroy_f_data;

            binary = 0;
            for(uint8_t x=0;x<g->w;x++){
                binary = (binary<<1)|(buffer[x]=='0'? 0 : 1);
            }

            g->bitmap[y] = binary;
        }
    }

    fclose(f);
    return f_data;
destroy_f_data:
    DESTROY_FONT_DATA(f_data);
exit:
    fclose(f);
    return NULL;
};

void DRAW_TEXT(TEXT* text,SDL_Surface* surface){
    if(!text || !surface 
        || !text->buffer 
            || !text->font 
                || !text->font_size
                    || surface->format->BytesPerPixel!=4) return;

    uint32_t* pixels = surface->pixels;
    size_t s_w = surface->pitch/4;

    int scale = text->font_size/text->font->LINE_HEIGHT;
    if(!scale) scale = 1;
    int line_advance = text->font->LINE_HEIGHT*scale + 2*scale;

    int x0 = text->rect.x;
    int y0 = text->rect.y;
    int x1 = x0 + text->rect.w;
    int y1 = y0 + text->rect.h;

    if(text->FLAGS&CENTER_X && text->text_w<text->rect.w) x0 += (text->rect.w-text->text_w)/2;
    if(text->FLAGS&CENTER_Y && text->text_h<text->rect.h) y0 += (text->rect.h-text->text_h)/2;

    int cursor_x = x0;
    int cursor_y = y0 - text->scroll_y;

    int ax,ay,bx,by,cax,cay,cbx,cby;
    GLYPH* g = NULL;
    char* p = text->buffer;
    while(*p){
        if(*p=='\n'){
            cursor_y += line_advance;
            cursor_x = x0;
            p++;
            continue;
        }

        if((unsigned char)*p>=GLYPH_CAPACITY){ p++;continue; }
        g = &text->font->glyphs[(unsigned char)*p];

        if(text->FLAGS&CLIP){
            if(cursor_y>y1) break;
        }

        if(text->FLAGS&WRAP && cursor_x+g->i*scale>x1){ cursor_y += line_advance;cursor_x = x0; }

        ax = cursor_x;
        ay = cursor_y + g->offset_y * scale;
        bx = cursor_x + g->w * scale;
        by = ay + g->h * scale;

        if(cursor_x>=surface->w || bx<0 || ay>=surface->h || by<0) goto step;

        cax = cursor_x<0? 0 : cursor_x;
        cay = ay<0? 0 : ay;
        cbx = bx>surface->w? surface->w : bx;
        cby = by>surface->h? surface->h : by;

        if(text->FLAGS&CLIP){
            if(cax<x0) cax = x0;
            if(cbx>x1) cbx = x1;
            if(cay<y0) cay = y0;
            if(cby>y1) cby = y1;
        }

        for(int py=cay;py<cby;py++){
            uint8_t row = g->bitmap[(py-ay)/scale];
            uint32_t* dst = pixels + py * s_w;

            for(int px=cax;px<cbx;px++){
                int bit = (row >> (g->w-(px-ax)/scale-1)) & 1;
                if(!bit) continue;
                dst[px] = text->color;
            }
        }
step:
        cursor_x += g->i*scale;
        p++;
    }
}

void SET_TEXT_DIMENSIONS(TEXT* text){
    if(!text || !text->buffer || !text->font) return;

    int x1 = text->rect.x + text->rect.w;

    int scale = text->font_size/text->font->LINE_HEIGHT;
    if(!scale) scale = 1;
    int line_height = text->font->LINE_HEIGHT*scale + 2*scale;

    text->text_w = 0;
    text->text_h = line_height;

    int curr_line_width = 0;
    int cursor_x = text->rect.x;
    GLYPH* g = NULL;
    char* p = text->buffer;
    while(*p){
        if(*p=='\n'){
            text->text_h += line_height;
            cursor_x = text->rect.x;
            p++;

            if(curr_line_width>text->text_w) text->text_w = curr_line_width;
            curr_line_width = 0;

            continue;
        }

        if((unsigned char)*p>=GLYPH_CAPACITY){ p++;continue; }

        g = &text->font->glyphs[(unsigned char)*p];

        if(text->FLAGS&WRAP && cursor_x+g->i*scale>x1){
            text->text_h += line_height;
            cursor_x = text->rect.x;

            if(curr_line_width>text->text_w) text->text_w = curr_line_width;
            curr_line_width = 0;
        };

        curr_line_width += g->i * scale;
        cursor_x += g->i * scale;
        p++;
    }

    if(curr_line_width>text->text_w) text->text_w = curr_line_width;
    text->text_h -= 2*scale;
}