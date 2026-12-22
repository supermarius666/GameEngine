/*
 * input.c
 * Implementazione della gestione input tastiera e mouse su SDL3.
 */
#include "engine/input.h"

#include <string.h>

static uint32_t input_button_mask(uint8_t button)
{
    if (button == 0 || button > 31) {
        return 0u;
    }
    return (1u << (uint32_t)(button - 1u));
}

void input_init(InputState *input)
{
    if (!input) {
        return;
    }
    memset(input, 0, sizeof(*input));
}

void input_begin_frame(InputState *input)
{
    if (!input) {
        return;
    }
    memcpy(input->keys_prev, input->keys_curr, sizeof(input->keys_curr));
    input->mouse_prev = input->mouse_curr;
    input->mouse_dx   = 0.0f;
    input->mouse_dy   = 0.0f;
    input->wheel_x    = 0.0f;
    input->wheel_y    = 0.0f;
}

void input_process_event(InputState *input, const SDL_Event *event)
{
    if (!input || !event) {
        return;
    }

    switch (event->type) {
        case SDL_EVENT_KEY_DOWN: {
            if (!event->key.repeat &&
                event->key.scancode >= 0 &&
                event->key.scancode < SDL_SCANCODE_COUNT) {
                input->keys_curr[event->key.scancode] = true;
            }
            break;
        }

        case SDL_EVENT_KEY_UP: {
            if (event->key.scancode >= 0 &&
                event->key.scancode < SDL_SCANCODE_COUNT) {
                input->keys_curr[event->key.scancode] = false;
            }
            break;
        }

        case SDL_EVENT_MOUSE_MOTION: {
            input->mouse_x  = event->motion.x;
            input->mouse_y  = event->motion.y;
            input->mouse_dx += event->motion.xrel;
            input->mouse_dy += event->motion.yrel;
            break;
        }

        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            input->mouse_x = event->button.x;
            input->mouse_y = event->button.y;
            input->mouse_curr |= input_button_mask(event->button.button);
            break;
        }

        case SDL_EVENT_MOUSE_BUTTON_UP: {
            input->mouse_x = event->button.x;
            input->mouse_y = event->button.y;
            input->mouse_curr &= ~input_button_mask(event->button.button);
            break;
        }

        case SDL_EVENT_MOUSE_WHEEL: {
            input->wheel_x += event->wheel.x;
            input->wheel_y += event->wheel.y;
            break;
        }

        default:
            break;
    }
}

bool input_key_down(const InputState *input, SDL_Scancode key)
{
    if (!input || key < 0 || key >= SDL_SCANCODE_COUNT) {
        return false;
    }
    return input->keys_curr[key];
}

bool input_key_pressed(const InputState *input, SDL_Scancode key)
{
    if (!input || key < 0 || key >= SDL_SCANCODE_COUNT) {
        return false;
    }
    return input->keys_curr[key] && !input->keys_prev[key];
}

bool input_key_released(const InputState *input, SDL_Scancode key)
{
    if (!input || key < 0 || key >= SDL_SCANCODE_COUNT) {
        return false;
    }
    return !input->keys_curr[key] && input->keys_prev[key];
}

bool input_mouse_down(const InputState *input, uint8_t button)
{
    if (!input) {
        return false;
    }
    uint32_t mask = input_button_mask(button);
    return (input->mouse_curr & mask) != 0u;
}

bool input_mouse_pressed(const InputState *input, uint8_t button)
{
    if (!input) {
        return false;
    }
    uint32_t mask = input_button_mask(button);
    return ((input->mouse_curr & mask) != 0u) && ((input->mouse_prev & mask) == 0u);
}

bool input_mouse_released(const InputState *input, uint8_t button)
{
    if (!input) {
        return false;
    }
    uint32_t mask = input_button_mask(button);
    return ((input->mouse_curr & mask) == 0u) && ((input->mouse_prev & mask) != 0u);
}
