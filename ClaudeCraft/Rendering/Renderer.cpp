#include "Renderer.h"
#include "TextureAtlas.h"
#include <d3dcompiler.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

namespace Rendering {
    Renderer::Renderer() : m_width(0), m_height(0) {}

    Renderer::~Renderer() {
        Shutdown();
    }

    bool Renderer::Initialize(HWND hwnd, int width, int height) {
        m_width = width;
        m_height = height;

        if (!CreateDeviceAndSwapChain(hwnd)) return false;
        if (!CreateRenderTargets()) return false;
        if (!CreateDepthStencil()) return false;
        if (!CreateShaders()) return false;
        if (!CreateStates()) return false;

        D3D11_VIEWPORT viewport = {};
        viewport.TopLeftX = 0;
        viewport.TopLeftY = 0;
        viewport.Width = static_cast<float>(width);
        viewport.Height = static_cast<float>(height);
        viewport.MinDepth = 0.0f;
        viewport.MaxDepth = 1.0f;
        m_context->RSSetViewports(1, &viewport);

        D3D11_BUFFER_DESC cbDesc = {};
        cbDesc.ByteWidth = sizeof(ConstantBuffer);
        cbDesc.Usage = D3D11_USAGE_DYNAMIC;
        cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

        if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr, &m_constantBuffer))) {
            return false;
        }

        m_textureAtlas = std::make_unique<TextureAtlas>();
        if (!m_textureAtlas->Initialize(m_device.Get(), "atlas.jpg")) {
            return false;
        }

        return true;
    }

    bool Renderer::CreateDeviceAndSwapChain(HWND hwnd) {
        DXGI_SWAP_CHAIN_DESC sd = {};
        sd.BufferCount = 2;
        sd.BufferDesc.Width = m_width;
        sd.BufferDesc.Height = m_height;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 60;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hwnd;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        D3D_FEATURE_LEVEL featureLevels[] = { D3D_FEATURE_LEVEL_11_0 };
        D3D_FEATURE_LEVEL featureLevel;

        HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
            0, featureLevels, 1, D3D11_SDK_VERSION, &sd, &m_swapChain, &m_device,
            &featureLevel, &m_context);

        return SUCCEEDED(hr);
    }

    bool Renderer::CreateRenderTargets() {
        ComPtr<ID3D11Texture2D> backBuffer;
        if (FAILED(m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), &backBuffer))) {
            return false;
        }

        if (FAILED(m_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &m_renderTargetView))) {
            return false;
        }

        return true;
    }

    bool Renderer::CreateDepthStencil() {
        D3D11_TEXTURE2D_DESC depthDesc = {};
        depthDesc.Width = m_width;
        depthDesc.Height = m_height;
        depthDesc.MipLevels = 1;
        depthDesc.ArraySize = 1;
        depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        depthDesc.SampleDesc.Count = 1;
        depthDesc.Usage = D3D11_USAGE_DEFAULT;
        depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

        if (FAILED(m_device->CreateTexture2D(&depthDesc, nullptr, &m_depthStencilBuffer))) {
            return false;
        }

        if (FAILED(m_device->CreateDepthStencilView(m_depthStencilBuffer.Get(), nullptr, &m_depthStencilView))) {
            return false;
        }

        m_context->OMSetRenderTargets(1, m_renderTargetView.GetAddressOf(), m_depthStencilView.Get());

        return true;
    }

    bool Renderer::CreateShaders() {
        const char* vertexShaderSource = R"(
cbuffer ConstantBuffer : register(b0) {
    float4x4 viewProjection;
    float4 cameraPosition;
};

struct VSInput {
    float3 position : POSITION;
    float3 normal : NORMAL;
    float2 texCoord : TEXCOORD;
    float ao : AO;
};

struct PSInput {
    float4 position : SV_POSITION;
    float3 worldPos : WORLDPOS;
    float3 normal : NORMAL;
    float2 texCoord : TEXCOORD;
    float ao : AO;
};

PSInput main(VSInput input) {
    PSInput output;
    output.worldPos = input.position;
    output.position = mul(float4(input.position, 1.0), viewProjection);
    output.normal = input.normal;
    output.texCoord = input.texCoord;
    output.ao = input.ao;
    return output;
}
)";

        const char* pixelShaderSource = R"(
