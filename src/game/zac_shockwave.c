#include <ultra64.h>

#include "sm64.h"
#include "engine/graph_node.h"
#include "engine/math_util.h"
#include "area.h"
#include "behavior_data.h"
#include "game_init.h"
#include "interaction.h"
#include "mario.h"
#include "mario_misc.h"
#include "memory.h"
#include "object_fields.h"
#include "object_constants.h"
#include "object_list_processor.h"
#include "rendering_graph_node.h"
#include "zac_shockwave.h"

#define RING_SEGMENTS 24
#define RING_DURATION 12

// Upwards speed of each bounce.
static const f32 sBounceSpeeds[ZAC_NUM_BOUNCES] = { 44.0f, 34.0f, 24.0f };
// Reach of the shockwave of the ground pound, then of each bounce.
static const f32 sShockwaveRadii[ZAC_NUM_BOUNCES + 1] = { 500.0f, 420.0f, 340.0f, 260.0f };

static Vec3f sRingPos;
static Vec3f sRingNormal;
static f32 sRingRadius = 0.0f;
static u16 sRingStart = 0;

/**
 * Sends Zac back in the air after an impact. Holding Z keeps him on the ground.
 */
s32 zac_try_bounce(struct MarioState *m, u32 bouncesDone) {
    if (bouncesDone >= ZAC_NUM_BOUNCES || (m->input & INPUT_Z_DOWN) || m->quicksandDepth > 0.0f) {
        return FALSE;
    }

    set_mario_action(m, ACT_ZAC_BOUNCE, bouncesDone + 1);
    m->vel[1] = sBounceSpeeds[bouncesDone];
    return TRUE;
}

/**
 * Hits an enemy as if Mario had attacked it. Returns without doing anything for
 * objects that are not regular enemies (coins, NPCs, bosses, crates...).
 */
static void shockwave_hit_object(struct Object *obj, s16 angleFromMario) {
    u32 attack;

    // These are not regular enemies either: a boss, and the switches of a puzzle.
    if (obj->behavior == segmented_to_virtual(bhvEyerokHand)
        || obj->behavior == segmented_to_virtual(bhvBookSwitch)) {
        return;
    }

    switch (obj->oInteractType) {
        case INTERACT_BOUNCE_TOP:
        case INTERACT_BOUNCE_TOP2:
        case INTERACT_KOOPA:
        case INTERACT_HIT_FROM_BELOW:
            attack = ATTACK_FAST_ATTACK;
            break;

        case INTERACT_BULLY:
            attack = ATTACK_FAST_ATTACK;
            obj->oMoveAngleYaw = angleFromMario;
            obj->oForwardVel = 3392.0f / obj->hitboxRadius;
            break;

        case INTERACT_GRABBABLE: // bob-ombs
            if (!(obj->oInteractionSubtype & INT_SUBTYPE_KICKABLE)) {
                return;
            }
            attack = ATTACK_KICK_OR_TRIP;
            break;

        default:
            return;
    }

    obj->oInteractStatus = attack | INT_STATUS_INTERACTED | INT_STATUS_WAS_ATTACKED;
}

/**
 * Hits the enemies around Zac, or only those at less than maxAngle from where he faces.
 */
static void hit_enemies_around(struct MarioState *m, f32 radius, s32 maxAngle, s32 isPunch) {
    static const s8 sTargetLists[] = { OBJ_LIST_DESTRUCTIVE, OBJ_LIST_GENACTOR, OBJ_LIST_PUSHABLE };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sTargetLists); i++) {
        struct Object *list = (struct Object *) &gObjectLists[sTargetLists[i]];
        struct Object *obj = (struct Object *) list->header.next;

        while (obj != list) {
            f32 dx = obj->oPosX - m->pos[0];
            f32 dy = obj->oPosY - m->pos[1];
            f32 dz = obj->oPosZ - m->pos[2];
            f32 reach = radius + obj->hitboxRadius;
            s16 yaw = atan2s(dz, dx);
            s16 yawFromFacing = yaw - m->faceAngle[1];

            if (obj->activeFlags != ACTIVE_FLAG_DEACTIVATED
                && !(obj->activeFlags & (ACTIVE_FLAG_FAR_AWAY | ACTIVE_FLAG_IN_DIFFERENT_ROOM))
                && obj->oIntangibleTimer == 0 && obj != m->heldObj
                && !(obj->oInteractStatus & INT_STATUS_INTERACTED)
                && dx * dx + dz * dz < reach * reach && dy > -200.0f && dy < 200.0f
                && yawFromFacing >= -maxAngle && yawFromFacing <= maxAngle
                // Punching a bob-omb from afar would make it hard to grab.
                && !(isPunch && obj->oInteractType == INTERACT_GRABBABLE)) {
                shockwave_hit_object(obj, yaw);
            }
            obj = (struct Object *) obj->header.next;
        }
    }
}

