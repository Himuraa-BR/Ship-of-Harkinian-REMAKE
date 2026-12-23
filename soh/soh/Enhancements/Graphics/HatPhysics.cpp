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
#define CVAR_HAT_STRENGTH CVAR_ENHANCEMENT("HatPhysics.Strength")

namespace {

struct Spring {
    float angle = 0.0f, velocity = 0.0f;
    void Step(float target, float impulse) {
        velocity += impulse + (target - angle) * 0.22f - velocity * 0.28f;
        angle = std::clamp(angle + velocity, -6000.0f, 6000.0f);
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

// Roda depois da animacao e antes de o Link ser desenhado
static void UpdateHat() {
    PlayState* play = gPlayState;
    if (play == nullptr) {
        return;
    }
    Player* player = GET_PLAYER(play);
    if (player == nullptr || player->skelAnime.jointTable == nullptr) {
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

        sFlap.Step(speed * 220.0f, fall * -120.0f);
        sSide.Step(0.0f, std::clamp((float)turn, -3000.0f, 3000.0f) * 0.18f);
    }

    Vec3s& joint = player->skelAnime.jointTable[PLAYER_LIMB_HAT];
    // se a animacao nao foi recarregada, nao soma o efeito duas vezes
    if (!sHasWritten || joint.x != sWritten.x || joint.y != sWritten.y || joint.z != sWritten.z) {
        sBase = joint;
    }
    float strength = std::clamp(CVarGetInteger(CVAR_HAT_STRENGTH, 100), 0, 200) / 100.0f;
    joint.x = sBase.x;
    joint.y = (s16)(sBase.y + (s16)(sSide.angle * strength));
    joint.z = (s16)(sBase.z + (s16)(sFlap.angle * strength));
    sWritten = joint;
    sHasWritten = true;
}

static void RegisterHat() {
    COND_HOOK(OnPlayDrawBegin, CVarGetInteger(CVAR_HAT, 1), UpdateHat);
}

static void RegisterHatWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Fisica no gorro do Link", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_HAT)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "Forca do balanco: %d%%", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_HAT_STRENGTH)
        .Options(UIWidgets::IntSliderOptions().Min(0).Max(200).DefaultValue(100));
}

static RegisterShipInitFunc initFunc(RegisterHat, { CVAR_HAT });
static RegisterMenuInitFunc menuInitFunc(RegisterHatWidgets);
