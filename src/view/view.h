/* Bank view: what the player sees. It reads the state of the rules and never changes it. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

enum {
    V_DARK,         /* everything off, the texts gone */
    V_MENU,         /* texts over the loading screen */
    V_STAGE,        /* n: the scenery 0 to 3, or 4 for the wall of the captives */
    V_SHOW,         /* the stage that V_STAGE made comes up */
    V_STATE,        /* after a pass: take the new places */
    V_FRAME,        /* n: the time in the pass, 0 to PASS */
    V_STILL,        /* every thing goes, the scenery stays */
    V_TEXT,         /* n: a text of the original, by its address */
    V_SCORE, V_BEST,
    V_LIVES,        /* n: how many */
    V_ROUNDS,       /* the icons of the gun */
    V_INTRO,        /* n: the flash of the texts before a stage */
    V_POSES         /* once: make the pictures of the figures and things */
};

extern uint16_t pictures, late;     /* for the tests: frames shown, and frames without a new one */

#endif
