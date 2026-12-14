#include "home_input.h"

#include "backends.h"
#include "ui_controls_nav.h"

int oracles_home_focus_click(OraclesFocusClick *click, const SDL_Event *event, int gain_pending)
{
    switch (event->type) {
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            click->gained_ns = event->common.timestamp;
            click->due = !click->taken;
            click->taken = 0;
            return 0;
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            /* X11 hands the window the click that focused it; Windows and macOS keep it, so a late press is the player's. */
            const int focusing = gain_pending || (click->due && event->common.timestamp <= click->gained_ns + ORACLES_FOCUS_CLICK_NS);
            click->due = 0;
            click->taken = gain_pending;
            if (focusing) click->button = event->button.button;
            return focusing;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (!click->button || event->button.button != click->button) return 0;
            click->button = 0;
            return 1;
        default: return 0;
    }
}

int oracles_home_key_action(SDL_Keycode key, OraclesHomeAction *action)
{
    switch (key) {
        case SDLK_UP: *action = ORACLES_HOME_UP; return 1;
        case SDLK_DOWN: *action = ORACLES_HOME_DOWN; return 1;
        case SDLK_LEFT: *action = ORACLES_HOME_LEFT; return 1;
        case SDLK_RIGHT: *action = ORACLES_HOME_RIGHT; return 1;
        case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: *action = ORACLES_HOME_OK; return 1;
        case SDLK_ESCAPE: case SDLK_BACKSPACE: *action = ORACLES_HOME_BACK; return 1;
#ifdef __ANDROID__
        case SDLK_AC_BACK: *action = ORACLES_HOME_BACK; return 1;   /* Android's Back; elsewhere a key like any other */
#endif
        default: return 0;
    }
}

int oracles_home_button_action(const OraclesHomeNav *nav, const SDL_Event *event, int *trigger_held, OraclesHomeAction *action)
{
    int menu_button, menu_trigger;
    oracles_sdl_menu_input(nav->controls.menu_pad, &menu_button, &menu_trigger);
    if (event->type == SDL_EVENT_GAMEPAD_AXIS_MOTION) {
        if (!oracles_sdl_trigger_moved(event, menu_trigger, trigger_held)) return 0;
        *action = ORACLES_HOME_BACK;
        return 1;
    }
    if (event->type != SDL_EVENT_GAMEPAD_BUTTON_DOWN) return 0;
    const int button = oracles_sdl_pad_button(event);
    switch (button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP: *action = ORACLES_HOME_UP; return 1;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: *action = ORACLES_HOME_DOWN; return 1;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: *action = ORACLES_HOME_LEFT; return 1;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: *action = ORACLES_HOME_RIGHT; return 1;
        case SDL_GAMEPAD_BUTTON_SOUTH: *action = ORACLES_HOME_OK; return 1;   /* "a" */
        case SDL_GAMEPAD_BUTTON_EAST: *action = ORACLES_HOME_BACK; return 1;   /* "b" */
        case SDL_GAMEPAD_BUTTON_GUIDE: *action = ORACLES_HOME_BACK; return 1;   /* the menu's in a game, as Escape */
        default:
            if (button != menu_button) return 0;
            *action = ORACLES_HOME_BACK;
            return 1;
    }
}

OraclesHomeReread oracles_home_reread(const SDL_Event *event)
{
    if (event->type == SDL_EVENT_WINDOW_FOCUS_GAINED) return ORACLES_HOME_REREAD_FILES;
    if ((event->type >= SDL_EVENT_DISPLAY_FIRST && event->type <= SDL_EVENT_DISPLAY_LAST) || event->type == SDL_EVENT_WINDOW_RESIZED
        || event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || event->type == SDL_EVENT_WINDOW_SAFE_AREA_CHANGED)
        return ORACLES_HOME_REREAD_SCREEN;
    return ORACLES_HOME_REREAD_NONE;
}

int oracles_home_page_rereads(OraclesScreen before, OraclesScreen now) { return now == ORACLES_SCREEN_GAME && before != ORACLES_SCREEN_GAME; }

int oracles_home_menu_device(int source)
{
    switch (source) {
        case ORACLES_SDL_MENU_FROM_KEY: return ORACLES_INPUT_KEYBOARD;
        case ORACLES_SDL_MENU_FROM_PAD: return ORACLES_INPUT_GAMEPAD;
        case ORACLES_SDL_MENU_FROM_TOUCH: return ORACLES_INPUT_POINTER;
        default: return -1;
    }
}

