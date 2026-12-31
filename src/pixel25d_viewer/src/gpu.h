// =============================================================================
// gpu.h - Direct3D 11 back end.
//
// The ground, then every sprite in one instanced call, cut only where the shadows lie:
// each light has a call of its own there, and the stencil sees to it that no light darkens
// a place twice. The shaders address texels with whole numbers only. There is no sampler in
// the program at all, so nothing can ever be filtered or blurred.
//
// While the camera leans in a little (Camera::closer) the world is drawn as always, to a
// picture of its own, and that is laid onto the screen a fraction larger: every pixel of
// the screen takes exactly the part of the picture that lies under it.
// CC0-1.0.
// =============================================================================
#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <d3d11.h>
#include <d3d11sdklayers.h>
#include <d3dcompiler.h>
#include <dxgi1_3.h>

#include "palette.h"

namespace px {

template <class T> class Com { // the smallest smart pointer that cannot leak
public:
    Com() = default;
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    ~Com() { reset(); }
    T*   get() const { return p_; }
    T*   operator->() const { return p_; }
    explicit operator bool() const { return p_ != nullptr; }
    T**  put() { reset(); return &p_; }
    void reset() { if (p_) { p_->Release(); p_ = nullptr; } }
    template <class U> HRESULT as(Com<U>& out) const { return p_->QueryInterface(IID_PPV_ARGS(out.put())); }
private:
    T* p_ = nullptr;
};

enum InstFlags : uint8_t { IF_FLIP_X = 1, IF_SOLID = 2, IF_WORLD = 4, IF_SHADOW = 8 }; // world: moves with the lens while the zoom glides; shadow: a sprite laid down on the grass, see Lay

struct Inst {                     // one sprite, 24 bytes
    int16_t  x = 0, y = 0;        // screen pixels
    uint16_t w = 0, h = 0;        // art pixels
    uint16_t u = 0, v = 0;        // atlas texel
    uint8_t  zoom = 1, flags = 0; // screen pixels per art pixel
    uint16_t pal = 0;             // palette row
    uint32_t tint = 0xFFFFFFFFu;  // RGBA8 multiplier
    int8_t   lay[4] = {};         // of a shadow: see make_lay
};
static_assert(sizeof(Inst) == 24, "Inst layout");

// How a sprite falls on the ground as a shadow. A point of it h pixels above the grass lands (h * x, h * y)
// pixels from the feet; backwards, row and column of the shadow give the pixel that throws it. Four small
// numbers are enough for that: where the first row starts, and how much further every next one goes.
struct Lay { int8_t lay[4]; int x, y, w, h; }; // and the rectangle of it, art pixels from the feet
inline constexpr float kLayX = 24.0f, kLayY = 14.0f;
inline Lay make_lay(int ox, int oy, int w, int h, float x, float y) { // the sprite's corner against the feet, its size, the fall of the light
    y = std::copysign(std::max(std::fabs(y), 0.125f), y);
    const float top = static_cast<float>(-oy), low = static_cast<float>(-(oy + h)); // heights of its upper and lower edge
    const float y0 = std::min(top * y, low * y), y1 = std::max(top * y, low * y), x0 = std::min(top * x, low * x), x1 = std::max(top * x, low * x);
    Lay l;
    l.x = ox + ifloor(x0); l.y = ifloor(y0);
    l.w = w + ifloor(x1) - ifloor(x0) + 1; l.h = std::max(1, ifloor(y1) - l.y + 1);
    const float mid = static_cast<float>(l.y) + 0.5f; // the middle of the first row, and the height that throws it
    l.lay[0] = static_cast<int8_t>(clampv(iround(static_cast<float>(l.x - ox) - mid * x / y), -127, 127));
    l.lay[1] = static_cast<int8_t>(clampv(iround(-x / y * kLayX), -127, 127));
    l.lay[2] = static_cast<int8_t>(clampv(ifloor(static_cast<float>(-oy) - mid / y), -127, 127));
    l.lay[3] = static_cast<int8_t>(clampv(iround(-1.0f / y * kLayY), -127, 127));
    return l;
}

inline constexpr int kPaletteRows = 228;

struct FrameParams {
    int cam_x = 0, cam_y = 0; // screen pixels from the centre spot to the middle of the view
    int zoom  = 3;
    int map_x0 = 0, map_y0 = 0;
    float scale = 1.0f; // of the world about the middle of the view: 1, but for the moment in which one whole zoom becomes another
    float closer = 1.0f; // how far the camera leans in on top of that: 1 as long as it stands
    static constexpr int kLights = 6; // where everybody stands, four masts, and the ball
    int    lights = 0;                // how many groups of shadows there are
    size_t cut[kLights + 1] = {};     // where each begins in the list of sprites; the last one where they end
    size_t glass = ~size_t{ 0 };      // from here on the sprites belong to the glass and not to the world
};

class Gpu {
public:
    struct Timing { double gpu_ms = 0.0; bool valid = false; };

