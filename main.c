#include "SDL2/SDL.h"
#include "gui.h"
#include "graphics.h"

#include <stdio.h>
#include <stdbool.h>

int W_WIDTH = 900;
int W_HEIGHT = 600;

void A(){printf("You clicked \"OK\"!\n");}
void B(){printf("You clicked \"CLICK\"!\n");}
void C(){printf("HELLO WORLD!\n");}

int main(int argc,char** argv){
    if(SDL_Init(SDL_INIT_VIDEO)!=0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Window",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        W_WIDTH,W_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );

    if(!window){ SDL_Quit();return 1; }

    SDL_Surface* surface = SDL_GetWindowSurface(window);

    DEFAULT_FONT = GET_FONT_DATA("./assets/font.txt");

    WIDGET_MANAGER* manager = CREATE_WIDGET_MANAGER();
    manager->surface = surface;

    WND* wnd = CREATE_WND(100,100,400,300);
    
    TARGET_WIDGET = (WIDGET*)wnd;
    
    WND* wnd_b = CREATE_WND(5,25,200,100);
    wnd_b->background_color = 0xFFE8ECF2;
    wnd_b->tab_color = 0xFFCBD5E1;
    wnd_b->title = "WINDOW B";
    wnd_b->title_color = 0xFF000000;

    LABEL* label_a = CREATE_LABEL(212,25,180,100);
    label_a->title = "HELLO WORLD!";
    label_a->text.buffer = "  #### LABEL ####\n"
    "HELLO, STRANGER.\n\n"
    "HOW ARE YOU?\n\n"
    "GOOD LUCK :) :]";
    label_a->text.font = DEFAULT_FONT;
    SET_TEXT_DIMENSIONS(&label_a->text);
    label_a->text.FLAGS = WRAP | CLIP | CENTER_X | CENTER_Y;

    BTN* btn_a = CREATE_BTN(212,145,50,20,"OK");
    btn_a->background_color = 0xFFBE123C;
    btn_a->shadow_color = 0xFF881337;
    btn_a->ON_CLICK = A;

    BTN* btn_b = CREATE_BTN(267,145,50,20,"click");
    btn_b->background_color = 0xFF2563EB;
    btn_b->shadow_color = 0xFF1D4ED8;
    btn_b->ON_CLICK = B;

    BTN* btn_c = CREATE_BTN(322,145,70,20,"print");
    btn_c->ON_CLICK = C;

    CANVAS* canvas = CREATE_CANVAS(5,150,100,100);

    bool running = true;
    SDL_Event e;
    uint32_t last = SDL_GetTicks();
    while(running){
        while(SDL_PollEvent(&e)){
            switch(e.type){
                case SDL_QUIT:
                    running = false;
                    break;
                case SDL_WINDOWEVENT:
                    if(e.window.event == SDL_WINDOWEVENT_RESIZED){
                        surface = SDL_GetWindowSurface(window);
                        manager->surface = surface;
                    }

                    break;
            }

            WIDGET_MANAGER_HANDLE_EVENT(manager,&e);
        }

        clear_surface(surface,0xFFFFFFFF);
        WIDGET_MANAGER_DRAW_WIDGETS(manager);

        uint32_t curr = SDL_GetTicks();
        float dt = (curr-last)/1000.0f;
        
        SDL_UpdateWindowSurface(window);
        last = curr;
    }

    DESTROY_FONT_DATA(DEFAULT_FONT);
    DESTROY_WIDGET_MANAGER(manager);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}