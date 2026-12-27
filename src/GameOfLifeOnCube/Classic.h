#pragma once

#include <cstdint>
#include "../MFrameWork.h"
#include "Life.h"
#include "Mode.h"
#include "Type.h"

// 従来のモード: 宇宙の背景に、盤面を貼った半透明のキューブを重ねる
namespace Gol3d {

class CubeMotion;

class BackGround : public MFW::IObject
{
public:
    BackGround(const ModeSwitch& mode, Position position) noexcept;

public:
    virtual void Update() noexcept final {}
    virtual void DrawBackground(shapoco::gfx2d::Graphics2D& g2d) noexcept final;
    virtual uint8_t GetTypeValue() const noexcept final
    {
        return 0;
    }
    virtual bool IsActive() const noexcept final
    {
        return m_Mode.Get() == Mode::Classic;
    }

private:
    const ModeSwitch& m_Mode;
    const Position m_Position;
};

class ClassicCube : public MFW::IObject
{
public:
    // length: キューブの1辺の長さ (ピクセル)
    ClassicCube(const ModeSwitch& mode, const CubeMotion& motion, int length, long seed) noexcept;

public:
    virtual void Update() noexcept final;
    virtual void BuildScene(shapoco::gfx3d::Graphics3D& g3d) noexcept final;
    virtual uint8_t GetTypeValue() const noexcept final
    {
        return 2;
    }
    virtual bool IsActive() const noexcept final
    {
        return m_Mode.Get() == Mode::Classic;
    }

    ClassicLife& GetLife() noexcept
    {
        return m_Life;
    }

private:
    void UpdateTexture(int faceIndex) noexcept;
    void PutFace(shapoco::gfx3d::Graphics3D& g3d, int faceIndex) noexcept;

private:
    const ModeSwitch& m_Mode;
    const CubeMotion& m_Motion;
    const int m_Length;

    ClassicLife::GlowBuffer m_Glow;
    ClassicLife m_Life;

    // 面ごとのテクスチャ。1マスが1画素。描画が終わるまで参照されるので、メンバーとして持つ
    uint16_t m_Pixels[ClassicLife::FaceCount][ClassicLife::CellCount];
    shapoco::gfx2d::Texture m_Texture[ClassicLife::FaceCount];
    shapoco::gfx3d::Material m_Material[ClassicLife::FaceCount];
};

}
