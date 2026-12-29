#ifndef ZAC_MODEL_H
#define ZAC_MODEL_H

#include <PR/ultratypes.h>
#include "types.h"

void zac_compute_skin_matrices(f32 (*skin)[4][3], const f32 (*invBind)[4][3], Mat4 *partMatrices,
                               s32 numParts, Mat4 root);

void zac_compute_light(Vec3f light, Mat4 mtx);

Gfx *geo_zac_capture_part(s32 callContext, struct GraphNode *node, Mat4 *mtx);
Gfx *geo_zac_render(s32 callContext, struct GraphNode *node, Mat4 *mtx);
Gfx *geo_zac_title(s32 callContext, struct GraphNode *node, Mat4 *mtx);

Gfx *geo_zac_peach_capture_part(s32 callContext, struct GraphNode *node, Mat4 *mtx);
Gfx *geo_zac_peach_eyes(s32 callContext, struct GraphNode *node, Mat4 *mtx);
Gfx *geo_zac_peach_render(s32 callContext, struct GraphNode *node, Mat4 *mtx);

Gfx *geo_zac_bowser_capture_part(s32 callContext, struct GraphNode *node, Mat4 *mtx);
Gfx *geo_zac_bowser_eyes(s32 callContext, struct GraphNode *node, Mat4 *mtx);
Gfx *geo_zac_bowser_render(s32 callContext, struct GraphNode *node, Mat4 *mtx);

#endif // ZAC_MODEL_H
