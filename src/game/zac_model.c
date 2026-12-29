#include <ultra64.h>

#include "sm64.h"
#include "engine/graph_node.h"
#include "engine/math_util.h"
#include "area.h"
#include "game_init.h"
#include "level_update.h"
#include "mario.h"
#include "mario_misc.h"
#include "memory.h"
#include "rendering_graph_node.h"
#include "zac_model.h"

/*
 * Draws Zac in place of Mario. While the geo layout walks Mario's animated
 * parts, geo_zac_capture_part stores the matrix of each one. geo_zac_render
 * then skins the whole mesh on the CPU, so that the limbs bend without seams.
 */

#define ZAC_PARTS 15
// Extra precision for the s16 vertex positions, undone by a scale matrix.
#define ZAC_PRECISION 8

struct ZacVertex {
    f32 pos[3];
    s16 tc[2];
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
static void zac_compute_skin_matrices(f32 skin[ZAC_PARTS][4][3], Mat4 root) {
    f32 scaleSq[3]; // per axis, since squishing scales them differently
    f32 rel[4][3];
    s32 p, i, j, k;

    for (j = 0; j < 3; j++) {
        scaleSq[j] = root[j][0] * root[j][0] + root[j][1] * root[j][1] + root[j][2] * root[j][2];
    }

    for (p = 0; p < ZAC_PARTS; p++) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 3; j++) {
                rel[i][j] = 0.0f;
                for (k = 0; k < 3; k++) {
                    f32 value = sPartMatrices[p][i][k] - (i == 3 ? root[3][k] : 0.0f);
                    rel[i][j] += value * root[j][k] / scaleSq[j];
                }
            }
        }
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 3; j++) {
                skin[p][i][j] = (i == 3) ? rel[3][j] : 0.0f;
                for (k = 0; k < 3; k++) {
                    skin[p][i][j] += sZacInvBind[p][i][k] * rel[k][j];
                }
            }
        }
    }
}

static void zac_skin_vertices(Vtx *out, f32 skin[ZAC_PARTS][4][3], s32 metal) {
    s32 v, i, j;

    for (v = 0; v < ARRAY_COUNT(sZacVertices); v++) {
        const struct ZacVertex *in = &sZacVertices[v];
        f32 pos[3] = { 0.0f, 0.0f, 0.0f };
        f32 normal[3] = { 0.0f, 0.0f, 0.0f };

        for (i = 0; i < 4 && in->weight[i] > 0.0f; i++) {
            f32(*m)[3] = skin[in->part[i]];
            for (j = 0; j < 3; j++) {
                pos[j] += in->weight[i] * (in->pos[0] * m[0][j] + in->pos[1] * m[1][j]
                                           + in->pos[2] * m[2][j] + m[3][j]);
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
        if (metal) {
            for (j = 0; j < 3; j++) {
                f32 n = normal[j];
                out[v].n.n[j] = n > 127.0f ? 127 : (n < -127.0f ? -127 : n);
            }
        } else {
            out[v].v.cn[0] = out[v].v.cn[1] = out[v].v.cn[2] = 255;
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

#define ZAC_TEXTURE_SETUP(name, texture)                                                          \
    static const Gfx name[] = {                                                                   \
        gsDPPipeSync(),                                                                           \
        gsDPSetTextureImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 256, texture),                           \
        gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 64, 0, G_TX_LOADTILE, 0, G_TX_CLAMP,             \
                    G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD),                \
        gsDPLoadSync(),                                                                           \
        gsDPLoadTile(G_TX_LOADTILE, 0, 0, 255 << G_TEXTURE_IMAGE_FRAC,                            \
                     255 << G_TEXTURE_IMAGE_FRAC),                                                \
        gsDPPipeSync(),                                                                           \
        gsDPSetTile(G_IM_FMT_RGBA, G_IM_SIZ_16b, 64, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, 8,        \
                    G_TX_NOLOD, G_TX_CLAMP, 8, G_TX_NOLOD),                                       \
        gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, 255 << G_TEXTURE_IMAGE_FRAC,                       \
                        255 << G_TEXTURE_IMAGE_FRAC),                                             \
        gsSPEndDisplayList(),                                                                     \
    }

ZAC_TEXTURE_SETUP(sZacSetupBody, sZacTexture0);
ZAC_TEXTURE_SETUP(sZacSetupLegs, sZacTexture1);

Gfx *geo_zac_render(s32 callContext, struct GraphNode *node, Mat4 *mtx) {
    struct GraphNodeGenerated *asGenerated = (struct GraphNodeGenerated *) node;
    struct MarioBodyState *bodyState = &gBodyStates[asGenerated->parameter];
    f32 skin[ZAC_PARTS][4][3];
    s32 metal, layer, material = -1;
    Mat4 scale;
    Mtx *scaleMtx;
    Vtx *vertices;
    Gfx *head, *gfx;
    u32 i;

    if (callContext != GEO_CONTEXT_RENDER) {
        return NULL;
    }

    head = alloc_display_list((ARRAY_COUNT(sZacBatches) * 2 + 20) * sizeof(Gfx));
    vertices = alloc_display_list(ARRAY_COUNT(sZacVertices) * sizeof(Vtx));
    scaleMtx = alloc_display_list(sizeof(Mtx));
    if (head == NULL || vertices == NULL || scaleMtx == NULL) {
        return NULL;
    }

    metal = (bodyState->modelState & MODEL_STATE_METAL) != 0;
    layer = (bodyState->modelState & MODEL_STATE_NOISE_ALPHA) ? LAYER_TRANSPARENT : LAYER_OPAQUE;
    asGenerated->fnNode.node.flags = (asGenerated->fnNode.node.flags & 0xFF) | (layer << 8);

    zac_compute_skin_matrices(skin, *mtx);
    zac_skin_vertices(vertices, skin, metal);

    mtxf_identity(scale);
    scale[0][0] = scale[1][1] = scale[2][2] = 1.0f / ZAC_PRECISION;
    mtxf_to_mtx(scaleMtx, scale);

    gfx = head;
    gSPMatrix(gfx++, scaleMtx, G_MTX_MODELVIEW | G_MTX_MUL | G_MTX_PUSH);
    if (metal) {
        gSPDisplayList(gfx++, sZacSetupMetal);
    } else {
        gDPPipeSync(gfx++);
        gSPClearGeometryMode(gfx++, G_LIGHTING);
        gDPSetCombineMode(gfx++, G_CC_MODULATERGBFADEA, G_CC_MODULATERGBFADEA);
        gSPTexture(gfx++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);
    }

    for (i = 0; i < ARRAY_COUNT(sZacBatches); i++) {
        const struct ZacBatch *batch = &sZacBatches[i];

        if (!metal && batch->material != material) {
            material = batch->material;
            gSPDisplayList(gfx++, material == 0 ? sZacSetupBody : sZacSetupLegs);
        }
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
