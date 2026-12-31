#include <ultra64.h>

#include "sm64.h"
#include "engine/graph_node.h"
#include "engine/math_util.h"
#include "area.h"
#include "audio/external.h"
#include "game_init.h"
#include "level_update.h"
#include "mario.h"
#include "mario_misc.h"
#include "memory.h"
#include "rendering_graph_node.h"
#include "sound_init.h"
#include "zac_model.h"
#include "zac_physics.h"

/*
 * Draws Zac in place of Mario. While the geo layout walks Mario's animated
 * parts, geo_zac_capture_part stores the matrix of each one. geo_zac_render
 * then skins the whole mesh on the CPU, so that the limbs bend without seams.
 */

#define ZAC_PARTS 15
// Extra precision for the s16 vertex positions, undone by a scale matrix.
#define ZAC_PRECISION 8

enum ZacMaterial { ZAC_MATERIAL_SKIN, ZAC_MATERIAL_PLAIN, ZAC_MATERIAL_EYES, ZAC_MATERIAL_CAP };

enum ZacCap { ZAC_CAP_ON, ZAC_CAP_OFF, ZAC_CAP_IN_HAND };

#define ZAC_PART_LEFT_HAND 5
#define ZAC_PART_RIGHT_HAND 8

struct ZacVertex {
    f32 pos[3];
    s16 tc[2];
    u8 color[3];
    s8 normal[3];
    u8 part[4];
    f32 weight[4];
};

struct ZacBatch {
    u8 material;
    u16 firstVertex;
    u8 numVertices;
    const Gfx *triangles;
};

#include "actors/mario/zac_data.inc.c"

static Mat4 sPartMatrices[ZAC_PARTS];

Gfx *geo_zac_capture_part(s32 callContext, struct GraphNode *node, Mat4 *mtx) {
    if (callContext == GEO_CONTEXT_RENDER) {
        mtxf_copy(sPartMatrices[((struct GraphNodeGenerated *) node)->parameter], *mtx);
    }
    return NULL;
}

// Transforms from the bind pose to the space of the root matrix.
void zac_compute_skin_matrices(f32 (*skin)[4][3], const f32 (*invBind)[4][3], Mat4 *partMatrices,
                               s32 numParts, Mat4 root) {
    f32 scaleSq[3]; // per axis, since squishing scales them differently
    f32 rel[4][3];
    s32 p, i, j, k;

    for (j = 0; j < 3; j++) {
        scaleSq[j] = root[j][0] * root[j][0] + root[j][1] * root[j][1] + root[j][2] * root[j][2];
    }

    for (p = 0; p < numParts; p++) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 3; j++) {
                rel[i][j] = 0.0f;
                for (k = 0; k < 3; k++) {
                    f32 value = partMatrices[p][i][k] - (i == 3 ? root[3][k] : 0.0f);
                    rel[i][j] += value * root[j][k] / scaleSq[j];
                }
            }
        }
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 3; j++) {
                skin[p][i][j] = (i == 3) ? rel[3][j] : 0.0f;
                for (k = 0; k < 3; k++) {
                    skin[p][i][j] += invBind[p][i][k] * rel[k][j];
                }
            }
        }
    }
}

struct ZacLook {
    s32 metal;
    s32 eyesShut;
    enum ZacCap cap;
};

