#include <ultra64.h>

#include "sm64.h"
#include "engine/math_util.h"
#include "engine/surface_collision.h"
#include "audio/external.h"
#include "area.h"
#include "game_init.h"
#include "mario.h"
#include "mario_actions_airborne.h"
#include "mario_step.h"
#include "pc/controller/controller_keyboard.h"
#include "surface_terrains.h"
#include "zac_physics.h"
#include "zac_shockwave.h"

/*
 * Zac is made of goo: he floats a bit more than Mario, bounces after long falls,
 * sticks to walls, stretches his arms and can throw himself like a slingshot.
 */

#define CLAMP(x, low, high) (MIN(MAX((x), (low)), (high)))

#define CHARGE_TAP_FRAMES 6   // a shorter press of B is still a sweep kick
#define CHARGE_FULL_FRAMES 30
#define WALL_STICK_FRAMES 25  // before he starts sliding down
#define MIN_JUMP_BOUNCE_FALL 500.0f // with A held
#define MIN_BOUNCE_FALL 900.0f      // higher than any jump
#define PUNCH_REACH 170.0f
#define PUNCH_ARM_LENGTH 420.0f // in the units of the model

struct ZacGoo gZacGoo;

static f32 sHeight = 1.0f; // of the body, 1 at rest
static f32 sHeightVel = 0.0f;

s32 zac_physics_enabled(void) {
    return gCurrDemoInput == NULL;
}

/**
 * Keys only know 8 directions, so with them he turns at once instead of in a curve.
 */
s32 zac_keyboard_steering(void) {
    return zac_physics_enabled() && keyboard_is_steering();
}

f32 zac_gravity(struct MarioState *m) {
    if (zac_physics_enabled()) {
        switch (m->action) {
            case ACT_JUMP:
            case ACT_DOUBLE_JUMP:
            case ACT_TRIPLE_JUMP:
            case ACT_BACKFLIP:
            case ACT_SIDE_FLIP:
            case ACT_WALL_KICK_AIR:
            case ACT_FREEFALL:
            case ACT_ZAC_SLINGSHOT:
                return 3.4f;
        }
    }
    return 4.0f;
}

/**
 * Long falls make him bounce instead of hurting him. The bounce is small, or
 * a real jump if A is held. Z cancels it.
 */
s32 zac_try_landing_bounce(struct MarioState *m, u32 landAction) {
    f32 impact = -m->vel[1];
    s32 holdsJump = (m->controller->buttonDown & A_BUTTON) != 0;

    switch (landAction) {
        case ACT_JUMP_LAND:
        case ACT_DOUBLE_JUMP_LAND:
        case ACT_TRIPLE_JUMP_LAND:
        case ACT_FREEFALL_LAND:
        case ACT_SIDE_FLIP_LAND:
        case ACT_BACKFLIP_LAND:
        case ACT_LONG_JUMP_LAND:
            break;
        default:
            return FALSE;
    }

    if (!zac_physics_enabled() || m->heldObj != NULL || (m->input & INPUT_Z_DOWN)
        || m->peakHeight - m->pos[1] < (holdsJump ? MIN_JUMP_BOUNCE_FALL : MIN_BOUNCE_FALL)
        || m->health < 0x100
        || m->floor->type == SURFACE_BURNING || m->floor->type == SURFACE_INSTANT_MOVING_QUICKSAND
        || SURFACE_IS_QUICKSAND(m->floor->type) || mario_floor_is_slope(m)) {
        return FALSE;
    }

    if (holdsJump) {
        set_mario_action(m, ACT_DOUBLE_JUMP, 0);
        m->vel[1] = MIN(impact * 0.85f, 62.0f);
    } else {
        set_mario_action(m, ACT_FREEFALL, 0);
        m->vel[1] = MIN(impact * 0.4f, 28.0f);
    }
    play_sound(SOUND_ACTION_BOUNCE_OFF_OBJECT, m->marioObj->header.gfx.cameraToObject);
    m->particleFlags |= PARTICLE_MIST_CIRCLE;
    sHeight = 0.5f; // splats, then springs back up
    sHeightVel = 0.0f;
    return TRUE;
}

