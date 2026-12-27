#pragma once

#include "MFrameWork.h"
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

    class BackGround : public MFW::IObject
    {
    public:
        explicit BackGround(Position position) noexcept;

    public:
        virtual void Update() noexcept final {}
        virtual void DrawBackground(shapoco::gfx2d::Graphics2D& g2d) noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 0;
        }

    private:
        const Position m_Position;
    };

    class Cube : public MFW::IObject
    {
    public:
        // position: 画面の中心から見たキューブの中心 (右が+x、上が+y)
        Cube(Position position, int length, long seed) noexcept;

    public:
        virtual void Update() noexcept final;
        virtual void BuildScene(shapoco::gfx3d::Graphics3D& g3d) noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 2;
        }

    private:
        void UpdateTexture(int faceIndex) noexcept;
        void PutFace(shapoco::gfx3d::Graphics3D& g3d, int faceIndex) noexcept;

    private:
        static constexpr int FaceCount = 6;
        static constexpr int CellCount = 32; // 1辺のマス目。1マスがテクスチャの1画素になる

        const Position m_Position;
        const int m_Length;

        Axes3d m_Attitude;
        Axes3d m_AttitudeDelta;

        const float m_Acceleration = 0.99;

        // 面ごとのテクスチャ。描画が終わるまで参照されるので、メンバーとして持つ
        uint16_t m_Pixels[FaceCount][CellCount * CellCount];
        shapoco::gfx2d::Texture m_Texture[FaceCount];
        shapoco::gfx3d::Material m_Material[FaceCount];
    };

    class InputEvent : public MFW::IObject
    {
    public:
        InputEvent(IInput* pInput) noexcept;

    public:
        virtual void Update() noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 0;
        }

    private:
        const IInput* m_pInput;
    };

}
