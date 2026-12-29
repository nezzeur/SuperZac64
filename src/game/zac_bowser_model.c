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
 * Draws Zac with a shell in place of Bowser. It is skinned on the CPU like
 * zac_model.c. The textures are grey, and tinted by the vertex colors.
 */

#define ZAC_BOWSER_PARTS 16
// Extra precision for the s16 vertex positions, undone by a scale matrix.
#define ZAC_BOWSER_PRECISION 8

enum ZacBowserMaterial {
    ZAC_BOWSER_MATERIAL_SKIN,
    ZAC_BOWSER_MATERIAL_LEGS,
    ZAC_BOWSER_MATERIAL_PLAIN,
    ZAC_BOWSER_MATERIAL_EYES
};

struct ZacBowserVertex {
    f32 pos[3];
    s16 tc[2];
    u8 color[3];
    s8 normal[3];
    u8 part[4];
    f32 weight[4];
};

struct ZacBowserBatch {
    u8 material;
    u16 firstVertex;
    u8 numVertices;
    const Gfx *triangles;
};

#include "actors/bowser/zac_bowser_data.inc.c"

static Mat4 sBowserPartMatrices[ZAC_BOWSER_PARTS];
static s32 sBowserEyes;

// Case number of geo_switch_bowser_eyes.
#define ZAC_BOWSER_EYES_SHUT 2

Gfx *geo_zac_bowser_capture_part(s32 callContext, struct GraphNode *node, Mat4 *mtx) {
    if (callContext == GEO_CONTEXT_RENDER) {
        mtxf_copy(sBowserPartMatrices[((struct GraphNodeGenerated *) node)->parameter], *mtx);
    }
    return NULL;
}

Gfx *geo_zac_bowser_eyes(s32 callContext, struct GraphNode *node, UNUSED Mat4 *mtx) {
    if (callContext == GEO_CONTEXT_RENDER) {
        sBowserEyes = ((struct GraphNodeGenerated *) node)->parameter;
    }
    return NULL;
}

static void zac_bowser_skin_vertices(Vtx *out, f32 skin[ZAC_BOWSER_PARTS][4][3], Vec3f light,
                                     s32 rainbow) {
    static const u8 sEyelidColor[] = { 84, 150, 50 };
    s32 batch, v, i, j;

    for (batch = 0; batch < ARRAY_COUNT(sZacBowserBatches); batch++) {
        s32 material = sZacBowserBatches[batch].material;
        s32 first = sZacBowserBatches[batch].firstVertex;
        s32 eyesShut = material == ZAC_BOWSER_MATERIAL_EYES && sBowserEyes == ZAC_BOWSER_EYES_SHUT;
        // The textures already have some shading.
        s32 textured = material <= ZAC_BOWSER_MATERIAL_LEGS;
        f32 ambient = textured ? 0.72f : 0.58f;
        f32 diffuse = textured ? 0.45f : 0.5f;

        for (v = first; v < first + sZacBowserBatches[batch].numVertices; v++) {
            const struct ZacBowserVertex *in = &sZacBowserVertices[v];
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
                if (rainbow) {
                    // Like the original model, which is drawn without lighting in the final battle.
                    c = 0.4f * c + 0.6f * (u8) in->normal[j];
                }
                out[v].v.ob[j] = pos[j] * ZAC_BOWSER_PRECISION;
                out[v].v.cn[j] = c > 255.0f ? 255 : c;
            }
            out[v].v.cn[3] = 255;
            out[v].v.flag = 0;
            out[v].v.tc[0] = in->tc[0];
            out[v].v.tc[1] = in->tc[1];
        }
    }
}

#define ZAC_BOWSER_TEXTURE_SETUP(name, texture)                                                   \
    static const Gfx name[] = {                                                                   \
        gsDPPipeSync(),                                                                           \
        gsDPSetCombineMode(G_CC_MODULATERGBFADEA, G_CC_MODULATERGBFADEA),                         \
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
        gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON),                                    \
        gsSPEndDisplayList(),                                                                     \
    }

