#ifndef GUI_H
#define GUI_H

#include <stddef.h>
#include <stdint.h>
#include "text.h"
#include <stdbool.h>

typedef enum {
    WND_TYPE,
    LABEL_TYPE,
    BTN_TYPE,
    INPUT_TYPE,
    CANVAS_TYPE
} WIDGET_TYPE;

typedef struct WIDGET WIDGET;

typedef struct {
    WIDGET* head;
    WIDGET* tail;
} WIDGET_LIST;

typedef struct SDL_Surface SDL_Surface;
typedef union SDL_Event SDL_Event;

struct WIDGET {
    WIDGET_TYPE type;

    int x, y;
    size_t w, h;

    struct WIDGET* parent;
    WIDGET_LIST children;
    
    bool hovered,pressed,focused,dragging;

    void (*DRAW_WIDGET)(WIDGET*,SDL_Surface*);
    bool (*HANDLE_EVENT)(WIDGET*,SDL_Event*);
    void (*DESTROY_WIDGET)(WIDGET*);

    struct WIDGET* next;
    struct WIDGET* prev;
};

typedef struct {
    int x,y;
} POINT;

typedef struct {
    WIDGET_LIST ROOT;
    SDL_Surface* surface;

    WIDGET* LAST_HOVERED;
    WIDGET* DRAGGING_WIDGET;
    int DRAG_OFFSET_X;
    int DRAG_OFFSET_Y;
    WIDGET* LAST_PRESSED;
} WIDGET_MANAGER;

extern WIDGET_LIST* TARGET_ROOT;
extern WIDGET* TARGET_WIDGET;

// ---- WIDGET METHODS ----

void INIT_WIDGET(
    WIDGET* widget,
    WIDGET_TYPE type,
    int x, int y,
    size_t w, size_t h,
    void (*DRAW_WIDGET)(WIDGET*,SDL_Surface*),
    bool (*HANDLE_EVENT)(WIDGET*,SDL_Event*),
    void (*DESTROY_WIDGET)(WIDGET*)
);

POINT ABSOLUTE_WIDGET_POS(WIDGET* widget);
bool POINT_IN_RECT(POINT point,RECT rect);

// ---- WIDGET_LIST METHODS ----

void WIDGET_LIST_APPEND(WIDGET_LIST* list, WIDGET* widget);
void WIDGET_LIST_FREE_WIDGETS(WIDGET_LIST* list);
void ADD_WIDGET(WIDGET* widget);
void WIDGET_LIST_DRAW_WIDGETS(WIDGET_LIST* list,SDL_Surface* surface);
WIDGET* WIDGET_LIST_HANDLE_EVENT(WIDGET_LIST* list,SDL_Event* e);

// ---- WIDGET_MANAGER METHODS ----

WIDGET_MANAGER* CREATE_WIDGET_MANAGER(void);
void DESTROY_WIDGET_MANAGER(WIDGET_MANAGER* manager);
void WIDGET_MANAGER_DRAW_WIDGETS(WIDGET_MANAGER* manager);
void WIDGET_MANAGER_HANDLE_EVENT(WIDGET_MANAGER* manager,SDL_Event* e);

// ---- WND

#define WND_TAB_HEIGHT 20

typedef struct {
    WIDGET widget;
    uint32_t background_color;
    uint32_t tab_color;
    char* title;
    uint32_t title_color;
} WND;

void DRAW_WND(WIDGET* widget,SDL_Surface* surface);
void DESTROY_WND(WIDGET* widget);
WND* CREATE_WND(int x,int y,size_t w,size_t h);

// ---- LABEL

#define LABEL_TAB_HEIGHT 14

typedef struct {
    WIDGET widget;
    uint32_t background_color;
    uint32_t tab_color;
    char* title;
    uint32_t title_color;
    TEXT text;
} LABEL;

void DRAW_LABEL(WIDGET* widget,SDL_Surface* surface);
void DESTROY_LABEL(WIDGET* widget);
bool WND_HANDLE_EVENT(WIDGET* w,SDL_Event* e);
LABEL* CREATE_LABEL(int x,int y,size_t w,size_t h);

// ---- BTN

typedef struct {
    WIDGET widget;
    uint32_t background_color;
    uint32_t color;
    uint32_t shadow_color;
    TEXT text;
    void (*ON_CLICK)();
} BTN;

void DRAW_BTN(WIDGET* widget,SDL_Surface* surface);
bool BTN_HANDLE_EVENT(WIDGET* w,SDL_Event* e);
void DESTROY_LABEL(WIDGET* widget);
BTN* CREATE_BTN(int x,int y,size_t w,size_t h,char* text);

// ---- CANVAS

typedef struct {
    WIDGET widget;
    uint32_t background_color;
    void (*UPDATE)(WIDGET*,SDL_Surface*,float);
} CANVAS;

void DRAW_CANVAS(WIDGET* widget,SDL_Surface* surface);
void DESTROY_CANVAS(WIDGET* widget);
CANVAS* CREATE_CANVAS(int x,int y,size_t w,size_t h);

#endif