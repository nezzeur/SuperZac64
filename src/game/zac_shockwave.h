#ifndef ZAC_SHOCKWAVE_H
#define ZAC_SHOCKWAVE_H

#include <PR/ultratypes.h>
#include "types.h"

// Number of bounces after a ground pound.
#define ZAC_NUM_BOUNCES 3

s32 zac_try_bounce(struct MarioState *m, u32 bouncesDone);
void zac_hit_enemies_in_front(struct MarioState *m, f32 reach, s16 maxAngle);
void zac_spawn_shockwave(struct MarioState *m, u32 bouncesDone);
Gfx *geo_zac_shockwave(s32 callContext, struct GraphNode *node, Mat4 *mtx);

#endif // ZAC_SHOCKWAVE_H