/**
 * Called when he hits a wall in the air. Returns FALSE where Mario should bonk.
 */
s32 zac_try_stick_to_wall(struct MarioState *m) {
    if (!zac_physics_enabled() || m->wall == NULL || m->heldObj != NULL
        || m->wall->normal.y > 0.1f || m->wall->normal.y < -0.1f
        || m->pos[1] < m->floorHeight + 80.0f) {
        return FALSE;
    }

    m->faceAngle[1] = atan2s(m->wall->normal.z, m->wall->normal.x) + 0x8000;
    m->vel[1] = CLAMP(m->vel[1] * 0.5f, 0.0f, 20.0f); // keeps some of the momentum
    play_sound(SOUND_ACTION_QUICKSAND_STEP, m->marioObj->header.gfx.cameraToObject);
    return set_mario_action(m, ACT_ZAC_WALL_STICK, 0);
}

s32 act_zac_wall_stick(struct MarioState *m) {
    f32 climb;

    if ((m->input & INPUT_A_PRESSED) && m->actionTimer > 0) {
        m->faceAngle[1] += 0x8000;
        return set_mario_action(m, ACT_WALL_KICK_AIR, 0);
    }

    if ((m->input & INPUT_Z_PRESSED)
        || (m->actionTimer > 8 && (m->input & INPUT_NONZERO_ANALOG)
            && coss(m->intendedYaw - m->faceAngle[1]) < -0.4f)) {
        mario_set_forward_vel(m, -8.0f);
        return set_mario_action(m, ACT_FREEFALL, 0);
    }

    // First he keeps going up a little, then he hangs there, then he slides down.
    if (m->vel[1] > 0.0f) {
        climb = m->vel[1] - 2.0f;
    } else if (m->actionTimer < WALL_STICK_FRAMES) {
        climb = 0.0f;
    } else {
        climb = MAX(-2.0f * (m->actionTimer - WALL_STICK_FRAMES + 1), -14.0f);
        m->particleFlags |= PARTICLE_DUST;
    }
    m->actionTimer++;

    m->vel[1] = climb;
    mario_set_forward_vel(m, 16.0f); // towards the wall, to notice where it ends
    set_mario_animation(m, MARIO_ANIM_START_WALLKICK);

    switch (perform_air_step(m, AIR_STEP_CHECK_LEDGE_GRAB)) {
        case AIR_STEP_NONE:
            mario_set_forward_vel(m, 0.0f);
            return set_mario_action(m, ACT_FREEFALL, 0);

        case AIR_STEP_LANDED:
            mario_set_forward_vel(m, 0.0f);
            return set_mario_action(m, ACT_FREEFALL_LAND, 0);

        case AIR_STEP_GRABBED_LEDGE:
            set_mario_animation(m, MARIO_ANIM_IDLE_ON_LEDGE);
            return drop_and_set_mario_action(m, ACT_LEDGE_GRAB, 0);

        case AIR_STEP_HIT_LAVA_WALL:
            mario_set_forward_vel(m, -16.0f);
            return set_mario_action(m, ACT_FREEFALL, 0);
    }

    m->vel[1] = climb; // no gravity
    m->peakHeight = m->pos[1];
    return FALSE;
}

/**
 * Slingshot: crouch, hold B to pull back, aim with the stick, then let go of B.
 */
