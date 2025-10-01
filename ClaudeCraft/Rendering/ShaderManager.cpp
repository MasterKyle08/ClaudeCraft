#include "ShaderManager.h"
#include <d3dcompiler.h>

namespace Rendering {
    ShaderManager::ShaderManager() : m_device(nullptr) {}

    bool ShaderManager::Initialize(ID3D11Device* device) {
        m_device = device;
        return true;
    }

    void ShaderManager::Shutdown() {
        m_programs.clear();
        m_device = nullptr;
    }

    bool ShaderManager::CompileShader(
        const char* source,
        const char* entryPoint,
        const char* target,
        ID3DBlob** blob
    ) {
        ComPtr<ID3DBlob> errorBlob;

        HRESULT hr = D3DCompile(
            source,
            strlen(source),
            nullptr,
            nullptr,
            nullptr,
            entryPoint,
            target,
            D3DCOMPILE_OPTIMIZATION_LEVEL3,
            0,
            blob,
            &errorBlob
        );

        if (FAILED(hr)) {
            if (errorBlob) {
                OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            }
            return false;
        }

        return true;
    }

    bool ShaderManager::CreateProgram(
        const std::string& name,
        const char* vsSource,
        const char* psSource,
        const D3D11_INPUT_ELEMENT_DESC* inputLayout,
        UINT layoutCount
    ) {
        ShaderProgram program;

        ComPtr<ID3DBlob> vsBlob, psBlob;

        if (!CompileShader(vsSource, "main", "vs_5_0", &vsBlob)) {
            return false;
        }

        if (!CompileShader(psSource, "main", "ps_5_0", &psBlob)) {
            return false;
        }

        if (FAILED(m_device->CreateVertexShader(
            vsBlob->GetBufferPointer(),
            vsBlob->GetBufferSize(),
            nullptr,
            &program.vertexShader
        ))) {
            return false;
        }

        if (FAILED(m_device->CreatePixelShader(
            psBlob->GetBufferPointer(),
            psBlob->GetBufferSize(),
            nullptr,
            &program.pixelShader
        ))) {
            return false;
        }

        if (inputLayout && layoutCount > 0) {
            if (FAILED(m_device->CreateInputLayout(
                inputLayout,
                layoutCount,
                vsBlob->GetBufferPointer(),
                vsBlob->GetBufferSize(),
                &program.inputLayout
            ))) {
                return false;
            }
        }

        m_programs[name] = program;
        return true;
    }

    ShaderProgram* ShaderManager::GetProgram(const std::string& name) {
        auto it = m_programs.find(name);
        if (it != m_programs.end()) {
            return &it->second;
        }
        return nullptr;
    }

    void ShaderManager::BindProgram(ID3D11DeviceContext* context, const std::string& name) {
        ShaderProgram* program = GetProgram(name);
        if (!program) return;

        if (program->inputLayout) {
            context->IASetInputLayout(program->inputLayout.Get());
        }

        if (program->vertexShader) {
            context->VSSetShader(program->vertexShader.Get(), nullptr, 0);
        }

        if (program->pixelShader) {
            context->PSSetShader(program->pixelShader.Get(), nullptr, 0);
        }

        if (program->geometryShader) {
            context->GSSetShader(program->geometryShader.Get(), nullptr, 0);
        }
    }
}