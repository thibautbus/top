/* The controller's Escape, without a ROM or a display (SDL's dummy video, a software renderer, SDL's virtual
 * controllers): the left stick's click, Guide, or the button or trigger menu_pad= names ask for the pause menu, never
 * the game, and are Back on the home screen and in the pause, where they give up a capture; the device an event comes
 * from, which the key hints follow, kept from the home screen to the pause and back; the toast over the first game
 * started with a controller, shown once it was drawn; the game's image under the darkening on every page of the pause;
 * the mouse cursor hidden while the mouse stays still in play, shown in the pause and back on the home screen; the
 * click that brings the focus back to the pause, ignored; the files read again at the focus back and as a game's page
 * opens, the screen's size at a resize; Settings in 4:3 scrolled in its room, its edges faded, the key
 * hints untouched. */
#include "backends.h"
#include "cursor_idle.h"
#include "filter_preview.h"
#include "home_input.h"
#include "pause.h"
#include "sdl_backend_internal.h"
#include "sdl_filter.h"
#include "ui_draw.h"
#include "ui_page_layout.h"
#include "ui_controls_nav.h"

#include "ui_page_nav.h"
#include "ui_page.h"
#include "ui_font.h"
#include "ui_home.h"
#include "ui_layout.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); failures++; } } while (0)

/* A virtual gamepad whose buttons and triggers the test moves. */
static SDL_JoystickID attach_gamepad(void)
{
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = 6;
    desc.nbuttons = 15;
    return SDL_AttachVirtualJoystick(&desc);
}

/* What a session's backend gave the host until none was left: pauses, ends, the game's buttons pressed, hotkeys'
 * commands. */
typedef struct menu_events {
    int pauses, quits, commands;
    unsigned pressed;
} menu_events;

static menu_events polled(oracles_host_backend *backend)
{
    menu_events got = { 0, 0, 0, 0 };
    oracles_host_event event;
    int has_event = 1;
    while (has_event && backend->poll_event(backend->opaque, &event, &has_event) && has_event) {
        if (event.type == ORACLES_HOST_EVENT_PAUSE) got.pauses++;
        if (event.type == ORACLES_HOST_EVENT_QUIT) got.quits++;
        if (event.type == ORACLES_HOST_EVENT_COMMAND) got.commands++;
        if (event.type == ORACLES_HOST_EVENT_BUTTON && event.pressed) got.pressed |= event.button;
    }
    return got;
}

/* A press then a release of `button` of the virtual gamepad, both polled. */
static menu_events press(oracles_host_backend *backend, SDL_JoystickID pad, SDL_GamepadButton button)
{
    SDL_Joystick *joystick = SDL_GetJoystickFromID(pad);
    SDL_SetJoystickVirtualButton(joystick, (int)button, true);
    SDL_UpdateJoysticks();
    menu_events got = polled(backend);
    SDL_SetJoystickVirtualButton(joystick, (int)button, false);
    SDL_UpdateJoysticks();
    const menu_events released = polled(backend);
    got.pauses += released.pauses;
    got.quits += released.quits;
    got.commands += released.commands;
    got.pressed |= released.pressed;
    return got;
}

/* The trigger `axis` of the virtual gamepad moved to `percent` of its travel: a virtual gamepad's trigger reads its
 * joystick axis from SDL_JOYSTICK_AXIS_MIN, released, to the maximum. */
static void set_trigger(SDL_JoystickID pad, SDL_GamepadAxis axis, int percent)
{
    const long value = SDL_JOYSTICK_AXIS_MIN + (long)(SDL_JOYSTICK_AXIS_MAX - SDL_JOYSTICK_AXIS_MIN) * percent / 100;
    SDL_SetJoystickVirtualAxis(SDL_GetJoystickFromID(pad), (int)axis, (Sint16)value);
    SDL_UpdateJoysticks();
}

static menu_events pull(oracles_host_backend *backend, SDL_JoystickID pad, SDL_GamepadAxis axis, int percent)
{
    set_trigger(pad, axis, percent);
    return polled(backend);
}

static int nothing(menu_events got) { return !got.pauses && !got.quits && !got.commands && !got.pressed; }
static int one_pause(menu_events got) { return got.pauses == 1 && !got.quits && !got.commands && !got.pressed; }

/* A session (`pause_menu`: the home screen's) with the menu's input `menu` (NULL: the default) and the first hotkey
 * slot's button `hotkey` (NULL: none). */
static int menu_session(oracles_host_backend *backend, SDL_Window *window, SDL_Renderer *renderer, int pause_menu, const char *menu, const char *hotkey)
{
    oracles_sdl_options options = { 0 };
    options.scale = 4;
    options.window = window;
    options.renderer = renderer;
    options.pause_menu = pause_menu;
    options.menu_pad_name = menu;
    options.hotkey_pad_names[0] = hotkey;
    if (!oracles_sdl_backend_init(backend, &options)) return 0;
    if (backend->start(backend->opaque, 160, 144, 48000, 0)) { polled(backend); return 1; }
    backend->stop(backend->opaque);
    oracles_sdl_backend_release(backend);
    return 0;
}

static void menu_end(oracles_host_backend *backend)
{
    backend->stop(backend->opaque);
    oracles_sdl_backend_release(backend);
}

/* The controller's Escape in play: the left stick's click by default and Guide always ask for the pause menu (nothing
 * in a --rom session, which has none), and neither, nor their releases, reaches the game; another button free of the game and of the
 * hotkeys, or a trigger past half its travel, can be it instead; one the game or a hotkey has stays theirs, Guide
 * still asking. */
static void menu_inputs(SDL_Window *window, SDL_Renderer *renderer)
{
    const SDL_JoystickID pad = attach_gamepad();
    oracles_host_backend backend;
    CHECK(pad != 0);
    if (menu_session(&backend, window, renderer, 1, NULL, NULL)) {
        /* What asked for the pause, which its key hints follow. */
        CHECK(oracles_sdl_backend_menu_source(&backend) == ORACLES_SDL_MENU_FROM_NONE);
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_LEFT_STICK)));
        CHECK(oracles_sdl_backend_menu_source(&backend) == ORACLES_SDL_MENU_FROM_PAD);
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_GUIDE)));
        CHECK(nothing(press(&backend, pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 100)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0)));
        CHECK(press(&backend, pad, SDL_GAMEPAD_BUTTON_SOUTH).pressed == ORACLES_KEY_A);
        /* The device of the last input in play, which the reminder over the game names the key of. */
        CHECK(oracles_sdl_backend_last_input(&backend) == ORACLES_SDL_MENU_FROM_PAD);
        SDL_Event key;
        SDL_zero(key);
        key.type = SDL_EVENT_KEY_DOWN;
        key.key.key = SDLK_M;
        SDL_PushEvent(&key);
        CHECK(nothing(polled(&backend)) && oracles_sdl_backend_last_input(&backend) == ORACLES_SDL_MENU_FROM_KEY);
        menu_end(&backend);
    } else CHECK(0);
    /* Where there is no pause menu (--rom): neither the button, nor Guide, nor a trigger end the session, as before
     * the controller had an Escape; Escape still does. */
    if (menu_session(&backend, window, renderer, 0, NULL, NULL)) {
        CHECK(nothing(press(&backend, pad, SDL_GAMEPAD_BUTTON_LEFT_STICK)));
        CHECK(nothing(press(&backend, pad, SDL_GAMEPAD_BUTTON_GUIDE)));
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.key = SDLK_ESCAPE;
        SDL_PushEvent(&e);
        const menu_events got = polled(&backend);
        CHECK(got.quits == 1 && !got.pauses);
        menu_end(&backend);
    } else CHECK(0);
    if (menu_session(&backend, window, renderer, 0, "righttrigger", NULL)) {
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 100)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0)));
        menu_end(&backend);
    } else CHECK(0);
    /* Moved to the right stick's click: the left one's is nobody's. */
    if (menu_session(&backend, window, renderer, 1, "rightstick", NULL)) {
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_RIGHT_STICK)));
        CHECK(nothing(press(&backend, pad, SDL_GAMEPAD_BUTTON_LEFT_STICK)));
        menu_end(&backend);
    } else CHECK(0);
    /* None: Guide alone. */
    if (menu_session(&backend, window, renderer, 1, "", NULL)) {
        CHECK(nothing(press(&backend, pad, SDL_GAMEPAD_BUTTON_LEFT_STICK)));
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_GUIDE)));
        menu_end(&backend);
    } else CHECK(0);
    /* The game's A, and the d-pad, stay the game's. */
    if (menu_session(&backend, window, renderer, 1, "a", NULL)) {
        const menu_events got = press(&backend, pad, SDL_GAMEPAD_BUTTON_SOUTH);
        CHECK(got.pressed == ORACLES_KEY_A && !got.pauses);
        menu_end(&backend);
    } else CHECK(0);
    if (menu_session(&backend, window, renderer, 1, "dpup", NULL)) {
        const menu_events got = press(&backend, pad, SDL_GAMEPAD_BUTTON_DPAD_UP);
        CHECK(got.pressed == ORACLES_KEY_UP && !got.pauses);
        menu_end(&backend);
    } else CHECK(0);
    /* A hotkey slot's button stays the slot's; Guide still asks. */
    if (menu_session(&backend, window, renderer, 1, NULL, "leftstick")) {
        const menu_events got = press(&backend, pad, SDL_GAMEPAD_BUTTON_LEFT_STICK);
        CHECK(got.commands == 2 && !got.pauses && !got.pressed);   /* the slot's down and up */
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_GUIDE)));
        menu_end(&backend);
    } else CHECK(0);
    /* An unknown name keeps the default. */
    if (menu_session(&backend, window, renderer, 1, "nosuchbutton", NULL)) {
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_LEFT_STICK)));
        menu_end(&backend);
    } else CHECK(0);
    /* The right trigger: down past half its travel, once; up below a quarter.  Eased a little, then pressed again
     * without being let go, it asks nothing more; the left one, and the click it replaced, are nobody's. */
    if (menu_session(&backend, window, renderer, 1, "righttrigger", NULL)) {
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 40)));
        CHECK(one_pause(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 60)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 100)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 35)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 100)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 10)));
        CHECK(one_pause(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 100)));
        /* Held through the pause, which took the press that closed it: the next press is a new one. */
        oracles_sdl_backend_hold(&backend, 1);
        oracles_sdl_backend_hold(&backend, 0);
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 90)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0)));
        CHECK(one_pause(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 100)));
        /* Let go during a pause, whose events the backend never reads: a press after it asks again. */
        oracles_sdl_backend_hold(&backend, 1);
        set_trigger(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
        oracles_sdl_backend_hold(&backend, 0);
        CHECK(one_pause(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 100)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 100)));
        CHECK(nothing(pull(&backend, pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0)));
        CHECK(nothing(press(&backend, pad, SDL_GAMEPAD_BUTTON_LEFT_STICK)));
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_GUIDE)));
        menu_end(&backend);
    } else CHECK(0);
    SDL_DetachVirtualJoystick(pad);
}

/* The turbo on a trigger (pad_turbo=righttrigger), Hold or Toggle: pressed past half its travel, let go below a
 * quarter, as the menu's; the pause stops it, and a trigger held through it starts nothing until pressed again.  The
 * menu named on the same trigger leaves it to the turbo, Guide alone opening the menu. */
