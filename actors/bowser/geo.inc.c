// Zac, skinned over Bowser's animated parts (see src/game/zac_bowser_model.c)
const GeoLayout zac_bowser_geo_body[] = {
   GEO_NODE_START(),
   GEO_OPEN_NODE(),
      GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
      GEO_OPEN_NODE(),
         GEO_ASM(0, geo_zac_bowser_capture_part),
         GEO_ANIMATED_PART(LAYER_OPAQUE, -89, -2, -18, NULL),
         GEO_OPEN_NODE(),
            GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
            GEO_OPEN_NODE(),
               GEO_ASM(13, geo_zac_bowser_capture_part),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 69, 0, 0, NULL),
               GEO_OPEN_NODE(),
                  GEO_ASM(14, geo_zac_bowser_capture_part),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 85, 0, 0, NULL),
                  GEO_OPEN_NODE(),
                     GEO_ASM(15, geo_zac_bowser_capture_part),
                     GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
                  GEO_CLOSE_NODE(),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
               GEO_CLOSE_NODE(),
            GEO_CLOSE_NODE(),
         GEO_CLOSE_NODE(),
         GEO_ANIMATED_PART(LAYER_OPAQUE, 0, -32, -112, NULL),
         GEO_OPEN_NODE(),
            GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
            GEO_OPEN_NODE(),
               GEO_ASM(3, geo_zac_bowser_capture_part),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
               GEO_ASM(0, geo_update_body_rot_from_parent),
            GEO_CLOSE_NODE(),
         GEO_CLOSE_NODE(),
         GEO_ANIMATED_PART(LAYER_OPAQUE, 127, 132, 65, NULL),
         GEO_OPEN_NODE(),
            GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
            GEO_OPEN_NODE(),
               GEO_ASM(4, geo_zac_bowser_capture_part),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 96, 0, 0, NULL),
               GEO_OPEN_NODE(),
                  GEO_ASM(5, geo_zac_bowser_capture_part),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 88, 0, 0, NULL),
                  GEO_OPEN_NODE(),
                     GEO_ASM(6, geo_zac_bowser_capture_part),
                     GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
                  GEO_CLOSE_NODE(),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
               GEO_CLOSE_NODE(),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
            GEO_CLOSE_NODE(),
         GEO_CLOSE_NODE(),
         GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 168, 130, NULL),
         GEO_OPEN_NODE(),
            GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
            GEO_OPEN_NODE(),
               GEO_ASM(1, geo_zac_bowser_capture_part),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 6, 0, 0, NULL),
               GEO_OPEN_NODE(),
                  GEO_ASM(2, geo_zac_bowser_capture_part),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
               GEO_CLOSE_NODE(),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
               GEO_SWITCH_CASE(9, geo_switch_bowser_eyes),
               GEO_OPEN_NODE(),
                  GEO_ASM(0, geo_zac_bowser_eyes),
                  GEO_ASM(1, geo_zac_bowser_eyes),
                  GEO_ASM(2, geo_zac_bowser_eyes),
                  GEO_ASM(3, geo_zac_bowser_eyes),
                  GEO_ASM(4, geo_zac_bowser_eyes),
                  GEO_ASM(5, geo_zac_bowser_eyes),
                  GEO_ASM(6, geo_zac_bowser_eyes),
                  GEO_ASM(7, geo_zac_bowser_eyes),
                  GEO_ASM(8, geo_zac_bowser_eyes),
               GEO_CLOSE_NODE(),
            GEO_CLOSE_NODE(),
         GEO_CLOSE_NODE(),
         GEO_ANIMATED_PART(LAYER_OPAQUE, -127, 132, 65, NULL),
         GEO_OPEN_NODE(),
            GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
            GEO_OPEN_NODE(),
               GEO_ASM(7, geo_zac_bowser_capture_part),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 96, 0, 0, NULL),
               GEO_OPEN_NODE(),
                  GEO_ASM(8, geo_zac_bowser_capture_part),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 88, 0, 0, NULL),
                  GEO_OPEN_NODE(),
                     GEO_ASM(9, geo_zac_bowser_capture_part),
                     GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
                  GEO_CLOSE_NODE(),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
               GEO_CLOSE_NODE(),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
            GEO_CLOSE_NODE(),
         GEO_CLOSE_NODE(),
         GEO_ANIMATED_PART(LAYER_OPAQUE, 89, -2, -18, NULL),
         GEO_OPEN_NODE(),
            GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
            GEO_OPEN_NODE(),
               GEO_ASM(10, geo_zac_bowser_capture_part),
               GEO_ANIMATED_PART(LAYER_OPAQUE, 69, 0, 0, NULL),
               GEO_OPEN_NODE(),
                  GEO_ASM(11, geo_zac_bowser_capture_part),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 85, 0, 0, NULL),
                  GEO_OPEN_NODE(),
                     GEO_ASM(12, geo_zac_bowser_capture_part),
                     GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
                  GEO_CLOSE_NODE(),
                  GEO_ANIMATED_PART(LAYER_OPAQUE, 0, 0, 0, NULL),
               GEO_CLOSE_NODE(),
            GEO_CLOSE_NODE(),
         GEO_CLOSE_NODE(),
      GEO_CLOSE_NODE(),
      GEO_ASM(0, geo_zac_bowser_render),
   GEO_CLOSE_NODE(),
   GEO_RETURN(),
};

