// Sombras de casas, muros e relevo, calculadas pela colisao do mapa.
#include <algorithm>
#include <cmath>
#include <vector>

#include <libultraship/bridge/consolevariablebridge.h>
#include <libultraship/bridge/resourcebridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ResourceManagerHelpers.h"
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

// Direcao fixa do sol, a mesma para os dois tipos de sombra
static const float SUN[3] = { 0.45f, 0.80f, 0.40f };

static void SetShadowVtx(Vtx& v, float x, float y, float z, u8 alpha) {
    v.v.ob[0] = (s16)x;
    v.v.ob[1] = (s16)y;
    v.v.ob[2] = (s16)z;
    v.v.flag = 0;
    v.v.tc[0] = v.v.tc[1] = 0;
    v.v.cn[0] = v.v.cn[1] = 0;
    v.v.cn[2] = 10;
    v.v.cn[3] = alpha;
}

// Monta a lista de desenho: cor do vertice, alfa do vertice x alfa do ambiente
static Gfx* EmitShadow(Gfx* dl, Vtx* vtx, int triangles, int darkness, u32 renderMode, u32 renderMode2) {
    gDPPipeSync(dl++);
    gSPTexture(dl++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetCycleType(dl++, G_CYC_1CYCLE);
    gDPSetRenderMode(dl++, renderMode, renderMode2);
    gDPSetEnvColor(dl++, 0, 0, 0, darkness);
    gDPSetCombineLERP(dl++, 0, 0, 0, SHADE, SHADE, 0, ENVIRONMENT, 0, 0, 0, 0, SHADE, SHADE, 0, ENVIRONMENT, 0);
    gSPClearGeometryMode(dl++, G_CULL_BOTH | G_LIGHTING | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(dl++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    gSPMatrix(dl++, &gMtxClear, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
    for (int first = 0; first < triangles; first += 10) {
        int n = std::min(10, triangles - first);
        gSPVertex(dl++, (uintptr_t)&vtx[first * 3], n * 3, 0);
        for (int i = 0; i < n; i++) {
            gSP1Triangle(dl++, i * 3, i * 3 + 1, i * 3 + 2, 0);
        }
    }
    gDPPipeSync(dl++);
    gSPEndDisplayList(dl++);
    return dl;
}

#define CVAR_SSHADOW CVAR_ENHANCEMENT("StructureShadow.Enabled")
#define CVAR_SSHADOW_DARK CVAR_ENHANCEMENT("StructureShadow.Darkness")

namespace {
constexpr size_t MAX_STORED = 60000; // triangulos sombreados por mapa
constexpr int MAX_DRAWN = 8000;
struct ShadowTri {
    float p[3][3];
    u8 a[3];
};
std::vector<ShadowTri> sTris;
CollisionHeader* sCollision = nullptr;
s16 sScene = -1;
u32 sNext = 0;
Vtx sVtx[2][MAX_DRAWN * 3];
Gfx sDl[2][MAX_DRAWN + MAX_DRAWN / 10 + 32];

bool Outdoors(s16 scene) {
    switch (scene) {
        case SCENE_HYRULE_FIELD:
        case SCENE_KOKIRI_FOREST:
        case SCENE_LOST_WOODS:
        case SCENE_SACRED_FOREST_MEADOW:
        case SCENE_KAKARIKO_VILLAGE:
        case SCENE_GRAVEYARD:
        case SCENE_ZORAS_RIVER:
        case SCENE_ZORAS_FOUNTAIN:
        case SCENE_LAKE_HYLIA:
        case SCENE_LON_LON_RANCH:
        case SCENE_HYRULE_CASTLE:
        case SCENE_CASTLE_COURTYARD_ZELDA:
        case SCENE_DEATH_MOUNTAIN_TRAIL:
        case SCENE_GERUDO_VALLEY:
            return true;
        default:
            return false;
    }
}

bool Blocked(PlayState* play, const float* p) {
    Vec3f a = { p[0] + SUN[0] * 6.0f, p[1] + SUN[1] * 6.0f, p[2] + SUN[2] * 6.0f };
    Vec3f b = { p[0] + SUN[0] * 1500.0f, p[1] + SUN[1] * 1500.0f, p[2] + SUN[2] * 1500.0f };
    Vec3f hit;
    CollisionPoly* poly = nullptr;
    s32 bgId = 0;
    return BgCheck_EntityLineTest1(&play->colCtx, &a, &b, &hit, &poly, true, true, true, false, &bgId);
}

// Processa um pouco por quadro para o jogo nao travar ao entrar no mapa
void Build(PlayState* play, CollisionHeader* col) {
    int rays = 0;
    for (; sNext < col->numPolygons && rays < 1500 && sTris.size() < MAX_STORED; sNext++) {
        CollisionPoly* poly = &col->polyList[sNext];
        if (poly->normal.y < 20000) {
            continue;
        }
        Vec3s v[3] = { col->vtxList[poly->flags_vIA & 0x1FFF], col->vtxList[poly->flags_vIB & 0x1FFF],
                       col->vtxList[poly->vIC] };
        float longest = 0;
        for (int i = 0; i < 3; i++) {
            longest = std::max(longest, std::hypot((float)(v[i].x - v[(i + 1) % 3].x),
                                                   (float)(v[i].z - v[(i + 1) % 3].z)));
        }
        const int n = std::clamp((int)(longest / 45.0f) + 1, 1, 32); // divide o chao em pedacos
        std::vector<float> points;
        std::vector<u8> dark;
        auto index = [n](int i, int j) { return i * (n + 1) - i * (i - 1) / 2 + j; };
        for (int i = 0; i <= n; i++) {
            for (int j = 0; j <= n - i; j++) {
                float u = (float)i / n, w = (float)j / n;
                float p[3] = { v[0].x + (v[1].x - v[0].x) * u + (v[2].x - v[0].x) * w,
                               v[0].y + (v[1].y - v[0].y) * u + (v[2].y - v[0].y) * w,
                               v[0].z + (v[1].z - v[0].z) * u + (v[2].z - v[0].z) * w };
                points.insert(points.end(), p, p + 3);
                dark.push_back(Blocked(play, p) ? 255 : 0);
                rays++;
            }
        }
        auto add = [&](int a, int b, int c) {
            if ((dark[a] | dark[b] | dark[c]) == 0 || sTris.size() >= MAX_STORED) {
                return;
            }
            ShadowTri t;
            int id[3] = { a, b, c };
            for (int k = 0; k < 3; k++) {
                for (int d = 0; d < 3; d++) {
                    t.p[k][d] = points[id[k] * 3 + d];
                }
                t.a[k] = dark[id[k]];
            }
            sTris.push_back(t);
        };
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n - i; j++) {
                add(index(i, j), index(i + 1, j), index(i, j + 1));
                if (j < n - i - 1) {
                    add(index(i + 1, j), index(i + 1, j + 1), index(i, j + 1));
                }
            }
        }
    }
}
} // namespace

static void DrawStructureShadows() {
    PlayState* play = gPlayState;
    if (play == nullptr || play->colCtx.colHeader == nullptr || !Outdoors(play->sceneNum)) {
        return;
    }
    CollisionHeader* col = play->colCtx.colHeader;
    if (col != sCollision || play->sceneNum != sScene) {
        sCollision = col;
        sScene = play->sceneNum;
        sNext = 0;
        sTris.clear();
    }
    Build(play, col);

    const int frame = play->gameplayFrames & 1;
    const Vec3f link = GET_PLAYER(play)->actor.world.pos;
    int drawn = 0;
    for (const ShadowTri& t : sTris) {
        float dx = t.p[0][0] - link.x, dz = t.p[0][2] - link.z;
        if (dx * dx + dz * dz > 2200.0f * 2200.0f) {
            continue;
        }
        for (int k = 0; k < 3; k++) {
            SetShadowVtx(sVtx[frame][drawn * 3 + k], t.p[k][0], t.p[k][1] + 1.0f, t.p[k][2], t.a[k]);
        }
        if (++drawn >= MAX_DRAWN) {
            break;
        }
    }
    if (drawn == 0) {
        return;
    }
    int darkness = std::clamp(CVarGetInteger(CVAR_SSHADOW_DARK, 80), 20, 160);
    EmitShadow(sDl[frame], sVtx[frame], drawn, darkness, G_RM_ZB_XLU_DECAL, G_RM_ZB_XLU_DECAL2);

    OPEN_DISPS(play->state.gfxCtx);
    gSPDisplayList(POLY_XLU_DISP++, sDl[frame]);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void RegisterStructureShadow() {
    COND_HOOK(OnPlayDrawEnd, CVarGetInteger(CVAR_SSHADOW, 1), DrawStructureShadows);
}
static void RegisterStructureShadowWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Sombras de casas e relevo", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_SSHADOW)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "Escuridao das estruturas: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_SSHADOW_DARK)
        .Options(UIWidgets::IntSliderOptions().Min(20).Max(160).DefaultValue(80));
}
static RegisterShipInitFunc initFunc(RegisterStructureShadow, { CVAR_SSHADOW });
static RegisterMenuInitFunc menuInitFunc(RegisterStructureShadowWidgets);