Texture2D atlasTexture : register(t0);
SamplerState atlasSampler : register(s0);

struct PSInput {
    float4 position : SV_POSITION;
    float3 worldPos : WORLDPOS;
    float3 normal : NORMAL;
    float2 texCoord : TEXCOORD;
    float ao : AO;
};

float4 main(PSInput input) : SV_TARGET {
    float3 lightDir = normalize(float3(0.5, 1.0, 0.3));
    float ndotl = max(dot(normalize(input.normal), lightDir), 0.0);
    float ambient = 0.3;
    float lighting = ambient + ndotl * 0.7;
    
    float4 texColor = atlasTexture.Sample(atlasSampler, input.texCoord);
    
    float3 finalColor = texColor.rgb * lighting * input.ao;
    return float4(finalColor, 1.0);
}
)";

        ComPtr<ID3DBlob> vsBlob, psBlob, errorBlob;

        HRESULT hr = D3DCompile(vertexShaderSource, strlen(vertexShaderSource), nullptr, nullptr,
            nullptr, "main", "vs_5_0", 0, 0, &vsBlob, &errorBlob);
        if (FAILED(hr)) return false;

        hr = D3DCompile(pixelShaderSource, strlen(pixelShaderSource), nullptr, nullptr,
            nullptr, "main", "ps_5_0", 0, 0, &psBlob, &errorBlob);
        if (FAILED(hr)) return false;

        if (FAILED(m_device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
            nullptr, &m_vertexShader))) {
            return false;
        }

        if (FAILED(m_device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(),
            nullptr, &m_pixelShader))) {
            return false;
        }

        D3D11_INPUT_ELEMENT_DESC layout[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "AO", 0, DXGI_FORMAT_R32_FLOAT, 0, 32, D3D11_INPUT_PER_VERTEX_DATA, 0 }
        };

        if (FAILED(m_device->CreateInputLayout(layout, 4, vsBlob->GetBufferPointer(),
            vsBlob->GetBufferSize(), &m_inputLayout))) {
            return false;
        }

        return true;
    }

    bool Renderer::CreateStates() {
        D3D11_DEPTH_STENCIL_DESC dsDesc = {};
        dsDesc.DepthEnable = TRUE;
        dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        dsDesc.DepthFunc = D3D11_COMPARISON_LESS;

        if (FAILED(m_device->CreateDepthStencilState(&dsDesc, &m_depthStencilState))) {
            return false;
        }

        D3D11_RASTERIZER_DESC rsDesc = {};
        rsDesc.FillMode = D3D11_FILL_SOLID;
        rsDesc.CullMode = D3D11_CULL_BACK;
        rsDesc.FrontCounterClockwise = FALSE;
        rsDesc.DepthClipEnable = TRUE;

        if (FAILED(m_device->CreateRasterizerState(&rsDesc, &m_rasterizerState))) {
            return false;
        }

        D3D11_SAMPLER_DESC sampDesc = {};
        sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sampDesc.MinLOD = 0;
        sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

        if (FAILED(m_device->CreateSamplerState(&sampDesc, &m_samplerState))) {
            return false;
        }

        return true;
    }

    void Renderer::BeginFrame() {
        float clearColor[4] = { 0.53f, 0.81f, 0.92f, 1.0f };
        m_context->ClearRenderTargetView(m_renderTargetView.Get(), clearColor);
        m_context->ClearDepthStencilView(m_depthStencilView.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

        m_context->IASetInputLayout(m_inputLayout.Get());
        m_context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
        m_context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
        m_context->OMSetDepthStencilState(m_depthStencilState.Get(), 0);
        m_context->RSSetState(m_rasterizerState.Get());
        m_context->PSSetSamplers(0, 1, m_samplerState.GetAddressOf());

        if (m_textureAtlas && m_textureAtlas->GetSRV()) {
            ID3D11ShaderResourceView* srv = m_textureAtlas->GetSRV();
            m_context->PSSetShaderResources(0, 1, &srv);
        }
    }

    void Renderer::EndFrame() {
        m_swapChain->Present(1, 0);
    }

    void Renderer::UpdateConstantBuffer(const Math::Mat4& viewProjection, const Math::Vec3& cameraPos) {
        D3D11_MAPPED_SUBRESOURCE mappedResource;
        if (SUCCEEDED(m_context->Map(m_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource))) {
            ConstantBuffer* cb = static_cast<ConstantBuffer*>(mappedResource.pData);
            cb->viewProjection = viewProjection;
            cb->cameraPosition = Math::Vec4(cameraPos.x, cameraPos.y, cameraPos.z, 1.0f);
            m_context->Unmap(m_constantBuffer.Get(), 0);
        }

        m_context->VSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
        m_context->PSSetConstantBuffers(0, 1, m_constantBuffer.GetAddressOf());
    }

    ComPtr<ID3D11Buffer> Renderer::CreateVertexBuffer(const Vertex* vertices, size_t count) {
        D3D11_BUFFER_DESC bufferDesc = {};
        bufferDesc.ByteWidth = static_cast<UINT>(sizeof(Vertex) * count);
        bufferDesc.Usage = D3D11_USAGE_DEFAULT;
        bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = vertices;

        ComPtr<ID3D11Buffer> buffer;
        if (FAILED(m_device->CreateBuffer(&bufferDesc, &initData, &buffer))) {
            return nullptr;
        }

        return buffer;
    }

    ComPtr<ID3D11Buffer> Renderer::CreateIndexBuffer(const uint32_t* indices, size_t count) {
        D3D11_BUFFER_DESC bufferDesc = {};
        bufferDesc.ByteWidth = static_cast<UINT>(sizeof(uint32_t) * count);
        bufferDesc.Usage = D3D11_USAGE_DEFAULT;
        bufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = indices;

        ComPtr<ID3D11Buffer> buffer;
        if (FAILED(m_device->CreateBuffer(&bufferDesc, &initData, &buffer))) {
            return nullptr;
        }

        return buffer;
    }

    void Renderer::DrawIndexed(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, uint32_t indexCount) {
        UINT stride = sizeof(Vertex);
        UINT offset = 0;
        m_context->IASetVertexBuffers(0, 1, &vertexBuffer, &stride, &offset);
        m_context->IASetIndexBuffer(indexBuffer, DXGI_FORMAT_R32_UINT, 0);
        m_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        m_context->DrawIndexed(indexCount, 0, 0);
    }

    void Renderer::OnResize(int width, int height) {
        if (width == 0 || height == 0) return;

        m_width = width;
        m_height = height;

        m_context->OMSetRenderTargets(0, nullptr, nullptr);
        m_renderTargetView.Reset();
        m_depthStencilView.Reset();
        m_depthStencilBuffer.Reset();

        m_swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);

        CreateRenderTargets();
        CreateDepthStencil();

        D3D11_VIEWPORT viewport = {};
        viewport.Width = static_cast<float>(width);
        viewport.Height = static_cast<float>(height);
        viewport.MinDepth = 0.0f;
        viewport.MaxDepth = 1.0f;
        m_context->RSSetViewports(1, &viewport);
    }

    void Renderer::Shutdown() {
        if (m_textureAtlas) {
            m_textureAtlas->Shutdown();
            m_textureAtlas.reset();
        }
        if (m_context) {
            m_context->ClearState();
        }
    }
}