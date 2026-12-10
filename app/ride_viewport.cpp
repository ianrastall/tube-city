#include "ride_viewport.hpp"
#include <QMouseEvent>

#include <QElapsedTimer>
#include <QEvent>
#include <QFutureWatcher>
#include <QImage>
#include <QPlatformSurfaceEvent>
#include <QPromise>
#include <QThreadPool>

#include <DirectXMath.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "ride_scene_vs.hpp"
#include "ride_scene_ps.hpp"
#include "ride_sky_vs.hpp"
#include "ride_sky_ps.hpp"
#include "ride_hud_ps.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>

namespace tubecity::ui {
namespace {

using Microsoft::WRL::ComPtr;
using namespace DirectX;

struct Constants {
    XMFLOAT4X4 viewProjection;
    XMFLOAT4 eyeTime, skyRight, skyUp, skyForward;
    XMFLOAT4 sunFog, ambientWindows, keyLight, haze, skyLayers, laneReflection;
};

struct Atmosphere {
    XMFLOAT4 sunFog;
    XMFLOAT4 ambientWindows;
    XMFLOAT4 keyLight;
    XMFLOAT4 haze;
};

constexpr Atmosphere atmospheres[]{
    {{-.36f, .19f, .91f, .0038f}, {.23f, .26f, .40f, .58f},
        {.79f, .40f, .21f, 1.0f}, {.36f, .19f, .19f, 1}},
    {{-.71f, .56f, .42f, .0060f}, {.28f, .48f, .54f, .32f},
        {.30f, .46f, .51f, .99f}, {.24f, .38f, .40f, 1}},
    {{.51f, .73f, .44f, .0024f}, {.32f, .49f, .63f, .10f},
        {.85f, .76f, .56f, 1.02f}, {.45f, .59f, .78f, 1}},
    {{-.52f, .51f, -.68f, .0043f}, {.045f, .065f, .18f, .82f},
        {.26f, .17f, .34f, .98f}, {.053f, .053f, .12f, 1}},
};

struct SkyBlend {
    int from, to;
    float weight;
};

SkyBlend skyBlendAt(float distance, float sectorLength)
{
    constexpr float transitionHalfWidth = 168;
    const int upcoming = std::clamp(static_cast<int>((distance + transitionHalfWidth) / sectorLength), 0, 3);
    const float boundary = static_cast<float>(upcoming) * sectorLength;
    if (upcoming > 0 && distance < boundary + transitionHalfWidth) {
        const float t = std::clamp((distance - boundary + transitionHalfWidth) / (2 * transitionHalfWidth), 0.0f, 1.0f);
        return {upcoming - 1, upcoming, t * t * (3 - 2 * t)};
    }
    return {upcoming, upcoming, 0};
}

XMFLOAT4 blend(XMFLOAT4 from, XMFLOAT4 to, float weight)
{
    XMFLOAT4 result;
    XMStoreFloat4(&result, XMVectorLerp(XMLoadFloat4(&from), XMLoadFloat4(&to), weight));
    return result;
}

using SkyImages = std::array<QImage, 4>;

SkyImages loadSkies()
{
    constexpr const char* names[]{":/sky/city-center.png", ":/sky/harbor-canal.png",
        ":/sky/skyline-gardens.png", ":/sky/market-towers.png"};
    SkyImages images;
    for (size_t index = 0; index < images.size(); ++index) {
        images[index] = QImage(QString::fromLatin1(names[index])).convertToFormat(QImage::Format_RGBA8888);
    }
    return images;
}

XMVECTOR xm(Vector3 v) { return XMVectorSet(v.x, v.y, v.z, 0); }
XMFLOAT4 components(Vector3 v, float w = 0) { return {v.x, v.y, v.z, w}; }

struct Batch {
    ComPtr<ID3D11Buffer> buffer;
    UINT count = 0;
};

struct Chunk {
    Batch opaque, glass;
};

}

struct RideViewport::Graphics {
    explicit Graphics(RideViewport& window);
    bool initialize(HWND hwnd);
    bool resize(QSize pixels);
    bool uploadImmutable(const Mesh& mesh, Batch& batch);
    bool uploadMoving(const Mesh& mesh);
    bool uploadSkies(const SkyImages& images);
    void requestChunk(const std::shared_ptr<const SceneRoute>& route, int index);
    int renderScene(const SceneRoute& route, const RideViewModel::Frame& frame, float liftDepth);
    bool renderHud(QSize logical, const SceneRoute& route, const RideViewModel::Frame& frame, const RideHud& hud);
    [[nodiscard]] LaneLabels placeLaneLabels(QSize logical) const;
    [[nodiscard]] std::optional<int> laneAt(QSize logical, QPointF point) const;
    void draw(const Batch& batch);

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain1> swap;
    ComPtr<ID3D11Texture2D> backBuffer, multisampleColor;
    ComPtr<ID3D11RenderTargetView> color, hudTarget;
    ComPtr<ID3D11DepthStencilView> depth;
    ComPtr<ID3D11VertexShader> sceneVs, skyVs;
    ComPtr<ID3D11PixelShader> scenePs, skyPs, hudPs;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11RasterizerState> rasterizer;
    ComPtr<ID3D11DepthStencilState> noDepth, readDepth;
    ComPtr<ID3D11BlendState> alphaBlend, hudBlend;
    ComPtr<ID3D11Buffer> constants;
    ComPtr<ID3D11ShaderResourceView> skyTexture;
    ComPtr<ID3D11Texture2D> hudImage;
    ComPtr<ID3D11ShaderResourceView> hudTexture;
    ComPtr<ID3D11SamplerState> skySampler;
    Batch moving;
    Mesh livePills;
    std::ptrdiff_t firstLivePill = -1;
    int livePillChunk = -1;
    quint32 livePillMask = 0;
    float drawnDeckDepth = -1;
    UINT movingCapacity = 0;
    QSize size;
    QSize hudRaster, hudLogical;
    QImage hudOverlay;
    QRegion previousHudCoverage;
    RideHud lastHud;
    LaneLabels laneLabels;
    RideViewModel::Frame hudFrame;
    TubePose cameraPose{};
    Vector3 cameraOffset{}, rayRight{}, rayUp{}, rayForward{};
    bool cameraReady = false;
    QString adapterName;
    bool software = false;
    bool uploadFailed = false;
    DXGI_SAMPLE_DESC samples{1, 0};
    std::map<int, Chunk> chunks;
    int pending = -1;
    QThreadPool meshWorker;
    QFutureWatcher<SceneChunk> ready;
    QFutureWatcher<SkyImages> skiesReady;
};

RideViewport::Graphics::Graphics(RideViewport& window)
{
    meshWorker.setMaxThreadCount(1);
    QObject::connect(&skiesReady, &QFutureWatcher<SkyImages>::finished, &window, [this, &window] {
        if (!uploadSkies(skiesReady.future().takeResult())) {
            qWarning("Tube City could not load its district sky textures.");
        }
        window.scheduleFrame();
    });
    QObject::connect(&ready, &QFutureWatcher<SceneChunk>::finished, &window, [this, &window] {
        const auto mesh = ready.future().takeResult();
        Chunk chunk;
        if (uploadImmutable(mesh.opaque, chunk.opaque) && uploadImmutable(mesh.glass, chunk.glass)) {
            chunks.emplace(pending, std::move(chunk));
        } else {
            uploadFailed = true;
        }
        pending = -1;
        window.scheduleFrame();
    });
}

bool RideViewport::Graphics::initialize(HWND hwnd)
{
    constexpr D3D_FEATURE_LEVEL levels[]{D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
    const auto create = [&](D3D_DRIVER_TYPE driver) {
        return D3D11CreateDevice(nullptr, driver, nullptr, 0, levels, static_cast<UINT>(std::size(levels)),
            D3D11_SDK_VERSION, device.ReleaseAndGetAddressOf(), nullptr, context.ReleaseAndGetAddressOf());
    };
    software = qEnvironmentVariableIntValue("TUBECITY_SOFTWARE_RENDERER") != 0;
    if (software || FAILED(create(D3D_DRIVER_TYPE_HARDWARE))) {
        software = true;
        if (FAILED(create(D3D_DRIVER_TYPE_WARP))) {
            return false;
        }
    }
    if (!software) {
        UINT colorQuality = 0;
        UINT depthQuality = 0;
        if (SUCCEEDED(device->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM, 4, &colorQuality))
            && SUCCEEDED(device->CheckMultisampleQualityLevels(DXGI_FORMAT_D24_UNORM_S8_UINT, 4, &depthQuality))
            && colorQuality && depthQuality) {
            samples.Count = 4;
        }
    }

    ComPtr<IDXGIDevice> dxgi;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    if (FAILED(device.As(&dxgi)) || FAILED(dxgi->GetAdapter(&adapter))
        || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) {
        return false;
    }
    DXGI_ADAPTER_DESC description{};
    if (SUCCEEDED(adapter->GetDesc(&description))) {
        adapterName = QString::fromWCharArray(description.Description);
    }
    DXGI_SWAP_CHAIN_DESC1 swapDesc{};
    swapDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapDesc.SampleDesc.Count = 1;
    swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapDesc.BufferCount = 2;
    swapDesc.Scaling = DXGI_SCALING_STRETCH;
    swapDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if (FAILED(factory->CreateSwapChainForHwnd(device.Get(), hwnd, &swapDesc, nullptr, nullptr, &swap))) {
        return false;
    }
    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);

