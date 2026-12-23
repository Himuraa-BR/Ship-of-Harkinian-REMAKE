// Fisica de mola para o gorro do Link.
#include <algorithm>

#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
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

#define CVAR_HAT CVAR_ENHANCEMENT("HatPhysics.Enabled")
#define CVAR_HAT_TEST CVAR_ENHANCEMENT("HatPhysics.Test")
#define CVAR_HAT_STRENGTH CVAR_ENHANCEMENT("HatPhysics.Strength")

namespace {

struct Spring {
    float angle = 0.0f, velocity = 0.0f;
    void Step(float target, float impulse) {
        velocity += impulse + (target - angle) * 0.22f - velocity * 0.28f;
        angle = std::clamp(angle + velocity, -12000.0f, 12000.0f);
    }
};

Spring sFlap, sSide;
float sLastSpeedY = 0.0f;
s16 sLastYaw = 0;
u32 sLastFrame = 0;
Vec3s sBase = { 0, 0, 0 };
Vec3s sWritten = { 0, 0, 0 };
bool sHasWritten = false;

} // namespace

// Roda durante o desenho do Link, logo antes do osso do gorro
static void UpdateHat(Player* player) {
    PlayState* play = gPlayState;
    if (play == nullptr || player == nullptr || player->skelAnime.jointTable == nullptr) {
        return;
    }

    if (play->gameplayFrames != sLastFrame) {
        sLastFrame = play->gameplayFrames;
        float speed = std::clamp(player->actor.speedXZ, -12.0f, 12.0f);
        float speedY = std::clamp(player->actor.velocity.y, -20.0f, 20.0f);
        s16 turn = (s16)(player->actor.shape.rot.y - sLastYaw);
        float fall = speedY - sLastSpeedY;
        sLastSpeedY = speedY;
        sLastYaw = player->actor.shape.rot.y;

        sFlap.Step(speed * 600.0f, fall * -300.0f);
        sSide.Step(0.0f, std::clamp((float)turn, -3000.0f, 3000.0f) * 0.4f);
    }

    Vec3s& joint = player->skelAnime.jointTable[PLAYER_LIMB_HAT];
    // se a animacao nao foi recarregada, nao soma o efeito duas vezes
    if (!sHasWritten || joint.x != sWritten.x || joint.y != sWritten.y || joint.z != sWritten.z) {
        sBase = joint;
    }
    float strength = std::clamp(CVarGetInteger(CVAR_HAT_STRENGTH, 100), 0, 400) / 100.0f;
    int flap = (int)std::clamp(sFlap.angle * strength, -14000.0f, 14000.0f);
    int side = (int)std::clamp(sSide.angle * strength, -10000.0f, 10000.0f);
    if (CVarGetInteger(CVAR_HAT_TEST, 0)) {
        flap = 0x4000; // 90 graus, so para ver se o gorro responde
    }
    joint.x = sBase.x;
    joint.y = (s16)(sBase.y + side);
    joint.z = (s16)(sBase.z + flap);
    sWritten = joint;
    sHasWritten = true;
}

static void RegisterHat() {
    COND_VB_SHOULD(VB_PLAYER_OVERRIDE_LIMB_DRAW, CVarGetInteger(CVAR_HAT, 1), {
        s32 limbIndex = va_arg(args, s32);
        va_arg(args, Gfx**);
        Actor* actor = va_arg(args, Actor*);
        if (limbIndex == PLAYER_LIMB_HEAD) {
            UpdateHat((Player*)actor);
        }
    });
}

static void RegisterHatWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Fisica no gorro do Link", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_HAT)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "Forca do balanco: %d%%", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_HAT_STRENGTH)
        .Options(UIWidgets::IntSliderOptions().Min(0).Max(400).DefaultValue(100));
    SohGui::mSohMenu->AddWidget(path, "Teste: virar o gorro 90 graus", WIDGET_CVAR_CHECKBOX).CVar(CVAR_HAT_TEST);
}

static RegisterShipInitFunc initFunc(RegisterHat, { CVAR_HAT });
static RegisterMenuInitFunc menuInitFunc(RegisterHatWidgets);