// Finds where the light comes from in the space of a matrix that is relative to the camera.
void zac_compute_light(Vec3f light, Mat4 mtx) {
    static const f32 sLight[] = { -0.35f, 0.65f, 0.68f };
    s32 i;

    for (i = 0; i < 3; i++) {
        f32 *axis = mtx[i];
        light[i] = (sLight[0] * axis[0] + sLight[1] * axis[1] + sLight[2] * axis[2])
                   / sqrtf(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    }
}

static void zac_skin_batch(Vtx *out, const struct ZacBatch *batch, f32 skin[ZAC_PARTS][4][3],
                           Vec3f light, const struct ZacLook *look) {
    static const u8 sEyelidColor[] = { 176, 22, 16 };
    s32 eyesShut = look->eyesShut && batch->material == ZAC_MATERIAL_EYES;
    s32 capInHand = look->cap == ZAC_CAP_IN_HAND && batch->material == ZAC_MATERIAL_CAP;
    // The skin texture already has some shading.
    f32 ambient = batch->material == ZAC_MATERIAL_SKIN ? 0.85f : 0.58f;
    f32 diffuse = batch->material == ZAC_MATERIAL_SKIN ? 0.25f : 0.5f;
    s32 v, i, j;

    for (v = batch->firstVertex; v < batch->firstVertex + batch->numVertices; v++) {
        const struct ZacVertex *in = &sZacVertices[v];
        const u8 *color = eyesShut ? sEyelidColor : in->color;
        f32 bind[3] = { in->pos[0], in->pos[1], in->pos[2] };
        f32 pos[3] = { 0.0f, 0.0f, 0.0f };
        f32 normal[3] = { 0.0f, 0.0f, 0.0f };

        if (capInHand) {
            for (j = 0; j < 3; j++) {
                bind[j] += sZacCapInHandOffset[j];
            }
        }

        for (i = 0; i < 4 && in->weight[i] > 0.0f; i++) {
            f32(*m)[3] = skin[capInHand ? ZAC_PART_RIGHT_HAND : in->part[i]];
            for (j = 0; j < 3; j++) {
                pos[j] += in->weight[i]
                          * (bind[0] * m[0][j] + bind[1] * m[1][j] + bind[2] * m[2][j] + m[3][j]);
                normal[j] += in->weight[i] * (in->normal[0] * m[0][j] + in->normal[1] * m[1][j]
                                              + in->normal[2] * m[2][j]);
            }
        }

        for (j = 0; j < 3; j++) {
            out[v].v.ob[j] = pos[j] * ZAC_PRECISION;
        }
        out[v].v.flag = 0;
        out[v].v.tc[0] = in->tc[0];
        out[v].v.tc[1] = in->tc[1];
        if (look->metal) {
            for (j = 0; j < 3; j++) {
                f32 n = normal[j];
                out[v].n.n[j] = n > 127.0f ? 127 : (n < -127.0f ? -127 : n);
            }
        } else {
            f32 length = sqrtf(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
            f32 shade = normal[0] * light[0] + normal[1] * light[1] + normal[2] * light[2];

            shade = ambient + (shade > 0.0f && length > 0.0f ? diffuse * shade / length : 0.0f);
            for (j = 0; j < 3; j++) {
                f32 c = color[j] * shade;
                out[v].v.cn[j] = c > 255.0f ? 255 : c;
            }
        }
        out[v].v.cn[3] = 255;
    }
}

extern const u8 mario_texture_metal[];

static const Gfx sZacSetupMetal[] = {
    gsDPPipeSync(),
    gsSPSetGeometryMode(G_TEXTURE_GEN),
    gsDPSetCombineMode(G_CC_DECALFADE, G_CC_DECALFADE),
    gsDPLoadTextureBlock(mario_texture_metal, G_IM_FMT_RGBA, G_IM_SIZ_16b, 64, 32, 0,
                         G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, 6, 5, G_TX_NOLOD,
                         G_TX_NOLOD),
    gsSPTexture(0x0F80, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsSPEndDisplayList(),
};

static const Gfx sZacSetupSkin[] = {
    gsDPPipeSync(),
    gsDPSetCombineMode(G_CC_MODULATERGBFADEA, G_CC_MODULATERGBFADEA),
    gsDPSetTextureImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 256, sZacTexture),
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 64, 0, G_TX_LOADTILE, 0, G_TX_CLAMP, G_TX_NOMASK,
                G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD),
    gsDPLoadSync(),
    gsDPLoadTile(G_TX_LOADTILE, 0, 0, 255 << G_TEXTURE_IMAGE_FRAC, 255 << G_TEXTURE_IMAGE_FRAC),
    gsDPPipeSync(),
    gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 64, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, 8, G_TX_NOLOD,
                G_TX_CLAMP, 8, G_TX_NOLOD),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, 255 << G_TEXTURE_IMAGE_FRAC, 255 << G_TEXTURE_IMAGE_FRAC),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),
    gsSPEndDisplayList(),
};

static const Gfx sZacSetupPlain[] = {
    gsDPPipeSync(),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF),
    gsDPSetCombineMode(G_CC_SHADEFADEA, G_CC_SHADEFADEA),
    gsSPEndDisplayList(),
};

