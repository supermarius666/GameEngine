/*
 * input.h
 * Gestione centralizzata di tastiera e mouse tramite SDL3.
 */
#ifndef ENGINE_INPUT_H
#define ENGINE_INPUT_H

#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL.h>

typedef struct InputState {
    bool     keys_curr[SDL_SCANCODE_COUNT];
    bool     keys_prev[SDL_SCANCODE_COUNT];
    uint32_t mouse_curr;
    uint32_t mouse_prev;
    float    mouse_x;
    float    mouse_y;
    float    mouse_dx;
    float    mouse_dy;
    float    wheel_x;
    float    wheel_y;
} InputState;

/* Azzera lo stato iniziale dell'input. */
void input_init(InputState *input);

/* Prepara lo stato per un nuovo frame copiando lo stato corrente in quello precedente. */
void input_begin_frame(InputState *input);

/* Aggiorna lo stato dell'input a partire da un singolo evento SDL3. */
void input_process_event(InputState *input, const SDL_Event *event);

/* Query tastiera: premuto continuamente, appena premuto in questo frame, appena rilasciato. */
bool input_key_down(const InputState *input, SDL_Scancode key);
bool input_key_pressed(const InputState *input, SDL_Scancode key);
bool input_key_released(const InputState *input, SDL_Scancode key);

/* Query pulsanti del mouse (es. SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT). */
bool input_mouse_down(const InputState *input, uint8_t button);
bool input_mouse_pressed(const InputState *input, uint8_t button);
bool input_mouse_released(const InputState *input, uint8_t button);

#endif /* ENGINE_INPUT_H */