static void turbo_trigger(SDL_Window *window, SDL_Renderer *renderer)
{
    const SDL_JoystickID pad = attach_gamepad();
    const SDL_GamepadAxis right = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
    CHECK(pad != 0);
    for (int toggle = 0; toggle < 2; toggle++) {
        oracles_host_backend backend;
        oracles_sdl_options options = { 0 };
        options.scale = 4;
        options.window = window;
        options.renderer = renderer;
        options.pause_menu = 1;
        options.menu_pad_name = "righttrigger";
        options.turbo_pad_name = "righttrigger";
        options.turbo_toggle = toggle;
        if (!oracles_sdl_backend_init(&backend, &options)) { CHECK(0); continue; }
        if (!backend.start(backend.opaque, 160, 144, 48000, 0)) { CHECK(0); oracles_sdl_backend_release(&backend); continue; }
        polled(&backend);
        CHECK(nothing(pull(&backend, pad, right, 40)) && !oracles_sdl_backend_turbo(&backend));
        CHECK(nothing(pull(&backend, pad, right, 60)) && oracles_sdl_backend_turbo(&backend));
        CHECK(nothing(pull(&backend, pad, right, 35)) && oracles_sdl_backend_turbo(&backend));
        CHECK(nothing(pull(&backend, pad, right, 10)) && oracles_sdl_backend_turbo(&backend) == toggle);
        CHECK(nothing(pull(&backend, pad, right, 100)) && oracles_sdl_backend_turbo(&backend) == !toggle);
        CHECK(nothing(pull(&backend, pad, right, 0)) && !oracles_sdl_backend_turbo(&backend));
        CHECK(nothing(pull(&backend, pad, right, 100)) && oracles_sdl_backend_turbo(&backend));
        oracles_sdl_backend_hold(&backend, 1);
        CHECK(!oracles_sdl_backend_turbo(&backend));
        oracles_sdl_backend_hold(&backend, 0);
        CHECK(nothing(pull(&backend, pad, right, 90)) && !oracles_sdl_backend_turbo(&backend));
        CHECK(nothing(pull(&backend, pad, right, 0)) && !oracles_sdl_backend_turbo(&backend));
        CHECK(nothing(pull(&backend, pad, right, 100)) && oracles_sdl_backend_turbo(&backend));
        /* Let go during a pause, whose events the backend never reads: a press after it starts the turbo again. */
        oracles_sdl_backend_hold(&backend, 1);
        set_trigger(pad, right, 0);
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
        oracles_sdl_backend_hold(&backend, 0);
        CHECK(nothing(pull(&backend, pad, right, 100)) && oracles_sdl_backend_turbo(&backend));
        CHECK(nothing(pull(&backend, pad, right, 0)) && oracles_sdl_backend_turbo(&backend) == toggle);
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_GUIDE)));
        backend.stop(backend.opaque);
        oracles_sdl_backend_release(&backend);
    }
    SDL_DetachVirtualJoystick(pad);
}

/* An event as the home screen and the pause take it: a waiting cell's capture first (a trigger it took held still),
 * else the screen's action, a trigger read with `held`.  STORE when the capture stored. */
static OraclesHomeCommand screen_event(OraclesHomeNav *nav, const SDL_Event *e, int *held)
{
    OraclesHomeCommand command = ORACLES_HOME_STAY;
    OraclesHomeAction action;
    if (oracles_home_capture(nav, e, &command)) {
        if (command == ORACLES_HOME_STORE) *held = oracles_home_trigger_held(nav);
        return command;
    }
    if (oracles_home_button_action(nav, e, held, &action)) return oracles_home_act(nav, action);
    return ORACLES_HOME_STAY;
}

static void suspended(void *opaque) { (*(int *)opaque)++; }

/* What asked for the pause is the device its hints start from: Escape the keyboard, the controller's Escape the
 * controller, the touch controls' pause a pointer; Android's Back and a suspension (the background) none, the hints
 * keeping the device used last, even after the controller asked for the pause before. */
static void menu_device(SDL_Window *window, SDL_Renderer *renderer)
{
    CHECK(oracles_home_menu_device(ORACLES_SDL_MENU_FROM_KEY) == ORACLES_INPUT_KEYBOARD);
    CHECK(oracles_home_menu_device(ORACLES_SDL_MENU_FROM_PAD) == ORACLES_INPUT_GAMEPAD);
    CHECK(oracles_home_menu_device(ORACLES_SDL_MENU_FROM_TOUCH) == ORACLES_INPUT_POINTER);
    CHECK(oracles_home_menu_device(ORACLES_SDL_MENU_FROM_NONE) == -1);
    CHECK(oracles_home_menu_device(ORACLES_SDL_MENU_FROM_BACK) == -1);   /* Android's Back: a finger's or a controller's */
    /* Opened by its key, Android's Back included; not by a suspension, which no device asked. */
    CHECK(oracles_home_menu_by_key(ORACLES_SDL_MENU_FROM_KEY) && oracles_home_menu_by_key(ORACLES_SDL_MENU_FROM_PAD)
          && oracles_home_menu_by_key(ORACLES_SDL_MENU_FROM_TOUCH) && oracles_home_menu_by_key(ORACLES_SDL_MENU_FROM_BACK));
    CHECK(!oracles_home_menu_by_key(ORACLES_SDL_MENU_FROM_NONE));
    const SDL_JoystickID pad = attach_gamepad();
    oracles_host_backend backend;
    if (pad && menu_session(&backend, window, renderer, 1, NULL, NULL)) {
        int stores = 0;
        backend.watch_suspend(backend.opaque, suspended, &stores);
        CHECK(one_pause(press(&backend, pad, SDL_GAMEPAD_BUTTON_LEFT_STICK)) && oracles_sdl_backend_menu_source(&backend) == ORACLES_SDL_MENU_FROM_PAD
              && oracles_home_menu_by_key((int)oracles_sdl_backend_menu_source(&backend)));
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
        SDL_PushEvent(&e);
        oracles_host_event event;
        int has_event = 0;
        CHECK(backend.poll_event(backend.opaque, &event, &has_event) && has_event && event.type == ORACLES_HOST_EVENT_SUSPEND && stores == 1);
        CHECK(oracles_sdl_backend_menu_source(&backend) == ORACLES_SDL_MENU_FROM_NONE && !oracles_home_menu_by_key((int)oracles_sdl_backend_menu_source(&backend)));
        polled(&backend);
        backend.watch_suspend(backend.opaque, NULL, NULL);
        menu_end(&backend);
    } else CHECK(0);
    SDL_DetachVirtualJoystick(pad);
}

/* Two controllers' triggers are one menu input: one let go while the other is held lets nothing go, in play as on the
 * home screen and in the pause, so that the one still held does not ask again when it moves. */
static void two_triggers(SDL_Window *window, SDL_Renderer *renderer)
{
    const SDL_JoystickID one = attach_gamepad(), two = attach_gamepad();
    const SDL_GamepadAxis right = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
    oracles_host_backend backend;
    CHECK(one && two);
    if (menu_session(&backend, window, renderer, 1, "righttrigger", NULL)) {
        CHECK(one_pause(pull(&backend, one, right, 100)));
        CHECK(nothing(pull(&backend, two, right, 100)));
        CHECK(nothing(pull(&backend, two, right, 0)));
        CHECK(nothing(pull(&backend, one, right, 90)));
        CHECK(nothing(pull(&backend, one, right, 0)));
        CHECK(one_pause(pull(&backend, two, right, 100)));
        CHECK(nothing(pull(&backend, two, right, 0)));
        menu_end(&backend);
    } else CHECK(0);
    OraclesSdlPads pads = { { NULL }, 0 };
    oracles_sdl_pads_open(&pads);
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    snprintf(nav.controls.menu_pad, sizeof nav.controls.menu_pad, "righttrigger");
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    int held = oracles_home_trigger_held(&nav), backs[5] = { 0 };
    static const struct { int first, percent; } moves[5] = { { 1, 100 }, { 0, 100 }, { 0, 0 }, { 1, 90 }, { 1, 0 } };
    for (int m = 0; m < 5; m++) {
        set_trigger(moves[m].first ? one : two, right, moves[m].percent);
        SDL_Event e;
        OraclesHomeAction action;
        while (SDL_PollEvent(&e)) backs[m] += oracles_home_button_action(&nav, &e, &held, &action) && action == ORACLES_HOME_BACK;
    }
    CHECK(backs[0] == 1 && !backs[1] && !backs[2] && !backs[3] && !backs[4] && !held);
    oracles_sdl_pads_close(&pads);
    SDL_DetachVirtualJoystick(one);
    SDL_DetachVirtualJoystick(two);
}

/* A controller's button or trigger event of a gamepad that is not plugged in, as the home screen and the pause read it. */
static SDL_Event pad_event(Uint32 type, int input, Sint16 value)
{
    SDL_Event e;
    SDL_zero(e);
    e.type = type;
    if (type == SDL_EVENT_GAMEPAD_AXIS_MOTION) { e.gaxis.axis = (Uint8)input; e.gaxis.value = value; }
    else { e.gbutton.button = (Uint8)input; e.gbutton.down = true; }
    return e;
}

/* On the home screen and in the pause, the controller's Escape is Back, as B and Escape are: Guide, the menu's button
 * unless A, B or the d-pad are it, or its trigger once past half its travel. */
static void menu_in_launcher(void)
{
    /* menu_pad= names a button or one of the two triggers; a stick's axis is neither. */
    int button = 0, axis = 0;
    CHECK(oracles_sdl_menu_input("leftstick", &button, &axis) && button == SDL_GAMEPAD_BUTTON_LEFT_STICK && axis == SDL_GAMEPAD_AXIS_INVALID);
    CHECK(oracles_sdl_menu_input("righttrigger", &button, &axis) && button == SDL_GAMEPAD_BUTTON_INVALID && axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    CHECK(oracles_sdl_menu_input("lefttrigger", &button, &axis) && axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    CHECK(oracles_sdl_menu_input("", &button, &axis) && button == SDL_GAMEPAD_BUTTON_INVALID && axis == SDL_GAMEPAD_AXIS_INVALID);
    CHECK(!oracles_sdl_menu_input("leftx", &button, &axis) && !oracles_sdl_menu_input("nosuchbutton", &button, &axis));

    OraclesHomeNav nav;
    oracles_home_init(&nav);
    OraclesHomeAction action = ORACLES_HOME_UP;
    int held = 0;
    SDL_Event e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_LEFT_STICK, 0);
    CHECK(!strcmp(nav.controls.menu_pad, "leftstick") && oracles_home_button_action(&nav, &e, &held, &action) && action == ORACLES_HOME_BACK);
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_GUIDE, 0);
    action = ORACLES_HOME_UP;
    CHECK(oracles_home_button_action(&nav, &e, &held, &action) && action == ORACLES_HOME_BACK);
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_RIGHT_STICK, 0);
    CHECK(!oracles_home_button_action(&nav, &e, &held, &action));
    snprintf(nav.controls.menu_pad, sizeof nav.controls.menu_pad, "a");
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    CHECK(oracles_home_button_action(&nav, &e, &held, &action) && action == ORACLES_HOME_OK);
    snprintf(nav.controls.menu_pad, sizeof nav.controls.menu_pad, "lefttrigger");
    CHECK(oracles_home_trigger_held(&nav) == 0);
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 30000);
    action = ORACLES_HOME_UP;
    CHECK(oracles_home_button_action(&nav, &e, &held, &action) && action == ORACLES_HOME_BACK && held);
    CHECK(!oracles_home_button_action(&nav, &e, &held, &action));
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0);
    CHECK(!oracles_home_button_action(&nav, &e, &held, &action) && !held);
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 30000);
    CHECK(!oracles_home_button_action(&nav, &e, &held, &action));
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_LEFT_STICK, 0);
    CHECK(!oracles_home_button_action(&nav, &e, &held, &action));

    /* Controls' Menu cell waiting: a trigger past half its travel binds, a trigger barely pressed is swallowed, a
     * button the game has is not taken, and B gives up waiting while the game has it. */
    OraclesHomeCommand command;
    oracles_controls_open(&nav);
    snprintf(nav.controls.menu_pad, sizeof nav.controls.menu_pad, "leftstick");
    oracles_controls_click(&nav, 2, ORACLES_CONTROLS_ROW_MENU, -1);
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 5000);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STAY && nav.controls.capturing);
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_SOUTH, 0);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STAY && nav.controls.capturing);
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 30000);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STORE && !nav.controls.capturing);
    CHECK(!strcmp(nav.controls.menu_pad, "righttrigger"));
    oracles_controls_click(&nav, 2, ORACLES_CONTROLS_ROW_MENU, -1);
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_EAST, 0);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STAY && !nav.controls.capturing);
    CHECK(!strcmp(nav.controls.menu_pad, "righttrigger"));
    /* R3 is the turbo's: Menu leaves it to it, and takes it once the turbo has none. */
    oracles_controls_click(&nav, 2, ORACLES_CONTROLS_ROW_MENU, -1);
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_RIGHT_STICK, 0);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STAY && nav.controls.capturing && !strcmp(nav.controls.menu_pad, "righttrigger"));
    oracles_controls_cancel(&nav);
    /* Turbo's button waiting: a trigger past half its travel binds, one barely pressed is swallowed; the menu's trigger
     * gives up waiting, as its button does; its key's cell takes none. */
    oracles_controls_click(&nav, ORACLES_CONTROLS_TURBO_PAD, ORACLES_CONTROLS_ROW_TURBO, -1);
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 5000);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STAY && nav.controls.capturing);
    int screen_held = 0;
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 30000);
    CHECK(!screen_event(&nav, &e, &screen_held) && !nav.controls.capturing && nav.screen == ORACLES_SCREEN_CONTROLS && screen_held);
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32000);   /* the same press, further */
    CHECK(!screen_event(&nav, &e, &screen_held) && nav.screen == ORACLES_SCREEN_CONTROLS && !strcmp(nav.controls.turbo_pad, "rightstick"));
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 0);
    CHECK(!screen_event(&nav, &e, &screen_held) && !screen_held);
    oracles_controls_click(&nav, ORACLES_CONTROLS_TURBO_PAD, ORACLES_CONTROLS_ROW_TURBO, -1);
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 30000);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STORE && !nav.controls.capturing && !strcmp(nav.controls.turbo_pad, "lefttrigger"));
    oracles_controls_click(&nav, ORACLES_CONTROLS_TURBO_KEY, ORACLES_CONTROLS_ROW_TURBO, -1);
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 30000);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STAY && nav.controls.capturing);
    oracles_controls_cancel(&nav);
    nav.controls.turbo_pad[0] = 0;
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_RIGHT_STICK, 0);
    oracles_controls_click(&nav, 2, ORACLES_CONTROLS_ROW_MENU, -1);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STORE && !strcmp(nav.controls.menu_pad, "rightstick"));

    /* A slot's button waiting: the controller's Escape, the menu's button or Guide, gives up as the hint says ("R3
     * Cancel"), the slot's button kept; another button binds. */
    oracles_controls_click(&nav, 3, 0, -1);
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_RIGHT_STICK, 0);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STAY && !nav.controls.capturing);
    CHECK(!strcmp(nav.controls.hotkey_pads[0], "x") && !strcmp(nav.controls.menu_pad, "rightstick"));
    OraclesHomeHint hints[ORACLES_HOME_MAX_HINTS];
    oracles_controls_click(&nav, 3, 0, -1);
    oracles_home_input(&nav, ORACLES_INPUT_GAMEPAD);
    CHECK(oracles_home_hints(&nav, hints) == 1 && !strcmp(hints[0].key, "R3") && !strcmp(hints[0].label, "Cancel"));
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_GUIDE, 0);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STAY && !nav.controls.capturing);
    oracles_controls_click(&nav, 3, 0, -1);
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_LEFT_STICK, 0);
    CHECK(oracles_home_capture(&nav, &e, &command) && command == ORACLES_HOME_STORE && !strcmp(nav.controls.hotkey_pads[0], "leftstick"));
}

