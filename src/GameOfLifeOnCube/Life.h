#pragma once

#include <cstdint>
#include <random>

namespace Gol3d {

// ライフゲームの操作。盤面の大きさによらない
class LifeControl
{
public:
    // 止めている間も盤面は残り、そのまま再開できる
    void SetPaused(bool paused) noexcept
    {
        m_Paused = paused;
    }

    // 次に世代を進めるときに、配置し直す
    void RequestRandomize() noexcept
    {
        m_RandomizeRequested = true;
    }

protected:
    bool m_Paused = false;
    bool m_RandomizeRequested = false;
};

// 6つの盤面のライフゲーム。盤面ごとに上下と左右がつながっている。
//
// 1行を整数1つ (Row) で持つので、1行ぶんの次の世代を数十回のビット演算で
// まとめて計算できる。マスごとに持つのは、描画に使う「明るさ」だけ。
// 1辺のマス目は Row のビット数になる
template <typename Row>
class BasicLife : public LifeControl
{
public:
    static constexpr int FaceCount = 6;
    static constexpr int Size = sizeof(Row) * 8;
    static constexpr int CellCount = Size * Size;

    // 明るさ。生まれた瞬間が最も明るく、1世代に1段ずつ落ち着く。死ぬと残光になって消えていく
    static constexpr uint8_t GlowBorn = 15;
    static constexpr uint8_t GlowAlive = 11;
    static constexpr uint8_t GlowDied = 6;
    static constexpr int GlowLevels = 16;

    typedef uint8_t GlowBuffer[FaceCount][CellCount];

    BasicLife(GlowBuffer& glow, long seed) noexcept;

    // 1世代進める。一時停止中は何もしない
    void Next() noexcept;

    // 生きているマス。ビットxが、左からx番目のマス
    Row GetAlive(int face, int y) const noexcept
    {
        return m_Alive[face][y];
    }

    uint8_t GetGlow(int face, int cell) const noexcept
    {
        return m_Glow[face][cell];
    }

    // 直前の Next() で明るさが変わったマス。ビットxが、左からx番目のマス
    Row GetChanged(int face, int y) const noexcept
    {
        return m_Changed[face][y];
    }

private:
    void Randomize() noexcept;
    void UpdateGlow(int face, int y, Row was, Row is) noexcept;

private:
    typedef Row Board[Size];

    Board m_Alive[FaceCount] = {};
    Board m_Lit[FaceCount] = {}; // 明るさが0でないマス
    Board m_Changed[FaceCount] = {};
    GlowBuffer& m_Glow;
    std::mt19937 m_Rnd;
};

typedef BasicLife<uint64_t> Life;        // 金属のキューブと部屋: 64×64
typedef BasicLife<uint32_t> ClassicLife; // 半透明のキューブ: 32×32

}