const GeoLayout zac_bowser_geo_with_shadow[] = {
   GEO_SHADOW(SHADOW_CIRCLE_9_VERTS, 0x9B, 400),
   GEO_OPEN_NODE(),
      GEO_BRANCH(1, zac_bowser_geo_body),
   GEO_CLOSE_NODE(),
   GEO_RETURN(),
};

#ifndef VERSION_JP
// 0x0D000AB8
const GeoLayout bowser_shadow_geo[] = {
   GEO_SHADOW(0x00, 0x9B, 400),
   GEO_RETURN(),
};
#endif

// 0x0D000AB8 / 0AC4
const GeoLayout bowser_geo[] = {
   GEO_NODE_START(),
   GEO_OPEN_NODE(),
      GEO_ASM(0, geo_update_layer_transparency),
#ifdef VERSION_JP
      GEO_SWITCH_CASE(2, geo_switch_anim_state),
#endif
#ifndef VERSION_JP
      GEO_SWITCH_CASE(3, geo_switch_anim_state),
#endif
      GEO_OPEN_NODE(),
         GEO_NODE_START(),
         GEO_OPEN_NODE(),
            GEO_BRANCH(1, zac_bowser_geo_with_shadow),
         GEO_CLOSE_NODE(),

         GEO_NODE_START(),
         GEO_OPEN_NODE(),
            GEO_BRANCH(1, zac_bowser_geo_with_shadow),
         GEO_CLOSE_NODE(),

#ifndef VERSION_JP
         GEO_NODE_START(),
         GEO_OPEN_NODE(),
            GEO_BRANCH(1, bowser_shadow_geo),
         GEO_CLOSE_NODE(),
#endif
      GEO_CLOSE_NODE(),

   GEO_CLOSE_NODE(),
   GEO_END(),
};

// 0x0D000B18 / 0B40
const GeoLayout bowser2_geo[] = {
   GEO_NODE_START(),
   GEO_OPEN_NODE(),
      GEO_ASM(0, geo_update_layer_transparency),

#ifdef VERSION_JP
      GEO_SWITCH_CASE(2, geo_switch_anim_state),
#endif
#ifndef VERSION_JP
      GEO_SWITCH_CASE(3, geo_switch_anim_state),
#endif
      GEO_OPEN_NODE(),

         GEO_NODE_START(),
         GEO_OPEN_NODE(),
            GEO_BRANCH(1, zac_bowser_geo_with_shadow),
         GEO_CLOSE_NODE(),

         GEO_NODE_START(),
         GEO_OPEN_NODE(),
            GEO_BRANCH(1, zac_bowser_geo_body),
         GEO_CLOSE_NODE(),

#ifndef VERSION_JP
         GEO_NODE_START(),
         GEO_OPEN_NODE(),
            GEO_BRANCH(1, bowser_shadow_geo),
         GEO_CLOSE_NODE(),
#endif
      GEO_CLOSE_NODE(),

   GEO_CLOSE_NODE(),
   GEO_END(),
};