/* The device an event comes from, which the key hints follow: a key, a controller's button, its stick or trigger past
 * half its travel, a click or a touch; not a release, a slight move, the pointer's motion. */
static void input_devices(void)
{
    OraclesInputDevice device = ORACLES_INPUT_POINTER;
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.key = SDLK_F5;
    CHECK(oracles_home_input_device(&e, &device) && device == ORACLES_INPUT_KEYBOARD);
    e.type = SDL_EVENT_KEY_UP;
    CHECK(!oracles_home_input_device(&e, &device));
    e = pad_event(SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_NORTH, 0);
    CHECK(oracles_home_input_device(&e, &device) && device == ORACLES_INPUT_GAMEPAD);
    device = ORACLES_INPUT_POINTER;
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_LEFTX, 8000);
    CHECK(!oracles_home_input_device(&e, &device));
    e = pad_event(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_GAMEPAD_AXIS_LEFTY, -30000);
    CHECK(oracles_home_input_device(&e, &device) && device == ORACLES_INPUT_GAMEPAD);
    SDL_zero(e);
    e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    CHECK(oracles_home_input_device(&e, &device) && device == ORACLES_INPUT_POINTER);
    e.type = SDL_EVENT_MOUSE_MOTION;
    CHECK(!oracles_home_input_device(&e, &device));
    e.type = SDL_EVENT_FINGER_DOWN;
    device = ORACLES_INPUT_KEYBOARD;
    CHECK(oracles_home_input_device(&e, &device) && device == ORACLES_INPUT_POINTER);
}

/* The device used last on the home screen is the pause's until one is used there, and the home screen's again after
 * the game; a key pressed is remembered with it. */
static void device_kept(SDL_Renderer *renderer)
{
    OraclesUiDraw *draw = oracles_ui_draw_create(renderer);
    OraclesHomeNav home, back;
    oracles_home_init(&home);
    oracles_home_init(&back);
    oracles_home_input(&home, ORACLES_INPUT_KEYBOARD);
    oracles_home_input(&home, ORACLES_INPUT_GAMEPAD);
    CHECK(home.device == ORACLES_INPUT_GAMEPAD && home.keyboard_used && back.device != ORACLES_INPUT_GAMEPAD && !back.keyboard_used);
    OraclesPause *pause = draw ? oracles_pause_create(draw, NULL, ORACLES_HOME_GAME_AGES, ORACLES_PROFILE_ENHANCED, 0, 0, &home) : NULL;
    CHECK(pause != NULL);
    if (pause) {
        oracles_pause_input(pause, &back);
        CHECK(back.device == ORACLES_INPUT_GAMEPAD && back.keyboard_used);
    }
    oracles_pause_destroy(pause);
    oracles_ui_draw_destroy(draw);
}

/* Each game started names the key that opens the menu on the device used last, until the player opened it by its key,
 * ten games at most: from the first frame that shows the status bar in play, counted once drawn. */
static void reminder(SDL_Renderer *renderer)
{
    char text[64];
    oracles_controls_menu_tip(ORACLES_INPUT_GAMEPAD, 0, "leftstick", text, sizeof text);
    CHECK(!strcmp(text, "L3 opens the menu"));
    oracles_controls_menu_tip(ORACLES_INPUT_GAMEPAD, 1, "leftstick", text, sizeof text);
    CHECK(!strcmp(text, "L3 or Back opens the menu"));
    oracles_controls_menu_tip(ORACLES_INPUT_GAMEPAD, 0, "righttrigger", text, sizeof text);
    CHECK(!strcmp(text, "RT opens the menu"));
    oracles_controls_menu_tip(ORACLES_INPUT_KEYBOARD, 0, "leftstick", text, sizeof text);
    CHECK(!strcmp(text, "Esc opens the menu"));
    oracles_controls_menu_tip(ORACLES_INPUT_KEYBOARD, 1, "leftstick", text, sizeof text);   /* a handheld's buttons as keys */
    CHECK(!strcmp(text, "Back opens the menu"));
    oracles_controls_menu_tip(ORACLES_INPUT_GAMEPAD, 0, "", text, sizeof text);   /* no button: Guide alone */
    CHECK(!strcmp(text, "Guide opens the menu"));
    oracles_controls_menu_tip(ORACLES_INPUT_GAMEPAD, 1, "", text, sizeof text);
    CHECK(!strcmp(text, "Back opens the menu"));
    oracles_controls_menu_tip(ORACLES_INPUT_POINTER, 1, "leftstick", text, sizeof text);
    CHECK(!strcmp(text, "The pause button opens the menu"));
    oracles_controls_menu_tip(ORACLES_INPUT_POINTER, 0, "leftstick", text, sizeof text);   /* a mouse: the keyboard's */
    CHECK(!strcmp(text, "Esc opens the menu"));
    /* Due at each game until shown ten times or dismissed. */
    int count = 0, games = 0;
    while (oracles_controls_menu_tip_due(count) && games < 20) { count = oracles_controls_tip_shown(count, ORACLES_MENU_TIPS); games++; }
    CHECK(games == ORACLES_MENU_TIPS && count == ORACLES_TIP_OFF);
    CHECK(!oracles_controls_menu_tip_due(ORACLES_TIP_OFF) && oracles_controls_tip_shown(ORACLES_TIP_OFF, ORACLES_MENU_TIPS) == ORACLES_TIP_OFF);
    CHECK(oracles_controls_tip_shown(0, ORACLES_HOTKEYS_TIPS) == 1 && oracles_controls_tip_shown(2, ORACLES_HOTKEYS_TIPS) == ORACLES_TIP_OFF);
    /* A text longer than its field loses its end on a character's boundary, never half a character. */
    oracles_ui_copy_whole(text, 8, "Menu \xc2\xb7 L3");
    CHECK(!strcmp(text, "Menu \xc2\xb7"));
    oracles_ui_copy_whole(text, 7, "Menu \xc2\xb7 L3");
    CHECK(!strcmp(text, "Menu "));
    oracles_controls_menu_tip(ORACLES_INPUT_GAMEPAD, 0, "\xc3\xa9\xc3\xa9", text, 4);
    CHECK(!strcmp(text, "\xc3\xa9"));
    OraclesUiDraw *draw = oracles_ui_draw_create(renderer);
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    OraclesPause *pause = draw ? oracles_pause_create(draw, NULL, ORACLES_HOME_GAME_AGES, ORACLES_PROFILE_ENHANCED, 0, 0, &nav) : NULL;
    CHECK(pause != NULL);
    if (pause) {
        const OraclesPauseFrame title = { 0, ORACLES_INPUT_GAMEPAD, 480, 270, 0, 0 }, play = { 1, ORACLES_INPUT_GAMEPAD, 480, 270, 0, 0 };
        CHECK(oracles_pause_overlay(pause, renderer, &play) && !oracles_pause_reminder_drawn(pause) && !oracles_pause_reminder_pending(pause));
        oracles_pause_reminder(pause, "leftstick");
        CHECK(oracles_pause_reminder_pending(pause) && !oracles_pause_reminder_drawn(pause));
        /* A title, a menu or a cutscene: it waits, drawing nothing. */
        CHECK(oracles_pause_overlay(pause, renderer, &title) && !oracles_pause_reminder_drawn(pause));
        CHECK(oracles_pause_overlay(pause, renderer, &play) && oracles_pause_reminder_drawn(pause));
        /* Shown, it stays its time whatever follows. */
        CHECK(oracles_pause_overlay(pause, renderer, &title) && oracles_pause_reminder_pending(pause));
    }
    oracles_pause_destroy(pause);
    /* F7's refusal, then F7 again once it has faded: the overlay is kept when nothing is left to draw, and the second
     * refusal shows (the backend drops an overlay that returns 0). */
    pause = draw ? oracles_pause_create(draw, NULL, ORACLES_HOME_GAME_AGES, ORACLES_PROFILE_FAITHFUL, 0, 0, &nav) : NULL;
    CHECK(pause != NULL);
    if (pause) {
        const OraclesPauseFrame play = { 1, ORACLES_INPUT_KEYBOARD, 160, 144, 0, 0 };
        oracles_pause_notice(pause, "No savestate yet");
        CHECK(oracles_pause_overlay_pending(pause) && oracles_pause_overlay_at(pause, renderer, &play, 1000.0) && oracles_pause_overlay_pending(pause));
        CHECK(oracles_pause_overlay_at(pause, renderer, &play, 1000.0 + 4700.0) && !oracles_pause_overlay_pending(pause));
        oracles_pause_notice(pause, "No savestate yet");
        CHECK(oracles_pause_overlay_pending(pause) && oracles_pause_overlay_at(pause, renderer, &play, 6000.0) && oracles_pause_overlay_pending(pause));
        CHECK(oracles_pause_overlay_at(pause, renderer, &play, 6000.0 + 4700.0) && !oracles_pause_overlay_pending(pause));
    }
    oracles_pause_destroy(pause);
    oracles_ui_draw_destroy(draw);
}

/* Display › Picture's Filter changed from the pause: the renderer's users hear of it, the session's backend setting the
 * game's presentation again, made again or not; the pause takes the window's renderer back and draws its menu in the
 * window's pixels, never through the game's presentation, until it resumes. */
typedef struct filter_pause {
    SDL_Window *window;
    OraclesUiDraw *draw;
    int step, changes, paints, enlarged, stale;
    const char *filters[2];
} filter_pause;

static const SDL_Keycode filter_keys[] = { SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_RETURN, SDLK_DOWN, SDLK_DOWN, SDLK_DOWN, SDLK_DOWN,
                                           SDLK_DOWN, SDLK_DOWN, SDLK_RETURN, SDLK_DOWN, SDLK_RIGHT, SDLK_RIGHT, SDLK_RIGHT,
                                           SDLK_RIGHT, SDLK_LEFT, SDLK_LEFT, SDLK_LEFT, SDLK_LEFT, SDLK_ESCAPE, SDLK_ESCAPE,
                                           SDLK_ESCAPE };

