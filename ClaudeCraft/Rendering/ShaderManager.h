#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <string>
#include <unordered_map>

using Microsoft::WRL::ComPtr;

namespace Rendering {
    enum class ShaderType {
        Vertex,
        Pixel,
        Geometry,
        Compute
    };

    struct ShaderProgram {
        ComPtr<ID3D11VertexShader> vertexShader;
        ComPtr<ID3D11PixelShader> pixelShader;
        ComPtr<ID3D11GeometryShader> geometryShader;
        ComPtr<ID3D11InputLayout> inputLayout;
    };

    class ShaderManager {
    private:
        ID3D11Device* m_device;
        std::unordered_map<std::string, ShaderProgram> m_programs;

        bool CompileShader(
            const char* source,
            const char* entryPoint,
            const char* target,
            ID3DBlob** blob
        );

    public:
        ShaderManager();

        bool Initialize(ID3D11Device* device);
        void Shutdown();

        bool CreateProgram(
            const std::string& name,
            const char* vsSource,
            const char* psSource,
            const D3D11_INPUT_ELEMENT_DESC* inputLayout,
            UINT layoutCount
        );

        ShaderProgram* GetProgram(const std::string& name);
        void BindProgram(ID3D11DeviceContext* context, const std::string& name);
    };
}