    const D3D11_INPUT_ELEMENT_DESC elements[]{
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 40, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R32_UINT, 0, 48, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    if (FAILED(device->CreateVertexShader(ride_scene_vs, sizeof(ride_scene_vs), nullptr, &sceneVs))
        || FAILED(device->CreatePixelShader(ride_scene_ps, sizeof(ride_scene_ps), nullptr, &scenePs))
        || FAILED(device->CreateVertexShader(ride_sky_vs, sizeof(ride_sky_vs), nullptr, &skyVs))
        || FAILED(device->CreatePixelShader(ride_sky_ps, sizeof(ride_sky_ps), nullptr, &skyPs))
        || FAILED(device->CreatePixelShader(ride_hud_ps, sizeof(ride_hud_ps), nullptr, &hudPs))
        || FAILED(device->CreateInputLayout(elements, static_cast<UINT>(std::size(elements)),
            ride_scene_vs, sizeof(ride_scene_vs), &layout))) {
        return false;
    }

    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
    sampler.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampler.ComparisonFunc = D3D11_COMPARISON_NEVER;
    if (FAILED(device->CreateSamplerState(&sampler, &skySampler))) {
        return false;
    }
    D3D11_BUFFER_DESC uniform{};
    uniform.ByteWidth = sizeof(Constants);
    uniform.Usage = D3D11_USAGE_DEFAULT;
    uniform.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    D3D11_RASTERIZER_DESC raster{};
    raster.FillMode = D3D11_FILL_SOLID;
    raster.CullMode = D3D11_CULL_NONE;
    raster.DepthClipEnable = TRUE;
    raster.MultisampleEnable = samples.Count > 1;
    CD3D11_DEPTH_STENCIL_DESC skyDepth(D3D11_DEFAULT);
    skyDepth.DepthEnable = FALSE;
    CD3D11_DEPTH_STENCIL_DESC glassDepth(D3D11_DEFAULT);
    glassDepth.DepthEnable = TRUE;
    glassDepth.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    glassDepth.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    D3D11_BLEND_DESC blend{};
    auto& channel = blend.RenderTarget[0];
    channel.BlendEnable = TRUE;
    channel.SrcBlend = D3D11_BLEND_SRC_ALPHA;
    channel.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    channel.BlendOp = D3D11_BLEND_OP_ADD;
    channel.SrcBlendAlpha = D3D11_BLEND_ONE;
    channel.DestBlendAlpha = D3D11_BLEND_ZERO;
    channel.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    channel.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(device->CreateBlendState(&blend, &alphaBlend))) {
        return false;
    }
    channel.SrcBlend = D3D11_BLEND_ONE;
    const bool created = SUCCEEDED(device->CreateBuffer(&uniform, nullptr, &constants))
        && SUCCEEDED(device->CreateRasterizerState(&raster, &rasterizer))
        && SUCCEEDED(device->CreateDepthStencilState(&skyDepth, &noDepth))
        && SUCCEEDED(device->CreateDepthStencilState(&glassDepth, &readDepth))
        && SUCCEEDED(device->CreateBlendState(&blend, &hudBlend));
    if (created) {
        QPromise<SkyImages> promise;
        skiesReady.setFuture(promise.future());
        QThreadPool::globalInstance()->start([promise = std::move(promise)]() mutable {
            promise.start();
            promise.addResult(loadSkies());
            promise.finish();
        });
    }
    return created;
}

