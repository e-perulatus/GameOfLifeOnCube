#pragma once

#include "MFrameWork.h"
#include "GameOfLifeOnCube/Classic.h"
#include "GameOfLifeOnCube/Mode.h"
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
        shapoco::gfx2d::Texture imageForOff;        // 金属のモード (暗い部屋に重ねる)
        shapoco::gfx2d::Texture imageForOffClassic; // 従来のモード (明るい背景に重ねる)
    };

    template <const IconContext& Context>
    class IconBase : public MFW::IObject
    {
    public:
        IconBase(const ModeSwitch& mode, Position position) noexcept;

    public:
        virtual void Update() noexcept final;
        virtual void DrawForeground(shapoco::gfx2d::Graphics2D& g2d) noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 1;
        }

    private:
        const ModeSwitch& m_Mode;
        const Position m_Position;
        const int m_Kind;
        bool m_Selected = false;
    };

    extern const IconContext StartIconContext;
    extern const IconContext PauseIconContext;
    extern const IconContext RandomizeIconContext;
    extern const IconContext ModeIconContext;

}

    template class detail::IconBase<detail::StartIconContext>;
    typedef detail::IconBase<detail::StartIconContext> StartIcon;
    template class detail::IconBase<detail::PauseIconContext>;
    typedef detail::IconBase<detail::PauseIconContext> PauseIcon;
    template class detail::IconBase<detail::RandomizeIconContext>;
    typedef detail::IconBase<detail::RandomizeIconContext> RandomizeIcon;
    template class detail::IconBase<detail::ModeIconContext>;
    typedef detail::IconBase<detail::ModeIconContext> ModeIcon;

    // タッチで回すキューブの姿勢。どちらのモードのキューブも同じ姿勢を使う
    class CubeMotion : public MFW::IObject
    {
    public:
        CubeMotion() noexcept;

    public:
        virtual void Update() noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 0;
        }

        // 姿勢を表す回転。ShapoGFX の向き (右が+x、上が+y、手前が+z) の座標に掛ける
        shapoco::gfx3d::mat4f GetMatrix() const noexcept;

    private:
        // キューブの軸の向き。右が+x、下が+y、奥が+z
        Axes3d m_Attitude;
        Axes3d m_AttitudeDelta;

        const float m_Acceleration = 0.99;
    };

    // 部屋が映り込む、角の丸い金属のキューブ
    class Cube : public MFW::IObject
    {
    public:
        Cube(const ModeSwitch& mode, const CubeMotion& motion, const Room& room) noexcept;

    public:
        virtual void Update() noexcept final {}
        virtual void BuildScene(shapoco::gfx3d::Graphics3D& g3d) noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 2;
        }
        virtual bool IsActive() const noexcept final
        {
            return m_Mode.Get() == Mode::Metal;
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

        const ModeSwitch& m_Mode;
        const CubeMotion& m_Motion;

        shapoco::gfx3d::Vertex m_Vertices[FaceSide * FaceSide];
        uint16_t m_Indices[IndexCount];
        shapoco::gfx3d::Material m_Material;
    };

    class InputEvent : public MFW::IObject
    {
    public:
        InputEvent(IInput* pInput, ModeSwitch& mode, LifeControl& metalLife, LifeControl& classicLife) noexcept;

    public:
        virtual void Update() noexcept final;
        virtual uint8_t GetTypeValue() const noexcept final
        {
            return 0;
        }

    private:
        void Execute(int iconKind) noexcept;

    private:
        const IInput* m_pInput;
        ModeSwitch& m_Mode;
        LifeControl& m_MetalLife;
        LifeControl& m_ClassicLife;
    };

}
