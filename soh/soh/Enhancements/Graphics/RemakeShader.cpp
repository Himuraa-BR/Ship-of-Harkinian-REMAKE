// Liga e desliga o shader de cores "remake" pelo menu (somente D3D11).
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "soh/SohGui/MenuTypes.h"
#include "soh/SohGui/SohMenu.h"
#include "ship/resource/ResourceManager.h"
#include "ship/resource/archive/ArchiveManager.h"
#include "ship/Context.h"
#include "fast/Fast3dWindow.h"
#include "fast/interpreter.h"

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

#define CVAR_SHADER CVAR_ENHANCEMENT("RemakeShader.Enabled")

alignas(8) static const char sShaderName[] = "__OTR__remake/cores";
static bool sPushed = false;

// Sem o arquivo remake/cores.hlsl o jogo fecharia, por isso conferimos antes
static bool HasShaderFile() {
    return Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager()->HasFile(
        "remake/cores.hlsl");
}

// O jogo nao inicializa o contador de shaders; registramos o nosso com um numero fixo (1),
// senao ele pode receber um numero invalido e ser ignorado
static bool RegisterShaderId() {
    auto window =
        std::dynamic_pointer_cast<Fast::Fast3dWindow>(Ship::Context::GetRawInstance()->GetWindow());
    if (window == nullptr) {
        return false;
    }
    auto interpreter = window->GetInterpreterWeak().lock();
    if (interpreter == nullptr) {
        return false;
    }
    interpreter->mShaders[1] = sShaderName + 7; // sem o "__OTR__"
    return true;
}

// Vale so para o mundo 3D: o HUD e os menus ficam com as cores originais
static void BeginShader() {
    PlayState* play = gPlayState;
    sPushed = false;
    if (play == nullptr || !HasShaderFile() || !RegisterShaderId()) {
        return;
    }
    OPEN_DISPS(play->state.gfxCtx);
    gSPPushShader(POLY_OPA_DISP++, sShaderName);
    CLOSE_DISPS(play->state.gfxCtx);
    sPushed = true;
}

static void EndShader() {
    PlayState* play = gPlayState;
    if (play == nullptr || !sPushed) {
        return;
    }
    OPEN_DISPS(play->state.gfxCtx);
    gSPPopShader(POLY_XLU_DISP++);
    CLOSE_DISPS(play->state.gfxCtx);
    sPushed = false;
}

static void RegisterShaderBegin() {
    COND_HOOK(OnPlayDrawBegin, CVarGetInteger(CVAR_SHADER, 1), BeginShader);
}

static void RegisterShaderEnd() {
    COND_HOOK(OnPlayDrawEnd, CVarGetInteger(CVAR_SHADER, 1), EndShader);
}

static void RegisterShaderWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Cores estilo remake", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_SHADER)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "AVISO: arquivo do shader nao encontrado", WIDGET_TEXT)
        .PreFunc([](WidgetInfo& info) { info.isHidden = HasShaderFile(); });
}

static RegisterShipInitFunc initBegin(RegisterShaderBegin, { CVAR_SHADER });
static RegisterShipInitFunc initEnd(RegisterShaderEnd, { CVAR_SHADER });
static RegisterMenuInitFunc menuInitFunc(RegisterShaderWidgets);
