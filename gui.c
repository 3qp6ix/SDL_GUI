#include "gui.h"
#include <stdlib.h>
#include "SDL2/SDL_surface.h"
#include "SDL2/SDL_events.h"
#include "graphics.h"

WIDGET_LIST* TARGET_ROOT = NULL;
WIDGET* TARGET_WIDGET = NULL;

// ---- WIDGET METHODS ----

void INIT_WIDGET(
    WIDGET* widget,
    WIDGET_TYPE type,
    int x,int y,
    size_t w,size_t h,
    void (*DRAW_WIDGET)(WIDGET*,SDL_Surface*),
    bool (*HANDLE_EVENT)(WIDGET*,SDL_Event*),
    void (*DESTROY_WIDGET)(WIDGET*)
){
    if(!widget) return;

    *widget = (WIDGET){
        .type = type,
        .x = x,.y = y,
        .w = w,.h = h,
        .DRAW_WIDGET = DRAW_WIDGET,
        .HANDLE_EVENT = HANDLE_EVENT,
        .DESTROY_WIDGET = DESTROY_WIDGET
    };
};

POINT ABSOLUTE_WIDGET_POS(WIDGET* widget){
    if(!widget) return (POINT){0};

    int x = 0,y = 0;
    while(widget){
        x += widget->x;
        y += widget->y;
        widget = widget->parent;
    }

    return (POINT){x,y};
}

bool POINT_IN_RECT(POINT point,RECT rect){
    return point.x >= rect.x && point.x < rect.x + (int)rect.w &&
           point.y >= rect.y && point.y < rect.y + (int)rect.h;
}

// ---- WIDGET_LIST METHODS ----

void WIDGET_LIST_APPEND(WIDGET_LIST* list,WIDGET* widget){
    if(!list || !widget) return;

    widget->prev = list->tail;
    widget->next = NULL;

    if(!list->tail){
        list->head = widget;
    }else{
        list->tail->next = widget;
    }

    list->tail = widget;
};

void WIDGET_LIST_FREE_WIDGETS(WIDGET_LIST* list){
    if(!list) return;

    WIDGET* curr = list->head;
    while(curr){
        WIDGET* next = curr->next;
        WIDGET_LIST_FREE_WIDGETS(&curr->children);
        if(curr->DESTROY_WIDGET) curr->DESTROY_WIDGET(curr);
        curr = next;
    }

    list->head = NULL;
    list->tail = NULL;
}

void ADD_WIDGET(WIDGET* widget){
    if(!widget) return;

    if(TARGET_WIDGET){
        WIDGET_LIST_APPEND(&TARGET_WIDGET->children,widget);
        widget->parent = TARGET_WIDGET;
    }else{
        WIDGET_LIST_APPEND(TARGET_ROOT,widget);
    }
}

void WIDGET_LIST_DRAW_WIDGETS(WIDGET_LIST* list,SDL_Surface* surface){
    if(!list || !surface || !list->head) return;
    WIDGET* curr = list->head;
    while(curr){
        if(curr->DRAW_WIDGET) curr->DRAW_WIDGET(curr,surface);
        WIDGET_LIST_DRAW_WIDGETS(&curr->children,surface);
        curr = curr->next;
    }
}

WIDGET* WIDGET_LIST_HANDLE_EVENT(WIDGET_LIST* list,SDL_Event* e){
    if(!list || !e) return NULL;

    WIDGET* curr = list->tail;
    while(curr){
        WIDGET* child = WIDGET_LIST_HANDLE_EVENT(&curr->children,e);
        if(child) return child;

        if(curr->HANDLE_EVENT && curr->HANDLE_EVENT(curr,e)) return curr;
        curr = curr->prev;
    }

    return NULL;
}

// ---- WIDGET_MANAGER METHODS ----

WIDGET_MANAGER* CREATE_WIDGET_MANAGER(void){
    WIDGET_MANAGER* new_widget_manager = calloc(1,sizeof(WIDGET_MANAGER));
    if(!new_widget_manager) return NULL;
    if(!TARGET_ROOT) TARGET_ROOT = &new_widget_manager->ROOT;
    return new_widget_manager;
};