/* Each drawing of the game's image: the presentation the menu draws through, then the next key. */
static int filter_paint(void *opaque, SDL_Renderer *renderer, const SDL_FRect *image)
{
    (void)image;
    filter_pause *f = opaque;
    int w = 0, h = 0;
    SDL_RendererLogicalPresentation mode = SDL_LOGICAL_PRESENTATION_DISABLED;
    SDL_GetRenderLogicalPresentation(renderer, &w, &h, &mode);
    f->paints++;
    if (mode != SDL_LOGICAL_PRESENTATION_DISABLED) f->enlarged++;
    if (renderer != SDL_GetRenderer(f->window)) f->stale++;
    if (f->step < (int)(sizeof filter_keys / sizeof filter_keys[0])) {
        SDL_Event e;
        SDL_zero(e);
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.key = filter_keys[f->step++];
        SDL_PushEvent(&e);
    }
    return 1;
}

static int filter_changed(void *opaque)
{
    filter_pause *f = opaque;
    oracles_sdl_renderer_swap(SDL_GetRenderer(f->window), f->filters[f->changes++ % 2]);
    return 0;
}

static void filter_heard(void *opaque, SDL_Renderer *renderer) { oracles_ui_draw_rebind(((filter_pause *)opaque)->draw, renderer); }

static void filter_from_pause(int remade)
{
    SDL_Window *window = SDL_CreateWindow("filter", 1280, 720, 0);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, SDL_SOFTWARE_RENDERER) : NULL;
    oracles_host_backend backend;
    OraclesUiDraw *draw = renderer ? oracles_ui_draw_create(renderer) : NULL;
    if (!draw || !menu_session(&backend, window, renderer, 1, NULL, NULL)) { CHECK(0); return; }
    filter_pause f = { window, draw, 0, 0, 0, 0, 0, { "smooth", "off" } };
    oracles_sdl_filters_refused();   /* Scanlines, CRT and LCD stepped over as the device's, whatever the video driver */
    oracles_sdl_renderer_listen(filter_heard, &f);
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    OraclesPause *pause = oracles_pause_create(draw, NULL, ORACLES_HOME_GAME_AGES, ORACLES_PROFILE_ENHANCED, 0, 0, &nav);
    OraclesPauseSession session;
    memset(&session, 0, sizeof session);
    session.opaque = &f;
    session.game_image = filter_paint;
    session.settings_changed = filter_changed;
    session.device = -1;
    session.window = -1;
    SDL_Texture *frame = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 160, 144);
    /* A change of renderer, which ORACLES_RENDERER=gpu asks for whatever the filter: the GPU renderer, or where none
     * can be made (SDL's dummy video), the usual one made again. */
    if (remade) SDL_setenv_unsafe("ORACLES_RENDERER", "gpu", 1);
    const unsigned remade_before = oracles_sdl_filter_changes(1);
    CHECK(pause && oracles_pause_run(pause, window, renderer, frame, 160, 144, &session) == ORACLES_PAUSE_RESUME);
    if (remade) SDL_unsetenv_unsafe("ORACLES_RENDERER");
    CHECK(f.changes == 2 && f.step == (int)(sizeof filter_keys / sizeof filter_keys[0]));
    CHECK(remade ? oracles_sdl_filter_changes(1) > remade_before : oracles_sdl_filter_changes(1) == remade_before);
    CHECK(f.paints > 3 && f.enlarged == 0 && f.stale == 0);
    oracles_sdl_renderer_unlisten(&f);
    oracles_pause_destroy(pause);
    if (frame && !remade) SDL_DestroyTexture(frame);
    menu_end(&backend);
    oracles_ui_draw_destroy(draw);
    oracles_sdl_filter_forget(SDL_GetRenderer(window));
    SDL_DestroyRenderer(SDL_GetRenderer(window));
    oracles_sdl_gpu_device_release();
    SDL_DestroyWindow(window);
}

/* A shader filter chosen where the GPU renderer cannot be made (SDL's dummy video has no Vulkan window): the usual
 * renderer made again draws the filter before, which is chosen again, and a shader filter chosen after it on the same
 * renderer is taken back too; from a shader filter kept from the start, which that renderer cannot draw either, to none. */
static void filter_taken_back(void)
{
    SDL_Window *window = SDL_CreateWindow("taken back", 640, 480, 0);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, SDL_SOFTWARE_RENDERER) : NULL;
    if (!renderer) { CHECK(0); return; }
    oracles_sdl_filter_start("smooth");
    const unsigned remade = oracles_sdl_filter_changes(1);
    renderer = oracles_sdl_renderer_swap(renderer, "scanlines");
    CHECK(renderer && renderer == SDL_GetRenderer(window));
    CHECK(oracles_sdl_filter_changes(1) == remade + 1);
    CHECK(!strcmp(oracles_sdl_filter_name(), "smooth") && oracles_sdl_filter_index() == ORACLES_DISPLAY_FILTER_SMOOTH);
    CHECK(!oracles_sdl_filters_runnable());
    CHECK(renderer && !oracles_sdl_filter_open(renderer));
    CHECK(oracles_sdl_filter_kept());
    renderer = oracles_sdl_renderer_swap(renderer, "crt");
    CHECK(renderer && oracles_sdl_filter_changes(1) == remade + 1);
    CHECK(!strcmp(oracles_sdl_filter_name(), "smooth") && oracles_sdl_filter_kept());
    oracles_sdl_filter_start("scanlines");
    renderer = oracles_sdl_renderer_swap(renderer, "crt");
    CHECK(renderer && !strcmp(oracles_sdl_filter_name(), "off") && !oracles_sdl_filter_kept());
    renderer = oracles_sdl_renderer_swap(renderer, "off");
    CHECK(renderer && !strcmp(oracles_sdl_filter_name(), "off"));
    if (renderer) {
        oracles_sdl_filter_forget(renderer);
        SDL_DestroyRenderer(renderer);
    }
    oracles_sdl_gpu_device_release();
    SDL_DestroyWindow(window);
}

/* A GPU renderer refused where the device was made: the shader filters say they cannot run from then on.  SDL's
 * offscreen video, which has Vulkan where the system does (lavapipe); skipped where no device can be made. */
static void filters_refused(void)
{
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) { printf("filters refused: no offscreen video, skipped\n"); return; }
    SDL_Renderer *renderer = oracles_sdl_gpu_renderer(NULL, 0);
    if (!renderer) printf("filters refused: no GPU device here (%s), skipped\n", SDL_GetError());
    else {
        CHECK(oracles_sdl_filters_runnable());
        oracles_sdl_filters_refused();
        CHECK(!oracles_sdl_filters_runnable());
        SDL_DestroyRenderer(renderer);
    }
    oracles_sdl_gpu_device_release();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

typedef struct LostHeard {
    int gone, made;
    SDL_Renderer *renderer;
} LostHeard;

static void lost_heard(void *opaque, SDL_Renderer *renderer)
{
    LostHeard *heard = opaque;
    if (renderer) heard->made++;
    else heard->gone++;
    heard->renderer = renderer;
}

/* A present that leaves the surface lost, as SDL's does when it made the swapchain again on the surface Android took away. */
static bool SDLCALL lost_present(SDL_Renderer *renderer)
{
    SDL_RenderPresent(renderer);
    return SDL_SetError("vkGetPhysicalDeviceSurfaceCapabilitiesKHR VK_ERROR_SURFACE_LOST_KHR");
}

/* The cursor's wait alone: hidden once the mouse stayed still two seconds in play, shown again by its move, in the
 * pause menu and at the end, the wait counted again from the resume; where a finger points (Android), counted only
 * once a mouse moved, a pen showing it again then as a mouse does, and never making it hide before. */
static void cursor_idle_wait(void)
{
    const uint64_t s = ORACLES_CURSOR_IDLE_NS;
    OraclesCursorIdle c = { 0, 1, 0 };
    CHECK(!oracles_cursor_idle_play(&c, 1000));
    CHECK(!oracles_cursor_idle_due(&c, 1000 + s - 1));
    CHECK(oracles_cursor_idle_due(&c, 1000 + s) && c.hidden);
    CHECK(!oracles_cursor_idle_counting(&c) && !oracles_cursor_idle_due(&c, 3 * s));
    CHECK(oracles_cursor_idle_moved(&c, 3 * s) && !c.hidden);
    CHECK(!oracles_cursor_idle_moved(&c, 3 * s + 10));
    CHECK(!oracles_cursor_idle_due(&c, 4 * s + 9) && oracles_cursor_idle_due(&c, 4 * s + 10));
    CHECK(oracles_cursor_idle_pen(&c, 4 * s + 20) && !c.hidden);
    CHECK(!oracles_cursor_idle_due(&c, 5 * s + 19) && oracles_cursor_idle_due(&c, 5 * s + 20));
    CHECK(oracles_cursor_idle_shown(&c) && !c.hidden && !oracles_cursor_idle_shown(&c));
    CHECK(!oracles_cursor_idle_play(&c, 10 * s));
    CHECK(!oracles_cursor_idle_due(&c, 11 * s - 1) && oracles_cursor_idle_due(&c, 11 * s));
    CHECK(oracles_cursor_idle_play(&c, 12 * s) && !c.hidden);
    CHECK(!oracles_cursor_idle_due(&c, 12 * s - 1));
    OraclesCursorIdle touch = { 0, 0, 0 };
    CHECK(!oracles_cursor_idle_play(&touch, 0));
    CHECK(!oracles_cursor_idle_counting(&touch) && !oracles_cursor_idle_due(&touch, 5 * s) && !touch.hidden);
    CHECK(!oracles_cursor_idle_pen(&touch, 5 * s) && !touch.armed && !oracles_cursor_idle_due(&touch, 8 * s));
    CHECK(!oracles_cursor_idle_moved(&touch, 9 * s) && touch.armed);
    CHECK(!oracles_cursor_idle_due(&touch, 10 * s - 1) && oracles_cursor_idle_due(&touch, 10 * s));
    CHECK(oracles_cursor_idle_pen(&touch, 11 * s) && !touch.hidden);
}

/* A mouse event of the session's window from `which` (SDL_TOUCH_MOUSEID: made by SDL of a finger, SDL_PEN_MOUSEID: of
 * a pen), its own time `at_ns` (0: now). */
static void push_mouse(SDL_EventType type, SDL_MouseID which, uint64_t at_ns)
{
    SDL_Event e;
    SDL_zero(e);
    e.type = type;
    e.common.timestamp = at_ns;
    if (type == SDL_EVENT_MOUSE_MOTION) { e.motion.which = which; e.motion.x = 40.0f; e.motion.y = 30.0f; e.motion.xrel = 1.0f; }
    else if (type == SDL_EVENT_MOUSE_WHEEL) { e.wheel.which = which; e.wheel.y = 1.0f; }
    else { e.button.which = which; e.button.button = SDL_BUTTON_LEFT; e.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN; }
    SDL_PushEvent(&e);
}

/* The session's mouse still for the whole wait (its last move put that far back), then polled: 1 when the cursor hid. */
static int still(oracles_host_backend *backend)
{
    sdl_backend *state = backend->opaque;
    state->cursor.since_ns = SDL_GetTicksNS() - ORACLES_CURSOR_IDLE_NS;
    return nothing(polled(backend)) && !SDL_CursorVisible();
}

/* The event `type` of `which` pushed and polled: 1 when the cursor is shown after it and the game had nothing of it. */
static int shown_by(oracles_host_backend *backend, SDL_EventType type, SDL_MouseID which, uint64_t at_ns)
{
    push_mouse(type, which, at_ns);
    return nothing(polled(backend)) && SDL_CursorVisible();
}

/* The cursor in a session: a mouse still for the wait hides it; a finger's mouse events leave it hidden; a mouse's
 * move, a button's press and its release, its wheel, and on a desktop a pen, show it, whatever their own time
 * says; the pause menu shows it and the resume keeps it shown, the end gives it back to the home screen shown; none of
 * it reaches the game. */