s32 act_zac_charge(struct MarioState *m) {
    f32 charge;

    if (m->input & INPUT_UNKNOWN_10) {
        return set_mario_action(m, ACT_SHOCKWAVE_BOUNCE, 0);
    }
    if (m->input & INPUT_OFF_FLOOR) {
        return set_mario_action(m, ACT_FREEFALL, 0);
    }
    if (m->input & INPUT_ABOVE_SLIDE) {
        return set_mario_action(m, ACT_BEGIN_SLIDING, 0);
    }
    if (m->input & INPUT_A_PRESSED) {
        return set_jumping_action(m, ACT_BACKFLIP, 0);
    }

    if (!(m->controller->buttonDown & B_BUTTON)) {
        if (m->actionTimer < CHARGE_TAP_FRAMES) {
            return set_mario_action(m, ACT_PUNCHING, 9);
        }
        charge = MIN(m->actionTimer, CHARGE_FULL_FRAMES) / (f32) CHARGE_FULL_FRAMES;
        set_mario_action(m, ACT_ZAC_SLINGSHOT, 0);
        mario_set_forward_vel(m, 28.0f + 36.0f * charge);
        m->vel[1] = 32.0f + 26.0f * charge;
        play_sound(SOUND_MARIO_YAHOO, m->marioObj->header.gfx.cameraToObject);
        m->particleFlags |= PARTICLE_MIST_CIRCLE;
        return TRUE;
    }

    if (m->input & INPUT_NONZERO_ANALOG) {
        m->faceAngle[1] =
            m->intendedYaw - approach_s32((s16)(m->intendedYaw - m->faceAngle[1]), 0, 0x600, 0x600);
    }

    if (m->actionTimer < CHARGE_FULL_FRAMES) {
        if (++m->actionTimer == CHARGE_FULL_FRAMES) {
            play_sound(SOUND_ACTION_SPIN, m->marioObj->header.gfx.cameraToObject);
            m->particleFlags |= PARTICLE_SPARKLES;
        }
    }

    stationary_ground_step(m);
    set_mario_animation(m, MARIO_ANIM_CROUCHING);
    return FALSE;
}

s32 act_zac_slingshot(struct MarioState *m) {
    if (m->input & INPUT_Z_PRESSED) {
        return set_mario_action(m, ACT_GROUND_POUND, 0);
    }

    common_air_action_step(m, ACT_ZAC_BOUNCE_LAND, MARIO_ANIM_AIRBORNE_ON_STOMACH,
                           AIR_STEP_CHECK_LEDGE_GRAB);

    if (m->action == ACT_ZAC_SLINGSHOT) {
        m->marioObj->header.gfx.angle[0] = -atan2s(MAX(m->forwardVel, 20.0f), m->vel[1]);
    } else if (m->action == ACT_ZAC_BOUNCE_LAND) {
        // Goes on like a ground pound that already bounced once.
        m->actionArg = 1;
        play_mario_heavy_landing_sound(m, SOUND_ACTION_TERRAIN_HEAVY_LANDING);
        m->particleFlags |= PARTICLE_MIST_CIRCLE | PARTICLE_HORIZONTAL_STAR;
        zac_spawn_shockwave(m, 1);
    }
    return FALSE;
}

/**
 * Hits what is in front of him, further than his hitbox reaches.
 */
void zac_stretch_punch(struct MarioState *m) {
    if (zac_physics_enabled() && (m->flags & MARIO_PUNCHING)) {
        zac_hit_enemies_in_front(m, PUNCH_REACH, 0x1C00);
    }
}

static void update_spring(f32 *value, f32 *velocity, f32 target, f32 stiffness) {
    *velocity = (*velocity + (target - *value) * stiffness) * 0.78f;
    *value += *velocity;
}

/**
 * Makes his body stretch, splat and wobble like jelly by scaling and bending the
 * model. This is only visual, the hitbox does not change.
 */
