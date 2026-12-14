// Stands in for vise_core.dll: the same drawing table, painted into a picture with GDI+.
#include <vise.h>
#include <windows.h>
#include <objidl.h>
#include <algorithm>
using std::min; using std::max;
#include <gdiplus.h>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#pragma comment(lib, "gdiplus")
using namespace Gdiplus;
namespace {
ULONG_PTR token; std::unique_ptr<Bitmap> bitmap; std::unique_ptr<Graphics> g;
struct F { std::wstring file; float size; std::unique_ptr<PrivateFontCollection> set; std::unique_ptr<Font> font; }; std::vector<F> fonts;
std::wstring wide(const char* s) { wchar_t b[512]{}; MultiByteToWideChar(CP_UTF8, 0, s, -1, b, 512); return b; }
Color colour(float r, float gr, float b, float a) { return Color(BYTE(a * 255), BYTE(r * 255), BYTE(gr * 255), BYTE(b * 255)); }
void VISE_CALL rect(void*, float x, float y, float w, float h, float r, float gr, float b, float a, float) { SolidBrush br(colour(r, gr, b, a)); g->FillRectangle(&br, x, y, w, h); }
void VISE_CALL line(void*, float a1, float b1, float a2, float b2, float r, float gr, float b, float a, float t) { Pen p(colour(r, gr, b, a), t); g->DrawLine(&p, a1, b1, a2, b2); }
uint32_t VISE_CALL load(void*, const char* path, float size) {
    F f; f.file = wide(path); f.size = size; const auto name = f.file.substr(f.file.find_last_of(L'/') + 1);
    f.set = std::make_unique<PrivateFontCollection>(); f.set->AddFontFile((L"C:\\Windows\\Fonts\\" + name).c_str());
    FontFamily family; int n = 0; f.set->GetFamilies(1, &family, &n); if (!n) return 0;
    // VISE's size is the line height; GDI+ wants the em.
    f.font = std::make_unique<Font>(&family, size * .75f, name.find(L"uib") != std::wstring::npos ? FontStyleBold : FontStyleRegular, UnitPixel);
    fonts.push_back(std::move(f)); return uint32_t(fonts.size()); }
void VISE_CALL measure(void*, const char* t, uint32_t id, float* w, float* h) { RectF r; g->MeasureString(wide(t).c_str(), -1, fonts[id - 1].font.get(), PointF(0, 0), StringFormat::GenericTypographic(), &r); *w = r.Width; *h = fonts[id - 1].size; }
void VISE_CALL text(void*, float x, float y, const char* t, float r, float gr, float b, float a, uint32_t id) { SolidBrush br(colour(r, gr, b, a)); g->DrawString(wide(t).c_str(), -1, fonts[id - 1].font.get(), PointF(x, y), StringFormat::GenericTypographic(), &br); }
struct Table { uint32_t size; void* ctx; void* a[11]; void* rect; void* t; void* line; void* i; void* load; void* p; void* q; void* measure; void* text; };
}
extern "C" __declspec(dllexport) int VISE_CALL vise_core_get_ui_bridge(void* out, uint32_t size) {
    Table t{}; t.size = min(size, uint32_t(sizeof(t))); t.rect = (void*)rect; t.line = (void*)line; t.load = (void*)load; t.measure = (void*)measure; t.text = (void*)text; std::memcpy(out, &t, t.size); return 1; }
extern "C" __declspec(dllexport) void canvas(int w, int h) {
    if (!token) { GdiplusStartupInput in; GdiplusStartup(&token, &in, nullptr); }
    bitmap = std::make_unique<Bitmap>(w, h, PixelFormat32bppARGB); g = std::make_unique<Graphics>(bitmap.get()); g->SetTextRenderingHint(TextRenderingHintAntiAliasGridFit); g->SetSmoothingMode(SmoothingModeAntiAlias); g->Clear(Color(255, 96, 120, 130)); }
extern "C" __declspec(dllexport) void save(const wchar_t* path) { CLSID png{0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}}; bitmap->Save(path, &png, nullptr); }