static void cursor_in_play(SDL_Window *window, SDL_Renderer *renderer)
{
    while (SDL_GetTicksNS() < ORACLES_CURSOR_IDLE_NS) SDL_Delay(20);
    oracles_host_backend backend;
    if (!menu_session(&backend, window, renderer, 1, NULL, NULL)) { CHECK(0); return; }
    CHECK(SDL_CursorVisible());
    CHECK(nothing(polled(&backend)) && SDL_CursorVisible());
    CHECK(still(&backend));
    push_mouse(SDL_EVENT_MOUSE_MOTION, SDL_TOUCH_MOUSEID, 0);
    push_mouse(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_TOUCH_MOUSEID, 0);
    push_mouse(SDL_EVENT_MOUSE_BUTTON_UP, SDL_TOUCH_MOUSEID, 0);
    push_mouse(SDL_EVENT_MOUSE_WHEEL, SDL_TOUCH_MOUSEID, 0);
    CHECK(nothing(polled(&backend)) && !SDL_CursorVisible());
    CHECK(shown_by(&backend, SDL_EVENT_MOUSE_MOTION, 1, 1));
    CHECK(nothing(polled(&backend)) && SDL_CursorVisible());
    CHECK(still(&backend) && shown_by(&backend, SDL_EVENT_MOUSE_BUTTON_DOWN, 1, 0));
    CHECK(still(&backend) && shown_by(&backend, SDL_EVENT_MOUSE_BUTTON_UP, 1, 0));
    CHECK(still(&backend) && shown_by(&backend, SDL_EVENT_MOUSE_WHEEL, 1, 0));
#ifndef __ANDROID__
    CHECK(still(&backend) && shown_by(&backend, SDL_EVENT_MOUSE_MOTION, SDL_PEN_MOUSEID, 0));
#endif
    CHECK(still(&backend));
    oracles_sdl_backend_hold(&backend, 1);
    CHECK(SDL_CursorVisible());
    oracles_sdl_backend_hold(&backend, 0);
    CHECK(nothing(polled(&backend)) && SDL_CursorVisible());
    CHECK(still(&backend));
    menu_end(&backend);
    CHECK(SDL_CursorVisible());
}

/* A present that leaves the window's Vulkan surface lost (the error SDL leaves when it makes the swapchain again on the
 * surface Android took away) makes the GPU renderer again, its users told, with its filter and vsync; after three made
 * again in a row that lose it still, the usual renderer, the shader filters off for the run.  SDL's offscreen video with
 * Vulkan where the system has it (lavapipe); skipped where no GPU renderer can be made for its window. */
static void surface_lost(void)
{
    CHECK(oracles_sdl_surface_lost("vkGetPhysicalDeviceSurfaceCapabilitiesKHR VK_ERROR_SURFACE_LOST_KHR"));
    CHECK(!oracles_sdl_surface_lost("Failed to recreate Vulkan surface!") && !oracles_sdl_surface_lost("") && !oracles_sdl_surface_lost(NULL));
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) { printf("surface lost: no offscreen video, skipped\n"); return; }
    SDL_Window *window = SDL_CreateWindow("surface lost", 640, 480, 0);
    oracles_sdl_filter_start("crt");
    SDL_Renderer *renderer = window ? oracles_sdl_gpu_renderer(window, 1) : NULL;
    if (!renderer) printf("surface lost: no GPU renderer for a window here (%s), skipped\n", SDL_GetError());
    else {
        LostHeard heard = { 0, 0, NULL };
        oracles_sdl_renderer_listen(lost_heard, &heard);
        const unsigned recoveries = oracles_sdl_renderer_recoveries();
        SDL_RenderClear(renderer);
        /* An error left before the present, a lost surface among them, is not the present's: kept as it was. */
        SDL_SetError("vkGetPhysicalDeviceSurfaceCapabilitiesKHR VK_ERROR_SURFACE_LOST_KHR");
        CHECK(oracles_sdl_renderer_present(renderer) == renderer && oracles_sdl_renderer_recoveries() == recoveries && !heard.gone);
        CHECK(oracles_sdl_surface_lost(SDL_GetError()));
        oracles_sdl_renderer_present_with(lost_present);
        renderer = oracles_sdl_renderer_present(renderer);
        CHECK(renderer && oracles_sdl_renderer_recoveries() == recoveries + 1 && heard.gone == 1 && heard.made == 1 && heard.renderer == renderer);
        int vsync = 0;
        CHECK(renderer && !strcmp(SDL_GetRendererName(renderer), SDL_GPU_RENDERER) && SDL_GetRenderVSync(renderer, &vsync) && vsync == 1);
        CHECK(!strcmp(oracles_sdl_filter_name(), "crt") && oracles_sdl_filter_open(renderer) && oracles_sdl_filters_runnable());
        CHECK(!oracles_sdl_surface_lost(SDL_GetError()));
        for (int i = 0; i < 3 && renderer; i++) renderer = oracles_sdl_renderer_present(renderer);
        CHECK(renderer && oracles_sdl_renderer_recoveries() == recoveries + 4 && heard.gone == 4 && heard.made == 4);
        CHECK(renderer && strcmp(SDL_GetRendererName(renderer), SDL_GPU_RENDERER) && !oracles_sdl_filters_runnable());
        CHECK(renderer && !oracles_sdl_filter_open(renderer));
        /* The usual renderer's presents leave nothing to make again. */
        CHECK(renderer && oracles_sdl_renderer_present(renderer) == renderer && oracles_sdl_renderer_recoveries() == recoveries + 4);
        oracles_sdl_renderer_present_with(NULL);
        oracles_sdl_renderer_unlisten(&heard);
    }
    oracles_sdl_filter_start("off");
    if (renderer) {
        oracles_sdl_filter_forget(renderer);
        SDL_DestroyRenderer(renderer);
    }
    oracles_sdl_gpu_device_release();
    if (renderer) CHECK(oracles_sdl_filters_runnable());   /* the refusal gone with the device: asked again */
    if (window) SDL_DestroyWindow(window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

/* The previews of Display › Picture's Filter take the filter drawn: Smooth sampled bilinearly, the others at the nearest
 * texel; the pause's game image through the shader for a shader filter alone, never for Off or Smooth. */
static int inset_filtered;

static int record_inset(void *opaque, SDL_Renderer *renderer, const SDL_FRect *image, int filtered)
{
    (void)opaque;
    (void)renderer;
    (void)image;
    inset_filtered = filtered;
    return 1;
}

static void filter_previews(SDL_Renderer *renderer)
{
    OraclesUiDraw *draw = oracles_ui_draw_create(renderer);
    SDL_Texture *frame = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 160, 144);
    if (!draw || !frame) { CHECK(0); return; }
    const SDL_FRect box = { 100.0f, 100.0f, 480.0f, 432.0f };
    for (int f = 0; f < ORACLES_DISPLAY_FILTERS; f++) {
        SDL_Texture *picture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 160, 144);
        OraclesFilterPreview preview = { renderer, picture, 160, 144, f };
        oracles_filter_preview_draw(&preview, renderer, &box);
        SDL_ScaleMode mode = SDL_SCALEMODE_INVALID;
        CHECK(picture && SDL_GetTextureScaleMode(picture, &mode) && mode == (f == ORACLES_DISPLAY_FILTER_SMOOTH ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST));
        oracles_filter_preview_forget(&preview);
    }
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.games[0].usable = 1;
    nav.games[0].rom = ORACLES_ROM_ORIGINAL;
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = nav.playing = ORACLES_PROFILE_ENHANCED;
    nav.in_game = nav.picture_page = 1;
    nav.row = ORACLES_DISPLAY_FILTER;
    nav.display.picture_scale = 3.0f;
    OraclesPauseSession session;
    memset(&session, 0, sizeof session);
    session.game_inset = record_inset;
    for (int f = 0; f < ORACLES_DISPLAY_FILTERS; f++) {
        nav.display.filter = f;
        OraclesUiHome view;
        oracles_ui_home_start(&view, &nav);
        inset_filtered = -1;
        oracles_pause_paint(draw, renderer, frame, 160, 144, 0, 1280, 720, &view, &nav, 0.0, &session);
        CHECK(inset_filtered == oracles_display_filter_shader(f));
    }
    CHECK(oracles_display_filter_shader(1) && !oracles_display_filter_shader(ORACLES_DISPLAY_FILTER_SMOOTH) && !oracles_display_filter_shader(0));
    SDL_DestroyTexture(frame);
    oracles_ui_draw_destroy(draw);
}

/* The game's image under every page of the pause, as under its menu: all the session draws of it (HUD Floating's
 * panels in the window's corners included) under the darkening, a page's text over it.  The image white, then black,
 * over the whole drawing, drawn once a paint, its top left corner read where no page writes: lighter for the white
 * image, darkened, in 16:9 no less on every page than on the menu, in 4:3 more by the pages' further darkening. */
static int image_level, image_calls;

static int flat_image(void *opaque, SDL_Renderer *renderer, const SDL_FRect *image)
{
    (void)opaque;
    image_calls++;
    SDL_SetRenderDrawColor(renderer, (Uint8)image_level, (Uint8)image_level, (Uint8)image_level, 255);
    return SDL_RenderFillRect(renderer, image);
}

static int corner_under_pause(OraclesUiDraw *draw, SDL_Renderer *renderer, SDL_Texture *frame, OraclesHomeNav *nav, int screen, int picture_page, int w, int h,
                              int level)
{
    nav->screen = screen;
    nav->picture_page = picture_page;
    nav->row = 0;
    OraclesPauseSession session;
    memset(&session, 0, sizeof session);
    session.game_image = flat_image;
    OraclesUiHome view;
    oracles_ui_home_start(&view, nav);
    image_level = level;
    image_calls = 0;
    oracles_pause_paint(draw, renderer, frame, w / 2, h / 2, 0, w, h, &view, nav, 0.0, &session);
    CHECK(image_calls == 1);
    const SDL_Rect corner = { 4, 4, 1, 1 };
    SDL_Surface *read = SDL_RenderReadPixels(renderer, &corner);
    Uint8 r = 0, g = 0, b = 0, a = 0;
    if (!read || !SDL_ReadSurfacePixel(read, 0, 0, &r, &g, &b, &a)) CHECK(0);
    SDL_DestroySurface(read);
    return r;
}

static void pages_over_the_image(SDL_Renderer *renderer)
{
    OraclesUiDraw *draw = oracles_ui_draw_create(renderer);
    SDL_Texture *frame = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, 1, 1);
    if (!draw || !frame) { CHECK(0); return; }
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.games[0].usable = 1;
    nav.games[0].rom = ORACLES_ROM_ORIGINAL;
    nav.display.profile = nav.playing = ORACLES_PROFILE_ENHANCED;
    nav.display.hud = ORACLES_DISPLAY_HUD_FLOATING;
    nav.in_game = 1;
    const int pages[4][2] = { { ORACLES_SCREEN_DISPLAY, 0 }, { ORACLES_SCREEN_DISPLAY, 1 }, { ORACLES_SCREEN_CONTROLS, 0 }, { ORACLES_SCREEN_CHEATS, 0 } };
    for (int layout = 0; layout < 2; layout++) {
        nav.layout = layout ? ORACLES_UI_LAYOUT_4_3 : ORACLES_UI_LAYOUT_16_9;
        const int w = layout ? 960 : 1280, h = 720;
        const int menu = corner_under_pause(draw, renderer, frame, &nav, ORACLES_SCREEN_PAUSE, 0, w, h, 255);
        CHECK(menu > 16 && menu < 200);
        CHECK(menu > corner_under_pause(draw, renderer, frame, &nav, ORACLES_SCREEN_PAUSE, 0, w, h, 0));
        for (int p = 0; p < 4; p++) {
            const int page = corner_under_pause(draw, renderer, frame, &nav, pages[p][0], pages[p][1], w, h, 255);
            CHECK(page > corner_under_pause(draw, renderer, frame, &nav, pages[p][0], pages[p][1], w, h, 0));
            if (layout) CHECK(page < menu);
            else CHECK(page <= menu);
        }
    }
    SDL_DestroyTexture(frame);
    oracles_ui_draw_destroy(draw);
}