bool RideViewport::Graphics::uploadSkies(const SkyImages& images)
{
    const auto dimensions = images.front().size();
    if (dimensions.isEmpty() || std::ranges::any_of(images,
            [dimensions](const QImage& image) { return image.size() != dimensions; })) {
        return false;
    }
    std::array<D3D11_SUBRESOURCE_DATA, 4> pixels{};
    for (size_t index = 0; index < pixels.size(); ++index) {
        pixels[index].pSysMem = images[index].constBits();
        pixels[index].SysMemPitch = static_cast<UINT>(images[index].bytesPerLine());
    }
    D3D11_TEXTURE2D_DESC texture{};
    texture.Width = static_cast<UINT>(dimensions.width());
    texture.Height = static_cast<UINT>(dimensions.height());
    texture.MipLevels = 1;
    texture.ArraySize = static_cast<UINT>(images.size());
    texture.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    texture.SampleDesc.Count = 1;
    texture.Usage = D3D11_USAGE_IMMUTABLE;
    texture.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    ComPtr<ID3D11Texture2D> array;
    return SUCCEEDED(device->CreateTexture2D(&texture, pixels.data(), &array))
        && SUCCEEDED(device->CreateShaderResourceView(array.Get(), nullptr, &skyTexture));
}

bool RideViewport::Graphics::resize(QSize pixels)
{
    const double limit = software ? 960.0 * 540.0 : 2560.0 * 1440.0;
    const double scale = std::min(1.0, std::sqrt(limit / (static_cast<double>(pixels.width()) * pixels.height())));
    const QSize target = pixels * scale;
    if (target == size && color && depth) {
        return true;
    }
    context->OMSetRenderTargets(0, nullptr, nullptr);
    color.Reset();
    hudTarget.Reset();
    depth.Reset();
    backBuffer.Reset();
    multisampleColor.Reset();
    const auto width = static_cast<UINT>(std::max(1, target.width()));
    const auto height = static_cast<UINT>(std::max(1, target.height()));
    if (FAILED(swap->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0))
        || FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&backBuffer)))) {
        return false;
    }
    D3D11_TEXTURE2D_DESC texture{};
    texture.Width = width;
    texture.Height = height;
    texture.MipLevels = 1;
    texture.ArraySize = 1;
    texture.SampleDesc = samples;
    ID3D11Texture2D* targetTexture = backBuffer.Get();
    if (samples.Count > 1) {
        texture.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        texture.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(device->CreateTexture2D(&texture, nullptr, &multisampleColor))) {
            return false;
        }
        targetTexture = multisampleColor.Get();
    }
    if (FAILED(device->CreateRenderTargetView(targetTexture, nullptr, &color))
        || FAILED(device->CreateRenderTargetView(backBuffer.Get(), nullptr, &hudTarget))) {
        return false;
    }
    texture.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    texture.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    ComPtr<ID3D11Texture2D> buffer;
    if (FAILED(device->CreateTexture2D(&texture, nullptr, &buffer))
        || FAILED(device->CreateDepthStencilView(buffer.Get(), nullptr, &depth))) {
        return false;
    }
    size = target;
    return true;
}

