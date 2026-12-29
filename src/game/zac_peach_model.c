#include <ultra64.h>

#include "sm64.h"
#include "engine/graph_node.h"
#include "engine/math_util.h"
#include "game_init.h"
#include "memory.h"
#include "object_fields.h"
#include "rendering_graph_node.h"
#include "zac_model.h"

/*
 * Draws Zac in a dress in place of Peach. It is skinned on the CPU like
 * zac_model.c, but most of it is made of plain vertex colors.
 */

#define ZAC_PEACH_PARTS 10
// Extra precision for the s16 vertex positions, undone by a scale matrix.
#define ZAC_PEACH_PRECISION 8

enum ZacPeachMaterial { ZAC_PEACH_MATERIAL_SKIN, ZAC_PEACH_MATERIAL_PLAIN, ZAC_PEACH_MATERIAL_EYES };

struct ZacPeachVertex {
    f32 pos[3];
    s16 tc[2];
    u8 color[3];
    s8 normal[3];
    u8 part[4];
    f32 weight[4];
};

struct ZacPeachBatch {
    u8 material;
    u16 firstVertex;
    u8 numVertices;
    const Gfx *triangles;
};

#include "actors/peach/zac_peach_data.inc.c"

static Mat4 sPeachPartMatrices[ZAC_PEACH_PARTS];
static s32 sPeachEyes;

// Case numbers of geo_switch_peach_eyes, without the mouth.
#define ZAC_PEACH_EYES_HALF_SHUT 2
#define ZAC_PEACH_EYES_SHUT 3

Gfx *geo_zac_peach_capture_part(s32 callContext, struct GraphNode *node, Mat4 *mtx) {
    if (callContext == GEO_CONTEXT_RENDER) {
        mtxf_copy(sPeachPartMatrices[((struct GraphNodeGenerated *) node)->parameter], *mtx);
    }
    return NULL;
}

Gfx *geo_zac_peach_eyes(s32 callContext, struct GraphNode *node, UNUSED Mat4 *mtx) {
    if (callContext == GEO_CONTEXT_RENDER) {
        sPeachEyes = ((struct GraphNodeGenerated *) node)->parameter;
    }
    return NULL;
}

