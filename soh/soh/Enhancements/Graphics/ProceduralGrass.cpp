// Grama procedural low poly (estilo N64/GameCube) para o Ship of Harkinian.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include <libultraship/bridge/consolevariablebridge.h>
#include <libultraship/bridge/resourcebridge.h>
#include "fast/resource/type/Texture.h"
#include "ship/resource/ResourceManager.h"
#include "ship/resource/archive/ArchiveManager.h"
#include "soh/ResourceManagerHelpers.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/ShipInit.hpp"
#include "ship/Context.h"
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
#define CVAR_GRASS_ERASER CVAR_ENHANCEMENT("ProceduralGrass.Eraser")
#define CVAR_GRASS_VISUAL CVAR_ENHANCEMENT("ProceduralGrass.FollowTexture")
#define CVAR_GRASS_GREEN CVAR_ENHANCEMENT("ProceduralGrass.Green")
#define CVAR_GRASS_COUNT CVAR_ENHANCEMENT("ProceduralGrass.MaxTufts")
#define CVAR_GRASS_SPACING CVAR_ENHANCEMENT("ProceduralGrass.Spacing")
#define CVAR_GRASS_DISTANCE CVAR_ENHANCEMENT("ProceduralGrass.Distance")

namespace {

constexpr int MAX_TUFTS = 20000;       // maximo absoluto por quadro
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
int sBuiltGreen = 0;
int sBuiltVisual = -1;
const void* sBuiltRoom = nullptr;
const void* sBuiltPrevRoom = nullptr;
Vtx sVtx[2][MAX_TUFTS * 6];
Gfx sDl[2][MAX_TUFTS / TUFTS_PER_LOAD * 11 + 32];

// Pseudoaleatorio fixo: a grama nasce sempre no mesmo lugar
float Rand(u32& s) {
    s = s * 1664525u + 1013904223u;
    return (s >> 8) / 16777216.0f;
}

// Borracha: circulos apagados pelo jogador, salvos em um arquivo por mapa
constexpr float ERASE_RADIUS = 45.0f;
struct Spot {
    float x, y, z;
};
std::vector<Spot> sErased;

std::string EraseFile(s16 scene) {
    return Ship::Context::GetPathRelativeToAppDirectory("grama_apagada_" + std::to_string(scene) + ".txt");
}

bool Covers(const Spot& s, const Tuft& t) {
    float dx = t.x - s.x, dz = t.z - s.z;
    return dx * dx + dz * dz < ERASE_RADIUS * ERASE_RADIUS && std::fabs(t.y - s.y) < 60.0f;
}

void LoadErased(s16 scene) {
    sErased.clear();
    std::ifstream file(EraseFile(scene));
    Spot s;
    while (file >> s.x >> s.y >> s.z) {
        sErased.push_back(s);
    }
}

void EraseAt(const Vec3f& pos, s16 scene) {
    Spot s = { pos.x, pos.y, pos.z };
    for (const Spot& o : sErased) {
        float dx = o.x - s.x, dz = o.z - s.z;
        if (dx * dx + dz * dz < 400.0f && std::fabs(o.y - s.y) < 30.0f) {
            return; // ja apagado aqui
        }
    }
    sErased.push_back(s);
    std::ofstream(EraseFile(scene), std::ios::app) << s.x << ' ' << s.y << ' ' << s.z << '\n';
    std::erase_if(sTufts, [&](const Tuft& t) { return Covers(s, t); });
}

bool UnderWater(CollisionHeader* col, const Tuft& t) {
    for (u32 i = 0; i < col->numWaterBoxes; i++) {
        const WaterBox& w = col->waterBoxes[i];
        if (t.x >= w.xMin && t.x <= w.xMin + w.xLength && t.z >= w.zMin && t.z <= w.zMin + w.zLength &&
            t.y < w.ySurface + 1.0f) {
            return true;
        }
    }
    return false;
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
            if (UnderWater(col, t) ||
                std::any_of(sErased.begin(), sErased.end(), [&](const Spot& s) { return Covers(s, t); })) {
                continue;
            }
            sTufts.push_back(t);
        }
    }
}