/* Oracle of Ages with its original ROM, Enhanced, Display › Picture open on `row`, at a `width` x `height` screen. */
static void picture_page(OraclesHomeNav *nav, OraclesUiLayout layout, int width, int height, unsigned row)
{
    oracles_home_init(nav);
    nav->games[0].usable = 1;
    nav->games[0].rom = ORACLES_ROM_ORIGINAL;
    nav->layout = layout;
    nav->screen = ORACLES_SCREEN_DISPLAY;
    nav->display.profile = ORACLES_PROFILE_ENHANCED;
    nav->display.window = layout == ORACLES_UI_LAYOUT_4_3 ? 2 : 1;
    nav->display.cores = 8;
    nav->display.screen_w = nav->display.room_w = width;
    nav->display.screen_h = height;
    nav->display.room_h = height - 64;
    nav->row = ORACLES_DISPLAY_PICTURE;
    CHECK(oracles_display_act(nav, ORACLES_HOME_OK) == ORACLES_HOME_STAY && nav->picture_page);
    nav->row = row;
}

/* Display › Picture in 16:9: its rows fit their room, 896 high, the panel above the hints' line; from the pause, its notes
 * under the rows, they outgrow it; the room lowered, they scroll in it as Editions' do: the highlight kept in sight 40 px clear of a faded edge, the panel as tall
 * as the room, the pointer finding a row only where it is drawn (marked faded under an edge), the wheel's scroll kept
 * within the page's ends.  At 1280x960 in 4:3, Far size shown, the page outgrows its own room and scrolls the same. */
static void picture_scroll(void)
{
    if (!oracles_ui_fonts_load()) { CHECK(0); return; }
    OraclesHomeNav nav;
    static OraclesUiDisplayTexts t;
    static OraclesUiDisplayLayout l;
    picture_page(&nav, ORACLES_UI_LAYOUT_16_9, 1920, 1080, ORACLES_DISPLAY_SCREEN_EDGE);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(l.rows_room.h == 896.0f && l.scroll_max == 0.0f && oracles_ui_display_follow(&nav) == 0.0f && oracles_ui_display_scrolled(&nav, 100.0f) == 0.0f);
    nav.in_game = 1;
    nav.playing = ORACLES_PROFILE_ENHANCED;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(l.rows_room.h == 896.0f && l.scroll_max > 0.0f && oracles_ui_display_follow(&nav) == l.scroll_max);
    const float fits = l.panel.h;
    OraclesHomeHint h[ORACLES_HOME_MAX_HINTS];
    OraclesUiHintLayout hl[ORACLES_HOME_MAX_HINTS];
    const unsigned count = oracles_home_hints(&nav, h);
    oracles_ui_layout_hints(nav.layout, h, count, hl);
    CHECK(count > 0 && l.rows_room.y + 896.0f + 24.0f + 1.0f <= hl[0].box.y && l.panel.y + l.panel.h <= hl[0].box.y);
    oracles_ui_picture_room_for_tests(400.0f);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(l.scroll_max > 0.0f && l.scroll == 0.0f && l.panel.h == 1.0f + 24.0f + 400.0f + 24.0f + 1.0f && l.panel.h < fits);
    const OraclesUiBox *room = &l.rows_room, *edge = &l.rows[ORACLES_DISPLAY_SCREEN_EDGE], *scaling = &l.rows[ORACLES_DISPLAY_SCALING];
    int option;
    /* At the top: Screen edge past the room takes nothing there; the row under the faded foot is found, marked. */
    CHECK(edge->y > room->y + room->h);
    CHECK(oracles_ui_display_hit(&nav, edge->x + 40.0f, edge->y + 10.0f, &option) == -1);
    const int foot = oracles_ui_display_hit(&nav, scaling->x + 40.0f, room->y + room->h - 10.0f, &option);
    CHECK(foot >= 0 && option == ORACLES_UI_DISPLAY_FADED);
    CHECK(oracles_ui_display_hit(&nav, scaling->x + 40.0f, scaling->y + 10.0f, &option) == ORACLES_DISPLAY_SCALING);
    /* The highlight on the last row: scrolled to the end, the row whole in the room, where the pointer finds it. */
    oracles_display_reveal(&nav, ORACLES_DISPLAY_SCREEN_EDGE);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(nav.display_scroll == l.scroll_max && l.scroll == l.scroll_max && edge->y + edge->h - l.scroll <= room->y + room->h);
    CHECK(oracles_ui_display_hit(&nav, l.screen_edge[2].box.x + 4.0f, l.screen_edge[2].box.y - l.scroll + 4.0f, &option) == ORACLES_DISPLAY_SCREEN_EDGE
          && option == 2);
    int top = -1;   /* the first row drawn under the faded top edge, between two rows' gaps */
    for (float y = room->y + 2.0f; y < room->y + 40.0f && top < 0; y += 2.0f) top = oracles_ui_display_hit(&nav, scaling->x + 40.0f, y, &option);
    CHECK(top >= 0 && option == ORACLES_UI_DISPLAY_FADED);
    CHECK(oracles_ui_display_hit(&nav, scaling->x + 40.0f, room->y - 4.0f, &option) == -1);
    /* The wheel: past either end, kept there; the first row highlighted, back to the top. */
    CHECK(oracles_ui_display_scrolled(&nav, 1e6f) == l.scroll_max && oracles_ui_display_scrolled(&nav, -1e6f) == 0.0f);
    oracles_display_reveal(&nav, ORACLES_DISPLAY_SCALING);
    CHECK(nav.display_scroll == 0.0f);
    /* A middle row from the end: brought in, 40 px clear of the faded top edge. */
    nav.display_scroll = l.scroll_max;
    oracles_display_reveal(&nav, ORACLES_DISPLAY_COLOUR);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(l.rows[ORACLES_DISPLAY_COLOUR].y - l.scroll >= room->y + 40.0f || l.scroll == 0.0f);
    CHECK(l.rows[ORACLES_DISPLAY_COLOUR].y + l.rows[ORACLES_DISPLAY_COLOUR].h - l.scroll <= room->y + room->h);
    oracles_ui_picture_room_for_tests(0.0f);
    /* 4:3 on a handheld, Far size shown: Screen edge past the room, found once scrolled to. */
    picture_page(&nav, ORACLES_UI_LAYOUT_4_3, 1280, 960, ORACLES_DISPLAY_SCALING);
    nav.android = 1;
    nav.display.fullscreen_only = 1;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(t.far_size && l.scroll_max > 0.0f && edge->y + edge->h > room->y + room->h);
    CHECK(oracles_ui_display_hit(&nav, edge->x + 40.0f, edge->y + edge->h - 10.0f, &option) == -1);
    oracles_display_reveal(&nav, ORACLES_DISPLAY_SCREEN_EDGE);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(nav.display_scroll == l.scroll_max && edge->y + edge->h - l.scroll <= room->y + room->h);
    CHECK(oracles_ui_display_hit(&nav, l.screen_edge[0].box.x + 4.0f, l.screen_edge[0].box.y - l.scroll + 4.0f, &option) == ORACLES_DISPLAY_SCREEN_EDGE
          && option == 0);
    /* Display's own page in 16:9 never scrolls. */
    picture_page(&nav, ORACLES_UI_LAYOUT_16_9, 1920, 1080, ORACLES_DISPLAY_SCALING);
    nav.picture_page = 0;
    nav.row = ORACLES_DISPLAY_PROFILE;
    nav.display_scroll = 0.0f;
    CHECK(oracles_ui_display_follow(&nav) == 0.0f && oracles_ui_display_scrolled(&nav, 100.0f) == 0.0f);
}

/* Display in 4:3 at 640x480 with HUD on Floating, taller than its room: at the top and scrolled to the end, the pointer
 * finds a row only where it is drawn, in its room; under the room (the hints), no row; the wheel's and the drag's scroll
 * kept within the page's ends. */
static void display_scroll_hits(void)
{
    if (!oracles_ui_fonts_load()) { CHECK(0); return; }
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.games[0].usable = 1;
    nav.games[0].rom = ORACLES_ROM_ORIGINAL;
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.hud = ORACLES_DISPLAY_HUD_FLOATING;
    nav.display.screen_w = nav.display.room_w = 640;
    nav.display.screen_h = 480;
    nav.display.room_h = 416;
    nav.display.fullscreen_only = 1;
    static OraclesUiDisplayTexts t;
    static OraclesUiDisplayLayout l;
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(l.scroll == 0.0f && l.scroll_max > 0.0f);
    const OraclesUiBox *picture = &l.rows[ORACLES_DISPLAY_PICTURE], *room = &l.rows_room;
    int option;
    /* At the top: Picture's part past the room, over the hints, takes nothing; Text, in the room, is Text. */
    CHECK(picture->y + picture->h > room->y + room->h);
    CHECK(oracles_ui_display_hit(&nav, picture->x + 40.0f, room->y + room->h + 20.0f, &option) == -1);
    const OraclesUiBox *text = &l.rows[ORACLES_DISPLAY_TEXT];
    CHECK(oracles_ui_display_hit(&nav, text->x + 40.0f, text->y + 10.0f, &option) == ORACLES_DISPLAY_TEXT);
    /* The wheel down past the end stops there; Picture then whole in the room, where the pointer finds it as drawn. */
    nav.display_scroll = oracles_ui_display_scrolled(&nav, 1000.0f);
    CHECK(nav.display_scroll == l.scroll_max);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(l.scroll == l.scroll_max && picture->y + picture->h - l.scroll <= room->y + room->h);
    CHECK(oracles_ui_display_hit(&nav, picture->x + 40.0f, picture->y - l.scroll + 10.0f, &option) == ORACLES_DISPLAY_PICTURE);
    CHECK(oracles_ui_display_hit(&nav, picture->x + 40.0f, room->y + room->h + 20.0f, &option) == -1);
    /* Profile, scrolled above the room, takes nothing there; Advanced, above it, still answers. */
    const OraclesUiBox *profile = &l.rows[ORACLES_DISPLAY_PROFILE];
    if (profile->y - l.scroll < room->y) CHECK(oracles_ui_display_hit(&nav, profile->x + 40.0f, room->y - 2.0f, &option) != ORACLES_DISPLAY_PROFILE);
    const OraclesUiBox *advanced = &l.rows[ORACLES_DISPLAY_ADVANCED];
    CHECK(oracles_ui_display_hit(&nav, advanced->x + 4.0f, advanced->y + 4.0f, &option) == ORACLES_DISPLAY_ADVANCED);
    /* Back up past the top. */
    nav.display_scroll = oracles_ui_display_scrolled(&nav, -1000.0f);
    CHECK(nav.display_scroll == 0.0f);
    /* Under the faded bottom edge, Picture is found but marked faded: a click there brings it into sight. */
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(oracles_ui_display_hit(&nav, picture->x + 40.0f, room->y + room->h - 10.0f, &option) == ORACLES_DISPLAY_PICTURE && option == ORACLES_UI_DISPLAY_FADED);
    CHECK(oracles_ui_display_hit(&nav, text->x + 40.0f, room->y + room->h - 60.0f, &option) == ORACLES_DISPLAY_TEXT && option == -1);
    oracles_display_reveal(&nav, ORACLES_DISPLAY_PICTURE);
    CHECK(nav.row == ORACLES_DISPLAY_PICTURE && nav.display_scroll == l.scroll_max);
    /* At the end, the faded top edge: the row there marked faded too, the bottom one not. */
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(oracles_ui_display_hit(&nav, picture->x + 40.0f, room->y + 10.0f, &option) >= 0 && option == ORACLES_UI_DISPLAY_FADED);
    CHECK(oracles_ui_display_hit(&nav, picture->x + 40.0f, room->y + room->h - 10.0f, &option) == ORACLES_DISPLAY_PICTURE && option == -1);
    /* A press stays a tap for a 40th of the window's height from where it was pressed, straight: a finger's 3 points
     * down and back up at 480 lines, twice over, is a tap; 12 points away, a drag, which stays one. */
    OraclesUiDisplayDrag drag;
    oracles_ui_display_drag_start(&drag, 300.0f);
    const float jitter[4] = { 303.0f, 300.0f, 303.0f, 300.0f };
    for (int i = 0; i < 4; i++) CHECK(!oracles_ui_display_drag_moved(&drag, jitter[i], 480.0f));
    CHECK(!oracles_ui_display_drag_moved(&drag, 311.0f, 480.0f) && oracles_ui_display_drag_moved(&drag, 312.0f, 480.0f));
    CHECK(oracles_ui_display_drag_moved(&drag, 300.0f, 480.0f));
    oracles_ui_display_drag_start(&drag, 300.0f);
    CHECK(!drag.dragged && !oracles_ui_display_drag_moved(&drag, 320.0f, 1080.0f) && oracles_ui_display_drag_moved(&drag, 327.0f, 1080.0f));
}