ZAC_BOWSER_TEXTURE_SETUP(sZacBowserSetupSkin, sZacBowserTextureSkin);
ZAC_BOWSER_TEXTURE_SETUP(sZacBowserSetupLegs, sZacBowserTextureLegs);

static const Gfx sZacBowserSetupPlain[] = {
    gsDPPipeSync(),
    gsSPTexture(0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF),
    gsDPSetCombineMode(G_CC_SHADEFADEA, G_CC_SHADEFADEA),
    gsSPEndDisplayList(),
};

static Gfx *zac_bowser_append_mesh(Gfx *gfx, Vtx *vertices) {
    const Gfx *lastSetup = NULL;
    s32 i;

    for (i = 0; i < ARRAY_COUNT(sZacBowserBatches); i++) {
        const struct ZacBowserBatch *batch = &sZacBowserBatches[i];

        const Gfx *setup = batch->material == ZAC_BOWSER_MATERIAL_SKIN   ? sZacBowserSetupSkin
                           : batch->material == ZAC_BOWSER_MATERIAL_LEGS ? sZacBowserSetupLegs
                                                                         : sZacBowserSetupPlain;

        if (setup != lastSetup) {
            lastSetup = setup;
            gSPDisplayList(gfx++, setup);
        }
        gSPVertex(gfx++, &vertices[batch->firstVertex], batch->numVertices, 0);
        gSPDisplayList(gfx++, batch->triangles);
    }
    gDPPipeSync(gfx++);
    return gfx;
}

Gfx *geo_zac_bowser_render(s32 callContext, struct GraphNode *node, Mat4 *mtx) {
    struct Object *object = (struct Object *) gCurGraphNodeObject;
    f32 skin[ZAC_BOWSER_PARTS][4][3];
    Vec3f light;
    Mat4 scale;
    Mtx *scaleMtx;
    Vtx *vertices;
    Gfx *head, *gfx;
    s32 opacity, i;

    if (callContext != GEO_CONTEXT_RENDER) {
        return NULL;
    }
    if (gCurGraphNodeHeldObject != NULL) {
        // Swung around by the tail.
        object = gCurGraphNodeHeldObject->objNode;
    }
    if (object == NULL || object->oOpacity <= 0) {
        return NULL;
    }

    opacity = object->oOpacity;
    node->flags = (node->flags & 0xFF) | ((opacity < 255 ? LAYER_TRANSPARENT : LAYER_OPAQUE) << 8);

    head = alloc_display_list((ARRAY_COUNT(sZacBowserBatches) * 4 + 30) * sizeof(Gfx));
    vertices = alloc_display_list(ARRAY_COUNT(sZacBowserVertices) * sizeof(Vtx));
    scaleMtx = alloc_display_list(sizeof(Mtx));
    if (head == NULL || vertices == NULL || scaleMtx == NULL) {
        return NULL;
    }

    zac_compute_skin_matrices(skin, sZacBowserInvBind, sBowserPartMatrices, ZAC_BOWSER_PARTS, *mtx);
    zac_compute_light(light, *mtx);
    zac_bowser_skin_vertices(vertices, skin, light, object->oBowserUnk1B2 != 0);

    mtxf_identity(scale);
    for (i = 0; i < 3; i++) {
        scale[i][i] = 1.0f / ZAC_BOWSER_PRECISION;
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
        gfx = zac_bowser_append_mesh(gfx, vertices);
        gDPSetRenderMode(gfx++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
    }
    gDPSetEnvColor(gfx++, 255, 255, 255, opacity);
    gfx = zac_bowser_append_mesh(gfx, vertices);

    gDPSetEnvColor(gfx++, 255, 255, 255, 255);
    gSPTexture(gfx++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetCombineMode(gfx++, G_CC_SHADE, G_CC_SHADE);
    gSPSetGeometryMode(gfx++, G_LIGHTING);
    gSPPopMatrix(gfx++, G_MTX_MODELVIEW);
    gSPEndDisplayList(gfx);
    return head;
}