bool RideViewport::Graphics::uploadImmutable(const Mesh& mesh, Batch& batch)
{
    if (mesh.empty()) {
        return true;
    }
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = static_cast<UINT>(mesh.size() * sizeof(Vertex));
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA data{};
    data.pSysMem = mesh.data();
    batch.count = static_cast<UINT>(mesh.size());
    return SUCCEEDED(device->CreateBuffer(&desc, &data, &batch.buffer));
}

bool RideViewport::Graphics::uploadMoving(const Mesh& mesh)
{
    moving.count = static_cast<UINT>(mesh.size());
    if (moving.count == 0) {
        return true;
    }
    if (moving.count > movingCapacity) {
        D3D11_BUFFER_DESC desc{};
        const auto capacity = std::max(4096u, moving.count * 2);
        desc.ByteWidth = capacity * sizeof(Vertex);
        desc.Usage = D3D11_USAGE_DYNAMIC;
        desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if (FAILED(device->CreateBuffer(&desc, nullptr, moving.buffer.ReleaseAndGetAddressOf()))) {
            return false;
        }
        movingCapacity = capacity;
    }
    D3D11_MAPPED_SUBRESOURCE data{};
    if (FAILED(context->Map(moving.buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &data))) {
        return false;
    }
    std::memcpy(data.pData, mesh.data(), mesh.size() * sizeof(Vertex));
    context->Unmap(moving.buffer.Get(), 0);
    return true;
}

void RideViewport::Graphics::requestChunk(const std::shared_ptr<const SceneRoute>& route, int index)
{
    pending = index;
    QPromise<SceneChunk> promise;
    ready.setFuture(promise.future());
    meshWorker.start([promise = std::move(promise), route, index]() mutable {
        promise.start();
        promise.addResult(buildSceneChunk(*route, index));
        promise.finish();
    });
}

