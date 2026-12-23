// Grama procedural low poly (estilo N64/GameCube) para o Ship of Harkinian.
#include <algorithm>
#include <cmath>
#include <vector>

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

#define CVAR_GRASS CVAR_ENHANCEMENT("ProceduralGrass.Enabled")
#define CVAR_GRASS_SPACING CVAR_ENHANCEMENT("ProceduralGrass.Spacing")
#define CVAR_GRASS_DISTANCE CVAR_ENHANCEMENT("ProceduralGrass.Distance")

namespace {

constexpr int MAX_TUFTS = 3000;        // limite desenhado por quadro
constexpr size_t MAX_STORED = 200000;  // limite por mapa
constexpr int TUFTS_PER_LOAD = 5;      // 5 tufos x 6 vertices = 30
constexpr s32 MATERIAL_GRASS = 8;      // indice do som de passo na grama

struct Tuft {
    float x, y, z, angle, height;
};

std::vector<Tuft> sTufts;
CollisionHeader* sBuiltFor = nullptr;
s16 sBuiltScene = -1;
int sBuiltSpacing = 0;
Vtx sVtx[2][MAX_TUFTS * 6];
Gfx sDl[2][MAX_TUFTS / TUFTS_PER_LOAD * 11 + 32];

// Pseudoaleatorio fixo: a grama nasce sempre no mesmo lugar
float Rand(u32& s) {
    s = s * 1664525u + 1013904223u;
    return (s >> 8) / 16777216.0f;
}

void BuildTufts(PlayState* play, CollisionHeader* col, int spacing) {
    sTufts.clear();
    for (u32 i = 0; i < col->numPolygons && sTufts.size() < MAX_STORED; i++) {
        CollisionPoly* poly = &col->polyList[i];
        if (poly->normal.y < 24000) { // so chao pouco inclinado
            continue;
        }
        if ((s32)func_80041F10(&play->colCtx, poly, BGCHECK_SCENE) != MATERIAL_GRASS) {
            continue;
        }
        Vec3s a = col->vtxList[poly->flags_vIA & 0x1FFF];
        Vec3s b = col->vtxList[poly->flags_vIB & 0x1FFF];
        Vec3s c = col->vtxList[poly->vIC];
        float area = 0.5f * std::fabs((float)(b.x - a.x) * (c.z - a.z) - (float)(c.x - a.x) * (b.z - a.z));
        u32 seed = i * 2654435761u + 1;
        int count = (int)(area / (spacing * spacing) + Rand(seed));
        for (int n = 0; n < count && sTufts.size() < MAX_STORED; n++) {
            float u = Rand(seed), v = Rand(seed);
            if (u + v > 1.0f) {
                u = 1.0f - u;
                v = 1.0f - v;
            }
            Tuft t;
            t.x = a.x + (b.x - a.x) * u + (c.x - a.x) * v;
            t.y = a.y + (b.y - a.y) * u + (c.y - a.y) * v;
            t.z = a.z + (b.z - a.z) * u + (c.z - a.z) * v;
            t.angle = Rand(seed) * 6.2831853f;
            t.height = 9.0f + Rand(seed) * 8.0f;
            sTufts.push_back(t);
        }
    }
}

void SetVtx(Vtx& v, float x, float y, float z, const u8* color) {
    v.v.ob[0] = (s16)x;
    v.v.ob[1] = (s16)y;
    v.v.ob[2] = (s16)z;
    v.v.flag = 0;
    v.v.tc[0] = v.v.tc[1] = 0;
    v.v.cn[0] = color[0];
    v.v.cn[1] = color[1];
    v.v.cn[2] = color[2];
    v.v.cn[3] = 255;
}

} // namespace