// Draws Zac in the space of the transform, which is applied over the current matrix.
static Gfx *zac_draw(f32 skin[ZAC_PARTS][4][3], Mat4 transform, Vec3f light,
                     const struct ZacLook *look) {
    s32 textured = -1;
    Mat4 scale;
    s32 row, col;
    Mtx *scaleMtx;
    Vtx *vertices;
    Gfx *head, *gfx;
    u32 i;

    head = alloc_display_list((ARRAY_COUNT(sZacBatches) * 2 + 20) * sizeof(Gfx));
    vertices = alloc_display_list(ARRAY_COUNT(sZacVertices) * sizeof(Vtx));
    scaleMtx = alloc_display_list(sizeof(Mtx));
    if (head == NULL || vertices == NULL || scaleMtx == NULL) {
        return NULL;
    }

    mtxf_copy(scale, transform);
    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            scale[row][col] /= ZAC_PRECISION;
        }
    }
    mtxf_to_mtx(scaleMtx, scale);

    gfx = head;
    gSPMatrix(gfx++, scaleMtx, G_MTX_MODELVIEW | G_MTX_MUL | G_MTX_PUSH);
    if (look->metal) {
        gSPDisplayList(gfx++, sZacSetupMetal);
    } else {
        gDPPipeSync(gfx++);
        gSPClearGeometryMode(gfx++, G_LIGHTING);
    }

    for (i = 0; i < ARRAY_COUNT(sZacBatches); i++) {
        const struct ZacBatch *batch = &sZacBatches[i];

        if (batch->material == ZAC_MATERIAL_CAP && look->cap == ZAC_CAP_OFF) {
            continue;
        }
        if (!look->metal && textured != (batch->material == ZAC_MATERIAL_SKIN)) {
            textured = batch->material == ZAC_MATERIAL_SKIN;
            gSPDisplayList(gfx++, textured ? sZacSetupSkin : sZacSetupPlain);
        }
        zac_skin_batch(vertices, batch, skin, light, look);
        gSPVertex(gfx++, &vertices[batch->firstVertex], batch->numVertices, 0);
        gSPDisplayList(gfx++, batch->triangles);
    }

    gDPPipeSync(gfx++);
    gSPTexture(gfx++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetCombineMode(gfx++, G_CC_SHADE, G_CC_SHADE);
    gSPClearGeometryMode(gfx++, G_TEXTURE_GEN);
    gSPSetGeometryMode(gfx++, G_LIGHTING);
    gSPPopMatrix(gfx++, G_MTX_MODELVIEW);
    gSPEndDisplayList(gfx);
    return head;
}

// Same timing as geo_switch_mario_eyes.
static s32 zac_eyes_are_shut(struct MarioBodyState *bodyState, s32 index) {
    if (bodyState->eyeState == MARIO_EYES_BLINK) {
        return (((index * 32 + gAreaUpdateCounter) >> 1) & 0x1F) < 6;
    }
    return bodyState->eyeState == MARIO_EYES_CLOSED || bodyState->eyeState == MARIO_EYES_DEAD;
}

// Leans the body and stretches the arms. x is sideways, y is up and z is forward.
static void zac_bend_skin(f32 skin[ZAC_PARTS][4][3]) {
    s32 p, i;

    for (p = 0; p < ZAC_PARTS; p++) {
        for (i = 0; i < 4; i++) {
            skin[p][i][0] += gZacGoo.leanX * skin[p][i][1];
            skin[p][i][2] += gZacGoo.leanZ * skin[p][i][1];
        }
    }
    for (i = 0; i < 2; i++) {
        s32 hand = i == 0 ? ZAC_PART_RIGHT_HAND : ZAC_PART_LEFT_HAND;

        skin[hand - 1][3][2] += gZacGoo.armReach[i] * 0.5f;
        skin[hand][3][2] += gZacGoo.armReach[i];
    }
}

Gfx *geo_zac_render(s32 callContext, struct GraphNode *node, Mat4 *mtx) {
    struct GraphNodeGenerated *asGenerated = (struct GraphNodeGenerated *) node;
    struct MarioBodyState *bodyState = &gBodyStates[asGenerated->parameter];
    f32 skin[ZAC_PARTS][4][3];
    struct ZacLook look;
    Vec3f light;
    Mat4 identity;
    s32 layer;

    if (callContext != GEO_CONTEXT_RENDER) {
        return NULL;
    }

    layer = (bodyState->modelState & MODEL_STATE_NOISE_ALPHA) ? LAYER_TRANSPARENT : LAYER_OPAQUE;
    asGenerated->fnNode.node.flags = (asGenerated->fnNode.node.flags & 0xFF) | (layer << 8);

    zac_compute_skin_matrices(skin, sZacInvBind, sPartMatrices, ZAC_PARTS, *mtx);
    zac_bend_skin(skin);
    mtxf_identity(identity);

    look.metal = (bodyState->modelState & MODEL_STATE_METAL) != 0;
    look.eyesShut = zac_eyes_are_shut(bodyState, asGenerated->parameter);
    if (!(bodyState->capState & 1)) {
        look.cap = ZAC_CAP_ON;
    } else if (bodyState->handState == MARIO_HAND_HOLDING_CAP
               || bodyState->handState == MARIO_HAND_HOLDING_WING_CAP) {
        look.cap = ZAC_CAP_IN_HAND;
    } else {
        look.cap = ZAC_CAP_OFF;
    }

    zac_compute_light(light, *mtx);
    return zac_draw(skin, identity, light, &look);
}

