#include "TextureAtlas.h"
#include <vector>
#include <cmath>
#include <fstream>

#define STB_IMAGE_IMPLEMENTATION
#include "../stb_image.h"

namespace Rendering {
    TextureAtlas::TextureAtlas()
        : m_atlasWidth(0), m_atlasHeight(0), m_tileSize(0), m_tilesPerRow(0) {}

    bool TextureAtlas::Initialize(ID3D11Device* device, const std::string& atlasPath) {
        m_tilesPerRow = 4;

        if (!atlasPath.empty() && LoadFromFile(device, atlasPath)) {
            m_tileSize = m_atlasWidth / m_tilesPerRow;
            return true;
        }

        m_tileSize = 16;
        m_atlasWidth = m_tileSize * m_tilesPerRow;
        m_atlasHeight = m_tileSize * m_tilesPerRow;
        GenerateProceduralTexture(device);

        return true;
    }

    bool TextureAtlas::LoadFromFile(ID3D11Device* device, const std::string& filename) {
        int width, height, channels;
        unsigned char* data = stbi_load(filename.c_str(), &width, &height, &channels, 4);

        if (!data) {
            return false;
        }

        m_atlasWidth = width;
        m_atlasHeight = height;

        D3D11_TEXTURE2D_DESC texDesc = {};
        texDesc.Width = width;
        texDesc.Height = height;
        texDesc.MipLevels = 1;
        texDesc.ArraySize = 1;
        texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        texDesc.SampleDesc.Count = 1;
        texDesc.Usage = D3D11_USAGE_DEFAULT;
        texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = data;
        initData.SysMemPitch = width * 4;

        HRESULT hr = device->CreateTexture2D(&texDesc, &initData, &m_texture);

        stbi_image_free(data);

        if (FAILED(hr)) {
            return false;
        }

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = texDesc.Format;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;

        hr = device->CreateShaderResourceView(m_texture.Get(), &srvDesc, &m_srv);

        return SUCCEEDED(hr);
    }

    void TextureAtlas::GenerateProceduralTexture(ID3D11Device* device) {
        int width = m_atlasWidth;
        int height = m_atlasHeight;

        std::vector<uint32_t> pixels(width * height);

        uint32_t colors[16] = {
            0xFF4CAF50, 0xFF8B4513, 0xFF808080, 0xFFC2B280,
            0xFFD2B48C, 0xFF654321, 0xFFB0B0B0, 0xFF696969,
            0xFF87CEEB, 0xFF4682B4, 0xFFFF4500, 0xFF2F4F4F,
            0xFF708090, 0xFF556B2F, 0xFF40E0D0, 0xFF228B22
        };

        for (int ty = 0; ty < m_tilesPerRow; ty++) {
            for (int tx = 0; tx < m_tilesPerRow; tx++) {
                int tileIndex = ty * m_tilesPerRow + tx;
                uint32_t baseColor = colors[tileIndex % 16];

                for (int py = 0; py < m_tileSize; py++) {
                    for (int px = 0; px < m_tileSize; px++) {
                        int x = tx * m_tileSize + px;
                        int y = ty * m_tileSize + py;

                        float noise = (std::sin(px * 0.5f) * std::cos(py * 0.5f) + 1.0f) * 0.05f;

                        uint8_t r = static_cast<uint8_t>(((baseColor >> 16) & 0xFF) * (0.9f + noise));
                        uint8_t g = static_cast<uint8_t>(((baseColor >> 8) & 0xFF) * (0.9f + noise));
                        uint8_t b = static_cast<uint8_t>((baseColor & 0xFF) * (0.9f + noise));

                        pixels[y * width + x] = 0xFF000000 | (r << 16) | (g << 8) | b;
                    }
                }
            }
        }

        D3D11_TEXTURE2D_DESC texDesc = {};
        texDesc.Width = width;
        texDesc.Height = height;
        texDesc.MipLevels = 1;
        texDesc.ArraySize = 1;
        texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        texDesc.SampleDesc.Count = 1;
        texDesc.Usage = D3D11_USAGE_DEFAULT;
        texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = pixels.data();
        initData.SysMemPitch = width * sizeof(uint32_t);

        device->CreateTexture2D(&texDesc, &initData, &m_texture);

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Format = texDesc.Format;
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;

        device->CreateShaderResourceView(m_texture.Get(), &srvDesc, &m_srv);
    }

    TextureCoords TextureAtlas::CalculateCoords(int tileX, int tileY) {
        float u0 = static_cast<float>(tileX) / m_tilesPerRow;
        float v0 = static_cast<float>(tileY) / m_tilesPerRow;
        float u1 = static_cast<float>(tileX + 1) / m_tilesPerRow;
        float v1 = static_cast<float>(tileY + 1) / m_tilesPerRow;

        return TextureCoords(u0, v0, u1, v1);
    }

    TextureCoords TextureAtlas::GetTextureCoords(World::BlockType type, int face) {
        int tileX = 0;
        int tileY = 0;

        switch (type) {
        case World::BlockType::Grass:
            if (face == 0) {
                tileX = 0; tileY = 0;
            }
            else if (face == 1) {
                tileX = 1; tileY = 0;
            }
            else {
                tileX = 1; tileY = 1;
            }
            break;
        case World::BlockType::Dirt:
            tileX = 1; tileY = 0;
            break;
        case World::BlockType::Stone:
            tileX = 2; tileY = 0;
            break;
        case World::BlockType::Sand:
            tileX = 3; tileY = 0;
            break;
        case World::BlockType::Water:
            tileX = 0; tileY = 2;
            break;
        case World::BlockType::Bedrock:
            tileX = 3; tileY = 3;
            break;
        default:
            tileX = 0; tileY = 0;
            break;
        }

        return CalculateCoords(tileX, tileY);
    }

    void TextureAtlas::Shutdown() {
        m_srv.Reset();
        m_texture.Reset();
    }
}