    ~Gpu() { shutdown(); }

    bool init(bool warp, bool debug) {
        const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
        const UINT flags = debug ? static_cast<UINT>(D3D11_CREATE_DEVICE_DEBUG) : 0u;
        hr_ = D3D11CreateDevice(nullptr, warp ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels, 3,
                                D3D11_SDK_VERSION, dev_.put(), nullptr, ctx_.put());
        if (FAILED(hr_) && !warp) // no usable graphics card: the software device draws the same picture
            hr_ = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, levels, 3, D3D11_SDK_VERSION, dev_.put(), nullptr, ctx_.put());
        if (FAILED(hr_)) return false;
        return create_pipeline();
    }

    // A window target. Flip model, no scaling by the compositor.
    bool attach(HWND hwnd) {
        Com<IDXGIDevice1> dxgi; Com<IDXGIAdapter> adapter; Com<IDXGIFactory2> factory;
        if (FAILED(hr_ = dev_.as(dxgi)) || FAILED(hr_ = dxgi->GetAdapter(adapter.put())) ||
            FAILED(hr_ = adapter->GetParent(IID_PPV_ARGS(factory.put())))) return false;
        dxgi->SetMaximumFrameLatency(1);
        DXGI_SWAP_CHAIN_DESC1 d{};
        d.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
        d.SampleDesc.Count = 1;
        d.BufferUsage      = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.BufferCount      = 2;
        d.Scaling          = DXGI_SCALING_NONE;
        d.SwapEffect       = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        hr_ = factory->CreateSwapChainForHwnd(dev_.get(), hwnd, &d, nullptr, nullptr, swap_.put());
        if (FAILED(hr_)) return false;
        factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
        return bind_back_buffer();
    }
    // An off-screen target: captures, tests and benchmarks need no window.
    bool offscreen(int w, int h) {
        rtv_.reset(); target_.reset();
        D3D11_TEXTURE2D_DESC d{};
        d.Width = static_cast<UINT>(w); d.Height = static_cast<UINT>(h);
        d.MipLevels = d.ArraySize = 1; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1;
        d.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(hr_ = dev_->CreateTexture2D(&d, nullptr, target_.put()))) return false;
        if (FAILED(hr_ = dev_->CreateRenderTargetView(target_.get(), nullptr, rtv_.put()))) return false;
        w_ = w; h_ = h;
        return make_rooms();
    }
    bool resize(int w, int h) {
        if (!swap_ || w < 1 || h < 1 || (w == w_ && h == h_)) return true;
        ctx_->OMSetRenderTargets(0, nullptr, nullptr);
        rtv_.reset(); target_.reset(); drop_rooms();
        hr_ = swap_->ResizeBuffers(0, static_cast<UINT>(w), static_cast<UINT>(h), DXGI_FORMAT_UNKNOWN, 0);
        return SUCCEEDED(hr_) && bind_back_buffer();
    }

    // ---- content -------------------------------------------------------------
    bool upload_ground(const Image8& map, const Image8& light) {
        return make_r8(map, map_tex_, map_srv_) && make_r8(light, light_tex_, light_srv_);
    }
    bool upload_ground_palette(const std::vector<uint32_t>& rgba) {
        return make_rgba(256, static_cast<int>(rgba.size() / 256), rgba.data(), ground_pal_tex_, ground_pal_srv_);
    }
    bool upload_atlas(const Image8& sheet) { return make_r8(sheet, atlas_tex_, atlas_srv_); }
    void update_atlas(int x, int y, const Image8& part) {
        const D3D11_BOX box{ static_cast<UINT>(x), static_cast<UINT>(y), 0, static_cast<UINT>(x + part.w), static_cast<UINT>(y + part.h), 1 };
        ctx_->UpdateSubresource(atlas_tex_.get(), 0, &box, part.px.data(), static_cast<UINT>(part.w), 0);
    }
    bool upload_palettes(const std::vector<Palette>& rows) {
        std::vector<Palette> all = rows;
        all.resize(static_cast<size_t>(kPaletteRows));
        return make_rgba(256, kPaletteRows, all[0].data(), pal_tex_, pal_srv_);
    }
    void update_palette(int row, const Palette& p) {
        const D3D11_BOX box{ 0, static_cast<UINT>(row), 0, 256, static_cast<UINT>(row + 1), 1 };
        ctx_->UpdateSubresource(pal_tex_.get(), 0, &box, p.data(), 256 * 4, 0);
    }

    // ---- one frame -----------------------------------------------------------
    void draw(const FrameParams& f, const std::vector<Inst>& sprites) {
        begin_timing();
        struct Constants { int32_t view[4], cam[4], map[4]; float lens[4]; } c{};
        c.view[0] = w_; c.view[1] = h_; c.view[2] = f.zoom;
        c.cam[0] = f.cam_x - w_ / 2; c.cam[1] = f.cam_y - h_ / 2;
        c.map[0] = f.map_x0; c.map[1] = f.map_y0;
        c.lens[0] = f.scale; c.lens[1] = static_cast<float>(w_ / 2); c.lens[2] = static_cast<float>(h_ / 2); c.lens[3] = std::max(f.closer, 1.0f);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx_->Map(cb_.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) { std::memcpy(m.pData, &c, sizeof(c)); ctx_->Unmap(cb_.get(), 0); }

        const bool leans = f.closer > 1.0f && lens_rtv_;
        ID3D11RenderTargetView* rtv = leans ? lens_rtv_.get() : rtv_.get();
        ctx_->OMSetRenderTargets(1, &rtv, stencil_.get());
        if (stencil_) ctx_->ClearDepthStencilView(stencil_.get(), D3D11_CLEAR_STENCIL, 1.0f, 0);
        ctx_->OMSetDepthStencilState(plain_.get(), 0);
        const D3D11_VIEWPORT vp{ 0.0f, 0.0f, static_cast<float>(w_), static_cast<float>(h_), 0.0f, 1.0f };
        ctx_->RSSetViewports(1, &vp);
        ctx_->RSSetState(raster_.get());
        ctx_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        ID3D11Buffer* cb = cb_.get();
        ctx_->VSSetConstantBuffers(0, 1, &cb);
        ctx_->PSSetConstantBuffers(0, 1, &cb);
        if (map_srv_) {
            ID3D11ShaderResourceView* srv[3] = { map_srv_.get(), light_srv_.get(), ground_pal_srv_.get() };
            ctx_->IASetInputLayout(nullptr);
            ctx_->VSSetShader(ground_vs_.get(), nullptr, 0);
            ctx_->PSSetShader(ground_ps_.get(), nullptr, 0);
            ctx_->PSSetShaderResources(0, 3, srv);
            ctx_->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFFu);
            ctx_->Draw(4, 0);
        } else {
            const float black[4] = { 0.1f, 0.09f, 0.12f, 1.0f };
            ctx_->ClearRenderTargetView(rtv, black);
        }
        const size_t n = std::min(sprites.size(), kMaxSprites), glass = std::min(f.glass, n);
        if (n && atlas_srv_ && pal_srv_) {
            if (SUCCEEDED(ctx_->Map(vb_.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
                std::memcpy(m.pData, sprites.data(), n * sizeof(Inst));
                ctx_->Unmap(vb_.get(), 0);
            }
            set_sprites();
            size_t at = 0;
            auto run = [&](size_t to) { to = std::min(to, n); if (to > at) ctx_->DrawInstanced(4, static_cast<UINT>(to - at), 0, static_cast<UINT>(at)); at = std::max(at, to); };
            for (int k = 0; k < f.lights; ++k) {
                run(f.cut[k]);
                ctx_->OMSetDepthStencilState(stencil_ ? once_.get() : plain_.get(), static_cast<UINT>(k + 1));
                run(f.cut[k + 1]);
                ctx_->OMSetDepthStencilState(plain_.get(), 0);
            }
            run(leans ? glass : n);
            if (leans) { lean(); set_sprites(); run(n); }
        } else if (leans) lean();
        end_timing();
    }

    HRESULT present(bool vsync) { return hr_ = swap_ ? swap_->Present(vsync ? 1u : 0u, 0u) : S_OK; }
    void    flush() { if (ctx_) ctx_->Flush(); }

    bool read_back(ImageRgba& out) {
        if (!target_) return false;
        D3D11_TEXTURE2D_DESC d{};
        target_->GetDesc(&d);
        d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0;
        Com<ID3D11Texture2D> copy;
        if (FAILED(hr_ = dev_->CreateTexture2D(&d, nullptr, copy.put()))) return false;
        ctx_->CopyResource(copy.get(), target_.get());
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(hr_ = ctx_->Map(copy.get(), 0, D3D11_MAP_READ, 0, &m))) return false;
        out = ImageRgba(static_cast<int>(d.Width), static_cast<int>(d.Height));
        for (int y = 0; y < out.h; ++y)
            std::memcpy(&out.px[out.at(0, y)], static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch, static_cast<size_t>(out.w) * 4u);
        ctx_->Unmap(copy.get(), 0);
        for (uint32_t& p : out.px) p |= 0xFF000000u;
        return true;
    }

    // Milliseconds the card spent on the latest finished frame.
    Timing gpu_time() {
        Timing t;
        for (int i = 0; i < kQueries; ++i) {
            const int q = (query_ + i) % kQueries;
            if (!pending_[q]) continue;
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj{};
            UINT64 a = 0, b = 0;
            if (ctx_->GetData(disjoint_[q].get(), &dj, sizeof(dj), 0) != S_OK || ctx_->GetData(t0_[q].get(), &a, sizeof(a), 0) != S_OK ||
                ctx_->GetData(t1_[q].get(), &b, sizeof(b), 0) != S_OK) continue;
            pending_[q] = false;
            if (!dj.Disjoint && dj.Frequency) { t.gpu_ms = static_cast<double>(b - a) * 1000.0 / static_cast<double>(dj.Frequency); t.valid = true; }
        }
        return t;
    }

    // Releases everything. Returns the device's reference count after our last
    // Release: zero means that no object of ours is still alive.
    ULONG shutdown() {
        if (!dev_) return 0;
        ctx_->ClearState();
        ctx_->Flush();
        for (int i = 0; i < kQueries; ++i) { disjoint_[i].reset(); t0_[i].reset(); t1_[i].reset(); pending_[i] = false; }
        map_srv_.reset(); light_srv_.reset(); ground_pal_srv_.reset(); atlas_srv_.reset(); pal_srv_.reset();
        map_tex_.reset(); light_tex_.reset(); ground_pal_tex_.reset(); atlas_tex_.reset(); pal_tex_.reset();
        ground_vs_.reset(); ground_ps_.reset(); sprite_vs_.reset(); sprite_ps_.reset(); lens_ps_.reset(); layout_.reset();
        cb_.reset(); vb_.reset(); blend_.reset(); raster_.reset(); plain_.reset(); once_.reset();
        drop_rooms();
        rtv_.reset(); target_.reset(); swap_.reset();
        ctx_->Flush();
        ctx_.reset();
        ID3D11Device* raw = dev_.get();
        raw->AddRef();
        dev_.reset();
        return raw->Release();
    }

    std::wstring adapter_name() const {
        Com<IDXGIDevice1> dxgi; Com<IDXGIAdapter> adapter;
        DXGI_ADAPTER_DESC d{};
        if (dev_ && SUCCEEDED(dev_.as(dxgi)) && SUCCEEDED(dxgi->GetAdapter(adapter.put())) && SUCCEEDED(adapter->GetDesc(&d))) return d.Description;
        return L"?";
    }
    ID3D11Device* device() const { return dev_.get(); }
    HRESULT       last_error() const { return hr_; }
    int           width() const { return w_; }
    int           height() const { return h_; }
    const std::string& compile_log() const { return log_; }

    static constexpr size_t kMaxSprites = 8192;

