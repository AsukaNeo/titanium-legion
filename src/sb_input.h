/*
 * The Steel Battalion controller, played on a pad and a keyboard
 * (sb_input.c). Button numbers are the controller's report bits, 0-38 from
 * report byte 2, in the order the controller is documented in. Each was
 * checked on the game's CONTROLLER FUNCTION VERIFICATION screen; only the
 * order within the function grid's columns (13-15, 19-21) couldn't be read
 * there (docs/controller.md).
 */
#ifndef TL_SB_INPUT_H
#define TL_SB_INPUT_H

#include <stdint.h>

enum {
    SB_MAIN_WEAPON, SB_FIRE, SB_LOCK_ON, SB_EJECT, SB_HATCH, SB_IGNITION,
    SB_START, SB_MULTIMON_OPEN, SB_MAP_ZOOM, SB_MODE_SELECT, SB_SUB_MONITOR,
    SB_ZOOM_IN, SB_ZOOM_OUT, SB_FSS, SB_MANIPULATOR, SB_LINE_COLOR,
    SB_WASHING, SB_EXTINGUISHER, SB_CHAFF, SB_TANK_DETACH, SB_OVERRIDE,
    SB_NIGHT_SCOPE, SB_F1, SB_F2, SB_F3, SB_WEAPON_MAIN, SB_WEAPON_SUB,
    SB_MAGAZINE, SB_COMM1, SB_COMM2, SB_COMM3, SB_COMM4, SB_COMM5,
    SB_SIGHT_CHANGE, SB_TOGGLE_FILTER, SB_TOGGLE_OXYGEN, SB_TOGGLE_FUEL_FLOW,
    SB_TOGGLE_BUFFER, SB_TOGGLE_VT_LOCATION
};

/* Hook the controller's report and lamps into the toolkit. Before the
 * entry point. */
void tl_sb_input_init(void);

/* Lamp `lamp` (0-39) as the game last set it, 0-15. */
int tl_sb_lamp(int lamp);

/* Where the start-up has got to, worked out from the lamps and the game's
 * own state, for the prompts (sb_help.c) and the Start button. */
enum {
    TL_STEP_NONE, TL_STEP_HATCH, TL_STEP_IGNITION, TL_STEP_SWITCHES,
    TL_STEP_START, TL_STEP_ENGINE, TL_STEP_SHIFT, TL_STEP_ACCELERATE
};

typedef struct {
    int step;
    int switches;       /* of the five, flipped on during the checklist */
    int ask_lamp;       /* a lamp the game is blinking in a fight, or -1 */
    int card;           /* the controls card is up */
    int hints;          /* prompts are on */
    int view;           /* the pilot view is on */
    int classic;        /* the controller's own layout, not the simple one */
    int real;           /* the original controller is connected (sb_usb.c) */
} TlSbGuide;

const TlSbGuide *tl_sb_guide(void);

/* In the cockpit: from the first start-up step until a menu. */
int tl_sb_in_cockpit(void);

/* [controls] onscreen: the controls beside the picture, or in a corner. */
int tl_sb_onscreen(void);
/* The game's camera matrices (D3DXMatrixPerspectiveFovLH, wrapped in
 * recomp_manual.c): widescreen and the outside view's field of view. */
void tl_view_camera(uint32_t ret, float *fovy, float *aspect);

/* The controls card for the layout in use (fb_game.h's FbControlsCard). */
struct FbControlsCard;
const struct FbControlsCard *tl_sb_controls_card(void);

/* Install the prompts and the controls card over the frame (sb_help.c). */
void tl_sb_help_init(void);

#endif /* TL_SB_INPUT_H */