// ---- Modo por textura: le a malha visivel da sala ----
struct Point {
    float x, y, z;
};
struct Water {
    Point p[3];
};
struct Material {
    std::shared_ptr<Fast::Texture> pending, image[2], tlut;
    int images = 0;
    bool used = false;
    bool lit = false;
    u8 prim[3] = { 255, 255, 255 };
};
struct Walk {
    PlayState* play;
    int spacing;
    float green;
    bool water; // true: so coleta superficies transparentes (agua)
    std::vector<Water> surfaces;
    Vtx buffer[128];
    bool loaded[128];
    Material mat;
};

std::shared_ptr<Fast::Texture> LoadTexture(const char* name) {
    if (name == nullptr) {
        return nullptr;
    }
    return std::static_pointer_cast<Fast::Texture>(
        Ship::Context::GetRawInstance()->GetResourceManager()->LoadResourceProcess(name));
}

bool Rgba16(const Fast::Texture& t, size_t index, int* rgb) {
    if (index * 2 + 1 >= t.ImageDataSize) {
        return false;
    }
    u16 v = (t.ImageData[index * 2] << 8) | t.ImageData[index * 2 + 1];
    rgb[0] = ((v >> 11) & 31) * 255 / 31;
    rgb[1] = ((v >> 6) & 31) * 255 / 31;
    rgb[2] = ((v >> 1) & 31) * 255 / 31;
    return true;
}

// Cor do pixel da textura na coordenada (s, t) do triangulo
bool Sample(const Material& mat, const Fast::Texture* tex, float s, float t, int* rgb) {
    if (tex == nullptr || tex->ImageData == nullptr || tex->Width == 0 || tex->Height == 0) {
        return false;
    }
    int x = ((int)std::floor(s) % tex->Width + tex->Width) % tex->Width;
    int y = ((int)std::floor(t) % tex->Height + tex->Height) % tex->Height;
    size_t i = (size_t)y * tex->Width + x;
    const u8* d = tex->ImageData;
    int gray = -1;
    switch (tex->Type) {
        case Fast::TextureType::RGBA32bpp:
            if (i * 4 + 3 >= tex->ImageDataSize) {
                return false;
            }
            for (int c = 0; c < 3; c++) {
                rgb[c] = d[i * 4 + c];
            }
            return true;
        case Fast::TextureType::RGBA16bpp:
            return Rgba16(*tex, i, rgb);
        case Fast::TextureType::Palette4bpp:
            if (mat.tlut == nullptr || i / 2 >= tex->ImageDataSize) {
                return false;
            }
            return Rgba16(*mat.tlut, (i & 1) ? (d[i / 2] & 15) : (d[i / 2] >> 4), rgb);
        case Fast::TextureType::Palette8bpp:
            if (mat.tlut == nullptr || i >= tex->ImageDataSize) {
                return false;
            }
            return Rgba16(*mat.tlut, d[i], rgb);
        case Fast::TextureType::Grayscale4bpp:
        case Fast::TextureType::GrayscaleAlpha4bpp:
            gray = i / 2 < tex->ImageDataSize ? ((i & 1) ? (d[i / 2] & 15) : (d[i / 2] >> 4)) * 17 : -1;
            break;
        case Fast::TextureType::Grayscale8bpp:
        case Fast::TextureType::GrayscaleAlpha8bpp:
            gray = i < tex->ImageDataSize ? d[i] : -1;
            break;
        case Fast::TextureType::GrayscaleAlpha16bpp:
            gray = i * 2 < tex->ImageDataSize ? d[i * 2] : -1;
            break;
        default:
            break;
    }
    if (gray < 0) {
        return false;
    }
    for (int c = 0; c < 3; c++) {
        rgb[c] = gray * mat.prim[c] / 255;
    }
    return true;
}

bool UnderSurface(const std::vector<Water>& surfaces, const Tuft& t) {
    for (const Water& w : surfaces) {
        const Point* p = w.p;
        float det = (p[1].z - p[2].z) * (p[0].x - p[2].x) + (p[2].x - p[1].x) * (p[0].z - p[2].z);
        if (std::fabs(det) < 1.0f) {
            continue;
        }
        float a = ((p[1].z - p[2].z) * (t.x - p[2].x) + (p[2].x - p[1].x) * (t.z - p[2].z)) / det;
        float b = ((p[2].z - p[0].z) * (t.x - p[2].x) + (p[0].x - p[2].x) * (t.z - p[2].z)) / det;
        float c = 1.0f - a - b;
        if (a >= 0 && b >= 0 && c >= 0) {
            float h = a * p[0].y + b * p[1].y + c * p[2].y;
            if (h > t.y + 1.0f && h < t.y + 80.0f) {
                return true;
            }
        }
    }
    return false;
}

