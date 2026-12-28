/* The way into bank rules. */
#include "rules/rules.h"
#include "game/machine.h"

void *rules_run(void *request)
{
    const request_t *q = request;
    uint8_t r = 0;

    switch (q->what) {
    case R_TABLES:
        rules_tables(orig);
        break;
    case R_NEW:
        rules_new();
        break;
    case R_STAGE:
        rules_stage();
        break;
    case R_PASS:
        r = rules_pass((uint8_t)q->n);
        break;
    case R_LOST:
        r = rules_lost();
        break;
    case R_BONUS:
        rules_bonus();
        break;
    }
    return (void *)(uint16_t)r;
}
