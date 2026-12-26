// Sombra no formato de cada personagem (Link, NPCs e inimigos), projetada no chao.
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
static Gfx* EmitShadow(Gfx* dl, Vtx* vtx, int triangles, int darkness, Mtx* matrix) {
    gDPPipeSync(dl++);
    gSPTexture(dl++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetCycleType(dl++, G_CYC_1CYCLE);
    gDPSetRenderMode(dl++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    gDPSetEnvColor(dl++, 0, 0, 0, darkness);
    gDPSetCombineLERP(dl++, 0, 0, 0, SHADE, SHADE, 0, ENVIRONMENT, 0, 0, 0, 0, SHADE, SHADE, 0, ENVIRONMENT, 0);
    gSPClearGeometryMode(dl++, G_CULL_BOTH | G_LIGHTING | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(dl++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    gSPMatrix(dl++, matrix, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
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

// Tabela gerada em LinkShadowTable.c: onde fica a animacao de cada personagem
extern "C" {
extern const s16 gShadowActorIds[];
extern const u32 gShadowAnimOffsets[];
extern const s32 gShadowActorCount;
}

#define CVAR_LSHADOW CVAR_ENHANCEMENT("LinkShadow.Enabled")

namespace {
constexpr int MAX_TRIS = 24000;
constexpr int GRID = 48;          // resolucao da silhueta
constexpr float SCALE = 8.0f;     // vertices com precisao de 1/8 de unidade
Vtx sVtx[2][MAX_TRIS * 3];
Gfx sDl[2][MAX_TRIS + MAX_TRIS / 10 + 32];

struct Mat {
    float m[3][4];
};
Mat Identity() {
    return { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } } };
}
Mat Mul(const Mat& a, const Mat& b) {
    Mat r;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 4; j++) {
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + (j == 3 ? a.m[i][3] : 0);
        }
    }
    return r;
}
Mat Translate(float x, float y, float z) {
    Mat r = Identity();
    r.m[0][3] = x;
    r.m[1][3] = y;
    r.m[2][3] = z;
    return r;
}
Mat Rotate(int axis, s16 angle) {
    float a = angle * (3.14159265f / 32768.0f), c = std::cos(a), s = std::sin(a);
    int i = (axis + 1) % 3, j = (axis + 2) % 3;
    Mat r = Identity();
    r.m[i][i] = c;
    r.m[j][j] = c;
    r.m[i][j] = -s;
    r.m[j][i] = s;
    return r;
}

struct Limb {
    const Gfx* list;
    Mat matrix;
    int index;
};

// Pecas que o jogo realmente desenhou no Link (maos com espada e escudo, bainha...)
const Gfx* sLinkLists[PLAYER_LIMB_MAX];
bool sLinkSeen[PLAYER_LIMB_MAX];

struct Caster {
    Mat matrices[100];
    int count = 0;
    float buffer[64][3];
    float floorPoint[3], normal[3];
    Vtx* out;
    int triangles = 0;
    float origin[3];
    std::vector<float> flat; // triangulos ja projetados, 9 numeros cada

    void Project(const float* p, float* q) {
        float nl = normal[0] * SUN[0] + normal[1] * SUN[1] + normal[2] * SUN[2];
        float d = normal[0] * (p[0] - floorPoint[0]) + normal[1] * (p[1] - floorPoint[1]) +
                  normal[2] * (p[2] - floorPoint[2]);
        float t = d / std::max(nl, 0.2f);
        for (int i = 0; i < 3; i++) {
            q[i] = p[i] - SUN[i] * t + normal[i] * 1.5f;
        }
    }
    void Triangle(int a, int b, int c) {
        if (flat.size() >= 9 * 4000 || a > 63 || b > 63 || c > 63) {
            return;
        }
        int index[3] = { a, b, c };
        for (int i = 0; i < 3; i++) {
            float q[3];
            Project(buffer[index[i]], q);
            flat.insert(flat.end(), q, q + 3);
        }
    }

    // Junta todos os triangulos em uma unica mancha, sem sobreposicao
    void Flush() {
        if (flat.empty()) {
            return;
        }
        float minX = flat[0], maxX = flat[0], minZ = flat[2], maxZ = flat[2];
        for (size_t i = 0; i < flat.size(); i += 3) {
            minX = std::min(minX, flat[i]);
            maxX = std::max(maxX, flat[i]);
            minZ = std::min(minZ, flat[i + 2]);
            maxZ = std::max(maxZ, flat[i + 2]);
        }
        // celula e inicio presos a uma grade fixa do mundo, para a borda nao tremer
        float cell = std::ceil(std::max(maxX - minX, maxZ - minZ) / (GRID - 4) * 2.0f) / 2.0f;
        cell = std::max(cell, 1.0f);
        minX = std::floor(minX / cell) * cell - cell * 2;
        minZ = std::floor(minZ / cell) * cell - cell * 2;
        static u8 mask[GRID + 1][GRID + 1];
        static u8 soft[GRID + 1][GRID + 1];
        std::fill(&mask[0][0], &mask[0][0] + (GRID + 1) * (GRID + 1), 0);
        for (size_t t = 0; t < flat.size(); t += 9) {
            const float* p = &flat[t];
            float det = (p[5] - p[8]) * (p[0] - p[6]) + (p[6] - p[3]) * (p[2] - p[8]);
            if (std::fabs(det) < 0.001f) {
                continue;
            }
            int i0 = (int)std::floor((std::min({ p[0], p[3], p[6] }) - minX) / cell);
            int i1 = (int)std::ceil((std::max({ p[0], p[3], p[6] }) - minX) / cell);
            int j0 = (int)std::floor((std::min({ p[2], p[5], p[8] }) - minZ) / cell);
            int j1 = (int)std::ceil((std::max({ p[2], p[5], p[8] }) - minZ) / cell);
            for (int i = std::max(i0, 0); i <= std::min(i1, GRID); i++) {
                for (int j = std::max(j0, 0); j <= std::min(j1, GRID); j++) {
                    float x = minX + i * cell, z = minZ + j * cell;
                    float u = ((p[5] - p[8]) * (x - p[6]) + (p[6] - p[3]) * (z - p[8])) / det;
                    float v = ((p[8] - p[2]) * (x - p[6]) + (p[0] - p[6]) * (z - p[8])) / det;
                    if (u >= -0.05f && v >= -0.05f && u + v <= 1.05f) {
                        mask[i][j] = 1;
                    }
                }
            }
        }
        flat.clear();
        // suaviza a borda
        for (int i = 0; i <= GRID; i++) {
            for (int j = 0; j <= GRID; j++) {
                int sum = 0;
                for (int a = -1; a <= 1; a++) {
                    for (int b = -1; b <= 1; b++) {
                        int x = std::clamp(i + a, 0, GRID), z = std::clamp(j + b, 0, GRID);
                        sum += mask[x][z] * (a == 0 ? 2 : 1) * (b == 0 ? 2 : 1);
                    }
                }
                soft[i][j] = (u8)(sum * 255 / 16);
            }
        }
        auto vertex = [&](Vtx& v, int i, int j) {
            float x = minX + i * cell, z = minZ + j * cell;
            float y = floorPoint[1] -
                      (normal[0] * (x - floorPoint[0]) + normal[2] * (z - floorPoint[2])) / std::max(normal[1], 0.2f) +
                      1.5f;
            SetShadowVtx(v, (x - origin[0]) * SCALE, (y - origin[1]) * SCALE, (z - origin[2]) * SCALE, soft[i][j]);
        };
        for (int i = 0; i < GRID; i++) {
            for (int j = 0; j < GRID; j++) {
                if (!(soft[i][j] | soft[i + 1][j] | soft[i][j + 1] | soft[i + 1][j + 1]) || triangles + 2 > MAX_TRIS) {
                    continue;
                }
                Vtx* v = &out[triangles * 3];
                vertex(v[0], i, j);
                vertex(v[1], i + 1, j);
                vertex(v[2], i, j + 1);
                vertex(v[3], i + 1, j);
                vertex(v[4], i + 1, j + 1);
                vertex(v[5], i, j + 1);
                triangles += 2;
            }
        }
    }
    void Load(const Vtx* v, int n, int at, const Mat& m) {
        for (int i = 0; v != nullptr && i < n && at >= 0 && at + i < 64; i++) {
            for (int k = 0; k < 3; k++) {
                buffer[at + i][k] = m.m[k][0] * v[i].v.ob[0] + m.m[k][1] * v[i].v.ob[1] +
                                    m.m[k][2] * v[i].v.ob[2] + m.m[k][3];
            }
        }
    }
    void Walk(const Gfx* gfx, Mat& current, int depth) {
        if (gfx == nullptr || depth > 8) {
            return;
        }
        if (ResourceMgr_OTRSigCheck((char*)gfx)) {
            gfx = ResourceMgr_LoadGfxByName((const char*)gfx);
        }
        for (int guard = 0; gfx != nullptr && guard < 4000; guard++, gfx++) {
            const u32 w0 = (u32)gfx->words.w0;
            const uintptr_t w1 = gfx->words.w1;
            const int n = (w0 >> 12) & 0xFF;
            const int at = (int)((w0 >> 1) & 0x7F) - n;
            auto hash = [&]() {
                gfx++;
                return ((u64)(u32)gfx->words.w0 << 32) | (u32)gfx->words.w1;
            };
            switch (w0 >> 24) {
                case 0x01:
                    if (w1 > 0xFFFFF && !(w1 & 1)) {
                        Load(ResourceMgr_OTRSigCheck((char*)w1)
                                 ? (const Vtx*)ResourceGetDataByName((const char*)w1)
                                 : (const Vtx*)w1,
                             n, at, current);
                    }
                    break;
                case 0x32: {
                    u64 h = hash();
                    if (w1 > 0xFFFFF) {
                        Load((const Vtx*)w1, n, at, current);
                    } else {
                        const char* base = (const char*)ResourceGetDataByCrc(h);
                        Load(base ? (const Vtx*)(base + w1) : nullptr, n, at, current);
                    }
                    break;
                }
                case 0x24: {
                    const Vtx* base = (const Vtx*)ResourceGetDataByName((const char*)w1);
                    gfx++;
                    Load(base ? base + (gfx->words.w1 & 0xFFFF) : nullptr, (int)gfx->words.w0,
                         (int)(gfx->words.w1 >> 16), current);
                    break;
                }
                case 0xDA: { // matriz de outro osso (segmento 0x0D)
                    int index = (int)((w1 & 0xFFFFFF) / 64);
                    if ((w1 >> 24) == 0x0D && index < count) {
                        current = matrices[index];
                    }
                    break;
                }
                case 0x05:
                    Triangle(((w0 >> 16) & 0xFF) / 2, ((w0 >> 8) & 0xFF) / 2, (w0 & 0xFF) / 2);
                    break;
                case 0x06:
                case 0x07:
                    Triangle(((w0 >> 16) & 0xFF) / 2, ((w0 >> 8) & 0xFF) / 2, (w0 & 0xFF) / 2);
                    Triangle(((w1 >> 16) & 0xFF) / 2, ((w1 >> 8) & 0xFF) / 2, (w1 & 0xFF) / 2);
                    break;
                case 0x26:
                    Triangle(w0 & 0xFFFF, (w1 >> 16) & 0xFFFF, w1 & 0xFFFF);
                    break;
                case 0x31:
                    Walk((const Gfx*)ResourceGetDataByCrc(hash()), current, depth + 1);
                    if (w0 & (1 << 16)) {
                        return;
                    }
                    break;
                case 0x27:
                    Walk(ResourceMgr_LoadGfxByName((const char*)w1), current, depth + 1);
                    if (w0 & (1 << 16)) {
                        return;
                    }
                    break;
                case 0xDE:
                    if (w1 > 0xFFFFF && !(w1 & 1)) {
                        Walk((const Gfx*)w1, current, depth + 1);
                    }
                    if (w0 & (1 << 16)) {
                        return;
                    }
                    break;
                case 0x20:
                case 0x33:
                case 0x35:
                case 0x36:
                case 0x42:
                    gfx++;
                    break;
                case 0xDF:
                    return;
                default:
                    break;
            }
        }
    }
};

// Calcula a posicao de cada osso, na mesma ordem em que o jogo desenha
void Pose(const SkelAnime& anime, float rootScale, int index, const Mat& parent, std::vector<Limb>& limbs, int depth) {
    if (index < 0 || index >= anime.limbCount - 1 || depth > 100) {
        return;
    }
    // StandardLimb e LodLimb comecam com os mesmos campos
    const StandardLimb* limb = (const StandardLimb*)anime.skeleton[index];
    if (limb == nullptr) {
        return;
    }
    Vec3s rot = anime.jointTable[index + 1];
    float x = limb->jointPos.x, y = limb->jointPos.y, z = limb->jointPos.z;
    if (index == 0) {
        Vec3s root = anime.jointTable[0];
        x = root.x * rootScale;
        y = root.y * rootScale;
        z = root.z * rootScale;
    }
    Mat m = Mul(Mul(Mul(Mul(parent, Translate(x, y, z)), Rotate(2, rot.z)), Rotate(1, rot.y)), Rotate(0, rot.x));
    if (limb->dList != nullptr) {
        limbs.push_back({ limb->dList, m, index });
    }
    if (limb->child != 0xFF) {
        Pose(anime, rootScale, limb->child, m, limbs, depth + 1);
    }
    if (limb->sibling != 0xFF) {
        Pose(anime, rootScale, limb->sibling, parent, limbs, depth + 1);
    }
}

void AddShadow(PlayState* play, Caster& c, Actor& a, const SkelAnime& anime, float rootScale, bool isLink) {
    if (a.draw == nullptr || anime.skeleton == nullptr || anime.jointTable == nullptr || anime.limbCount < 2 ||
        anime.limbCount > 100) {
        return;
    }
    if (a.yDistToWater > 5.0f) { // dentro da agua: sem sombra
        return;
    }
    Vec3f from = { a.world.pos.x, a.world.pos.y + 30.0f, a.world.pos.z };
    CollisionPoly* poly = nullptr;
    float floor = BgCheck_EntityRaycastFloor1(&play->colCtx, &poly, &from);
    if (poly == nullptr || a.world.pos.y - floor > 250.0f) {
        return;
    }
    c.floorPoint[0] = from.x;
    c.floorPoint[1] = floor;
    c.floorPoint[2] = from.z;
    c.normal[0] = poly->normal.x / 32767.0f;
    c.normal[1] = poly->normal.y / 32767.0f;
    c.normal[2] = poly->normal.z / 32767.0f;

    Mat base = Mul(Translate(a.world.pos.x, a.world.pos.y + a.shape.yOffset * a.scale.y, a.world.pos.z),
                   Mul(Mul(Rotate(1, a.shape.rot.y), Rotate(0, a.shape.rot.x)), Rotate(2, a.shape.rot.z)));
    Mat scale = Identity();
    scale.m[0][0] = a.scale.x;
    scale.m[1][1] = a.scale.y;
    scale.m[2][2] = a.scale.z;

    static std::vector<Limb> limbs;
    limbs.clear();
    Pose(anime, rootScale, 0, Mul(base, scale), limbs, 0);
    c.count = std::min((int)limbs.size(), 100);
    for (int i = 0; i < c.count; i++) {
        c.matrices[i] = limbs[i].matrix;
    }
    for (const Limb& limb : limbs) {
        Mat current = limb.matrix;
        const Gfx* list = limb.list;
        int playerLimb = limb.index + 1;
        if (isLink && playerLimb < PLAYER_LIMB_MAX && sLinkSeen[playerLimb]) {
            list = sLinkLists[playerLimb];
        }
        c.Walk(list, current, 0);
    }
    c.Flush();
}
} // namespace

static void DrawLinkShadow() {
    PlayState* play = gPlayState;
    if (play == nullptr) {
        return;
    }
    Player* player = GET_PLAYER(play);
    if (player == nullptr) {
        return;
    }
    const int frame = play->gameplayFrames & 1;
    static Caster c;
    c.out = sVtx[frame];
    c.triangles = 0;
    c.origin[0] = std::floor(player->actor.world.pos.x / 1024.0f) * 1024.0f;
    c.origin[1] = std::floor(player->actor.world.pos.y / 1024.0f) * 1024.0f;
    c.origin[2] = std::floor(player->actor.world.pos.z / 1024.0f) * 1024.0f;
    AddShadow(play, c, player->actor, player->skelAnime, LINK_IS_ADULT ? 1.0f : 0.64f, true);

    const Vec3f link = player->actor.world.pos;
    int others = 0;
    for (int category : { ACTORCAT_NPC, ACTORCAT_ENEMY, ACTORCAT_BOSS }) {
        for (Actor* actor = play->actorCtx.actorLists[category].head; actor != nullptr && others < 16;
             actor = actor->next) {
            float dx = actor->world.pos.x - link.x, dz = actor->world.pos.z - link.z;
            if (actor->update == nullptr || dx * dx + dz * dz > 900.0f * 900.0f) {
                continue;
            }
            for (int i = 0; i < gShadowActorCount; i++) {
                if (gShadowActorIds[i] == actor->id) {
                    AddShadow(play, c, *actor, *(const SkelAnime*)((const u8*)actor + gShadowAnimOffsets[i]), 1.0f, false);
                    others++;
                    break;
                }
            }
        }
    }
    if (c.triangles == 0) {
        return;
    }
    Matrix_Push();
    Matrix_Translate(c.origin[0], c.origin[1], c.origin[2], MTXMODE_NEW);
    Matrix_Scale(1.0f / SCALE, 1.0f / SCALE, 1.0f / SCALE, MTXMODE_APPLY);
    Mtx* matrix = MATRIX_NEWMTX(play->state.gfxCtx);
    Matrix_Pop();
    EmitShadow(sDl[frame], sVtx[frame], c.triangles, 100, matrix);

    OPEN_DISPS(play->state.gfxCtx);
    gSPDisplayList(POLY_XLU_DISP++, sDl[frame]);
    CLOSE_DISPS(play->state.gfxCtx);
}

static void RegisterLinkShadow() {
    COND_VB_SHOULD(VB_PLAYER_OVERRIDE_LIMB_DRAW, CVarGetInteger(CVAR_LSHADOW, 1), {
        s32 limbIndex = va_arg(args, s32);
        Gfx** dList = va_arg(args, Gfx**);
        if (limbIndex > 0 && limbIndex < PLAYER_LIMB_MAX) {
            sLinkLists[limbIndex] = *dList;
            sLinkSeen[limbIndex] = true;
        }
    });
    COND_HOOK(OnPlayDrawEnd, CVarGetInteger(CVAR_LSHADOW, 1), DrawLinkShadow);
}
static void RegisterLinkShadowWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Sombras no formato dos personagens", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_LSHADOW)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
}
static RegisterShipInitFunc initFunc(RegisterLinkShadow, { CVAR_LSHADOW });
static RegisterMenuInitFunc menuInitFunc(RegisterLinkShadowWidgets);
