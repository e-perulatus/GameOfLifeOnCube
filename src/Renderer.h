#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <shapoco/gfx2d/gfx2d.hpp>
#include <shapoco/gfx3d/gfx3d.hpp>

// 1コマを、横長の「帯」に分けて描く。
//
// 画面1枚ぶんのバッファは持たない。帯を1本描いては Output に渡して転送し、
// 次の帯を描く。帯は1コアにつき2本あり、片方を転送している間にもう片方を描ける。
// 転送の方法とコアの使い方はこのクラスの外 (main.cpp) にあり、ここは知らない
//
// 1コマの使い方:
//   BeginFrame()              : 1つのコアで1回
//   DrawStrips(core, output)  : CoreCount 個のコアから同時に呼んでよい
//   EndFrame()                : 全部の DrawStrips() が戻ってから1回
class Renderer
{
public:
    // 画面の大きさと、毎コマ描き直す範囲 (外側の黒い縁は描かない)
    static constexpr int ScreenWidth = 320;
    static constexpr int ScreenHeight = 240;
    static constexpr int ViewX = 24;
    static constexpr int ViewY = 20;
    static constexpr int ViewWidth = 272;
    static constexpr int ViewHeight = 200;
    static constexpr int StripRows = 16;
    static constexpr int CoreCount = 2;

    class Output
    {
    public:
        virtual ~Output() noexcept {}
        // 帯の転送を始めて、すぐに戻る。戻った時点で、1つ前に渡された帯の転送は
        // 終わっていること (次にその帯へ描くため)。複数のコアから呼ばれる
        virtual void Send(int x, int y, int width, int rows, const uint16_t* pPixels) noexcept = 0;
    };

    // 3Dレンダラーの作業メモリの大きさ
    static constexpr size_t ArenaSize = 72 * 1024;

    // pArena: ArenaSize バイト。毎コマ何度も読み書きするので、内蔵メモリに置く
    bool Initialize(void* pArena) noexcept;
    void BeginFrame() noexcept;
    void DrawStrips(int core, Output& output) noexcept;
    void EndFrame() noexcept;

private:
    shapoco::gfx3d::Graphics3D m_Graphics3D;

    // コアごとに2本を交互に使う (コマをまたいでも続きから)。DMAで転送するので、4バイト境界に置く
    alignas(4) uint16_t m_Strip[CoreCount][2][ViewWidth * StripRows];
    int m_StripIndex[CoreCount] = {};

    // 次に描く帯の番号。手の空いたコアが1つずつ取っていく
    std::atomic<int> m_NextStrip{ 0 };
};
