#pragma once

#include "MFrameWork.h"
#include "GameOfLifeOnCube/Room.h"
#include "GameOfLifeOnCube/Type.h"

namespace Gol3d {

    class IInput
    {        
    public:
        virtual ~IInput() noexcept {}
        virtual InputFlag Get() const noexcept = 0;
        virtual Position GetTouchMove() const noexcept = 0;
    };

namespace detail {

    struct IconContext
    {
        int kind;
        shapoco::gfx2d::Texture imageForOn;
        shapoco::gfx2d::Texture imageForOff;
    };

    template <const IconContext& Context>
    class IconBase : public MFW::IObject
    {
    public:
        explicit IconBase(Position position) noexcept;

    public:
        virtual void Update() noexcept final;
        virtual void DrawForeground(shapoco::gfx2d::Graphics2D& g2d) noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 1;
        }

    private:
        const Position m_Position;
        const int m_Kind;
        bool m_Selected = false;
    };

    extern const IconContext StartIconContext;
    extern const IconContext PauseIconContext;
    extern const IconContext RandomizeIconContext;

}

    template class detail::IconBase<detail::StartIconContext>;
    typedef detail::IconBase<detail::StartIconContext> StartIcon;
    template class detail::IconBase<detail::PauseIconContext>;
    typedef detail::IconBase<detail::PauseIconContext> PauseIcon;
    template class detail::IconBase<detail::RandomizeIconContext>;
    typedef detail::IconBase<detail::RandomizeIconContext> RandomizeIcon;

    // 部屋が映り込む、角の丸い金属のキューブ
    class Cube : public MFW::IObject
    {
    public:
        explicit Cube(const Room& room) noexcept;

    public:
        virtual void Update() noexcept final;
        virtual void BuildScene(shapoco::gfx3d::Graphics3D& g3d) noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 2;
        }

    private:
        void BuildFace() noexcept;

    private:
        // 1つの面を分ける数。映り込みの位置は頂点でだけ正しく計算され、間は直線で補間される。
        // 細かくするほど映り込みは滑らかになるが、頂点の計算と作業メモリが増える
        static constexpr int CornerDivisions = 2;
        static constexpr int FlatDivisions = 3;
        static constexpr int FaceSide = CornerDivisions * 2 + FlatDivisions + 1;
        static constexpr int IndexCount = (FaceSide - 1) * (FaceSide - 1) * 6;

        // キューブの軸の向き。右が+x、下が+y、奥が+z
        Axes3d m_Attitude;
        Axes3d m_AttitudeDelta;

        const float m_Acceleration = 0.99;

        shapoco::gfx3d::Vertex m_Vertices[FaceSide * FaceSide];
        uint16_t m_Indices[IndexCount];
        shapoco::gfx3d::Material m_Material;
    };

    class InputEvent : public MFW::IObject
    {
    public:
        InputEvent(IInput* pInput, Life& life) noexcept;

    public:
        virtual void Update() noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 0;
        }

    private:
        const IInput* m_pInput;
        Life& m_Life;
    };

}