void Triangle(Walk& w, int i0, int i1, int i2) {
    w.mat.used = true;
    if (i0 > 127 || i1 > 127 || i2 > 127 || !w.loaded[i0] || !w.loaded[i1] || !w.loaded[i2]) {
        return;
    }
    const Vtx* v[3] = { &w.buffer[i0], &w.buffer[i1], &w.buffer[i2] };
    Point p[3];
    for (int i = 0; i < 3; i++) {
        p[i] = { (float)v[i]->v.ob[0], (float)v[i]->v.ob[1], (float)v[i]->v.ob[2] };
    }
    float ux = p[1].x - p[0].x, uy = p[1].y - p[0].y, uz = p[1].z - p[0].z;
    float vx = p[2].x - p[0].x, vy = p[2].y - p[0].y, vz = p[2].z - p[0].z;
    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    float len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len < 1.0f || ny / len < 0.7f) { // so superficies viradas para cima
        return;
    }
    if (w.water) {
        w.surfaces.push_back({ { p[0], p[1], p[2] } });
        return;
    }
    u32 seed = (u32)((s32)p[0].x * 73856093) ^ (u32)((s32)p[1].z * 19349663) ^ (u32)((s32)p[2].x * 83492791);
    int count = (int)(ny * 0.5f / (w.spacing * w.spacing) + Rand(seed));
    CollisionHeader* col = w.play->colCtx.colHeader;
    for (int n = 0; n < count && sTufts.size() < MAX_STORED; n++) {
        float a = Rand(seed), b = Rand(seed);
        if (a + b > 1.0f) {
            a = 1.0f - a;
            b = 1.0f - b;
        }
        float k[3] = { 1.0f - a - b, a, b };
        float s = 0, t = 0, shade[4] = { 0, 0, 0, 0 };
        for (int i = 0; i < 3; i++) {
            s += k[i] * v[i]->v.tc[0] / 32.0f;
            t += k[i] * v[i]->v.tc[1] / 32.0f;
            for (int c = 0; c < 4; c++) {
                shade[c] += k[i] * v[i]->v.cn[c];
            }
        }
        int rgb[3], second[3];
        if (!Sample(w.mat, w.mat.image[0].get(), s, t, rgb)) {
            continue;
        }
        // duas texturas misturadas (ex.: grama e terra): o alfa do vertice escolhe
        if (w.mat.images > 1 && Sample(w.mat, w.mat.image[1].get(), s, t, second)) {
            float mix = shade[3] / 255.0f;
            for (int c = 0; c < 3; c++) {
                rgb[c] = (int)(rgb[c] * mix + second[c] * (1.0f - mix));
            }
        }
        if (!w.mat.lit) {
            for (int c = 0; c < 3; c++) {
                rgb[c] = (int)(rgb[c] * shade[c] / 255.0f);
            }
        }
        if (rgb[1] < 12 || rgb[1] < rgb[0] * w.green || rgb[1] < rgb[2] * 1.15f) { // nao e verde
            continue;
        }
        Tuft tuft;
        tuft.x = k[0] * p[0].x + a * p[1].x + b * p[2].x;
        tuft.y = k[0] * p[0].y + a * p[1].y + b * p[2].y;
        tuft.z = k[0] * p[0].z + a * p[1].z + b * p[2].z;
        tuft.angle = Rand(seed) * 6.2831853f;
        tuft.height = 9.0f + Rand(seed) * 8.0f;
        if (UnderWater(col, tuft) || UnderSurface(w.surfaces, tuft) ||
            std::any_of(sErased.begin(), sErased.end(), [&](const Spot& e) { return Covers(e, tuft); })) {
            continue;
        }
        // so vale onde existe chao solido (evita grama flutuando)
        Vec3f from = { tuft.x, tuft.y + 10.0f, tuft.z };
        CollisionPoly* floor = nullptr;
        s32 bgId = BGCHECK_SCENE;
        float height = BgCheck_EntityRaycastFloor3(&w.play->colCtx, &floor, &bgId, &from);
        // pontes, madeira e pedra tem outro material na colisao
        if (floor == nullptr || bgId != BGCHECK_SCENE || std::fabs(height - tuft.y) > 12.0f ||
            (s32)func_80041F10(&w.play->colCtx, floor, bgId) != MATERIAL_GRASS) {
            continue;
        }
        sTufts.push_back(tuft);
    }
}

