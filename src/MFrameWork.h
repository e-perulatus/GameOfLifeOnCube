#pragma once

#include <memory>
#include "MFrameWork/IObject.h"

namespace MFW {

    void AddObject(std::unique_ptr<IObject>&& pObject) noexcept;
    void Update() noexcept;
    void DrawBackground(shapoco::gfx2d::Graphics2D& g2d) noexcept;
    void BuildScene(shapoco::gfx3d::Graphics3D& g3d) noexcept;
    void DrawForeground(shapoco::gfx2d::Graphics2D& g2d) noexcept;

}