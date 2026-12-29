#ifndef ZAC_MODEL_H
#define ZAC_MODEL_H

#include <PR/ultratypes.h>
#include "types.h"

Gfx *geo_zac_capture_part(s32 callContext, struct GraphNode *node, Mat4 *mtx);
Gfx *geo_zac_render(s32 callContext, struct GraphNode *node, Mat4 *mtx);
Gfx *geo_zac_title(s32 callContext, struct GraphNode *node, Mat4 *mtx);

#endif // ZAC_MODEL_H