bool IsOtrPath(uintptr_t address) {
    return address > 0xFFFFF && !(address & 1) && ResourceMgr_OTRSigCheck((char*)address);
}

// Percorre uma display list guardando vertices, texturas e triangulos
void WalkList(Walk& w, const Gfx* gfx, int depth) {
    if (gfx == nullptr || depth > 8) {
        return;
    }
    if (IsOtrPath((uintptr_t)gfx)) {
        gfx = ResourceMgr_LoadGfxByName((const char*)gfx);
    }
    for (int guard = 0; gfx != nullptr && guard < 20000; guard++, gfx++) {
        const u32 w0 = (u32)gfx->words.w0;
        const uintptr_t w1 = gfx->words.w1;
        const u8 op = w0 >> 24;
        const int count = (w0 >> 12) & 0xFF;
        const int start = (int)((w0 >> 1) & 0x7F) - count;
        auto loadVertices = [&](const Vtx* src, int n, int at) {
            for (int i = 0; src != nullptr && i < n && at >= 0 && at + i < 128; i++) {
                w.buffer[at + i] = src[i];
                w.loaded[at + i] = true;
            }
        };
        auto nextHash = [&]() {
            gfx++;
            return ((u64)(u32)gfx->words.w0 << 32) | (u32)gfx->words.w1;
        };
        auto setImage = [&](std::shared_ptr<Fast::Texture> texture) {
            if (w.mat.used) {
                w.mat.images = 0;
                w.mat.image[1] = nullptr;
                w.mat.used = false;
            }
            w.mat.pending = texture;
        };
        switch (op) {
            case 0x01: // G_VTX
                if (IsOtrPath(w1)) {
                    loadVertices((const Vtx*)ResourceGetDataByName((const char*)w1), count, start);
                } else if (w1 > 0xFFFFF && !(w1 & 1)) {
                    loadVertices((const Vtx*)w1, count, start);
                }
                break;
            case 0x32: { // vertices por hash
                u64 hash = nextHash();
                if (w1 > 0xFFFFF) {
                    loadVertices((const Vtx*)w1, count, start);
                } else {
                    const char* base = (const char*)ResourceGetDataByCrc(hash);
                    loadVertices(base ? (const Vtx*)(base + w1) : nullptr, count, start);
                }
                break;
            }
            case 0x24: { // vertices por caminho
                const Vtx* base = (const Vtx*)ResourceGetDataByName((const char*)w1);
                gfx++;
                loadVertices(base ? base + (gfx->words.w1 & 0xFFFF) : nullptr, (int)gfx->words.w0,
                             (int)(gfx->words.w1 >> 16));
                break;
            }
            case 0x05: // um triangulo
                Triangle(w, ((w0 >> 16) & 0xFF) / 2, ((w0 >> 8) & 0xFF) / 2, (w0 & 0xFF) / 2);
                break;
            case 0x06: // dois triangulos
            case 0x07:
                Triangle(w, ((w0 >> 16) & 0xFF) / 2, ((w0 >> 8) & 0xFF) / 2, (w0 & 0xFF) / 2);
                Triangle(w, ((w1 >> 16) & 0xFF) / 2, ((w1 >> 8) & 0xFF) / 2, (w1 & 0xFF) / 2);
                break;
            case 0x26:
                Triangle(w, w0 & 0xFFFF, (w1 >> 16) & 0xFFFF, w1 & 0xFFFF);
                break;
            case 0x20: { // textura por hash
                u64 hash = nextHash();
                setImage(LoadTexture(
                    Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager()->HashToCString(hash)));
                break;
            }
            case 0x25:
                setImage(LoadTexture((const char*)w1));
                break;
            case 0xFD: // G_SETTIMG
                setImage(IsOtrPath(w1) ? LoadTexture((const char*)w1) : nullptr);
                break;
            case 0xF0: // carrega paleta
                w.mat.tlut = w.mat.pending;
                break;
            case 0xF3: // carrega textura
            case 0xF4:
                if (w.mat.images < 2) {
                    w.mat.image[w.mat.images++] = w.mat.pending;
                }
                break;
            case 0xFA: // cor primaria
                w.mat.prim[0] = (w1 >> 24) & 0xFF;
                w.mat.prim[1] = (w1 >> 16) & 0xFF;
                w.mat.prim[2] = (w1 >> 8) & 0xFF;
                break;
            case 0xD9: // modo de geometria (iluminacao)
                if (!(w0 & G_LIGHTING)) {
                    w.mat.lit = false;
                }
                if (w1 & G_LIGHTING) {
                    w.mat.lit = true;
                }
                break;
            case 0x31: // outra lista por hash
                WalkList(w, (const Gfx*)ResourceGetDataByCrc(nextHash()), depth + 1);
                if (w0 & (1 << 16)) {
                    return;
                }
                break;
            case 0x27:
                WalkList(w, ResourceMgr_LoadGfxByName((const char*)w1), depth + 1);
                if (w0 & (1 << 16)) {
                    return;
                }
                break;
            case 0xDE: // G_DL
                if (w1 > 0xFFFFF && !(w1 & 1)) {
                    WalkList(w, (const Gfx*)w1, depth + 1);
                }
                if (w0 & (1 << 16)) {
                    return;
                }
                break;
            case 0x33: // comandos de duas palavras que nao usamos
            case 0x35:
            case 0x36:
            case 0x42:
                gfx++;
                break;
            case 0xDF: // fim
                return;
            default:
                break;
        }
    }
}

