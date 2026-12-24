// Sombras suaves que se alongam conforme a direcao do sol (personagens e objetos).
#include <algorithm>
#include <cmath>

#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/SohGui/MenuTypes.h"
#include "soh/SohGui/SohMenu.h"

extern "C" {
#include "z64.h"
#include "macros.h"
#include "variables.h"
#include "functions.h"
extern PlayState* gPlayState;
void FrameInterpolation_RecordOpenChild(const void* a, int b);
void FrameInterpolation_RecordCloseChild(void);
}

namespace SohGui {
extern std::shared_ptr<SohMenu> mSohMenu;
}

#define CVAR_SHADOW CVAR_ENHANCEMENT("SoftShadows.Enabled")
#define CVAR_SHADOW_DARK CVAR_ENHANCEMENT("SoftShadows.Darkness")

namespace {
constexpr int SIDES = 12;
constexpr int MAX_SHADOWS = 160;
Vtx sVtx[2][MAX_SHADOWS * (1 + SIDES * 2)];
Gfx sDl[2][MAX_SHADOWS * (SIDES * 2 + 2) + 16];
} // namespace

static void DrawShadows() {
    PlayState* play = gPlayState;
    if (play == nullptr || play->colCtx.colHeader == nullptr) {
        return;
    }
    const int frame = play->gameplayFrames & 1;
    Gfx* dl = sDl[frame];
    gDPPipeSync(dl++);
    gSPTexture(dl++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetCycleType(dl++, G_CYC_1CYCLE);
    gDPSetRenderMode(dl++, G_RM_ZB_XLU_DECAL, G_RM_ZB_XLU_DECAL2);
    gDPSetCombineMode(dl++, G_CC_SHADE, G_CC_SHADE);
    gSPClearGeometryMode(dl++, G_CULL_BOTH | G_LIGHTING | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(dl++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    gSPMatrix(dl++, &gMtxClear, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);

    // direcao e comprimento da sombra a partir da luz principal
    const auto& sun = play->envCtx.dirLight1.params.dir;
    float horizontal = std::sqrt((float)sun.x * sun.x + (float)sun.z * sun.z);
    float dirX = horizontal > 1.0f ? -sun.x / horizontal : 0.0f;
    float dirZ = horizontal > 1.0f ? -sun.z / horizontal : 1.0f;
    float stretch = std::clamp(horizontal / std::max(30.0f, std::fabs((float)sun.y)), 0.2f, 2.5f);
    const int dark = std::clamp(CVarGetInteger(CVAR_SHADOW_DARK, 90), 20, 180);
    const Vec3f link = GET_PLAYER(play)->actor.world.pos;

    int count = 0;
    const int categories[] = { ACTORCAT_PLAYER, ACTORCAT_NPC,   ACTORCAT_ENEMY,     ACTORCAT_BOSS,
                               ACTORCAT_PROP,   ACTORCAT_CHEST, ACTORCAT_EXPLOSIVE, ACTORCAT_MISC };
    for (int category : categories) {
        for (Actor* actor = play->actorCtx.actorLists[category].head; actor != nullptr && count < MAX_SHADOWS;
             actor = actor->next) {
            if (actor->draw == nullptr) {
                continue;
            }
            Vec3f pos = actor->world.pos;
            float dx = pos.x - link.x, dz = pos.z - link.z;
            if (dx * dx + dz * dz > 1500.0f * 1500.0f) {
                continue;
            }
            Vec3f from = { pos.x, pos.y + 30.0f, pos.z };
            CollisionPoly* poly = nullptr;
            float floor = BgCheck_EntityRaycastFloor1(&play->colCtx, &poly, &from);
            if (poly == nullptr || pos.y - floor > 200.0f || poly->normal.y < 12000) {
                continue;
            }
            float radius = 16.0f;
            if (category != ACTORCAT_PLAYER && actor->shape.shadowScale > 0.0f) {
                radius = std::clamp(actor->shape.shadowScale * 0.7f, 10.0f, 70.0f);
            }
            if (actor->id == ACTOR_EN_WOOD02) { // arvores e arbustos
                radius = std::clamp(actor->scale.x * 4000.0f, 30.0f, 110.0f);
            }
            float length = radius * stretch;
            float fade = 1.0f - std::clamp((pos.y - floor) / 200.0f, 0.0f, 1.0f);
            float nx = poly->normal.x / (float)poly->normal.y;
            float nz = poly->normal.z / (float)poly->normal.y;

            Vtx* v = &sVtx[frame][count * (1 + SIDES * 2)];
            auto set = [&](int i, float x, float z, int alpha) {
                v[i].v.ob[0] = (s16)(pos.x + x);
                v[i].v.ob[1] = (s16)(floor - nx * x - nz * z + 1.0f); // acompanha a inclinacao do chao
                v[i].v.ob[2] = (s16)(pos.z + z);
                v[i].v.flag = 0;
                v[i].v.tc[0] = v[i].v.tc[1] = 0;
                v[i].v.cn[0] = 0;
                v[i].v.cn[1] = 0;
                v[i].v.cn[2] = 12;
                v[i].v.cn[3] = (u8)alpha;
            };
            float centerX = dirX * length * 0.6f, centerZ = dirZ * length * 0.6f;
            set(0, centerX, centerZ, (int)(dark * fade));
            for (int i = 0; i < SIDES; i++) {
                float a = i * 6.2831853f / SIDES;
                float along = std::cos(a) * (radius + length * 0.6f);
                float across = std::sin(a) * radius;
                float x = dirX * along - dirZ * across;
                float z = dirZ * along + dirX * across;
                set(1 + i, centerX + x * 0.6f, centerZ + z * 0.6f, (int)(dark * fade * 0.8f));
                set(1 + SIDES + i, centerX + x * 1.15f, centerZ + z * 1.15f, 0);
            }
            gSPVertex(dl++, (uintptr_t)v, 1 + SIDES * 2, 0);
            for (int i = 0; i < SIDES; i++) {
                int j = (i + 1) % SIDES;
                gSP1Triangle(dl++, 0, 1 + i, 1 + j, 0);
                gSP2Triangles(dl++, 1 + i, 1 + SIDES + i, 1 + SIDES + j, 0, 1 + i, 1 + SIDES + j, 1 + j, 0);
            }
            count++;
        }
    }
    if (count == 0) {
        return;
    }
    gDPPipeSync(dl++);
    gSPEndDisplayList(dl++);

    OPEN_DISPS(play->state.gfxCtx);
    gSPDisplayList(POLY_XLU_DISP++, sDl[frame]);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void RegisterShadows() {
    COND_HOOK(OnPlayDrawEnd, CVarGetInteger(CVAR_SHADOW, 1), DrawShadows);
}

static void RegisterShadowWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Sombras suaves", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_SHADOW)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "Escuridao da sombra: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_SHADOW_DARK)
        .Options(UIWidgets::IntSliderOptions().Min(20).Max(180).DefaultValue(90));
}

static RegisterShipInitFunc initFunc(RegisterShadows, { CVAR_SHADOW });
static RegisterMenuInitFunc menuInitFunc(RegisterShadowWidgets);