void zac_hit_enemies_in_front(struct MarioState *m, f32 reach, s16 maxAngle) {
    hit_enemies_around(m, reach, maxAngle, TRUE);
}

void zac_spawn_shockwave(struct MarioState *m, u32 bouncesDone) {
    f32 radius = sShockwaveRadii[MIN(bouncesDone, ZAC_NUM_BOUNCES)];

    vec3f_copy(sRingPos, m->pos);
    vec3f_set(sRingNormal, m->floor->normal.x, m->floor->normal.y, m->floor->normal.z);
    sRingRadius = radius;
    sRingStart = gAreaUpdateCounter;
    hit_enemies_around(m, radius, 0x8000, FALSE);
}

/**
 * Draws the ring of the last shockwave, flat on the floor it was started from.
 */
Gfx *geo_zac_shockwave(s32 callContext, struct GraphNode *node, UNUSED Mat4 *mtx) {
    u16 age = gAreaUpdateCounter - sRingStart;
    f32 progress, outer, inner;
    Vec3f sideways, forward;
    Mat4 transform;
    Mtx *fixedMtx;
    Vtx *vertices;
    Gfx *head, *gfx;
    s32 i, j;

    if (callContext != GEO_CONTEXT_RENDER || sRingRadius == 0.0f || gCurGraphNodeCamera == NULL
        || gCurGraphNodeObject == &gMirrorMario) {
        return NULL;
    }
    if (age >= RING_DURATION) {
        sRingRadius = 0.0f;
        return NULL;
    }

    head = alloc_display_list((RING_SEGMENTS * 2 + 16) * sizeof(Gfx));
    vertices = alloc_display_list(RING_SEGMENTS * 4 * sizeof(Vtx));
    fixedMtx = alloc_display_list(sizeof(Mtx));
    if (head == NULL || vertices == NULL || fixedMtx == NULL) {
        return NULL;
    }

    node->flags = (node->flags & 0xFF) | (LAYER_TRANSPARENT << 8);

    progress = (f32)(age + 1) / RING_DURATION;
    outer = sRingRadius * (1.0f - (1.0f - progress) * (1.0f - progress));
    inner = outer * (0.55f + 0.4f * progress);

    // Two axes along the floor. Walkable floors always have an upwards normal.
    vec3f_set(sideways, sRingNormal[1], -sRingNormal[0], 0.0f);
    vec3f_normalize(sideways);
    vec3f_cross(forward, sideways, sRingNormal);

    for (i = 0; i < RING_SEGMENTS * 4; i++) {
        // Each segment has its own corners: inner, outer, next inner, next outer.
        s16 angle = ((i / 4) + ((i & 2) >> 1)) * (0x10000 / RING_SEGMENTS);
        f32 dist = (i & 1) ? outer : inner;

        for (j = 0; j < 3; j++) {
            vertices[i].v.ob[j] = dist * (sideways[j] * coss(angle) + forward[j] * sins(angle))
                                  + sRingNormal[j] * 12.0f;
        }
        vertices[i].v.flag = 0;
        vertices[i].v.tc[0] = vertices[i].v.tc[1] = 0;
        vertices[i].v.cn[0] = 255;
        vertices[i].v.cn[1] = (i & 1) ? 235 : 90;
        vertices[i].v.cn[2] = (i & 1) ? 200 : 50;
        vertices[i].v.cn[3] = 255;
    }

    // The ring stays where it started, so ignore Mario's own transformation.
    mtxf_translate(transform, sRingPos);
    mtxf_mul(transform, transform, *gCurGraphNodeCamera->matrixPtr);
    mtxf_to_mtx(fixedMtx, transform);

    gfx = head;
    gSPMatrix(gfx++, fixedMtx, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_PUSH);
    gDPPipeSync(gfx++);
    gSPClearGeometryMode(gfx++, G_LIGHTING | G_CULL_BACK);
    gDPSetCombineMode(gfx++, G_CC_SHADEFADEA, G_CC_SHADEFADEA);
    gDPSetEnvColor(gfx++, 255, 255, 255, (s32)(220.0f * (1.0f - progress * progress)));
    for (i = 0; i < RING_SEGMENTS; i++) {
        gSPVertex(gfx++, &vertices[i * 4], 4, 0);
        gSP2Triangles(gfx++, 0, 1, 2, 0x0, 1, 3, 2, 0x0);
    }
    gDPPipeSync(gfx++);
    gDPSetEnvColor(gfx++, 255, 255, 255, 255);
    gDPSetCombineMode(gfx++, G_CC_SHADE, G_CC_SHADE);
    gSPSetGeometryMode(gfx++, G_LIGHTING | G_CULL_BACK);
    gSPPopMatrix(gfx++, G_MTX_MODELVIEW);
    gSPEndDisplayList(gfx);
    return head;
}