void zac_update_goo_body(struct MarioState *m) {
    static f32 sLeanXVel, sLeanZVel, sDepth = 1.0f, sDepthVel;
    static f32 sLastForwardVel;
    static s16 sLastYaw, sRunPhase;
    static s32 sWasAirborne = FALSE;

    u32 group = m->action & ACT_GROUP_MASK;
    s32 onGround = group == ACT_GROUP_STATIONARY || group == ACT_GROUP_MOVING;
    f32 height = 1.0f, depth = 1.0f, leanX = 0.0f, leanZ = 0.0f;
    f32 width, reach;
    s32 arm = -1, i;

    if (group == ACT_GROUP_CUTSCENE) {
        sHeight = sDepth = 1.0f;
        sHeightVel = sDepthVel = sLeanXVel = sLeanZVel = 0.0f;
        bzero(&gZacGoo, sizeof(gZacGoo));
        sLastForwardVel = m->forwardVel;
        sLastYaw = m->faceAngle[1];
        sWasAirborne = FALSE;
        return;
    }

    if (sWasAirborne && onGround) {
        f32 strength = CLAMP((m->peakHeight - m->pos[1]) / 1000.0f, 0.35f, 1.0f);

        if (m->action == ACT_GROUND_POUND_LAND) {
            strength = 1.0f;
        } else if (m->action == ACT_ZAC_BOUNCE_LAND) {
            strength = 1.0f - 0.2f * m->actionArg;
        }
        sHeight = MIN(sHeight, 1.0f - 0.45f * strength);
        sHeightVel = -0.12f * strength;
    } else if (!sWasAirborne && group == ACT_GROUP_AIRBORNE && m->vel[1] > 20.0f) {
        sHeightVel += 0.12f;
    }
    sWasAirborne = group == ACT_GROUP_AIRBORNE;

    if (m->action == ACT_ZAC_WALL_STICK) {
        depth = 0.62f;
    } else if (m->action == ACT_ZAC_SLINGSHOT) {
        depth = 1.45f;
        height = 0.85f;
    } else if (m->action == ACT_ZAC_CHARGE) {
        f32 charge = (f32) m->actionTimer / CHARGE_FULL_FRAMES;
        height = 1.0f - 0.35f * charge;
        leanZ = -0.7f * charge;
        if (m->actionTimer == CHARGE_FULL_FRAMES) {
            leanX = 0.08f * sins(gGlobalTimer * 0x3000); // trembles
        }
    } else if (m->action == ACT_WALKING) {
        sRunPhase += m->forwardVel * 0xC0;
        height = 1.0f + 0.07f * sins(sRunPhase) * MIN(m->forwardVel / 32.0f, 1.0f);
    } else if (group == ACT_GROUP_AIRBORNE) {
        height = 1.0f + 0.3f * MIN(ABS(m->vel[1]) / 60.0f, 1.0f);
    }

    // The top of the body is late when he speeds up, brakes or turns.
    if (onGround || group == ACT_GROUP_AIRBORNE) {
        s16 turn = m->faceAngle[1] - sLastYaw;
        f32 push = CLAMP(m->forwardVel - sLastForwardVel, -12.0f, 12.0f);

        sLeanZVel -= push * 0.012f;
        if (turn > -0x2000 && turn < 0x2000) {
            sLeanXVel -= CLAMP(m->forwardVel * turn / 0x800, -40.0f, 40.0f) * 0.0009f;
        }
    }
    sLastForwardVel = m->forwardVel;
    sLastYaw = m->faceAngle[1];

    update_spring(&sHeight, &sHeightVel, height, 0.28f);
    update_spring(&sDepth, &sDepthVel, depth, 0.28f);
    update_spring(&gZacGoo.leanX, &sLeanXVel, leanX, 0.2f);
    update_spring(&gZacGoo.leanZ, &sLeanZVel, leanZ, 0.2f);
    sHeight = CLAMP(sHeight, 0.35f, 1.5f);
    gZacGoo.leanX = CLAMP(gZacGoo.leanX, -0.35f, 0.35f);
    gZacGoo.leanZ = CLAMP(gZacGoo.leanZ, -0.8f, 0.35f);

    // Frames 0 to 3 of a punch throw the arm out, then it snaps back.
    if (m->action == ACT_PUNCHING || m->action == ACT_MOVE_PUNCHING) {
        if (m->actionArg == 1 || m->actionArg == 2) {
            arm = 0;
        } else if (m->actionArg == 4 || m->actionArg == 5) {
            arm = 1;
        }
    }
    for (i = 0; i < 2; i++) {
        reach = i == arm && (m->flags & MARIO_PUNCHING) ? PUNCH_ARM_LENGTH : 0.0f;
        gZacGoo.armReach[i] += (reach - gZacGoo.armReach[i]) * (reach > 0.0f ? 0.7f : 0.45f);
    }

    width = 1.0f / sqrtf(sHeight * sDepth); // keeps about the same volume
    m->marioObj->header.gfx.scale[0] *= width;
    m->marioObj->header.gfx.scale[1] *= sHeight;
    m->marioObj->header.gfx.scale[2] *= width * sDepth;
}