static void zac_peach_skin_vertices(Vtx *out, f32 skin[ZAC_PEACH_PARTS][4][3], Vec3f light) {
    static const u8 sEyelidColor[] = { 226, 62, 138 };
    s32 batch, v, i, j;

    for (batch = 0; batch < ARRAY_COUNT(sZacPeachBatches); batch++) {
        s32 material = sZacPeachBatches[batch].material;
        s32 first = sZacPeachBatches[batch].firstVertex;
        s32 eyesShut = material == ZAC_PEACH_MATERIAL_EYES && sPeachEyes >= ZAC_PEACH_EYES_HALF_SHUT;
        // The skin texture already has some shading.
        f32 ambient = material == ZAC_PEACH_MATERIAL_SKIN ? 0.8f : 0.58f;
        f32 diffuse = material == ZAC_PEACH_MATERIAL_SKIN ? 0.25f : 0.5f;

        for (v = first; v < first + sZacPeachBatches[batch].numVertices; v++) {
            const struct ZacPeachVertex *in = &sZacPeachVertices[v];
            const u8 *color = eyesShut ? sEyelidColor : in->color;
            f32 pos[3] = { 0.0f, 0.0f, 0.0f };
            f32 normal[3] = { 0.0f, 0.0f, 0.0f };
            f32 length, shade;

            for (i = 0; i < 4 && in->weight[i] > 0.0f; i++) {
                f32(*m)[3] = skin[in->part[i]];
                for (j = 0; j < 3; j++) {
                    pos[j] += in->weight[i] * (in->pos[0] * m[0][j] + in->pos[1] * m[1][j]
                                               + in->pos[2] * m[2][j] + m[3][j]);
                    normal[j] += in->weight[i] * (in->normal[0] * m[0][j] + in->normal[1] * m[1][j]
                                                  + in->normal[2] * m[2][j]);
                }
            }

            length = sqrtf(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
            shade = normal[0] * light[0] + normal[1] * light[1] + normal[2] * light[2];
            shade = ambient + (shade > 0.0f && length > 0.0f ? diffuse * shade / length : 0.0f);

            for (j = 0; j < 3; j++) {
                f32 c = color[j] * shade;
                out[v].v.ob[j] = pos[j] * ZAC_PEACH_PRECISION;
                out[v].v.cn[j] = c > 255.0f ? 255 : c;
            }
            out[v].v.cn[3] = 255;
            out[v].v.flag = 0;
            out[v].v.tc[0] = in->tc[0];
            out[v].v.tc[1] = in->tc[1];
        }
    }
}

static const Gfx sZacPeachSetupSkin[] = {
    gsDPPipeSync(),
    gsDPSetCombineMode(G_CC_MODULATERGBFADEA, G_CC_MODULATERGBFADEA),
    gsDPSetTextureImage(G_IM_FMT_RGBA, G_IM_SIZ_16b, 256, sZacPeachTexture),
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

static const Gfx sZacPeachSetupPlain[] = {
    gsDPPipeSync(),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF),
    gsDPSetCombineMode(G_CC_SHADEFADEA, G_CC_SHADEFADEA),
    gsSPEndDisplayList(),
};

static Gfx *zac_peach_append_mesh(Gfx *gfx, Vtx *vertices) {
    s32 textured = -1;
    s32 i;

    for (i = 0; i < ARRAY_COUNT(sZacPeachBatches); i++) {
        const struct ZacPeachBatch *batch = &sZacPeachBatches[i];

        if (textured != (batch->material == ZAC_PEACH_MATERIAL_SKIN)) {
            textured = batch->material == ZAC_PEACH_MATERIAL_SKIN;
            gSPDisplayList(gfx++, textured ? sZacPeachSetupSkin : sZacPeachSetupPlain);
        }
        gSPVertex(gfx++, &vertices[batch->firstVertex], batch->numVertices, 0);
        gSPDisplayList(gfx++, batch->triangles);
    }
    gDPPipeSync(gfx++);
    return gfx;
}

Gfx *geo_zac_peach_render(s32 callContext, struct GraphNode *node, Mat4 *mtx) {
    // Where the light comes from, as seen by the camera.
    static const f32 sLight[] = { -0.35f, 0.65f, 0.68f };
    struct Object *object = (struct Object *) gCurGraphNodeObject;
    f32 skin[ZAC_PEACH_PARTS][4][3];
    Vec3f light;
    Mat4 scale;
    Mtx *scaleMtx;
    Vtx *vertices;
    Gfx *head, *gfx;
    s32 opacity, i;

    if (callContext != GEO_CONTEXT_RENDER || object == NULL || object->oOpacity <= 0) {
        return NULL;
    }

    opacity = object->oOpacity;
    node->flags = (node->flags & 0xFF) | ((opacity < 255 ? LAYER_TRANSPARENT : LAYER_OPAQUE) << 8);

    head = alloc_display_list((ARRAY_COUNT(sZacPeachBatches) * 4 + 30) * sizeof(Gfx));
    vertices = alloc_display_list(ARRAY_COUNT(sZacPeachVertices) * sizeof(Vtx));
    scaleMtx = alloc_display_list(sizeof(Mtx));
    if (head == NULL || vertices == NULL || scaleMtx == NULL) {
        return NULL;
    }

    zac_compute_skin_matrices(skin, sZacPeachInvBind, sPeachPartMatrices, ZAC_PEACH_PARTS, *mtx);
    for (i = 0; i < 3; i++) {
        f32 *axis = (*mtx)[i];
        light[i] = (sLight[0] * axis[0] + sLight[1] * axis[1] + sLight[2] * axis[2])
                   / sqrtf(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    }
    zac_peach_skin_vertices(vertices, skin, light);

    mtxf_identity(scale);
    for (i = 0; i < 3; i++) {
        scale[i][i] = 1.0f / ZAC_PEACH_PRECISION;
    }
    mtxf_to_mtx(scaleMtx, scale);

    gfx = head;
    gSPMatrix(gfx++, scaleMtx, G_MTX_MODELVIEW | G_MTX_MUL | G_MTX_PUSH);
    gDPPipeSync(gfx++);
    gSPClearGeometryMode(gfx++, G_LIGHTING);
    if (opacity < 255) {
        // Fill the depth buffer first, so that the body doesn't show through the dress.
        gDPSetRenderMode(gfx++, G_RM_AA_ZB_XLU_SURF | Z_UPD, G_RM_AA_ZB_XLU_SURF2 | Z_UPD);
        gDPSetEnvColor(gfx++, 255, 255, 255, 0);
        gfx = zac_peach_append_mesh(gfx, vertices);
        gDPSetRenderMode(gfx++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
    }
    gDPSetEnvColor(gfx++, 255, 255, 255, opacity);
    gfx = zac_peach_append_mesh(gfx, vertices);

    gDPSetEnvColor(gfx++, 255, 255, 255, 255);
    gSPTexture(gfx++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetCombineMode(gfx++, G_CC_SHADE, G_CC_SHADE);
    gSPSetGeometryMode(gfx++, G_LIGHTING);
    gSPPopMatrix(gfx++, G_MTX_MODELVIEW);
    gSPEndDisplayList(gfx);
    return head;
}