static void DrawGrass() {
    PlayState* play = gPlayState;
    if (play == nullptr || play->colCtx.colHeader == nullptr) {
        return;
    }
    CollisionHeader* col = play->colCtx.colHeader;
    int spacing = std::clamp(CVarGetInteger(CVAR_GRASS_SPACING, 28), 16, 60);
    if (col != sBuiltFor || play->sceneNum != sBuiltScene || spacing != sBuiltSpacing) {
        BuildTufts(play, col, spacing);
        sBuiltFor = col;
        sBuiltScene = play->sceneNum;
        sBuiltSpacing = spacing;
    }
    if (sTufts.empty()) {
        return;
    }

    // Cor acompanha a iluminacao do cenario (dia, noite, entardecer)
    u8 base[3], tip[3];
    const u8 baseColor[3] = { 45, 95, 30 };
    const u8 tipColor[3] = { 135, 190, 65 };
    for (int i = 0; i < 3; i++) {
        float light = std::min(1.0f, (play->envCtx.lightSettings.ambientColor[i] +
                                      play->envCtx.lightSettings.light1Color[i] * 0.6f) /
                                         255.0f);
        base[i] = (u8)(baseColor[i] * light);
        tip[i] = (u8)(tipColor[i] * light);
    }

    const int frame = play->gameplayFrames & 1;
    const float radius = (float)std::clamp(CVarGetInteger(CVAR_GRASS_DISTANCE, 700), 300, 1500);
    const float time = play->gameplayFrames * 0.08f;
    const Vec3f link = GET_PLAYER(play)->actor.world.pos;
    const Vec3f eye = play->view.eye;
    const float fx = play->view.lookAt.x - eye.x;
    const float fz = play->view.lookAt.z - eye.z;

    Vtx* vtx = sVtx[frame];
    int drawn = 0;
    for (const Tuft& t : sTufts) {
        float dx = t.x - link.x, dz = t.z - link.z;
        float dist2 = dx * dx + dz * dz;
        if (dist2 > radius * radius || std::fabs(t.y - link.y) > 500.0f) {
            continue;
        }
        if ((t.x - eye.x) * fx + (t.z - eye.z) * fz < 0.0f) { // atras da camera
            continue;
        }
        // encolhe na borda para nao aparecer de repente
        float h = t.height * std::min(1.0f, (radius - std::sqrt(dist2)) / (radius * 0.25f));
        float swayX = std::sin(time + t.x * 0.02f) * 2.5f;
        float swayZ = std::cos(time * 0.8f + t.z * 0.02f) * 1.5f;
        // a grama se abre perto do Link
        if (dist2 < 900.0f && std::fabs(t.y - link.y) < 20.0f) {
            float dist = std::sqrt(dist2) + 0.01f;
            float push = (30.0f - dist) / 30.0f;
            swayX += dx / dist * push * 14.0f;
            swayZ += dz / dist * push * 14.0f;
            h *= 1.0f - 0.5f * push;
        }
        float cx = std::cos(t.angle) * 4.0f, cz = std::sin(t.angle) * 4.0f;
        Vtx* v = &vtx[drawn * 6];
        SetVtx(v[0], t.x - cx, t.y, t.z - cz, base);
        SetVtx(v[1], t.x + cx, t.y, t.z + cz, base);
        SetVtx(v[2], t.x + swayX - cz, t.y + h, t.z + swayZ + cx, tip);
        SetVtx(v[3], t.x - cz, t.y, t.z + cx, base);
        SetVtx(v[4], t.x + cz, t.y, t.z - cx, base);
        SetVtx(v[5], t.x + swayX + cx, t.y + h * 0.8f, t.z + swayZ + cz, tip);
        if (++drawn >= MAX_TUFTS) {
            break;
        }
    }
    if (drawn == 0) {
        return;
    }

    Gfx* dl = sDl[frame];
    gDPPipeSync(dl++);
    gSPTexture(dl++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetCycleType(dl++, G_CYC_2CYCLE);
    gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2);
    gDPSetCombineMode(dl++, G_CC_SHADE, G_CC_PASS2);
    gSPClearGeometryMode(dl++, G_CULL_BOTH | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(dl++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH | G_FOG);
    gSPMatrix(dl++, &gMtxClear, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
    for (int first = 0; first < drawn; first += TUFTS_PER_LOAD) {
        int n = std::min(TUFTS_PER_LOAD, drawn - first);
        gSPVertex(dl++, (uintptr_t)&vtx[first * 6], n * 6, 0);
        for (int i = 0; i < n; i++) {
            int k = i * 6;
            gSP2Triangles(dl++, k, k + 1, k + 2, 0, k + 3, k + 4, k + 5, 0);
        }
    }
    gDPPipeSync(dl++);
    gSPEndDisplayList(dl++);

    OPEN_DISPS(play->state.gfxCtx);
    POLY_OPA_DISP = Play_SetFog(play, POLY_OPA_DISP);
    gSPDisplayList(POLY_OPA_DISP++, sDl[frame]);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void RegisterGrass() {
    COND_HOOK(OnPlayDrawEnd, CVarGetInteger(CVAR_GRASS, 1), DrawGrass);
}

static void RegisterGrassWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Grama procedural", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_GRASS)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "Espacamento da grama: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_GRASS_SPACING)
        .Options(UIWidgets::IntSliderOptions().Min(16).Max(60).DefaultValue(28));
    SohGui::mSohMenu->AddWidget(path, "Distancia da grama: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_GRASS_DISTANCE)
        .Options(UIWidgets::IntSliderOptions().Min(300).Max(1500).DefaultValue(700));
}

RegisterShipInitFunc initFunc(RegisterGrass, { CVAR_GRASS });
RegisterMenuInitFunc menuInitFunc(RegisterGrassWidgets);
