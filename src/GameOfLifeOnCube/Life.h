#pragma once

#include <cstdint>
#include <random>

namespace Gol3d {

// 6つの盤面のライフゲーム。盤面ごとに上下と左右がつながっている。
//
// 1行 (64マス) を uint64_t 1つで持つので、1行ぶんの次の世代を数十回のビット演算で
// まとめて計算できる。セルごとに持つのは、描画に使う「明るさ」だけ
class Life
{
public:
    static constexpr int FaceCount = 6;
    static constexpr int Size = 64; // 1辺のマス目。uint64_t の幅と同じ
    static constexpr int CellCount = Size * Size;

    // 明るさ。生まれた瞬間が最も明るく、1世代に1段ずつ落ち着く。死ぬと残光になって消えていく
    static constexpr uint8_t GlowBorn = 15;
    static constexpr uint8_t GlowAlive = 11;
    static constexpr uint8_t GlowDied = 6;
    static constexpr int GlowLevels = 16;

    typedef uint8_t GlowBuffer[FaceCount][CellCount];

    Life(GlowBuffer& glow, long seed) noexcept;

    // 1世代進める。一時停止中は何もしない
    void Next() noexcept;

    // アイコンの番号 (0: 再開, 1: 一時停止, 2: 配置し直し)
    void SetState(int state) noexcept;

    uint8_t GetGlow(int face, int cell) const noexcept
    {
        return m_Glow[face][cell];
    }

    // 直前の Next() で明るさが変わったマス。ビットxが、左からx番目のマス
    uint64_t GetChanged(int face, int y) const noexcept
    {
        return m_Changed[face][y];
    }

private:
    void Randomize() noexcept;
    void UpdateGlow(int face, int y, uint64_t was, uint64_t is) noexcept;

private:
    typedef uint64_t Board[Size];

    Board m_Alive[FaceCount] = {};
    Board m_Lit[FaceCount] = {}; // 明るさが0でないマス
    Board m_Changed[FaceCount] = {};
    GlowBuffer& m_Glow;
    std::mt19937 m_Rnd;
    bool m_Paused = false;
    bool m_RandomizeRequested = false;
};

}
