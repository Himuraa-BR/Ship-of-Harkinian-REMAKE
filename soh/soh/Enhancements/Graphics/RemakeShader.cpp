// Pos-processamento "remake": copia a imagem do mundo 3D e redesenha com bloom e cores (D3D11).
#include <algorithm>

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
#include "soh/framebuffer_effects.h"
extern PlayState* gPlayState;
void FrameInterpolation_RecordOpenChild(const void* a, int b);
void FrameInterpolation_RecordCloseChild(void);
int16_t OTRGetRectDimensionFromLeftEdge(float v);
int16_t OTRGetRectDimensionFromRightEdge(float v);
uint32_t OTRGetGameRenderWidth(void);
uint32_t OTRGetGameRenderHeight(void);
}

namespace SohGui {
extern std::shared_ptr<SohMenu> mSohMenu;
}

#define CVAR_SHADER CVAR_ENHANCEMENT("RemakeShader.Enabled")
#define CVAR_SHADER_STRENGTH CVAR_ENHANCEMENT("RemakeShader.Strength")
#define CVAR_SHADER_COMPARE CVAR_ENHANCEMENT("RemakeShader.Compare")

alignas(8) static const char sShaderName[] = "__OTR__remake/post";

static bool HasShaderFile() {
    return Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager()->HasFile("remake/post.hlsl");
}

// O jogo nao inicializa o contador de shaders; registramos o nosso com um numero fixo (1)
static bool RegisterShaderId() {
    auto window = std::dynamic_pointer_cast<Fast::Fast3dWindow>(Ship::Context::GetRawInstance()->GetWindow());
    if (window == nullptr) {
        return false;
    }
    auto interpreter = window->GetInterpreterWeak().lock();
    if (interpreter == nullptr) {
        return false;
    }
    interpreter->mShaders[1] = sShaderName + 7;
    return true;
}

// Roda no fim do mundo 3D, antes do HUD
static void DrawPost() {
    PlayState* play = gPlayState;
    if (play == nullptr || gReusableFrameBuffer < 0 || !HasShaderFile() || !RegisterShaderId()) {
        return;
    }
    const int alpha = std::clamp(CVarGetInteger(CVAR_SHADER_STRENGTH, 100), 0, 100) * 255 / 100;
    const int left = CVarGetInteger(CVAR_SHADER_COMPARE, 0) ? SCREEN_WIDTH / 2 : OTRGetRectDimensionFromLeftEdge(0);

    OPEN_DISPS(play->state.gfxCtx);
    Gfx* gfx = POLY_XLU_DISP;

    FB_CopyToFramebuffer(&gfx, 0, gReusableFrameBuffer, false, NULL);

    gSPPushShader(gfx++, sShaderName);
    gSPMatrix(gfx++, &gMtxClear, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gDPPipeSync(gfx++);
    gDPSetEnvColor(gfx++, 255, 255, 255, alpha);
    gDPSetOtherMode(gfx++,
                    G_AD_DISABLE | G_CD_DISABLE | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                        G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_NPRIMITIVE,
                    G_AC_NONE | G_ZS_PRIM | G_RM_CLD_SURF | G_RM_CLD_SURF2);
    gSPClearGeometryMode(gfx++, G_CULL_BOTH | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gDPSetCombineLERP(gfx++, TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0, ENVIRONMENT, TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0,
                      ENVIRONMENT);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, std::max(left, 0), 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetTextureImageFB(gfx++, 0, 0, 0, gReusableFrameBuffer);
    gDPImageRectangle(gfx++, OTRGetRectDimensionFromLeftEdge(0) << 2, 0 << 2, 0, 0,
                      OTRGetRectDimensionFromRightEdge(SCREEN_WIDTH) << 2, SCREEN_HEIGHT << 2, OTRGetGameRenderWidth(),
                      OTRGetGameRenderHeight(), G_TX_RENDERTILE, OTRGetGameRenderWidth(), OTRGetGameRenderHeight());
    gDPPipeSync(gfx++);
    gSPPopShader(gfx++);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    POLY_XLU_DISP = gfx;
    CLOSE_DISPS(play->state.gfxCtx);
}

static void RegisterShader() {
    COND_HOOK(OnPlayDrawEnd, CVarGetInteger(CVAR_SHADER, 1), DrawPost);
}

static void RegisterShaderWidgets() {
    WidgetPath path = { "Enhancements", "Graphics", SECTION_COLUMN_1 };
    SohGui::mSohMenu->AddWidget(path, "Pos-processamento remake (bloom e cores)", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_SHADER)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "Intensidade do efeito: %d%%", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_SHADER_STRENGTH)
        .Options(UIWidgets::IntSliderOptions().Min(0).Max(100).DefaultValue(100));
    SohGui::mSohMenu->AddWidget(path, "Comparar: so a metade direita com efeito", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_SHADER_COMPARE);
    SohGui::mSohMenu->AddWidget(path, "AVISO: arquivo remake/post.hlsl nao encontrado", WIDGET_TEXT)
        .PreFunc([](WidgetInfo& info) { info.isHidden = HasShaderFile(); });
}

static RegisterShipInitFunc initFunc(RegisterShader, { CVAR_SHADER });
static RegisterMenuInitFunc menuInitFunc(RegisterShaderWidgets);