void RideViewport::Graphics::draw(const Batch& batch)
{
    if (batch.count == 0) {
        return;
    }
    constexpr UINT stride = sizeof(Vertex);
    constexpr UINT offset = 0;
    context->IASetVertexBuffers(0, 1, batch.buffer.GetAddressOf(), &stride, &offset);
    context->Draw(batch.count, 0);
}

int RideViewport::Graphics::renderScene(const SceneRoute& route, const RideViewModel::Frame& frame, float liftDepth)
{
    const float distance = static_cast<float>(frame.distance);
    const float terminalAlign = std::clamp((distance - route.terminal) / 43, 0.0f, 1.0f);
    const float angle = std::remainder(static_cast<float>(frame.roll), 8.0f) * laneAngle
        * (1 - terminalAlign * terminalAlign * (3 - 2 * terminalAlign));
    const auto here = tubePose(route, distance, frame.branch);
    const auto ahead = tubePose(route, distance + 28.0f, frame.branch);
    constexpr float cameraRadius = 2.06f;
    const Vector3 descent{0, liftDepth, 0};
    const auto rideEye = here.at(angle, cameraRadius);
    const auto eye = rideEye - descent;
    const auto target = ahead.at(angle, cameraRadius) - descent;
    const auto forward = unit(target - eye);
    const auto right = unit(cross(here.center - rideEye, forward));
    const auto up = unit(cross(forward, right));
    const auto aspect = static_cast<float>(size.width()) / static_cast<float>(size.height());
    const float fov = 1.05f + 0.09f * std::clamp((static_cast<float>(frame.speed) - 28) / 112, 0.0f, 1.0f);
    const float spread = std::tan(fov * 0.5f);
    cameraPose = here;
    cameraOffset = eye - here.center;
    rayRight = right * (spread * aspect);
    rayUp = up * spread;
    rayForward = forward;
    cameraReady = true;
    const float end = software ? 410.0f : 590.0f;
    Constants data{};
    XMStoreFloat4x4(&data.viewProjection,
        XMMatrixLookAtLH(xm(eye), xm(target), xm(up)) * XMMatrixPerspectiveFovLH(fov, aspect, 0.08f, end));
    data.eyeTime = components(eye, static_cast<float>(frame.time));
    data.skyRight = components(rayRight);
    data.skyUp = components(rayUp);
    data.skyForward = components(forward);
    const auto sky = skyBlendAt(distance, route.sectorLength());
    const auto& from = atmospheres[sky.from];
    const auto& to = atmospheres[sky.to];
    data.sunFog = blend(from.sunFog, to.sunFog, sky.weight);
    data.ambientWindows = blend(from.ambientWindows, to.ambientWindows, sky.weight);
    data.keyLight = blend(from.keyLight, to.keyLight, sky.weight);
    data.haze = blend(from.haze, to.haze, sky.weight);
    data.skyLayers = {static_cast<float>(sky.from), static_cast<float>(sky.to), sky.weight,
        skyTexture ? (software ? 2.0f : 1.0f) : 0.0f};
    const bool onBranch = frame.junction < route.junctions.size()
        && distance >= route.junctions[frame.junction].split;
    const auto current = destinationTint(destinationAt(onBranch ? frame.junction
        : (frame.junction ? frame.junction - 1 : 0), onBranch ? frame.branch : 0));
    auto reflection = current;
    if (!onBranch && frame.junction < route.junctions.size()) {
        const auto planned = destinationTint(destinationAt(frame.junction, route.laneBranches[frame.lane]));
        const float blendToLane = std::clamp((laneTintApproach - (route.junctions[frame.junction].split - distance))
            / (laneTintApproach - 450), 0.0f, 1.0f);
        for (int i = 0; i < 3; ++i) {
            reflection[i] = std::lerp(current[i], planned[i], blendToLane);
        }
    }
    data.laneReflection = {reflection[0], reflection[1], reflection[2], onBranch ? .15f : .09f};
    context->UpdateSubresource(constants.Get(), 0, nullptr, &data, 0, 0);
    context->VSSetConstantBuffers(0, 1, constants.GetAddressOf());
    context->PSSetConstantBuffers(0, 1, constants.GetAddressOf());
    context->PSSetShaderResources(0, 1, skyTexture.GetAddressOf());
    context->PSSetSamplers(0, 1, skySampler.GetAddressOf());

    const D3D11_VIEWPORT viewport{0, 0, static_cast<float>(size.width()), static_cast<float>(size.height()), 0, 1};
    context->RSSetViewports(1, &viewport);
    context->RSSetState(rasterizer.Get());
    context->OMSetRenderTargets(1, color.GetAddressOf(), depth.Get());
    context->ClearDepthStencilView(depth.Get(), D3D11_CLEAR_DEPTH, 1, 0);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->OMSetBlendState(nullptr, nullptr, 0xffffffff);
    context->OMSetDepthStencilState(noDepth.Get(), 0);
    context->IASetInputLayout(nullptr);
    context->VSSetShader(skyVs.Get(), nullptr, 0);
    context->PSSetShader(skyPs.Get(), nullptr, 0);
    context->Draw(3, 0);

    context->OMSetDepthStencilState(nullptr, 0);
    context->IASetInputLayout(layout.Get());
    context->VSSetShader(sceneVs.Get(), nullptr, 0);
    context->PSSetShader(scenePs.Get(), nullptr, 0);
    int vertices = 0;
    for (const auto& [index, chunk] : chunks) {
        draw(chunk.opaque);
        vertices += static_cast<int>(chunk.opaque.count);
    }

    const auto first = std::lower_bound(route.pills.begin(), route.pills.end(), distance,
        [](const ScenePill& pill, float position) { return pill.distance < position; });
    const int pillChunk = static_cast<int>(distance) / chunkLength;
    const auto firstIndex = first - route.pills.begin();
    const float deckDepth = distance >= route.stop - end ? liftDepth : -1;
    if (firstIndex != firstLivePill || pillChunk != livePillChunk || frame.availablePills != livePillMask
        || deckDepth != drawnDeckDepth) {
        livePills.clear();
        const auto guideFrom = static_cast<float>(pillChunk * chunkLength) - 10;
        const auto guideTo = guideFrom + chunkLength + 10 + end;
        for (auto it = first; it != route.pills.end() && it->distance <= guideTo + pillGuideLead; ++it) {
            if (frame.pillAvailable(it->kind)) {
                appendPillGeometry(livePills, route, *it, guideFrom, guideTo);
            }
        }
        if (deckDepth >= 0) {
            appendTerminalDeck(livePills, route, deckDepth);
        }
        if (!uploadMoving(livePills)) {
            return -1;
        }
        firstLivePill = firstIndex;
        livePillChunk = pillChunk;
        livePillMask = frame.availablePills;
        drawnDeckDepth = deckDepth;
    }
    draw(moving);
    vertices += static_cast<int>(moving.count);

    context->OMSetDepthStencilState(readDepth.Get(), 0);
    context->OMSetBlendState(alphaBlend.Get(), nullptr, 0xffffffff);
    for (auto it = chunks.rbegin(); it != chunks.rend(); ++it) {
        draw(it->second.glass);
        vertices += static_cast<int>(it->second.glass.count);
    }
    return vertices;
}