void DESTROY_WIDGET_MANAGER(WIDGET_MANAGER* manager){
    if(!manager) return;
    WIDGET_LIST_FREE_WIDGETS(&manager->ROOT);

    if(TARGET_ROOT==&manager->ROOT){
        TARGET_ROOT = NULL;
        TARGET_WIDGET = NULL;
    }

    free(manager);
};

void WIDGET_MANAGER_DRAW_WIDGETS(WIDGET_MANAGER* manager){
    if(!manager || !manager->surface || !manager->ROOT.head) return;
    WIDGET_LIST_DRAW_WIDGETS(&manager->ROOT,manager->surface);
}

void WIDGET_MANAGER_HANDLE_EVENT(WIDGET_MANAGER* manager,SDL_Event* e){
    if(!manager || !e) return;

    WIDGET* handled = WIDGET_LIST_HANDLE_EVENT(&manager->ROOT,e);

    if(handled){
        switch(e->type){
            case SDL_MOUSEMOTION:
                if(handled->hovered && manager->LAST_HOVERED!=handled){
                    if(manager->LAST_HOVERED) manager->LAST_HOVERED->hovered = false;
                    manager->LAST_HOVERED = handled;
                }

                break;
            case SDL_MOUSEBUTTONDOWN:
                if(handled->dragging){
                    manager->DRAGGING_WIDGET = handled;
                    manager->DRAG_OFFSET_X = e->button.x - handled->x;
                    manager->DRAG_OFFSET_Y = e->button.y - handled->y;
                }else if(handled->pressed){
                    manager->LAST_PRESSED = handled;
                }

                break;
        }
    }else{
        switch(e->type){
            case SDL_MOUSEMOTION:
                if(manager->LAST_HOVERED){
                    manager->LAST_HOVERED->hovered = false;
                    manager->LAST_HOVERED = NULL;
                }
                break;
        }
    }

    switch(e->type){
        case SDL_MOUSEMOTION:
            if(manager->DRAGGING_WIDGET){
                manager->DRAGGING_WIDGET->x = e->motion.x - manager->DRAG_OFFSET_X;
                manager->DRAGGING_WIDGET->y = e->motion.y - manager->DRAG_OFFSET_Y;
            }
            break;
        case SDL_MOUSEBUTTONUP:
            if(manager->DRAGGING_WIDGET){
                manager->DRAGGING_WIDGET->dragging = false;
                manager->DRAGGING_WIDGET = NULL;
            }

            if(manager->LAST_PRESSED){
                manager->LAST_PRESSED->pressed = false;
                manager->LAST_PRESSED = NULL;
            }

            break;
    }
}

// ---- WND ----

void DRAW_WND(WIDGET* widget,SDL_Surface* surface){
    if(!widget || !surface) return;

    WIDGET* w = widget;
    WND* wnd = (WND*)w;
    POINT abs = ABSOLUTE_WIDGET_POS(widget);

    fill_rect((SDL_Rect){abs.x,abs.y,w->w,WND_TAB_HEIGHT},w->hovered? 0xFF2563EB : wnd->tab_color,surface);

    if(wnd->title){
        DRAW_TEXT(
            &(TEXT){
                .buffer = wnd->title,
                .color = w->hovered? 0xFFFFFFFF : wnd->title_color,
                .font = DEFAULT_FONT,
                .font_size = 10,
                .rect = (RECT){abs.x+5,abs.y+5,w->w-10,10},
            },surface
        );
    }

    fill_rect((SDL_Rect){abs.x,abs.y+WND_TAB_HEIGHT,w->w,w->h},wnd->background_color,surface);
}

void DESTROY_WND(WIDGET* widget){
    free((WND*)widget);
};