/* Cartridge in 4:3, Ages on its original ROM with its Advance Shop row, taller than its room: the pointer finds a row
 * only where it is drawn, Advance Shop under the faded bottom edge found but marked so, Play brought into sight, Off
 * and On then where the layout puts them scrolled; the wheel's scroll kept within the page's ends. */
static void cartridge_scroll_hits(void)
{
    if (!oracles_ui_fonts_load()) { CHECK(0); return; }
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.games[0].usable = 1;
    nav.games[0].rom = ORACLES_ROM_ORIGINAL;
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.screen = ORACLES_SCREEN_GAME;
    nav.row = ORACLES_ROW_ROM;
    static OraclesUiGameTexts t;
    static OraclesUiGameLayout l;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTones tones;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(t.advance_shop_row && l.scroll == 0.0f && l.scroll_max > 0.0f);
    const OraclesUiBox *play = &l.rows[ORACLES_ROW_PLAY], *room = &l.rows_room;
    int option;
    CHECK(play->y + play->h > room->y + room->h);
    CHECK(oracles_ui_page_hit(&nav, play->x + 40.0f, room->y + room->h + 20.0f, &option) == -1);
    /* Play wholly under the room; Advance Shop across its faded bottom edge, found there but marked so. */
    CHECK(play->y >= room->y + room->h);
    CHECK(oracles_ui_page_hit(&nav, play->x + 40.0f, room->y + room->h - 10.0f, &option) == ORACLES_ROW_ADVANCE_SHOP && option == ORACLES_UI_DISPLAY_FADED);
    oracles_page_reveal(&nav, ORACLES_ROW_PLAY);
    CHECK(nav.row == ORACLES_ROW_PLAY && nav.game_scroll == l.scroll_max);
    oracles_ui_game_texts(&nav, &t, state, &tones);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    const OraclesUiBox *on = &l.advance_shop[1].box;
    CHECK(oracles_ui_page_hit(&nav, on->x + 8.0f, on->y - l.scroll + on->h * 0.5f, &option) == ORACLES_ROW_ADVANCE_SHOP && option == 1);
    CHECK(oracles_ui_page_hit(&nav, play->x + play->w - 40.0f, play->y - l.scroll + play->h * 0.5f, &option) == ORACLES_ROW_PLAY && option == -1);
    CHECK(oracles_ui_page_hit(&nav, play->x + 40.0f, room->y - 2.0f, &option) == -1);
    nav.game_scroll = oracles_ui_game_scrolled(&nav, -1000.0f);
    CHECK(nav.game_scroll == 0.0f && oracles_ui_game_scrolled(&nav, 1000.0f) == l.scroll_max);
    /* In 16:9 it fits: no scroll. */
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    CHECK(oracles_ui_game_scrolled(&nav, 1000.0f) == 0.0f && oracles_ui_game_follow(&nav) == 0.0f);
    /* Back to 4:3 on Advance Shop, the window resized: the rows scroll to keep it in sight; the page's rows changed
     * while a file was chosen, the same. */
    nav.row = ORACLES_ROW_ADVANCE_SHOP;
    nav.game_scroll = 0.0f;
    oracles_page_set_layout(&nav, ORACLES_UI_LAYOUT_4_3);
    CHECK(nav.layout == ORACLES_UI_LAYOUT_4_3 && nav.game_scroll > 0.0f && nav.game_scroll == oracles_ui_game_follow(&nav));
    nav.game_scroll = 0.0f;
    oracles_page_keep_row(&nav);
    CHECK(nav.row == ORACLES_ROW_ADVANCE_SHOP && nav.game_scroll > 0.0f);
    /* Display the same: Picture highlighted, 16:9 to 4:3. */
    nav.screen = ORACLES_SCREEN_DISPLAY;
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    nav.row = ORACLES_DISPLAY_PICTURE;
    nav.display_scroll = 0.0f;
    nav.display.profile = ORACLES_PROFILE_ENHANCED;
    nav.display.hud = ORACLES_DISPLAY_HUD_FLOATING;
    nav.display.screen_w = nav.display.room_w = 640;
    nav.display.screen_h = 480;
    nav.display.room_h = 416;
    nav.display.fullscreen_only = 1;
    oracles_page_set_layout(&nav, ORACLES_UI_LAYOUT_4_3);
    CHECK(nav.display_scroll > 0.0f && nav.display_scroll == oracles_ui_display_follow(&nav));
}

/* The page of `nav` drawn at its scene's size (1440x1080 in 4:3, 1920x1080 in 16:9), one pixel a point: the surface it
 * is drawn on. */
static SDL_Surface *page_drawn(const OraclesHomeNav *nav)
{
    const int w = nav->layout == ORACLES_UI_LAYOUT_4_3 ? 1440 : 1920;
    SDL_Surface *surface = SDL_CreateSurface(w, 1080, SDL_PIXELFORMAT_ARGB8888);
    SDL_Renderer *renderer = surface ? SDL_CreateSoftwareRenderer(surface) : NULL;
    OraclesUiDraw *draw = renderer ? oracles_ui_draw_create(renderer) : NULL;
    if (draw) {
        OraclesUiHome view;
        oracles_ui_home_start(&view, nav);
        oracles_ui_draw_layout(draw, nav->layout);
        if (oracles_ui_draw_begin(draw, w, 1080, 0.0)) {
            oracles_ui_home_draw(draw, &view, nav, 0.0);
            oracles_ui_draw_end(draw);
        }
        SDL_RenderPresent(renderer);
        oracles_ui_draw_destroy(draw);
    } else CHECK(0);
    if (renderer) SDL_DestroyRenderer(renderer);
    return surface;
}

/* Settings drawn at 1440x1080, its 4:3 scene at one pixel a point. */
static SDL_Surface *settings_drawn(const OraclesHomeNav *nav) { return page_drawn(nav); }

/* The largest difference of a channel from the scene's ground (0x0c0b0f) along line `y`, from `x0` to `x1`. */
static int off_ground(SDL_Surface *s, int y, int x0, int x1)
{
    int most = 0;
    for (int x = x0; x < x1; x++) {
        Uint8 r, g, b, a;
        if (!SDL_ReadSurfacePixel(s, x, y, &r, &g, &b, &a)) return 255;
        const int d[3] = { abs(r - 0x0c), abs(g - 0x0b), abs(b - 0x0f) };
        for (int i = 0; i < 3; i++) if (d[i] > most) most = d[i];
    }
    return most;
}

/* Whether lines y0 to y1 of two surfaces are the same. */
static int same_lines(SDL_Surface *a, SDL_Surface *b, int y0, int y1)
{
    for (int y = y0; y < y1; y++)
        for (int x = 0; x < a->w; x++) {
            Uint8 p[4], q[4];
            if (!SDL_ReadSurfacePixel(a, x, y, &p[0], &p[1], &p[2], &p[3]) || !SDL_ReadSurfacePixel(b, x, y, &q[0], &q[1], &q[2], &q[3])) return 0;
            if (memcmp(p, q, 3)) return 0;
        }
    return 1;
}

/* Whether the box `b` of two surfaces is the same. */
static int same_box(SDL_Surface *a, SDL_Surface *b, const OraclesUiBox *box)
{
    for (int y = (int)box->y; y < (int)(box->y + box->h); y++)
        for (int x = (int)box->x; x < (int)(box->x + box->w); x++) {
            Uint8 p[4], q[4];
            if (!SDL_ReadSurfacePixel(a, x, y, &p[0], &p[1], &p[2], &p[3]) || !SDL_ReadSurfacePixel(b, x, y, &q[0], &q[1], &q[2], &q[3])) return 0;
            if (memcmp(p, q, 3)) return 0;
        }
    return 1;
}

/* The largest difference of a channel from pixel (gx, gy) along line `y`, from `x0` to `x1`. */
static int off_pixel(SDL_Surface *s, int y, int x0, int x1, int gx, int gy)
{
    Uint8 g[4];
    if (!SDL_ReadSurfacePixel(s, gx, gy, &g[0], &g[1], &g[2], &g[3])) return 255;
    int most = 0;
    for (int x = x0; x < x1; x++) {
        Uint8 r, gg, b, a;
        if (!SDL_ReadSurfacePixel(s, x, y, &r, &gg, &b, &a)) return 255;
        const int d[3] = { abs(r - g[0]), abs(gg - g[1]), abs(b - g[2]) };
        for (int i = 0; i < 3; i++) if (d[i] > most) most = d[i];
    }
    return most;
}

/* Display › Picture drawn in 16:9, Filter highlighted, its preview in the diagram's place: as drawn where the rows fit,
 * so where they scroll in a lowered room, the preview outside their room and their shift; the room's edge that hides
 * more (its foot at the top, its head at the end) fades into the panel, as the line under the room shows it, and the
 * rows drawn scrolled differ from the rows at the top. */
static void picture_drawn(void)
{
    if (!oracles_ui_fonts_load()) { CHECK(0); return; }
    OraclesHomeNav nav;
    static OraclesUiDisplayTexts t;
    static OraclesUiDisplayLayout l;
    picture_page(&nav, ORACLES_UI_LAYOUT_16_9, 1920, 1080, ORACLES_DISPLAY_FILTER);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(t.filter_preview && l.scroll_max == 0.0f && l.filter_preview.w > 0.0f);
    const OraclesUiBox preview = { l.filter_preview.x, l.filter_preview.y, l.filter_preview.w,
                                   l.filter_caption.lines[0].y + l.filter_caption.h - l.filter_preview.y };
    SDL_Surface *fits = page_drawn(&nav);
    oracles_ui_picture_room_for_tests(400.0f);
    oracles_ui_display_texts(&nav, &t);
    oracles_ui_layout_display(nav.layout, &t, &l);
    CHECK(l.scroll == 0.0f && l.scroll_max > 0.0f && l.filter_preview.x + l.filter_preview.w < l.rows_room.x - 16.0f);
    SDL_Surface *top = page_drawn(&nav);
    nav.display_scroll = l.scroll_max;
    SDL_Surface *end = page_drawn(&nav);
    oracles_ui_picture_room_for_tests(0.0f);
    if (fits && top && end) {
        CHECK(same_box(fits, top, &preview) && same_box(fits, end, &preview));
        const int x0 = (int)l.rows_room.x, x1 = (int)(l.rows_room.x + l.rows_room.w), foot = (int)(l.rows_room.y + l.rows_room.h);
        CHECK(off_pixel(top, foot - 1, x0, x1, x0, foot + 8) <= 4 && off_pixel(end, (int)l.rows_room.y, x0, x1, x0, foot + 8) <= 4);
        const OraclesUiBox room = l.rows_room;
        CHECK(!same_box(top, end, &room));
    } else CHECK(0);
    SDL_DestroySurface(fits);
    SDL_DestroySurface(top);
    SDL_DestroySurface(end);
}

/* Settings in 4:3 on Windows with Portable mode's hint and status under it, taller than its room, which ends 32 above the key
 * hints: the keys move the highlight down to Licences and back up, the page scrolled as little as keeps the highlighted
 * place in the room, 40 clear of an edge more lies past; the wheel's scroll within the page's ends; the pointer finds a
 * place only where it is drawn, marked under a faded edge, which a click brings into sight.  Drawn, the room's edge
 * that hides more fades into the scene's ground, the other not; under the room, the key hints and the lines above them
 * are as on the page that fits. */