bool RideViewport::Graphics::renderHud(QSize logical, const SceneRoute& route,
    const RideViewModel::Frame& frame, const RideHud& hud)
{
    constexpr double pixelBudget = 1920.0 * 1080;
    const auto scale = std::min(1.0, std::sqrt(pixelBudget / (static_cast<double>(size.width()) * size.height())));
    const auto raster = size * scale;
    const bool resize = raster != hudRaster;
    if (resize) {
        hudImage.Reset();
        hudTexture.Reset();
        const auto desc = CD3D11_TEXTURE2D_DESC(DXGI_FORMAT_R8G8B8A8_UNORM,
            static_cast<UINT>(raster.width()), static_cast<UINT>(raster.height()), 1, 1);
        if (FAILED(device->CreateTexture2D(&desc, nullptr, &hudImage))
            || FAILED(device->CreateShaderResourceView(hudImage.Get(), nullptr, &hudTexture))) {
            return false;
        }
        hudOverlay = QImage(raster, QImage::Format_RGBA8888_Premultiplied);
        if (hudOverlay.isNull()) {
            return false;
        }
        hudRaster = raster;
    }
    if (resize || logical != hudLogical || hud != lastHud || std::abs(frame.roll - hudFrame.roll) > .008
        || frame.lane != hudFrame.lane
        || frame.junction != hudFrame.junction || frame.branch != hudFrame.branch
        || frame.availablePills != hudFrame.availablePills
        || std::abs(frame.distance - hudFrame.distance) >= 4.0) {
        laneLabels = placeLaneLabels(logical);
        const auto coverage = paintRideHud(hudOverlay, logical, route, frame, hud, laneLabels);
        const auto dirty = resize ? QRegion(hudOverlay.rect()) : coverage.united(previousHudCoverage);
        for (const QRect& area : dirty) {
            const D3D11_BOX box{static_cast<UINT>(area.left()), static_cast<UINT>(area.top()), 0,
                static_cast<UINT>(area.right() + 1), static_cast<UINT>(area.bottom() + 1), 1};
            context->UpdateSubresource(hudImage.Get(), 0, &box,
                hudOverlay.constScanLine(area.y()) + 4 * area.x(), static_cast<UINT>(hudOverlay.bytesPerLine()), 0);
        }
        previousHudCoverage = coverage;
        hudLogical = logical;
        hudFrame = frame;
        lastHud = hud;
    }
    context->OMSetRenderTargets(1, hudTarget.GetAddressOf(), nullptr);
    context->OMSetDepthStencilState(noDepth.Get(), 0);
    context->OMSetBlendState(hudBlend.Get(), nullptr, 0xffffffff);
    context->IASetInputLayout(nullptr);
    context->VSSetShader(skyVs.Get(), nullptr, 0);
    context->PSSetShader(hudPs.Get(), nullptr, 0);
    context->PSSetShaderResources(1, 1, hudTexture.GetAddressOf());
    context->Draw(3, 0);
    ID3D11ShaderResourceView* empty = nullptr;
    context->PSSetShaderResources(1, 1, &empty);
    return true;
}

