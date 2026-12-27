#pragma once

#include <cstdint>
#include <shapoco/gfx2d/gfx2d.hpp>
#include <shapoco/gfx3d/gfx3d.hpp>

namespace MFW
{

    // 1コマは次の順に作られる (Renderer.cpp)
    //   BuildScene()     : 1コマに1回。3Dの面をレンダラーに登録する
    //   DrawBackground() : 帯ごとに1回。3Dの下に2Dを描く
    //   (登録した3Dが、その帯のぶんだけ描かれる)
    //   DrawForeground() : 帯ごとに1回。3Dの上に2Dを描く
    // 2Dの座標は画面全体の座標で指定する。帯からはみ出たぶんは描かれないだけなので、
    // 描く側は帯を意識しなくてよい
    class IObject
    {
    public:
        virtual ~IObject() noexcept {}
        virtual void Update() noexcept = 0;
        virtual void DrawBackground(shapoco::gfx2d::Graphics2D&) noexcept {}
        virtual void BuildScene(shapoco::gfx3d::Graphics3D&) noexcept {}
        virtual void DrawForeground(shapoco::gfx2d::Graphics2D&) noexcept {}
        virtual uint8_t GetTypeValue() const noexcept = 0;
        // false の間は、上の処理がどれも呼ばれない
        virtual bool IsActive() const noexcept { return true; }
    };

}
