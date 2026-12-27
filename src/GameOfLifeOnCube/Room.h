#pragma once

#include <cstdint>
#include "../MFrameWork.h"
#include "Life.h"
#include "Mode.h"

namespace Gol3d {

// キューブを囲む部屋。6枚の壁が、それぞれライフゲームの盤面になっている。
//
// 同じ盤面を2つの形の絵で持つ:
//   環境マップ : 部屋の中心から見た全方向を1枚に収めた絵。キューブに映る
//   壁の絵     : 盤面1つをそのまま64×64の絵にしたもの。キューブの後ろに直接見える
// どちらも、明るさが変わったマスのぶんだけを描き直す
class Room : public MFW::IObject
{
public:
    static constexpr int EnvWidth = 512;
    static constexpr int EnvHeight = EnvWidth / 2;

    // 環境マップの中で、横に続く同じマスの画素
    struct EnvRun
    {
        uint32_t start : 17; // 環境マップの先頭から数えた画素の番号
        uint32_t length : 15;
    };
    static constexpr int MaxEnvRuns = 48 * 1024;

    // 大きい作業メモリ (約570KB)。場所は使う側が決める (Core2 では外付けの PSRAM)
    struct Buffers
    {
        uint16_t env[EnvWidth * EnvHeight];
        uint16_t wall[Life::FaceCount][Life::CellCount];
        Life::GlowBuffer glow;
        // マス c の画素は envRuns[envRunBegin[c]] から envRuns[envRunBegin[c + 1]] の手前まで
        uint16_t envRunBegin[Life::FaceCount * Life::CellCount + 1];
        EnvRun envRuns[MaxEnvRuns];
    };

    Room(const ModeSwitch& mode, Buffers& buffers, long seed) noexcept;

public:
    virtual void Update() noexcept final;
    virtual void BuildScene(shapoco::gfx3d::Graphics3D& g3d) noexcept final;
    virtual uint8_t GetTypeValue() const noexcept final
    {
        return 0;
    }
    virtual bool IsActive() const noexcept final
    {
        return m_Mode.Get() == Mode::Metal;
    }

    const shapoco::gfx2d::Texture& GetEnvironmentMap() const noexcept
    {
        return m_EnvTexture;
    }

    Life& GetLife() noexcept
    {
        return m_Life;
    }

private:
    void BuildEnvRuns() noexcept;
    void PaintChangedCells() noexcept;
    void PaintCell(int face, int cell) noexcept;
    void PutWall(shapoco::gfx3d::Graphics3D& g3d, int face) noexcept;

private:
    // 世代を進める間隔 (コマ数)。毎秒25コマなので、毎秒約8世代になる
    static constexpr int FramesPerGeneration = 3;

    const ModeSwitch& m_Mode;
    Buffers& m_Buffers;
    Life m_Life;
    int m_FrameCount = 0;

    // 光っているマスの色 [盤面][明るさ]
    uint16_t m_EnvPalette[Life::FaceCount][Life::GlowLevels];
    uint16_t m_WallPalette[Life::FaceCount][Life::GlowLevels];

    // 描画が終わるまで参照されるので、メンバーとして持つ
    shapoco::gfx2d::Texture m_EnvTexture;
    shapoco::gfx2d::Texture m_WallTexture[Life::FaceCount];
    shapoco::gfx3d::Material m_WallMaterial[Life::FaceCount];
};

// 盤面の向き。座標は ShapoGFX と同じで、右が+x、上が+y、手前が+z。
// x と y は盤面の横と縦が増える向き、normal は部屋の中心から見た壁の方向。
// キューブの6つの面の向きにも同じ表を使う
struct FaceFrame
{
    shapoco::gfx3d::vec3f normal;
    shapoco::gfx3d::vec3f x;
    shapoco::gfx3d::vec3f y;
};
extern const FaceFrame FaceFrames[Life::FaceCount];

}
