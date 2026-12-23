// Balanco na barra da tunica do Link (experimental): move os vertices de baixo da peca.
#include <algorithm>
#include <cmath>
#include <map>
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
extern PlayState* gPlayState;
}

namespace SohGui {
extern std::shared_ptr<SohMenu> mSohMenu;
}

#define CVAR_SKIRT CVAR_ENHANCEMENT("SkirtPhysics.Enabled")
#define CVAR_SKIRT_STRENGTH CVAR_ENHANCEMENT("SkirtPhysics.Strength")
#define CVAR_SKIRT_AXIS CVAR_ENHANCEMENT("SkirtPhysics.Axis")
#define CVAR_SKIRT_LIMB CVAR_ENHANCEMENT("SkirtPhysics.Limb")

namespace {

// vertices agrupados pela matriz em uso quando sao carregados
using Groups = std::map<uintptr_t, std::map<Vtx*, Vtx>>;

bool IsPath(uintptr_t a) {
    return a > 0xFFFFF && !(a & 1) && ResourceMgr_OTRSigCheck((char*)a);
}

void Collect(const Gfx* gfx, Groups& groups, uintptr_t& matrix, int depth) {
    if (gfx == nullptr || depth > 8) {
        return;
    }
    if (IsPath((uintptr_t)gfx)) {
        gfx = ResourceMgr_LoadGfxByName((const char*)gfx);
    }
    for (int guard = 0; gfx != nullptr && guard < 4000; guard++, gfx++) {
        const u32 w0 = (u32)gfx->words.w0;
        const uintptr_t w1 = gfx->words.w1;
        const int count = (w0 >> 12) & 0xFF;
        auto add = [&](Vtx* v, int n) {
            for (int i = 0; v != nullptr && i < n; i++) {
                groups[matrix].emplace(v + i, v[i]);
            }
        };
        auto hash = [&]() {
            gfx++;
            return ((u64)(u32)gfx->words.w0 << 32) | (u32)gfx->words.w1;
        };
        switch (w0 >> 24) {
            case 0x01:
                if (IsPath(w1)) {
                    add((Vtx*)ResourceGetDataByName((const char*)w1), count);
                } else if (w1 > 0xFFFFF && !(w1 & 1)) {
                    add((Vtx*)w1, count);
                }
                break;
            case 0x32: {
                u64 h = hash();
                if (w1 > 0xFFFFF) {
                    add((Vtx*)w1, count);
                } else {
                    char* base = (char*)ResourceGetDataByCrc(h);
                    add(base ? (Vtx*)(base + w1) : nullptr, count);
                }
                break;
            }
            case 0x24: {
                Vtx* base = (Vtx*)ResourceGetDataByName((const char*)w1);
                gfx++;
                add(base ? base + (gfx->words.w1 & 0xFFFF) : nullptr, (int)gfx->words.w0);
                break;
            }
            case 0xDA: // troca de matriz
                matrix = w1;
                break;
            case 0x36:
                matrix = (uintptr_t)hash();
                break;
            case 0x31:
                Collect((const Gfx*)ResourceGetDataByCrc(hash()), groups, matrix, depth + 1);
                if (w0 & (1 << 16)) {
                    return;
                }
                break;
            case 0x27:
                Collect(ResourceMgr_LoadGfxByName((const char*)w1), groups, matrix, depth + 1);
                if (w0 & (1 << 16)) {
                    return;
                }
                break;
            case 0xDE:
                if (w1 > 0xFFFFF && !(w1 & 1)) {
                    Collect((const Gfx*)w1, groups, matrix, depth + 1);
                }
                if (w0 & (1 << 16)) {
                    return;
                }
                break;
            case 0x20:
            case 0x33:
            case 0x35:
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

std::map<Vtx*, Vtx> sOriginal;
const void* sList = nullptr;
float sAngle[2] = { 0, 0 }, sSpeed[2] = { 0, 0 };
float sLastFall = 0.0f;
s16 sLastYaw = 0;
u32 sLastFrame = 0;

void Restore() {
    for (auto& [vertex, original] : sOriginal) {
        *vertex = original;
    }
}

} // namespace

static void UpdateSkirt() {
    PlayState* play = gPlayState;
    if (play == nullptr) {
        return;
    }
    Player* player = GET_PLAYER(play);
    if (player == nullptr || player->skelAnime.skeleton == nullptr) {
        return;
    }
    if (!CVarGetInteger(CVAR_SKIRT, 1)) {
        Restore();
        sOriginal.clear();
        sList = nullptr;
        return;
    }

    int limbIndex = std::clamp(CVarGetInteger(CVAR_SKIRT_LIMB, PLAYER_LIMB_WAIST), 1, PLAYER_LIMB_MAX - 1);
    LodLimb* limb = (LodLimb*)player->skelAnime.skeleton[limbIndex - 1];
    if (limb == nullptr) {
        return;
    }
    if (limb->dLists[0] != sList) {
        Restore();
        sOriginal.clear();
        sList = limb->dLists[0];
        Groups groups;
        uintptr_t matrix = 0;
        Collect(limb->dLists[0], groups, matrix, 0);
        for (auto& [key, vertices] : groups) {
            if (vertices.size() > sOriginal.size()) {
                sOriginal = vertices; // a maior parte e a da propria peca
            }
        }
    }
    if (sOriginal.empty()) {
        return;
    }

    if (play->gameplayFrames != sLastFrame) {
        sLastFrame = play->gameplayFrames;
        float speed = std::clamp(player->actor.speedXZ, -12.0f, 12.0f);
        float fall = std::clamp(player->actor.velocity.y, -20.0f, 20.0f);
        float turn = std::clamp((float)(s16)(player->actor.shape.rot.y - sLastYaw), -3000.0f, 3000.0f);
        float wave = std::sin(play->gameplayFrames * 0.9f) * speed * 0.012f; // passos
        float target[2] = { speed * 0.025f + wave, wave * 0.8f };
        float push[2] = { (fall - sLastFall) * -0.02f, turn * 0.00006f };
        sLastFall = fall;
        sLastYaw = player->actor.shape.rot.y;
        for (int i = 0; i < 2; i++) {
            sSpeed[i] += push[i] + (target[i] - sAngle[i]) * 0.25f - sSpeed[i] * 0.3f;
            sAngle[i] = std::clamp(sAngle[i] + sSpeed[i], -0.6f, 0.6f);
        }
    }

    // eixo: 0/1 = X, 2/3 = Y, 4/5 = Z (par e impar mudam qual lado e a barra)
    int choice = std::clamp(CVarGetInteger(CVAR_SKIRT_AXIS, 0), 0, 5);
    int axis = choice / 2;
    float sign = (choice & 1) ? -1.0f : 1.0f;
    float low = 1e9f, high = -1e9f;
    for (auto& [vertex, original] : sOriginal) {
        float h = original.v.ob[axis] * sign;
        low = std::min(low, h);
        high = std::max(high, h);
    }
    if (high - low < 1.0f) {
        return;
    }
    float strength = std::clamp(CVarGetInteger(CVAR_SKIRT_STRENGTH, 100), 0, 400) / 100.0f;
    for (auto& [vertex, original] : sOriginal) {
        float weight = (high - original.v.ob[axis] * sign) / (high - low); // 1 na barra
        weight = std::max(0.0f, weight - 0.5f) * 2.0f;                    // metade de cima fica parada
        *vertex = original;
        for (int i = 0; i < 2; i++) {
            int other = (axis + 1 + i) % 3;
            vertex->v.ob[other] = (s16)(original.v.ob[other] + sAngle[i] * weight * (high - low) * 0.6f * strength);
        }
    }
}

static void RegisterSkirt() {
    COND_HOOK(OnPlayDrawBegin, true, UpdateSkirt);
}

static void RegisterSkirtWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Fisica na tunica (experimental)", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_SKIRT)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "Forca da tunica: %d%%", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_SKIRT_STRENGTH)
        .Options(UIWidgets::IntSliderOptions().Min(0).Max(400).DefaultValue(100));
    SohGui::mSohMenu->AddWidget(path, "Eixo da barra: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_SKIRT_AXIS)
        .Options(UIWidgets::IntSliderOptions().Min(0).Max(5).DefaultValue(0));
    SohGui::mSohMenu->AddWidget(path, "Peca do corpo: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_SKIRT_LIMB)
        .Options(UIWidgets::IntSliderOptions().Min(1).Max(21).DefaultValue(2));
}

static RegisterShipInitFunc initFunc(RegisterSkirt);
static RegisterMenuInitFunc menuInitFunc(RegisterSkirtWidgets);
