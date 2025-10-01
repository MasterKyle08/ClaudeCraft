#pragma once

#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <memory>
#include "../Math/MathTypes.h"

using Microsoft::WRL::ComPtr;

namespace Rendering {
    class TextureAtlas;

    struct Vertex {
        float position[3];
        float normal[3];
        float texCoord[2];
        float ao;
    };

    struct ConstantBuffer {
        Math::Mat4 viewProjection;
        Math::Vec4 cameraPosition;
    };

    class Renderer {
    private:
        ComPtr<ID3D11Device> m_device;
        ComPtr<ID3D11DeviceContext> m_context;
        ComPtr<IDXGISwapChain> m_swapChain;
        ComPtr<ID3D11RenderTargetView> m_renderTargetView;
        ComPtr<ID3D11DepthStencilView> m_depthStencilView;
        ComPtr<ID3D11Texture2D> m_depthStencilBuffer;
        ComPtr<ID3D11DepthStencilState> m_depthStencilState;
        ComPtr<ID3D11RasterizerState> m_rasterizerState;
        ComPtr<ID3D11VertexShader> m_vertexShader;
        ComPtr<ID3D11PixelShader> m_pixelShader;
        ComPtr<ID3D11InputLayout> m_inputLayout;
        ComPtr<ID3D11Buffer> m_constantBuffer;
        ComPtr<ID3D11SamplerState> m_samplerState;

        std::unique_ptr<TextureAtlas> m_textureAtlas;

        int m_width;
        int m_height;

        bool CreateDeviceAndSwapChain(HWND hwnd);
        bool CreateRenderTargets();
        bool CreateDepthStencil();
        bool CreateShaders();
        bool CreateStates();

    public:
        Renderer();
        ~Renderer();

        bool Initialize(HWND hwnd, int width, int height);
        void Shutdown();
        void OnResize(int width, int height);

        void BeginFrame();
        void EndFrame();

        void UpdateConstantBuffer(const Math::Mat4& viewProjection, const Math::Vec3& cameraPos);

        ComPtr<ID3D11Buffer> CreateVertexBuffer(const Vertex* vertices, size_t count);
        ComPtr<ID3D11Buffer> CreateIndexBuffer(const uint32_t* indices, size_t count);
        void DrawIndexed(ID3D11Buffer* vertexBuffer, ID3D11Buffer* indexBuffer, uint32_t indexCount);

        ID3D11Device* GetDevice() { return m_device.Get(); }
        ID3D11DeviceContext* GetContext() { return m_context.Get(); }
        TextureAtlas* GetTextureAtlas() { return m_textureAtlas.get(); }
    };
}