private:
    static constexpr int kQueries = 4;

    bool bind_back_buffer() {
        if (FAILED(hr_ = swap_->GetBuffer(0, IID_PPV_ARGS(target_.put())))) return false;
        if (FAILED(hr_ = dev_->CreateRenderTargetView(target_.get(), nullptr, rtv_.put()))) return false;
        D3D11_TEXTURE2D_DESC d{};
        target_->GetDesc(&d);
        w_ = static_cast<int>(d.Width); h_ = static_cast<int>(d.Height);
        return make_rooms();
    }
    // As large as the picture: a place for the shadows to be counted in, and the picture the camera leans over.
    // Both are a luxury. Without them shadows overlap, and the camera stands.
    bool make_rooms() {
        drop_rooms();
        D3D11_TEXTURE2D_DESC d{};
        d.Width = static_cast<UINT>(w_); d.Height = static_cast<UINT>(h_);
        d.MipLevels = d.ArraySize = 1; d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_D24_UNORM_S8_UINT; d.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        if (FAILED(dev_->CreateTexture2D(&d, nullptr, stencil_tex_.put())) || FAILED(dev_->CreateDepthStencilView(stencil_tex_.get(), nullptr, stencil_.put()))) stencil_.reset();
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(dev_->CreateTexture2D(&d, nullptr, lens_tex_.put())) || FAILED(dev_->CreateShaderResourceView(lens_tex_.get(), nullptr, lens_srv_.put())) || FAILED(dev_->CreateRenderTargetView(lens_tex_.get(), nullptr, lens_rtv_.put()))) lens_rtv_.reset();
        return true;
    }
    void drop_rooms() { lens_srv_.reset(); lens_rtv_.reset(); lens_tex_.reset(); stencil_.reset(); stencil_tex_.reset(); }
    void set_sprites() {
        ID3D11ShaderResourceView* srv[2] = { atlas_srv_.get(), pal_srv_.get() };
        ID3D11Buffer*             vb     = vb_.get();
        const UINT                stride = sizeof(Inst), offset = 0;
        ctx_->IASetInputLayout(layout_.get());
        ctx_->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        ctx_->VSSetShader(sprite_vs_.get(), nullptr, 0);
        ctx_->PSSetShader(sprite_ps_.get(), nullptr, 0);
        ctx_->PSSetShaderResources(0, 2, srv);
        ctx_->OMSetBlendState(blend_.get(), nullptr, 0xFFFFFFFFu);
    }
    void lean() { // the world is finished: onto the screen with it, a little larger
        ID3D11RenderTargetView*   rtv = rtv_.get();
        ID3D11ShaderResourceView* srv = lens_srv_.get();
        ctx_->OMSetRenderTargets(1, &rtv, stencil_.get());
        ctx_->IASetInputLayout(nullptr);
        ctx_->VSSetShader(ground_vs_.get(), nullptr, 0);
        ctx_->PSSetShader(lens_ps_.get(), nullptr, 0);
        ctx_->PSSetShaderResources(1, 1, &srv);
        ctx_->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFFu);
        ctx_->Draw(4, 0);
        srv = nullptr;
        ctx_->PSSetShaderResources(1, 1, &srv); // the next picture is drawn into it again
    }
    bool make_texture(int w, int h, DXGI_FORMAT fmt, const void* data, UINT pitch, Com<ID3D11Texture2D>& tex, Com<ID3D11ShaderResourceView>& srv) {
        D3D11_TEXTURE2D_DESC now{};
        if (tex) tex->GetDesc(&now);
        if (tex && now.Width == static_cast<UINT>(w) && now.Height == static_cast<UINT>(h)) { // same shape: refresh in place
            ctx_->UpdateSubresource(tex.get(), 0, nullptr, data, pitch, 0);
            return true;
        }
        srv.reset();
        D3D11_TEXTURE2D_DESC d{};
        d.Width = static_cast<UINT>(w); d.Height = static_cast<UINT>(h);
        d.MipLevels = d.ArraySize = 1; d.Format = fmt; d.SampleDesc.Count = 1; d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        const D3D11_SUBRESOURCE_DATA init{ data, pitch, 0 };
        return SUCCEEDED(hr_ = dev_->CreateTexture2D(&d, &init, tex.put())) && SUCCEEDED(hr_ = dev_->CreateShaderResourceView(tex.get(), nullptr, srv.put()));
    }
    bool make_r8(const Image8& img, Com<ID3D11Texture2D>& tex, Com<ID3D11ShaderResourceView>& srv) {
        return make_texture(img.w, img.h, DXGI_FORMAT_R8_UINT, img.px.data(), static_cast<UINT>(img.w), tex, srv);
    }
    bool make_rgba(int w, int h, const uint32_t* px_, Com<ID3D11Texture2D>& tex, Com<ID3D11ShaderResourceView>& srv) {
        return make_texture(w, h, DXGI_FORMAT_R8G8B8A8_UNORM, px_, static_cast<UINT>(w) * 4u, tex, srv);
    }

    bool compile(const char* entry, const char* profile, Com<ID3DBlob>& out) {
        static const char kHlsl[] = R"hlsl(
cbuffer Frame : register(b0) {
    int4 view; // width, height, zoom of the world
    int4 cam;  // world position of the top-left screen pixel, in screen pixels
    int4 map;  // art position of the ground picture
    float4 lens; // scale of the world, the middle of the view it is scaled about, and how far the camera leans in
};
Texture2D<uint>   t0 : register(t0); // ground slots, or the sprite sheet
Texture2D<uint>   t1u : register(t1); // light levels
Texture2D<float4> t1f : register(t1); // sprite palettes
Texture2D<float4> t2 : register(t2); // ground palette, one row per light level

int2 floor_div(int2 a, int b) { return int2(a.x >= 0 ? a.x / b : -((b - 1 - a.x) / b), a.y >= 0 ? a.y / b : -((b - 1 - a.y) / b)); }

int floor_by(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }

// The pixel this one would be if the zoom stood still. It nearly always does: then nothing is calculated.
int2 at_rest(float2 pos, bool world) { return world && lens.x != 1.0 ? int2(floor((pos - lens.yz) / lens.x + lens.yz)) : int2(pos); }

float4 ground_vs(uint id : SV_VertexID) : SV_Position {
    return float4((id & 1) ? 1.0 : -1.0, (id & 2) ? -1.0 : 1.0, 0.0, 1.0);
}
float4 ground_ps(float4 pos : SV_Position) : SV_Target {
    int2 art = floor_div(at_rest(pos.xy, true) + cam.xy, view.z) - map.xy;
    int3 at  = int3(art, 0);
    uint ix  = t0.Load(at); // outside the picture this is 0: the dark beyond the stands
    uint lit = t1u.Load(at);
    return float4(t2.Load(int3(ix, lit, 0)).rgb, 1.0);
}

struct SpriteIn {
    int2   at   : AT;
    uint2  size : SIZE;
    uint2  uv   : TEXEL;
    uint4  misc : MISC;  // zoom, flags, palette row low and high byte
    float4 tint : TINT;
    int4   lay  : LAY;   // of a shadow
    uint   id   : SV_VertexID;
};
struct SpriteOut {
    float4               pos  : SV_Position;
    nointerpolation int4 rect : RECT; // screen origin, atlas origin
    nointerpolation int4 misc : MISC; // zoom, flags, row, width
    nointerpolation float4 tint : TINT;
    nointerpolation int4 lay : LAY;
};
SpriteOut sprite_vs(SpriteIn i) {
    SpriteOut o;
    float2 corner = float2(i.id & 1, i.id >> 1);
    float2 p = float2(i.at) + corner * float2(i.size) * float(i.misc.x);
    if ((i.misc.y & 4) && lens.x != 1.0) p = (p - lens.yz) * lens.x + lens.yz;
    o.pos  = float4(p.x * 2.0 / view.x - 1.0, 1.0 - p.y * 2.0 / view.y, 0.0, 1.0);
    o.rect = int4(i.at, int2(i.uv));
    o.misc = int4(i.misc.x, i.misc.y, i.misc.z | (i.misc.w << 8), i.size.x);
    o.tint = i.tint;
    o.lay = i.lay;
    return o;
}
float4 sprite_ps(SpriteOut i) : SV_Target {
    if (i.misc.y & 2) return i.tint;
    int2 art = (at_rest(i.pos.xy, (i.misc.y & 4) != 0) - i.rect.xy) / i.misc.x;
    if (i.misc.y & 8) { // the pixel of the man that throws this pixel of his shadow; where a palette row would be stands the size of his picture
        int2 from = int2(art.x + i.lay.x + floor_by(art.y * i.lay.y + 12, 24), i.lay.z + floor_by(art.y * i.lay.w + 7, 14)); // whole numbers: the same on every card
        int2 size = int2(i.misc.z & 255, i.misc.z >> 8);
        if (any(from < 0) || any(from >= size)) discard;
        if (t0.Load(int3(i.rect.zw + from, 0)) == 0) discard;
        return i.tint;
    }
    if (i.misc.y & 1) art.x = i.misc.w - 1 - art.x;
    uint ix = t0.Load(int3(i.rect.zw + art, 0));
    if (ix == 0) discard;
    return t1f.Load(int3(ix, i.misc.z, 0)) * i.tint;
}
// The finished world, a little larger. Under a pixel of the screen lies less than one pixel of it, so it
// touches two by two of them at the most: each counts for the part it covers. Nothing is guessed or smoothed.
float4 lens_ps(float4 pos : SV_Position) : SV_Target {
    float2 from = (pos.xy - 0.5 - lens.yz) / lens.w + lens.yz, first = floor(from + 1.0e-4);
    float2 next = saturate((from + 1.0 / lens.w - (first + 1.0)) * lens.w);
    int3   at   = int3(int2(first), 0);
    float3 a = lerp(t1f.Load(at).rgb, t1f.Load(at + int3(1, 0, 0)).rgb, next.x), b = lerp(t1f.Load(at + int3(0, 1, 0)).rgb, t1f.Load(at + int3(1, 1, 0)).rgb, next.x);
    return float4(lerp(a, b, next.y), 1.0);
}
)hlsl";
        Com<ID3DBlob> err;
        hr_ = D3DCompile(kHlsl, sizeof(kHlsl) - 1, "viewer", nullptr, nullptr, entry, profile, D3DCOMPILE_OPTIMIZATION_LEVEL3 | D3DCOMPILE_ENABLE_STRICTNESS, 0, out.put(), err.put());
        if (err) log_.append(static_cast<const char*>(err->GetBufferPointer()), err->GetBufferSize());
        return SUCCEEDED(hr_);
    }

    bool create_pipeline() {
        Com<ID3DBlob> gvs, gps, svs, sps, lps;
        if (!compile("ground_vs", "vs_4_0", gvs) || !compile("ground_ps", "ps_4_0", gps) || !compile("sprite_vs", "vs_4_0", svs) || !compile("sprite_ps", "ps_4_0", sps) || !compile("lens_ps", "ps_4_0", lps)) return false;
        const D3D11_INPUT_ELEMENT_DESC el[] = {
            { "AT", 0, DXGI_FORMAT_R16G16_SINT, 0, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
            { "SIZE", 0, DXGI_FORMAT_R16G16_UINT, 0, 4, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
            { "TEXEL", 0, DXGI_FORMAT_R16G16_UINT, 0, 8, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
            { "MISC", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, 12, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
            { "TINT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
            { "LAY", 0, DXGI_FORMAT_R8G8B8A8_SINT, 0, 20, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        };
        if (FAILED(hr_ = dev_->CreateVertexShader(gvs->GetBufferPointer(), gvs->GetBufferSize(), nullptr, ground_vs_.put())) ||
            FAILED(hr_ = dev_->CreatePixelShader(gps->GetBufferPointer(), gps->GetBufferSize(), nullptr, ground_ps_.put())) ||
            FAILED(hr_ = dev_->CreateVertexShader(svs->GetBufferPointer(), svs->GetBufferSize(), nullptr, sprite_vs_.put())) ||
            FAILED(hr_ = dev_->CreatePixelShader(sps->GetBufferPointer(), sps->GetBufferSize(), nullptr, sprite_ps_.put())) ||
            FAILED(hr_ = dev_->CreatePixelShader(lps->GetBufferPointer(), lps->GetBufferSize(), nullptr, lens_ps_.put())) ||
            FAILED(hr_ = dev_->CreateInputLayout(el, 6, svs->GetBufferPointer(), svs->GetBufferSize(), layout_.put()))) return false;

        D3D11_BUFFER_DESC b{};
        b.ByteWidth = 64; b.Usage = D3D11_USAGE_DYNAMIC; b.BindFlags = D3D11_BIND_CONSTANT_BUFFER; b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(hr_ = dev_->CreateBuffer(&b, nullptr, cb_.put()))) return false;
        b.ByteWidth = static_cast<UINT>(kMaxSprites * sizeof(Inst)); b.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        if (FAILED(hr_ = dev_->CreateBuffer(&b, nullptr, vb_.put()))) return false;

        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA; bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA; bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE; bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(hr_ = dev_->CreateBlendState(&bd, blend_.put()))) return false;
        D3D11_RASTERIZER_DESC rd{};
        rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.DepthClipEnable = TRUE;
        if (FAILED(hr_ = dev_->CreateRasterizerState(&rd, raster_.put()))) return false;
        D3D11_DEPTH_STENCIL_DESC sd{}; // nothing is ever hidden by depth here
        sd.StencilReadMask = sd.StencilWriteMask = 0xFFu;
        sd.FrontFace = sd.BackFace = { D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_COMPARISON_ALWAYS };
        if (FAILED(hr_ = dev_->CreateDepthStencilState(&sd, plain_.put()))) return false;
        sd.StencilEnable = TRUE; // light number k darkens a pixel once: where a lower number stands so far
        sd.FrontFace = sd.BackFace = { D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_GREATER };
        if (FAILED(hr_ = dev_->CreateDepthStencilState(&sd, once_.put()))) return false;

        for (int i = 0; i < kQueries; ++i) {
            const D3D11_QUERY_DESC dj{ D3D11_QUERY_TIMESTAMP_DISJOINT, 0 }, ts{ D3D11_QUERY_TIMESTAMP, 0 };
            if (FAILED(dev_->CreateQuery(&dj, disjoint_[i].put())) || FAILED(dev_->CreateQuery(&ts, t0_[i].put())) || FAILED(dev_->CreateQuery(&ts, t1_[i].put()))) {
                disjoint_[i].reset(); // timing is a luxury, drawing is not
            }
        }
        return true;
    }

    void begin_timing() {
        query_ = (query_ + 1) % kQueries;
        timing_ = disjoint_[query_] && !pending_[query_];
        if (timing_) { ctx_->Begin(disjoint_[query_].get()); ctx_->End(t0_[query_].get()); }
    }
    void end_timing() {
        if (!timing_) return;
        ctx_->End(t1_[query_].get());
        ctx_->End(disjoint_[query_].get());
        pending_[query_] = true;
    }

    HRESULT     hr_ = S_OK;
    std::string log_;
    int         w_ = 0, h_ = 0;
    // Declared in the order in which they must outlive each other.
    Com<ID3D11Device>        dev_;
    Com<ID3D11DeviceContext> ctx_;
    Com<IDXGISwapChain1>     swap_;
    Com<ID3D11Texture2D>          target_, map_tex_, light_tex_, ground_pal_tex_, atlas_tex_, pal_tex_, stencil_tex_, lens_tex_;
    Com<ID3D11RenderTargetView>   rtv_, lens_rtv_;
    Com<ID3D11DepthStencilView>   stencil_;
    Com<ID3D11ShaderResourceView> map_srv_, light_srv_, ground_pal_srv_, atlas_srv_, pal_srv_, lens_srv_;
    Com<ID3D11VertexShader>  ground_vs_, sprite_vs_;
    Com<ID3D11PixelShader>   ground_ps_, sprite_ps_, lens_ps_;
    Com<ID3D11InputLayout>   layout_;
    Com<ID3D11Buffer>        cb_, vb_;
    Com<ID3D11BlendState>    blend_;
    Com<ID3D11RasterizerState> raster_;
    Com<ID3D11DepthStencilState> plain_, once_;
    Com<ID3D11Query>         disjoint_[kQueries], t0_[kQueries], t1_[kQueries];
    bool                     pending_[kQueries] = {};
    bool                     timing_ = false;
    int                      query_ = 0;
};

} // namespace px
