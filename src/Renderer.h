#pragma once

#include <cstdint>
#include <shapoco/gfx2d/gfx2d.hpp>
#include <shapoco/gfx3d/gfx3d.hpp>

// 1コマを、横長の「帯」に分けて描く。
//
// 画面1枚ぶんのバッファは持たない。帯を1本描いては Output に渡して転送し、
// 次の帯を描く。帯は2本あり、片方を転送している間にもう片方を描ける。
// 転送の方法はこのクラスの外 (main.cpp) にあり、ここは液晶のドライバーを知らない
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

    class Output
    {
    public:
        virtual ~Output() noexcept {}
        // 帯の転送を始めて、すぐに戻る。戻った時点で、1つ前に渡された帯の転送は
        // 終わっていること (次にその帯へ描くため)
        virtual void Send(int x, int y, int width, int rows, const uint16_t* pPixels) noexcept = 0;
    };

    bool Initialize() noexcept;
    void DrawFrame(Output& output) noexcept;

private:
    shapoco::gfx3d::Graphics3D m_Graphics3D;

    // 3Dレンダラーの作業メモリ。ライブラリは自分でメモリを確保しない
    alignas(8) uint8_t m_Arena[32 * 1024];
    // 2本を交互に使う (コマをまたいでも続きから)。DMAで転送するので、4バイト境界に置く
    alignas(4) uint16_t m_Strip[2][ViewWidth * StripRows];
    int m_StripIndex = 0;
};
