// Sega Rally 2, DUST: ENHANCED (not in the original). Where a wheel throws up
// the road, the game draws a flat see-through fan of three stretches behind
// it (a cloud texture tinted with the ground's colour) and a row of five
// small sprites of flying bits. With the option on both are taken out and a
// particle system takes their place: a low, short-lived haze of dust that
// stays under the car's roof, in the ground's colour and lit by the sun, and
// solid dark lumps of earth thrown back and out from the tread that fall and
// bounce on the road.
#pragma once
#include <vector>

#include "r3d_scene.h"
#include "r3d_world.h"

// Limit the transparency change to the original effects. The game builds
// fan strips in polygon RAM with V=0 at the road and V=1 on the ridge.
// The water droplets use a separate self-lit, alpha-tested VROM quad.
inline bool r3d_wheel_effect(uint32_t address, const R3DVertex* q, int count) {
    const uint32_t model = address & 0xFFFFFF;
    const uint32_t material = q->flags & (R3D_TEXTURED | R3D_TEX_ALPHA | R3D_FIXED_SHADE | R3D_SPECULAR | R3D_LUMINOUS);
    if (model >= 0x100000)
        return model == 0x7143f7 && count == 4 && material == (R3D_TEXTURED | R3D_LUMINOUS) &&
               (q->flags & R3D_ALPHA_TEST);
    if (material != (R3D_TEXTURED | R3D_TEX_ALPHA | R3D_FIXED_SHADE)) return false;
    bool ground = false, ridge = false;
    for (int i = 0; i < count; ++i) {
        float v = q[i].uv[1];
        if (v >= -0.02f && v < 0.02f) ground = true;
        else if (v > 0.98f && v <= 1.02f) ridge = true;
        else return false;
    }
    return ground && ridge;
}

// After R3DSceneBuilder::link_previous (the vertices it adds have no keys)
void r3d_sr2_dust(R3DScene& out, const std::vector<std::vector<R3DInstance>>& instances, R3DTextureRam* textures);
void r3d_set_sr2_dust(bool enhanced);
// The race is on the Snowy course: the dust is snow there (runtime.cpp, from the game's round)
void r3d_set_sr2_snowy(bool snowy);