static void settings_scroll(void)
{
    if (!oracles_ui_fonts_load()) { CHECK(0); return; }
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.games[0].usable = 1;
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.windows = nav.portable_shown = nav.unfocused_shown = 1;
    oracles_home_input(&nav, ORACLES_INPUT_KEYBOARD);
    nav.screen = ORACLES_SCREEN_ABOUT;
    OraclesHomeHint hints[ORACLES_HOME_MAX_HINTS];
    OraclesUiHintLayout h[ORACLES_HOME_MAX_HINTS];
    oracles_ui_layout_hints(ORACLES_UI_LAYOUT_4_3, hints, oracles_home_hints(&nav, hints), h);
    static OraclesUiCheatsLayout l;
    oracles_ui_layout_about(ORACLES_UI_LAYOUT_4_3, &nav, "v1.5.0", "thibautbus/top", &l);
    CHECK(l.room.y == l.rows[0].y && l.room.y + l.room.h + 32.0f == h[0].box.y && l.scroll_max == 0.0f);
    SDL_Surface *fits = settings_drawn(&nav);
    nav.portable = 1;
    nav.games_outside = 2;
    nav.portable_status = ORACLES_PORTABLE_STATUS_KEPT;
    oracles_ui_layout_about(ORACLES_UI_LAYOUT_4_3, &nav, "v1.5.0", "thibautbus/top", &l);
    const float bottom = l.room.y + l.room.h;
    CHECK(l.scroll == 0.0f && l.scroll_max > 0.0f && l.about.row.y + l.about.row.h - l.scroll_max == bottom && l.help.h > 0.0f);
    const unsigned places = oracles_about_rows(&nav);
    for (int pass = 0; pass < 2; pass++)
        for (unsigned i = 0; i + 1u < places; i++) {
            CHECK(oracles_home_act(&nav, pass ? ORACLES_HOME_UP : ORACLES_HOME_DOWN) == ORACLES_HOME_STAY);
            oracles_ui_layout_about(ORACLES_UI_LAYOUT_4_3, &nav, "v1.5.0", "thibautbus/top", &l);
            const OraclesUiBox place = nav.row + 1u == places ? l.about.row : l.rows[nav.row];
            CHECK(l.scroll == nav.about_scroll && place.y - l.scroll >= l.room.y && place.y + place.h - l.scroll <= bottom);
            if (l.scroll < l.scroll_max) CHECK(place.y + place.h - l.scroll <= bottom - 40.0f);
            if (l.scroll > 0.0f) CHECK(place.y - l.scroll >= l.room.y + 40.0f);
            if (!pass && nav.row + 1u == places) CHECK(l.scroll == l.scroll_max);
        }
    CHECK(nav.row == 0 && nav.about_scroll == 0.0f);
    CHECK(oracles_ui_about_scrolled(&nav, 1e6f) == l.scroll_max && oracles_ui_about_scrolled(&nav, -1e6f) == 0.0f);
    /* At the top: the About block under the faded bottom edge, found but marked; under the room, nothing. */
    int option;
    oracles_ui_layout_about(ORACLES_UI_LAYOUT_4_3, &nav, "v1.5.0", "thibautbus/top", &l);
    CHECK(oracles_ui_about_hit(&nav, 200.0f, bottom - 10.0f, &option) == (int)places - 1 && option == ORACLES_UI_DISPLAY_FADED);
    CHECK(oracles_ui_about_hit(&nav, 200.0f, bottom + 10.0f, &option) == -1);
    CHECK(oracles_ui_about_hit(&nav, 200.0f, l.rows[0].y + 10.0f, &option) == 0 && option == -1);
    SDL_Surface *top = settings_drawn(&nav);
    /* A click there brings it into sight: the page at its end, the top edge faded, the bottom one not. */
    oracles_about_reveal(&nav, places - 1u);
    CHECK(nav.row + 1u == places && nav.about_scroll == l.scroll_max);
    oracles_ui_layout_about(ORACLES_UI_LAYOUT_4_3, &nav, "v1.5.0", "thibautbus/top", &l);
    CHECK(oracles_ui_about_hit(&nav, 200.0f, l.room.y + 10.0f, &option) >= 0 && option == ORACLES_UI_DISPLAY_FADED);
    CHECK(oracles_ui_about_hit(&nav, 200.0f, bottom - 10.0f, &option) == (int)places - 1 && option == -1);
    SDL_Surface *end = settings_drawn(&nav);
    if (fits && top && end) {
        const int x0 = (int)l.room.x, x1 = (int)(l.room.x + l.room.w), room_top = (int)l.room.y, room_bottom = (int)bottom;
        CHECK(off_ground(top, room_bottom - 1, x0, x1) <= 4 && off_ground(top, room_top, x0, x1) > 4);
        CHECK(off_ground(end, room_top, x0, x1) <= 4 && off_ground(end, room_bottom - 1, x0, x1) > 4);
        CHECK(same_lines(fits, top, room_bottom, 1080) && same_lines(fits, end, room_bottom, 1080));
    } else CHECK(0);
    SDL_DestroySurface(fits);
    SDL_DestroySurface(top);
    SDL_DestroySurface(end);
    /* In 16:9 the page fits: no room, no scroll. */
    nav.layout = ORACLES_UI_LAYOUT_16_9;
    oracles_ui_layout_about(ORACLES_UI_LAYOUT_16_9, &nav, "v1.5.0", "thibautbus/top", &l);
    CHECK(l.scroll_max == 0.0f && l.room.h == 0.0f && oracles_ui_about_follow(&nav) == 0.0f);
}

/* Cartridge in 4:3, Ages on its original ROM with its Advance Shop row, unscrolled: drawn, the room's bottom edge, which
 * hides Play, fades into the scene's ground, its top edge not; scrolled to its end, the other way round. */
static void cartridge_fades(void)
{
    if (!oracles_ui_fonts_load()) { CHECK(0); return; }
    OraclesHomeNav nav;
    oracles_home_init(&nav);
    nav.games[0].usable = 1;
    nav.games[0].rom = ORACLES_ROM_ORIGINAL;
    nav.layout = ORACLES_UI_LAYOUT_4_3;
    nav.screen = ORACLES_SCREEN_GAME;
    nav.row = ORACLES_ROW_ROM;
    static OraclesUiGameTexts t;
    static OraclesUiGameLayout l;
    char state[ORACLES_HOME_STATE_LENGTH];
    OraclesUiGameTones tones;
    oracles_ui_game_texts(&nav, &t, state, &tones);
    oracles_ui_layout_game(ORACLES_UI_LAYOUT_4_3, &t, &l);
    CHECK(l.scroll == 0.0f && l.scroll_max > 0.0f);
    SDL_Surface *top = settings_drawn(&nav);
    oracles_page_reveal(&nav, ORACLES_ROW_PLAY);
    CHECK(nav.game_scroll == l.scroll_max);
    SDL_Surface *end = settings_drawn(&nav);
    if (top && end) {
        const int x0 = (int)l.rows_room.x, x1 = (int)(l.rows_room.x + l.rows_room.w), room_top = (int)l.rows_room.y;
        const int room_bottom = (int)(l.rows_room.y + l.rows_room.h);
        CHECK(off_ground(top, room_bottom - 1, x0, x1) <= 4 && off_ground(top, room_top, x0, x1) > 4);
        CHECK(off_ground(end, room_top, x0, x1) <= 4 && off_ground(end, room_bottom - 1, x0, x1) > 4);
    } else CHECK(0);
    SDL_DestroySurface(top);
    SDL_DestroySurface(end);
}

static SDL_Event window_event(Uint32 type, Uint64 ns)
{
    SDL_Event e;
    SDL_zero(e);
    e.type = type;
    e.common.timestamp = ns;
    return e;
}

static SDL_Event button_event(Uint32 type, Uint8 button, Uint64 ns)
{
    SDL_Event e = window_event(type, ns);
    e.button.button = button;
    e.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN;
    return e;
}

/* In the pause, the click that brings the focus back is not the menu's: its press, the first within half a second
 * after the gain or one made while the gain is still queued, and that press's release; a press later, another
 * button's release, and the clicks after it are the menu's. */
static void focus_click(void)
{
    const Uint64 s = 1000000000u, ms = 1000000u;
    OraclesFocusClick c;
    memset(&c, 0, sizeof c);
    SDL_Event e = button_event(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, s);
    CHECK(!oracles_home_focus_click(&c, &e, 0));   /* no gain: the menu's */
    e = button_event(SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_LEFT, s + 50 * ms);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    e = window_event(SDL_EVENT_WINDOW_FOCUS_GAINED, 2 * s);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, 2 * s + 20 * ms);
    CHECK(oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_RIGHT, 2 * s + 30 * ms);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_LEFT, 2 * s + 900 * ms);
    CHECK(oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, 3 * s);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_LEFT, 3 * s + 50 * ms);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    /* The focus back by the keyboard (Alt-Tab) and the click well after it: the menu's. */
    e = window_event(SDL_EVENT_WINDOW_FOCUS_GAINED, 4 * s);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, 4 * s + 600 * ms);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_LEFT, 4 * s + 650 * ms);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    /* A press made while the window had no focus, its gain still queued behind it. */
    e = button_event(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, 5 * s);
    CHECK(oracles_home_focus_click(&c, &e, 1));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_LEFT, 5 * s + 80 * ms);
    CHECK(oracles_home_focus_click(&c, &e, 0));
    e = window_event(SDL_EVENT_WINDOW_FOCUS_GAINED, 5 * s + 10 * ms);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, 5 * s + 100 * ms);   /* one press per gain */
    CHECK(!oracles_home_focus_click(&c, &e, 0));
    e = button_event(SDL_EVENT_MOUSE_BUTTON_UP, SDL_BUTTON_LEFT, 5 * s + 150 * ms);
    CHECK(!oracles_home_focus_click(&c, &e, 0));
}

/* The home screen reads its files again when the window gets the focus back and when a game's page opens: a patch
 * replaced under its name while the launcher is open (Oracles Combined's 1.5 by its 1.6) is then the one Cartridge
 * shows, as Play takes it; its screen's size read again when the screen or the window is resized, for Display's sizes. */
static void home_rereads(void)
{
    SDL_Event e = window_event(SDL_EVENT_WINDOW_FOCUS_GAINED, 0);
    CHECK(oracles_home_reread(&e) == ORACLES_HOME_REREAD_FILES);
    e = window_event(SDL_EVENT_WINDOW_FOCUS_LOST, 0);
    CHECK(oracles_home_reread(&e) == ORACLES_HOME_REREAD_NONE);
    e = button_event(SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_BUTTON_LEFT, 0);
    CHECK(oracles_home_reread(&e) == ORACLES_HOME_REREAD_NONE);
    CHECK(oracles_home_page_rereads(ORACLES_SCREEN_HOME, ORACLES_SCREEN_GAME));
    CHECK(oracles_home_page_rereads(ORACLES_SCREEN_DISPLAY, ORACLES_SCREEN_GAME));
    CHECK(!oracles_home_page_rereads(ORACLES_SCREEN_GAME, ORACLES_SCREEN_GAME));
    CHECK(!oracles_home_page_rereads(ORACLES_SCREEN_GAME, ORACLES_SCREEN_HOME));
    CHECK(!oracles_home_page_rereads(ORACLES_SCREEN_HOME, ORACLES_SCREEN_DISPLAY));
    /* The screen resized: its size read again, for Display's sizes. */
    const Uint32 resized[] = { SDL_EVENT_DISPLAY_DESKTOP_MODE_CHANGED, SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED, SDL_EVENT_DISPLAY_USABLE_BOUNDS_CHANGED,
                               SDL_EVENT_DISPLAY_ORIENTATION, SDL_EVENT_WINDOW_RESIZED, SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED,
                               SDL_EVENT_WINDOW_SAFE_AREA_CHANGED };
    for (size_t i = 0; i < sizeof resized / sizeof resized[0]; i++) {
        e = window_event(resized[i], 0);
        CHECK(oracles_home_reread(&e) == ORACLES_HOME_REREAD_SCREEN);
    }
    e = window_event(SDL_EVENT_WINDOW_MOVED, 0);
    CHECK(oracles_home_reread(&e) == ORACLES_HOME_REREAD_NONE);
}

int main(void)
{
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    filter_taken_back();   /* first: the GPU filters not yet asked about, its window gone before the menus' */
    SDL_Window *window = SDL_CreateWindow("home", 1280, 720, SDL_WINDOW_RESIZABLE);
    SDL_Renderer *renderer = window ? SDL_CreateRenderer(window, SDL_SOFTWARE_RENDERER) : NULL;
    if (!renderer) { fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
    menu_inputs(window, renderer);
    two_triggers(window, renderer);
    turbo_trigger(window, renderer);
    menu_device(window, renderer);
    menu_in_launcher();
    input_devices();
    device_kept(renderer);
    reminder(renderer);
    filter_previews(renderer);
    pages_over_the_image(renderer);
    settings_scroll();
    cartridge_fades();
    filter_from_pause(0);
    filter_from_pause(1);
    cursor_idle_wait();
    cursor_in_play(window, renderer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    surface_lost();
    SDL_Quit();
    filters_refused();
    SDL_Quit();
    display_scroll_hits();
    picture_scroll();
    picture_drawn();
    cartridge_scroll_hits();
    focus_click();
    home_rereads();
    if (failures) { fprintf(stderr, "%d failure(s)\n", failures); return 1; }
    printf("oracles-launcher-menu: ok\n");
    return 0;
}