bool WND_HANDLE_EVENT(WIDGET* w,SDL_Event* e){
    if(!w || !e) return false;
    
    POINT abs = ABSOLUTE_WIDGET_POS(w);

    switch(e->type){
        case SDL_MOUSEMOTION:
            bool IN_RECT = POINT_IN_RECT(
                (POINT){e->motion.x,e->motion.y},
                (RECT){abs.x,abs.y,w->w,WND_TAB_HEIGHT+w->h}
            );

            if(IN_RECT){
                if(!w->hovered) w->hovered = true;
                return true;
            }

            break;
        case SDL_MOUSEBUTTONDOWN:
            if(e->button.button==SDL_BUTTON_LEFT){
                bool IN_TAB = POINT_IN_RECT(
                    (POINT){e->button.x,e->button.y},
                    (RECT){abs.x,abs.y,w->w,WND_TAB_HEIGHT}
                );

                if(IN_TAB && !w->parent){
                    if(!w->dragging) w->dragging = true;
                    return true;
                }
            }

            break;
    }

    return false;
}

WND* CREATE_WND(int x,int y,size_t w,size_t h){
    if(!w || !h || (!TARGET_ROOT && !TARGET_WIDGET)) return NULL;

    WND* new_wnd = calloc(1,sizeof(WND));
    if(!new_wnd) return NULL;

    INIT_WIDGET(
        &new_wnd->widget,
        WND_TYPE,
        x,y,w,h,
        DRAW_WND,
        WND_HANDLE_EVENT,
        DESTROY_WND
    );

    new_wnd->title = "WINDOW";
    new_wnd->background_color = 0xff23293b;
    new_wnd->tab_color = 0xff3f4e6e;
    new_wnd->title_color = 0xFFFFFFFF;

    ADD_WIDGET((WIDGET*)new_wnd);

    return new_wnd;
};

// ---- LABEL

void DRAW_LABEL(WIDGET* widget,SDL_Surface* surface){
    if(!widget || !surface) return;

    WIDGET* w = widget;
    LABEL* label = (LABEL*)widget;
    POINT abs = ABSOLUTE_WIDGET_POS(widget);

    fill_rect((SDL_Rect){abs.x,abs.y,w->w,LABEL_TAB_HEIGHT},label->tab_color,surface);

    if(label->title){
        DRAW_TEXT(
            &(TEXT){
                .buffer = label->title,
                .color = label->title_color,
                .font = DEFAULT_FONT,
                .font_size = 10,
                .rect = (RECT){abs.x+2,abs.y+3,w->w-4,10}
            },surface
        );
    }

    fill_rect((SDL_Rect){abs.x,abs.y+LABEL_TAB_HEIGHT,w->w,w->h},label->background_color,surface);

    if(label->text.buffer){
        label->text.rect = (RECT){abs.x+5,abs.y+LABEL_TAB_HEIGHT+5,w->w-10,w->h-10};
        DRAW_TEXT(&label->text,surface);
    }
};

void DESTROY_LABEL(WIDGET* widget){
    free((LABEL*)widget);
};

LABEL* CREATE_LABEL(int x,int y,size_t w,size_t h){
    if(!w || !h || (!TARGET_ROOT && !TARGET_WIDGET)) return NULL;

    LABEL* new_label = calloc(1,sizeof(LABEL));
    if(!new_label) return NULL;

    INIT_WIDGET(
        &new_label->widget,
        LABEL_TYPE,
        x,y,w,h,
        DRAW_LABEL,
        NULL,
        DESTROY_LABEL
    );

    new_label->background_color = 0xFF1C140B;
    new_label->title_color = 0xFFFFB52E;
    new_label->tab_color = 0xFFA85D00;
    new_label->text.color = 0xFFFFB000;
    new_label->text.font_size = 8;

    ADD_WIDGET((WIDGET*)new_label);

    return new_label;
};

// ---- BTN

void DRAW_BTN(WIDGET* widget,SDL_Surface* surface){
    POINT abs = ABSOLUTE_WIDGET_POS(widget);
    BTN* btn = (BTN*)widget;

    int shadow_height = widget->h * 0.25;
    if(shadow_height<=0) shadow_height = 2; 
    int offset_y = widget->hovered? shadow_height/2 : 0;
    if(widget->pressed) offset_y*=2;

    fill_rect((SDL_Rect){abs.x,abs.y+offset_y,widget->w,widget->h},btn->background_color,surface);

    if(btn->text.buffer){
        btn->text.rect = (RECT){abs.x,abs.y+offset_y+2,widget->w,widget->h};
        DRAW_TEXT(&btn->text,surface);
    }

    fill_rect((SDL_Rect){abs.x,abs.y+widget->h+offset_y,widget->w,shadow_height-offset_y},btn->shadow_color,surface);
};