void WalkRoom(Walk& w, const Room& room) {
    if (room.num < 0 || room.meshHeader == nullptr) {
        return;
    }
    auto walk = [&](const Gfx* list) {
        if (list != nullptr) {
            w.mat = Material();
            std::fill(std::begin(w.loaded), std::end(w.loaded), false);
            WalkList(w, list, 0);
        }
    };
    const u8 type = room.meshHeader->base.type;
    if (type == 0) {
        const PolygonDlist* d = (const PolygonDlist*)room.meshHeader->polygon0.start;
        for (int i = 0; i < room.meshHeader->polygon0.num; i++) {
            walk(w.water ? d[i].xlu : d[i].opa);
        }
    } else if (type == 2) {
        const PolygonDlist2* d = (const PolygonDlist2*)room.meshHeader->polygon2.start;
        for (int i = 0; i < room.meshHeader->polygon2.num; i++) {
            walk(w.water ? d[i].xlu : d[i].opa);
        }
    }
}

void BuildFromTexture(PlayState* play, int spacing, float green) {
    sTufts.clear();
    static Walk w;
    w.play = play;
    w.spacing = spacing;
    w.green = green;
    w.surfaces.clear();
    for (bool water : { true, false }) {
        w.water = water;
        WalkRoom(w, play->roomCtx.curRoom);
        if (play->roomCtx.prevRoom.num != play->roomCtx.curRoom.num) {
            WalkRoom(w, play->roomCtx.prevRoom);
        }
    }
}