/*
 * Title and game over screens: Zac's bust follows the stick, and squashes like
 * a spring when A is pressed.
 */

#define ZAC_TITLE_GAME_OVER 3

// Pivots of the head and of the whole bust, in the bind pose.
static const f32 sZacNeckHeight = 300.0f;
static const f32 sZacWaistHeight = 200.0f;

// Rotation around a point of the vertical axis, in the format of the skin matrices.
static void zac_title_rotate_part(f32 part[4][3], Vec3s angle, f32 pivotHeight) {
    Vec3f origin = { 0.0f, 0.0f, 0.0f };
    Mat4 rotation;
    s32 i, j;

    mtxf_rotate_zxy_and_translate(rotation, origin, angle);
    for (j = 0; j < 3; j++) {
        for (i = 0; i < 3; i++) {
            part[i][j] = rotation[i][j];
        }
        part[3][j] = -pivotHeight * rotation[1][j];
    }
    part[3][1] += pivotHeight;
}

Gfx *geo_zac_title(s32 callContext, struct GraphNode *node, UNUSED Mat4 *mtx) {
    static Vec3f light = { -0.35f, 0.65f, 0.68f };
    static f32 squash, squashVel, lookX, lookY;
    static u16 timer;
    f32 skin[ZAC_PARTS][4][3];
    s32 gameOver = ((struct GraphNodeGenerated *) node)->parameter == ZAC_TITLE_GAME_OVER;
    struct ZacLook look;
    Vec3s headAngle, bustAngle;
    Vec3f zero = { 0.0f, 0.0f, 0.0f };
    Vec3s noAngle = { 0, 0, 0 };
    Mat4 transform;
    f32 height, width;
    s32 p, i;

    if (callContext != GEO_CONTEXT_RENDER) {
        // Zac pops up from the ground.
        squash = -0.9f;
        squashVel = 0.0f;
        lookX = lookY = 0.0f;
        timer = 0;
        return NULL;
    }
    node->flags = (node->flags & 0xFF) | (LAYER_OPAQUE << 8);
    timer++;

    if (gWarpTransition.isActive == 0 && (gPlayer1Controller->buttonPressed & A_BUTTON)) {
        squashVel = -0.16f;
        play_sound(SOUND_MARIO_TWIRL_BOUNCE, gDefaultSoundArgs);
    }
    squashVel += -0.16f * squash - 0.13f * squashVel;
    squash += squashVel;
    if (squash < -0.9f) {
        squash = -0.9f;
    } else if (squash > 0.6f) {
        squash = 0.6f;
    }
    height = 1.0f + squash;
    width = 1.0f / sqrtf(height);

    lookX += (gPlayer1Controller->stickX / 64.0f - lookX) * 0.2f;
    lookY += (gPlayer1Controller->stickY / 64.0f - lookY) * 0.2f;

    if (gameOver) {
        // Dizzy: the head rolls around.
        vec3s_set(headAngle, 0x1400 + 0x900 * coss(timer * 0x300), 0x1000 * lookX,
                  0xC00 * sins(timer * 0x300));
    } else {
        vec3s_set(headAngle, 0x200 * sins(timer * 0x280) - 0x1000 * lookY,
                  0x700 * sins(timer * 0x130) + 0x1C00 * lookX, 0x300 * sins(timer * 0x1D0));
    }
    vec3s_set(bustAngle, 0, 0x500 * sins(timer * 0x130 - 0x1000) + 0xC00 * lookX,
              0x180 * sins(timer * 0x1D0));

    for (p = 0; p < ZAC_PARTS; p++) {
        zac_title_rotate_part(skin[p], noAngle, 0.0f);
    }
    zac_title_rotate_part(skin[2], headAngle, sZacNeckHeight);

    // Squash around the waist.
    mtxf_rotate_zxy_and_translate(transform, zero, bustAngle);
    for (i = 0; i < 3; i++) {
        transform[0][i] *= width;
        transform[1][i] *= height;
        transform[2][i] *= width;
    }
    transform[3][1] = sZacWaistHeight * (1.0f - height);

    look.metal = FALSE;
    look.eyesShut = gameOver || (timer % 90) < 5;
    look.cap = ZAC_CAP_ON;
    return zac_draw(skin, transform, light, &look);
}