LaneLabels RideViewport::Graphics::placeLaneLabels(QSize logical) const
{
    const auto dot = [](Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
    const auto cameraRight = rayRight * (1 / dot(rayRight, rayRight));
    const auto cameraUp = rayUp * (1 / dot(rayUp, rayUp));
    const QRectF safe = QRectF(QPointF{}, logical).adjusted(27, 89, -27, -24);
    LaneLabels labels;
    labels.fill({-100, -100});
    for (int lane = 0; lane < static_cast<int>(labels.size()); ++lane) {
        const auto panel = cameraPose.at(static_cast<float>(lane) * laneAngle, tubeRadius) - cameraPose.center;
        for (float distance = .5f; distance < 45; distance += .26f) {
            const auto relative = panel - cameraOffset + cameraPose.forward * distance;
            const auto cameraDepth = dot(relative, rayForward);
            if (cameraDepth <= 0) {
                continue;
            }
            const QPointF point((1 + dot(relative, cameraRight) / cameraDepth) * logical.width() * .5,
                (1 - dot(relative, cameraUp) / cameraDepth) * logical.height() * .5);
            if (safe.contains(point) && !hudCovers(logical, point + QPointF(14, -14))) {
                labels[lane] = point;
                break;
            }
        }
    }
    return labels;
}

std::optional<int> RideViewport::Graphics::laneAt(QSize logical, QPointF point) const
{
    if (!cameraReady) {
        return std::nullopt;
    }
    const auto dot = [](Vector3 a, Vector3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
    const auto ray = rayForward + rayRight * static_cast<float>(2 * point.x() / logical.width() - 1)
        + rayUp * static_cast<float>(1 - 2 * point.y() / logical.height());
    const float x = dot(cameraOffset, cameraPose.right);
    const float y = dot(cameraOffset, cameraPose.up);
    const float dx = dot(ray, cameraPose.right);
    const float dy = dot(ray, cameraPose.up);
    const float a = dx * dx + dy * dy;
    if (a < .0001f) {
        return std::nullopt;
    }
    const float b = x * dx + y * dy;
    const float c = x * x + y * y - tubeRadius * tubeRadius;
    const float hit = (std::sqrt(b * b - a * c) - b) / a;
    if (hit > 58) {
        return std::nullopt;
    }
    const float angle = std::atan2(x + hit * dx, -(y + hit * dy));
    return (static_cast<int>(std::lround(angle / laneAngle)) + 8) % 8;
}

RideViewport::RideViewport(std::shared_ptr<const SceneRoute> route)
    : route_(std::move(route))
{
    setFlag(Qt::WindowDoesNotAcceptFocus);
}

RideViewport::~RideViewport() = default;

QString RideViewport::rendererName() const
{
    return graphics_ ? graphics_->adapterName : QString{};
}

QSize RideViewport::renderingSize() const
{
    return graphics_ ? graphics_->size : QSize{};
}

bool RideViewport::hasSkyTextures() const
{
    return graphics_ && graphics_->skyTexture.Get();
}

std::optional<LaneLabels> RideViewport::renderedLaneLabels() const
{
    return graphics_ && graphics_->hudTexture ? std::optional(graphics_->laneLabels) : std::nullopt;
}

void RideViewport::setFrame(const RideViewModel::Frame& frame, RideHud hud)
{
    frame_ = frame;
    hud_ = std::move(hud);
    scheduleFrame();
}

void RideViewport::setLiftDepth(float meters)
{
    liftDepth_ = meters;
    scheduleFrame();
}

void RideViewport::scheduleFrame()
{
    if (!isExposed() || failed_ || frameQueued_) {
        return;
    }
    frameQueued_ = true;
    // RidePage already schedules the simulation. Coalesce repaint requests until
    // that event has returned instead of scheduling a second frame timer.
    QMetaObject::invokeMethod(this, [this] {
        frameQueued_ = false;
        render();
    }, Qt::QueuedConnection);
}

bool RideViewport::event(QEvent* event)
{
    if (event->type() == QEvent::UpdateRequest) {
        render();
        return true;
    }
    if (event->type() == QEvent::PlatformSurface
        && static_cast<QPlatformSurfaceEvent*>(event)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed) {
        graphics_.reset();
    }
    return QWindow::event(event);
}

void RideViewport::exposeEvent(QExposeEvent*)
{
    scheduleFrame();
}

void RideViewport::resizeEvent(QResizeEvent*)
{
    scheduleFrame();
}

void RideViewport::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && frame_.distance < route_->terminal) {
        auto lane = graphics_ ? hudLaneAt(graphics_->laneLabels, event->position()) : std::nullopt;
        if (!lane && graphics_ && !hudCovers(size(), event->position())) {
            lane = graphics_->laneAt(size(), event->position());
        }
        if (lane) {
            emit laneRequested(*lane);
            event->accept();
            return;
        }
    }
    QWindow::mousePressEvent(event);
}