// Grama so em areas ao ar livre (nada de casas, lojas e templos)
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
    if (!Outdoors(play->sceneNum)) {
        return;
    }
    CollisionHeader* col = play->colCtx.colHeader;
    int spacing = std::clamp(CVarGetInteger(CVAR_GRASS_SPACING, 28), 16, 60);
    const int visual = CVarGetInteger(CVAR_GRASS_VISUAL, 1);
    const int green = std::clamp(CVarGetInteger(CVAR_GRASS_GREEN, 104), 80, 140);
    const void* room = play->roomCtx.curRoom.meshHeader;
    const void* prevRoom = play->roomCtx.prevRoom.num >= 0 ? play->roomCtx.prevRoom.meshHeader : nullptr;
    if (col != sBuiltFor || play->sceneNum != sBuiltScene || spacing != sBuiltSpacing || visual != sBuiltVisual ||
        green != sBuiltGreen || room != sBuiltRoom || prevRoom != sBuiltPrevRoom) {
        LoadErased(play->sceneNum);
        if (visual) {
            BuildFromTexture(play, spacing, green / 100.0f);
        } else {
            BuildTufts(play, col, spacing);
        }
        sBuiltFor = col;
        sBuiltScene = play->sceneNum;
        sBuiltSpacing = spacing;
        sBuiltVisual = visual;
        sBuiltGreen = green;
        sBuiltRoom = room;
        sBuiltPrevRoom = prevRoom;
    }
    if (CVarGetInteger(CVAR_GRASS_ERASER, 0)) {
        EraseAt(GET_PLAYER(play)->actor.world.pos, play->sceneNum);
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
    const float radius = (float)std::clamp(CVarGetInteger(CVAR_GRASS_DISTANCE, 700), 300, 15000);
    const float time = play->gameplayFrames * 0.08f;
    const Vec3f link = GET_PLAYER(play)->actor.world.pos;
    const Vec3f eye = play->view.eye;
    const float fx = play->view.lookAt.x - eye.x;
    const float fz = play->view.lookAt.z - eye.z;

    Vtx* vtx = sVtx[frame];
    int drawn = 0;
    static std::vector<std::pair<float, const Tuft*>> closest;
    closest.clear();
    for (const Tuft& t : sTufts) {
        float dx = t.x - link.x, dz = t.z - link.z;
        float dist2 = dx * dx + dz * dz;
        if (dist2 <= radius * radius && std::fabs(t.y - link.y) <= std::max(500.0f, radius) &&
            (t.x - eye.x) * fx + (t.z - eye.z) * fz >= 0.0f) {
            closest.push_back({ dist2, &t });
        }
    }
    const size_t limit = std::clamp(CVarGetInteger(CVAR_GRASS_COUNT, 3000), 1000, MAX_TUFTS);
    if (closest.size() > limit) {
        std::nth_element(closest.begin(), closest.begin() + limit, closest.end(),
                         [](const auto& a, const auto& b) { return a.first < b.first; });
        closest.resize(limit);
    }
    for (const auto& entry : closest) {
        const Tuft& t = *entry.second;
        float dx = t.x - link.x, dz = t.z - link.z;
        float dist2 = dx * dx + dz * dz;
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
        ++drawn;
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
    SohGui::mSohMenu->AddWidget(path, "Borracha de grama (apaga onde o Link passa)", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_GRASS_ERASER);
    SohGui::mSohMenu->AddWidget(path, "Restaurar grama deste mapa", WIDGET_BUTTON)
        .Callback([](WidgetInfo& info) {
            if (gPlayState != nullptr) {
                std::remove(EraseFile(gPlayState->sceneNum).c_str());
                sBuiltFor = nullptr;
            }
        });
    SohGui::mSohMenu->AddWidget(path, "Grama segue a textura do chao", WIDGET_CVAR_CHECKBOX)
        .CVar(CVAR_GRASS_VISUAL)
        .Options(UIWidgets::CheckboxOptions().DefaultValue(true));
    SohGui::mSohMenu->AddWidget(path, "Rigor do verde: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_GRASS_GREEN)
        .Options(UIWidgets::IntSliderOptions().Min(80).Max(140).DefaultValue(104));
    SohGui::mSohMenu->AddWidget(path, "Maximo de tufos: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_GRASS_COUNT)
        .Options(UIWidgets::IntSliderOptions().Min(1000).Max(20000).DefaultValue(3000));
    SohGui::mSohMenu->AddWidget(path, "Espacamento da grama: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_GRASS_SPACING)
        .Options(UIWidgets::IntSliderOptions().Min(16).Max(60).DefaultValue(28));
    SohGui::mSohMenu->AddWidget(path, "Distancia da grama: %d", WIDGET_CVAR_SLIDER_INT)
        .CVar(CVAR_GRASS_DISTANCE)
        .Options(UIWidgets::IntSliderOptions().Min(300).Max(15000).DefaultValue(700));
}

RegisterShipInitFunc initFunc(RegisterGrass, { CVAR_GRASS });
RegisterMenuInitFunc menuInitFunc(RegisterGrassWidgets);
