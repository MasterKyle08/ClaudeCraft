#pragma once

#include "../World/Block.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <string>

using Microsoft::WRL::ComPtr;

namespace Rendering {
    struct TextureCoords {
        float u0, v0;
        float u1, v1;

        TextureCoords() : u0(0), v0(0), u1(1), v1(1) {}
        TextureCoords(float u0, float v0, float u1, float v1)
            : u0(u0), v0(v0), u1(u1), v1(v1) {}
    };

    class TextureAtlas {
    private:
        ComPtr<ID3D11Texture2D> m_texture;
        ComPtr<ID3D11ShaderResourceView> m_srv;
        int m_atlasWidth;
        int m_atlasHeight;
        int m_tileSize;
        int m_tilesPerRow;

        TextureCoords CalculateCoords(int tileX, int tileY);
        void GenerateProceduralTexture(ID3D11Device* device);
        bool LoadFromFile(ID3D11Device* device, const std::string& filename);

    public:
        TextureAtlas();

        bool Initialize(ID3D11Device* device, const std::string& atlasPath = "");
        void Shutdown();

        TextureCoords GetTextureCoords(World::BlockType type, int face);
        ID3D11ShaderResourceView* GetSRV() { return m_srv.Get(); }
    };
}