void DESTROY_BTN(WIDGET* widget){
    free((BTN*)widget);
};

bool BTN_HANDLE_EVENT(WIDGET* w,SDL_Event* e){
    if(!w || !e) return false;

    POINT abs = ABSOLUTE_WIDGET_POS(w);
    BTN* btn = (BTN*)w;

    switch(e->type){
        case SDL_MOUSEMOTION:
            bool IN_RECT = POINT_IN_RECT(
                (POINT){e->motion.x,e->motion.y},
                (RECT){abs.x,abs.y,w->w,w->h}
            );

            if(IN_RECT){
                if(!w->hovered) w->hovered = true;
                return true;
            }

            break;
        case SDL_MOUSEBUTTONDOWN:
            if(e->button.button==SDL_BUTTON_LEFT){
                IN_RECT = POINT_IN_RECT(
                    (POINT){e->motion.x,e->motion.y},
                    (RECT){abs.x,abs.y,w->w,w->h}
                );

                if(IN_RECT){
                    if(!w->pressed) w->pressed = true;
                    return true;
                }
            }
        case SDL_MOUSEBUTTONUP:
            if(e->button.button==SDL_BUTTON_LEFT){
                IN_RECT = POINT_IN_RECT(
                    (POINT){e->button.x,e->button.y},
                    (RECT){abs.x,abs.y,w->w,w->h}
                );

                if(IN_RECT && w->pressed){
                    if(btn->ON_CLICK) btn->ON_CLICK();
                    return true;
                }
            }

            break;
    }

    return false;
}

BTN* CREATE_BTN(int x,int y,size_t w,size_t h,char* text){
    if(!w || !h || (!TARGET_ROOT && !TARGET_WIDGET)) return NULL;

    BTN* new_btn = calloc(1,sizeof(BTN));
    if(!new_btn) return NULL;

    INIT_WIDGET(
        &new_btn->widget,
        BTN_TYPE,
        x,y,w,h,
        DRAW_BTN,
        BTN_HANDLE_EVENT,
        DESTROY_BTN
    );

    new_btn->background_color = 0xFF0F766E;
    new_btn->shadow_color = 0xFF134E4A;
    new_btn->text = (TEXT){
        .buffer = text,
        .color = 0xFFFFFFFF,
        .FLAGS = CENTER_X | CENTER_Y,
        .font = DEFAULT_FONT,
        .font_size = 10
    };SET_TEXT_DIMENSIONS(&new_btn->text);

    ADD_WIDGET((WIDGET*)new_btn);

    return new_btn;
};

// ---- CANVAS

void DRAW_CANVAS(WIDGET* widget,SDL_Surface* surface){
    if(!widget || !surface) return;

    POINT abs = ABSOLUTE_WIDGET_POS(widget);
    CANVAS* canvas = (CANVAS*)widget;

    fill_rect((SDL_Rect){abs.x,abs.y,widget->w,widget->h},canvas->background_color,surface);
};

void DESTROY_CANVAS(WIDGET* widget){
    free((CANVAS*)widget);
};

CANVAS* CREATE_CANVAS(int x,int y,size_t w,size_t h){
    if(!w || !h || (!TARGET_ROOT && !TARGET_WIDGET)) return NULL;

    CANVAS* new_canvas = calloc(1,sizeof(CANVAS));
    if(!new_canvas) return NULL;

    INIT_WIDGET(
        &new_canvas->widget,
        CANVAS_TYPE,
        x,y,w,h,
        DRAW_CANVAS,
        NULL,
        DESTROY_CANVAS
    );

    new_canvas->background_color = 0xFFFFFDF5;

    ADD_WIDGET((WIDGET*)new_canvas);

    return new_canvas;
};