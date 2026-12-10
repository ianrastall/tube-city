#include "ride_viewport.hpp"

#include <QElapsedTimer>
#include <QEvent>
#include <QFutureWatcher>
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
};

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
    void requestChunk(const std::shared_ptr<const SceneRoute>& route, int index);
    int renderScene(const SceneRoute& route, const RideViewModel::Frame& frame);
    void draw(const Batch& batch);

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain1> swap;
    ComPtr<ID3D11Texture2D> backBuffer, multisampleColor;
    ComPtr<ID3D11RenderTargetView> color;
    ComPtr<ID3D11DepthStencilView> depth;
    ComPtr<ID3D11VertexShader> sceneVs, skyVs;
    ComPtr<ID3D11PixelShader> scenePs, skyPs;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11RasterizerState> rasterizer;
    ComPtr<ID3D11DepthStencilState> noDepth, readDepth;
    ComPtr<ID3D11BlendState> alphaBlend;
    ComPtr<ID3D11Buffer> constants;
    Batch moving;
    UINT movingCapacity = 0;
    QSize size;
    QString adapterName;
    bool software = false;
    bool uploadFailed = false;
    DXGI_SAMPLE_DESC samples{1, 0};
    std::map<int, Chunk> chunks;
    int pending = -1;
    QThreadPool meshWorker;
    QFutureWatcher<SceneChunk> ready;
};

RideViewport::Graphics::Graphics(RideViewport& window)
{
    meshWorker.setMaxThreadCount(1);
    QObject::connect(&ready, &QFutureWatcher<SceneChunk>::finished, &window, [this, &window] {
        const auto mesh = ready.future().takeResult();
        Chunk chunk;
        if (uploadImmutable(mesh.opaque, chunk.opaque) && uploadImmutable(mesh.glass, chunk.glass)) {
            chunks.emplace(pending, std::move(chunk));
        } else {
            uploadFailed = true;
        }
        pending = -1;
        window.requestUpdate();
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
        || FAILED(device->CreateInputLayout(elements, static_cast<UINT>(std::size(elements)),
            ride_scene_vs, sizeof(ride_scene_vs), &layout))) {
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
    return SUCCEEDED(device->CreateBuffer(&uniform, nullptr, &constants))
        && SUCCEEDED(device->CreateRasterizerState(&raster, &rasterizer))
        && SUCCEEDED(device->CreateDepthStencilState(&skyDepth, &noDepth))
        && SUCCEEDED(device->CreateDepthStencilState(&glassDepth, &readDepth))
        && SUCCEEDED(device->CreateBlendState(&blend, &alphaBlend));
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
    if (FAILED(device->CreateRenderTargetView(targetTexture, nullptr, &color))) {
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

int RideViewport::Graphics::renderScene(const SceneRoute& route, const RideViewModel::Frame& frame)
{
    const float distance = static_cast<float>(frame.distance);
    const float angle = static_cast<float>(frame.roll) * laneAngle;
    const auto here = tubePose(route, distance, frame.branch);
    const auto behind = tubePose(route, distance - 3.3f, frame.branch);
    const auto ahead = tubePose(route, distance + 23.0f, frame.branch);
    const auto eye = behind.at(angle, 0.70f);
    const auto target = ahead.at(angle, 1.32f);
    const auto forward = unit(target - eye);
    const auto desiredUp = unit(here.center - here.at(angle, 1));
    const auto right = unit(cross(desiredUp, forward));
    const auto up = unit(cross(forward, right));
    const auto aspect = static_cast<float>(size.width()) / static_cast<float>(size.height());
    const float fov = 1.05f + 0.09f * std::clamp((static_cast<float>(frame.speed) - 28) / 56, 0.0f, 1.0f);
    const float spread = std::tan(fov * 0.5f);
    const float end = software ? 410.0f : 590.0f;
    Constants data{};
    XMStoreFloat4x4(&data.viewProjection,
        XMMatrixLookAtLH(xm(eye), xm(target), xm(up)) * XMMatrixPerspectiveFovLH(fov, aspect, 0.08f, end));
    data.eyeTime = components(eye, static_cast<float>(frame.time));
    data.skyRight = components(right * (spread * aspect));
    data.skyUp = components(up * spread);
    data.skyForward = components(forward);
    context->UpdateSubresource(constants.Get(), 0, nullptr, &data, 0, 0);
    context->VSSetConstantBuffers(0, 1, constants.GetAddressOf());
    context->PSSetConstantBuffers(0, 1, constants.GetAddressOf());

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

    auto live = buildCraft(here, static_cast<float>(frame.roll));
    const auto first = std::lower_bound(route.pills.begin(), route.pills.end(), distance,
        [](const ScenePill& pill, float position) { return pill.distance < position; });
    for (auto it = first; it != route.pills.end() && it->distance < distance + end; ++it) {
        appendPillMesh(live, route, *it);
    }
    if (!uploadMoving(live)) {
        return -1;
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

void RideViewport::setFrame(const RideViewModel::Frame& frame)
{
    frame_ = frame;
    if (isExposed()) {
        requestUpdate();
    }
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
    if (isExposed()) {
        requestUpdate();
    }
}

void RideViewport::resizeEvent(QResizeEvent*)
{
    if (isExposed()) {
        requestUpdate();
    }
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
        emit renderingFailed(tr("The 3D view could not be rendered. Return to the map or restart Tube City to retry."));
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
    const int vertices = graphics_->renderScene(*route_, frame_);
    if (vertices < 0) {
        fail();
        return;
    }
    if (graphics_->multisampleColor) {
        graphics_->context->OMSetRenderTargets(0, nullptr, nullptr);
        graphics_->context->ResolveSubresource(graphics_->backBuffer.Get(), 0,
            graphics_->multisampleColor.Get(), 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    }
    const HRESULT result = graphics_->swap->Present(0, DXGI_PRESENT_DO_NOT_WAIT);
    if (result == S_OK) {
        emit framePresented(static_cast<double>(timer.nsecsElapsed()) / 1e6, vertices);
    } else if (FAILED(result) && result != DXGI_ERROR_WAS_STILL_DRAWING) {
        fail();
    }
}

}