int oracles_home_menu_by_key(int source) { return source != ORACLES_SDL_MENU_FROM_NONE; }

int oracles_home_trigger_held(const OraclesHomeNav *nav)
{
    int menu_button, menu_trigger;
    oracles_sdl_menu_input(nav->controls.menu_pad, &menu_button, &menu_trigger);
    return oracles_sdl_trigger_held(menu_trigger);
}

int oracles_home_capture(OraclesHomeNav *nav, const SDL_Event *event, OraclesHomeCommand *command)
{
    *command = ORACLES_HOME_STAY;
    if (nav->screen != ORACLES_SCREEN_CONTROLS || !nav->controls.capturing) return 0;
    if (event->type == SDL_EVENT_KEY_DOWN) {
        if (!event->key.repeat) *command = oracles_controls_capture_key(nav, SDL_GetKeyName(event->key.key));
        return 1;
    }
    const int menu = nav->controls.row == ORACLES_CONTROLS_ROW_MENU;
    const int turbo = nav->controls.row == ORACLES_CONTROLS_ROW_TURBO;
    if (event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
        const SDL_GamepadButton button = (SDL_GamepadButton)oracles_sdl_pad_button(event);
        int menu_button, menu_trigger;
        oracles_sdl_menu_input(nav->controls.menu_pad, &menu_button, &menu_trigger);
        if (button == SDL_GAMEPAD_BUTTON_GUIDE || (int)button == menu_button) { oracles_controls_cancel(nav); return 1; }
        const int keyboard_cell = !menu && (turbo ? nav->controls.column == ORACLES_CONTROLS_TURBO_KEY : nav->controls.column == 0 || nav->controls.column == 2);
        /* A keyboard cell waits for a key; a controller's B gives up waiting, as Escape does, and so in Menu's cell and
         * Turbo's while the game has B. */
        const int b_taken = menu ? !oracles_controls_menu_free(&nav->controls, "b") : turbo && !oracles_controls_turbo_pad_free(&nav->controls, "b");
        if ((keyboard_cell || b_taken) && button == SDL_GAMEPAD_BUTTON_EAST)
            oracles_controls_cancel(nav);
        else *command = oracles_controls_capture_button(nav, SDL_GetGamepadStringForButton(button));
        return 1;
    }
    /* Menu's cell and Turbo's button take a trigger pressed past half its travel too.  In Turbo's, the menu's trigger
     * is left to the screen: its Back, read with the trigger's hold, gives up waiting once for the whole press. */
    if (event->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && (menu || turbo)
        && (event->gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || event->gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)) {
        int held = 0, menu_button, menu_trigger;
        oracles_sdl_menu_input(nav->controls.menu_pad, &menu_button, &menu_trigger);
        if (turbo && (int)event->gaxis.axis == menu_trigger) return 0;
        if (oracles_sdl_trigger_pressed(event->gaxis.value, &held))
            *command = oracles_controls_capture_button(nav, SDL_GetGamepadStringForAxis((SDL_GamepadAxis)event->gaxis.axis));
        return 1;
    }
    /* What the capture does not take while it waits: the other keys' releases, the arrows' repeats. */
    return event->type == SDL_EVENT_KEY_UP || event->type == SDL_EVENT_GAMEPAD_BUTTON_UP;
}

int oracles_home_input_device(const SDL_Event *event, OraclesInputDevice *device)
{
    const int half = SDL_JOYSTICK_AXIS_MAX / 2;
    switch (event->type) {
        case SDL_EVENT_KEY_DOWN:
#ifdef __ANDROID__
            if (event->key.key == SDLK_AC_BACK) return 0;
#endif
            *device = ORACLES_INPUT_KEYBOARD;
            return 1;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: *device = ORACLES_INPUT_GAMEPAD; return 1;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            if (event->gaxis.value <= half && event->gaxis.value >= -half) return 0;
            *device = ORACLES_INPUT_GAMEPAD;
            return 1;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_FINGER_DOWN: *device = ORACLES_INPUT_POINTER; return 1;
        default: return 0;
    }
}
