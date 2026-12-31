#ifndef ZAC_PHYSICS_H
#define ZAC_PHYSICS_H

#include <PR/ultratypes.h>
#include "types.h"

// How much the body of Zac is bent right now, in the space of his model.
struct ZacGoo {
    f32 leanX; // sideways shift for each unit of height
    f32 leanZ; // forward shift for each unit of height
    f32 armReach[2]; // extra length of the right arm, then of the left one
};

extern struct ZacGoo gZacGoo;

// The demos of the title screen were recorded with the physics of Mario.
s32 zac_physics_enabled(void);
s32 zac_keyboard_steering(void);

f32 zac_gravity(struct MarioState *m);
s32 zac_try_landing_bounce(struct MarioState *m, u32 landAction);
s32 zac_try_stick_to_wall(struct MarioState *m);
void zac_stretch_punch(struct MarioState *m);
void zac_update_goo_body(struct MarioState *m);

s32 act_zac_charge(struct MarioState *m);
s32 act_zac_slingshot(struct MarioState *m);
s32 act_zac_wall_stick(struct MarioState *m);

#endif // ZAC_PHYSICS_H