void RideViewport::render()
{
    if (!isExposed() || failed_ || size().isEmpty()) {
        return;
    }
    QElapsedTimer timer;
    timer.start();
    const auto fail = [this] {
        failed_ = true;
        emit renderingFailed(tr("The 3D view could not be rendered. Restart Tube City to retry."));
    };
    if (!graphics_) {
        graphics_ = std::make_unique<Graphics>(*this);
        if (!graphics_->initialize(reinterpret_cast<HWND>(winId()))) {
            fail();
            return;
        }
    }
    if (graphics_->uploadFailed || !graphics_->resize(size() * devicePixelRatio())) {
        fail();
        return;
    }

    const int active = static_cast<int>(frame_.distance) / chunkLength;
    const int first = std::max(0, active - 1);
    const int last = std::min(active + (graphics_->software ? 3 : 4),
        static_cast<int>(route_->length - 1) / chunkLength);
    std::erase_if(graphics_->chunks, [first, last](const auto& pair) {
        return pair.first < first || pair.first > last;
    });
    if (graphics_->pending == -1) {
        for (int index = active; index <= last; ++index) {
            if (!graphics_->chunks.contains(index)) {
                graphics_->requestChunk(route_, index);
                break;
            }
        }
        if (graphics_->pending == -1 && !graphics_->chunks.contains(first)) {
            graphics_->requestChunk(route_, first);
        }
    }
    const int vertices = graphics_->renderScene(*route_, frame_, liftDepth_);
    if (vertices < 0) {
        fail();
        return;
    }
    if (graphics_->multisampleColor) {
        graphics_->context->OMSetRenderTargets(0, nullptr, nullptr);
        graphics_->context->ResolveSubresource(graphics_->backBuffer.Get(), 0,
            graphics_->multisampleColor.Get(), 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    }
    if (!graphics_->renderHud(size(), *route_, frame_, hud_)) {
        fail();
        return;
    }
    const HRESULT result = graphics_->swap->Present(0, DXGI_PRESENT_DO_NOT_WAIT);
    if (result == S_OK) {
        emit framePresented(static_cast<double>(timer.nsecsElapsed()) / 1e6, vertices);
    } else if (FAILED(result) && result != DXGI_ERROR_WAS_STILL_DRAWING) {
        fail();
    }
}

}
