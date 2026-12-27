#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include "Type.h"
#include "../GameOfLifeOnCube.h"

namespace g2 = shapoco::gfx2d;
namespace g3 = shapoco::gfx3d;

namespace Gol3d{

namespace {

    inline float InverseSquareRoot(float value) noexcept
    {
        // cf. https://en.wikipedia.org/wiki/Fast_inverse_square_root
        const float x2 = value * 0.5F;
        const float threehalfs = 1.5F;
        union {
            float f;
            unsigned long i;
        } conv = { .f = value };
        conv.i = 0x5f3759df - (conv.i >> 1);
        conv.f *= (threehalfs - (x2 * conv.f * conv.f));
        return conv.f;
    }

    inline float SquareLength(const Vector3d& vec) noexcept
    {
        return vec.x * vec.x + vec.y * vec.y + vec.z * vec.z;
    }

    inline float Dot(const Vector3d& vec1, const Vector3d& vec2) noexcept
    {
        return vec1.x * vec2.x + vec1.y * vec2.y + vec1.z * vec2.z;
    }

    inline Vector3d Cross(const Vector3d& vec1, const Vector3d& vec2) noexcept
    {
        Vector3d ret;
        ret.x = vec1.y * vec2.z - vec1.z * vec2.y;
        ret.y = vec1.z * vec2.x - vec1.x * vec2.z;
        ret.z = vec1.x * vec2.y - vec1.y * vec2.x;
        return ret;
    }

    inline Vector3d Normalize(const Vector3d& vec) noexcept
    {
        auto l = InverseSquareRoot(SquareLength(vec));
        return { vec.x * l, vec.y * l, vec.z * l };
    }

    inline Axes3d Normalize(const Axes3d& axes) noexcept
    {
        auto cx = Normalize(axes.x);
        auto cy = Normalize(axes.y - cx * Dot(axes.y, cx));
        auto cz = Normalize(axes.z - (cx * Dot(axes.z, cx)) - (cy * Dot(axes.z, cy)));
        return { cx, cy, cz };
    }

    inline Vector3d Transform(const Axes3d& dstAxes, const Vector3d& dstVec, const Vector3d& srcVec) noexcept
    {
        Vector3d ret;
        ret.x = Dot({ dstAxes.x.x, dstAxes.y.x, dstAxes.z.x }, srcVec) - dstVec.x;
        ret.y = Dot({ dstAxes.x.y, dstAxes.y.y, dstAxes.z.y }, srcVec) - dstVec.y;
        ret.z = Dot({ dstAxes.x.z, dstAxes.y.z, dstAxes.z.z }, srcVec) - dstVec.z;
        return ret;
    }

    inline Axes3d Transform(const Axes3d& dstAxes, const Vector3d& dstVec, const Axes3d& srcAxes) noexcept
    {
        Axes3d ret;
        ret.x = Transform(dstAxes, dstVec, srcAxes.x);
        ret.y = Transform(dstAxes, dstVec, srcAxes.y);
        ret.z = Transform(dstAxes, dstVec, srcAxes.z);
        return ret;
    }
}

namespace {

    int g_SelectedIconKind = -1;

    Position g_LastMove = {};
}

namespace detail {

    template <const IconContext& Context>
    IconBase<Context>::IconBase(const ModeSwitch& mode, Position position) noexcept
        : m_Mode(mode)
        , m_Position(position)
        , m_Kind(Context.kind)
    {
    }

    template <const IconContext& Context>
    void IconBase<Context>::Update() noexcept
    {
        if (!m_Selected && g_SelectedIconKind == m_Kind)
        {
            m_Selected = true;
        }
        else if (m_Selected && g_SelectedIconKind != m_Kind)
        {
            m_Selected = false;
        }
    }

    template <const IconContext& Context>
    void IconBase<Context>::DrawForeground(g2::Graphics2D& g2d) noexcept
    {
        const auto& imageForOff = m_Mode.Get() == Mode::Classic ? Context.imageForOffClassic : Context.imageForOff;
        g2d.drawImage(m_Selected ? Context.imageForOn : imageForOff, m_Position.x, m_Position.y);
    }

    constexpr static const int IconWidth = 36;
    constexpr static const int IconHeight = 36;

    // アイコンの元データ (RGB565、上位と下位のバイトが逆) を ARGB4444 に変換する。
    // 濃さを画素ごとに持たせておくと、drawImage() だけで半透明に重なる。
    // black は、元データの黒を置き換える値。
    // constexpr なのでコンパイル時に計算され、結果はフラッシュに置かれる
    template <std::size_t Size>
    constexpr std::array<uint16_t, Size> ToArgb4444(const uint16_t (&source)[Size], uint16_t black)
    {
        constexpr uint16_t TransparentColor = 0x2001; // 元データで「何も描かない」を表す色
        std::array<uint16_t, Size> ret = {};
        for (std::size_t i = 0; i < Size; i++)
        {
            if (source[i] == TransparentColor)
            {
                continue; // A = 0 のまま
            }
            const uint16_t color = static_cast<uint16_t>(source[i] << 8 | source[i] >> 8);
            if (color == 0)
            {
                ret[i] = black;
                continue;
            }
            const uint16_t alpha = 9; // 9/15 の濃さ
            const uint16_t r = color >> 12;
            const uint16_t g = (color >> 7) & 0xF;
            const uint16_t b = (color >> 1) & 0xF;
            ret[i] = static_cast<uint16_t>(alpha << 12 | r << 8 | g << 4 | b);
        }
        return ret;
    }

    // 選んでいないアイコンは黒1色で描かれている。暗い部屋では埋もれるので白に変える
    constexpr static const uint16_t OffColor = 0x6FFF;        // 白、6/15 の濃さ
    constexpr static const uint16_t OffColorClassic = 0x6000; // 黒、6/15 の濃さ

    template <std::size_t Size>
    g2::Texture MakeIconTexture(const std::array<uint16_t, Size>& image)
    {
        return g2::makeTexture(g2::PixelFormat::ARGB4444, IconWidth, IconHeight, image.data());
    }

    constexpr static const uint16_t StartIconOnSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/StartOn.h"
    };
    constexpr static const auto StartIconOnImage = ToArgb4444(StartIconOnSource, OffColor);

    constexpr static const uint16_t StartIconOffSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/StartOff.h"
    };
    constexpr static const auto StartIconOffImage = ToArgb4444(StartIconOffSource, OffColor);
    constexpr static const auto StartIconOffClassicImage = ToArgb4444(StartIconOffSource, OffColorClassic);

    const IconContext StartIconContext = {
        0, MakeIconTexture(StartIconOnImage), MakeIconTexture(StartIconOffImage), MakeIconTexture(StartIconOffClassicImage)
    };

    constexpr static const uint16_t PauseIconOnSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/PauseOn.h"
    };
    constexpr static const auto PauseIconOnImage = ToArgb4444(PauseIconOnSource, OffColor);

    constexpr static const uint16_t PauseIconOffSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/PauseOff.h"
    };
    constexpr static const auto PauseIconOffImage = ToArgb4444(PauseIconOffSource, OffColor);
    constexpr static const auto PauseIconOffClassicImage = ToArgb4444(PauseIconOffSource, OffColorClassic);

    const IconContext PauseIconContext = {
        1, MakeIconTexture(PauseIconOnImage), MakeIconTexture(PauseIconOffImage), MakeIconTexture(PauseIconOffClassicImage)
    };

    constexpr static const uint16_t RandomizeIconOnSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/RandomizeOn.h"
    };
    constexpr static const auto RandomizeIconOnImage = ToArgb4444(RandomizeIconOnSource, OffColor);

    constexpr static const uint16_t RandomizeIconOffSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/RandomizeOff.h"
    };
    constexpr static const auto RandomizeIconOffImage = ToArgb4444(RandomizeIconOffSource, OffColor);
    constexpr static const auto RandomizeIconOffClassicImage = ToArgb4444(RandomizeIconOffSource, OffColorClassic);

    const IconContext RandomizeIconContext = {
        2, MakeIconTexture(RandomizeIconOnImage), MakeIconTexture(RandomizeIconOffImage), MakeIconTexture(RandomizeIconOffClassicImage)
    };

    constexpr static const uint16_t ModeIconOnSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/ModeOn.h"
    };
    constexpr static const auto ModeIconOnImage = ToArgb4444(ModeIconOnSource, OffColor);

    constexpr static const uint16_t ModeIconOffSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/ModeOff.h"
    };
    constexpr static const auto ModeIconOffImage = ToArgb4444(ModeIconOffSource, OffColor);
    constexpr static const auto ModeIconOffClassicImage = ToArgb4444(ModeIconOffSource, OffColorClassic);

    const IconContext ModeIconContext = {
        3, MakeIconTexture(ModeIconOnImage), MakeIconTexture(ModeIconOffImage), MakeIconTexture(ModeIconOffClassicImage)
    };

}

namespace {

    // 最初の姿勢。少し斜めから見て、丸い角と上の面にも部屋が映るようにする
    Axes3d MakeInitialAttitude() noexcept
    {
        constexpr float Yaw = 0.45f;   // 左右に回す角度 (ラジアン)
        constexpr float Pitch = 0.25f; // 上の面を手前に倒す角度
        const float cy = std::cos(Yaw), sy = std::sin(Yaw);
        const float cp = std::cos(Pitch), sp = std::sin(Pitch);
        return {
            {  cy, -sy * sp,  sy * cp },
            {   0,       cp,       sp },
            { -sy, -cy * sp,  cy * cp },
        };
    }

}

    CubeMotion::CubeMotion() noexcept
    : m_Attitude(MakeInitialAttitude())
    , m_AttitudeDelta{
        { 0.0, 0.0, 0.0 },
        { 0.0, 0.0, 0.0 },
        { 0.0, 0.0, 0.0 }
    }
    {
    }

    // 姿勢の計算は下が+y、奥が+z、ShapoGFX は上が+y、手前が+zなので、yとzの符号を反転する
    g3::mat4f CubeMotion::GetMatrix() const noexcept
    {
        const Vector3d column[3] = { m_Attitude.x, m_Attitude.y, m_Attitude.z };
        const float sign[3] = { 1, -1, -1 };
        auto ret = g3::mat4f::identity();
        for (int i = 0; i < 3; i++)
        {
            // 行と列の両方を反転する (キューブ自身の座標も ShapoGFX の向きにそろえるため)
            ret.m[i * 4 + 0] = sign[i] * sign[0] * column[i].x;
            ret.m[i * 4 + 1] = sign[i] * sign[1] * column[i].y;
            ret.m[i * 4 + 2] = sign[i] * sign[2] * column[i].z;
        }
        return ret;
    }

    void CubeMotion::Update() noexcept
    {
        constexpr const float Rate = 0.002;
        constexpr const float nRate = -0.002;

        const auto baseAttitude = Axes3d {
            { 1.0, 0.0, 0.0 },
            { 0.0, 1.0, 0.0 },
            { 0.0, 0.0, 1.0 }
        };

        auto nextAttitude = Normalize(baseAttitude + m_AttitudeDelta * m_Acceleration);

        {
            const auto base = Vector3d { 0.0, 0.0, 1.0 };
            const auto next = Normalize(base + Vector3d { nRate * g_LastMove.x, Rate * g_LastMove.y, 0.0 });

            auto q0 = Quaternion { base.x, base.y, base.z, 0.0 };
            auto q1 = Quaternion { next.x, next.y, next.z, 0.0 };
            auto dq = q1 * q0.Inverse();

            auto nx = dq * Quaternion { nextAttitude.x.x, nextAttitude.x.y, nextAttitude.x.z, 0.0 } * dq.Inverse();
            auto ny = dq * Quaternion { nextAttitude.y.x, nextAttitude.y.y, nextAttitude.y.z, 0.0 } * dq.Inverse();
            auto nz = dq * Quaternion { nextAttitude.z.x, nextAttitude.z.y, nextAttitude.z.z, 0.0 } * dq.Inverse();

            nextAttitude = Normalize(Axes3d {
                Normalize(static_cast<Vector3d>(nx)),
                Normalize(static_cast<Vector3d>(ny)),
                Normalize(static_cast<Vector3d>(nz)),
            });
        }

        m_AttitudeDelta = nextAttitude - baseAttitude;
        m_Attitude = Normalize(Transform(nextAttitude, { 0, 0, 0 }, m_Attitude));
    }

namespace {

    // 盤面の向きの表を行列にする。手前を向いた面を、その盤面の向きに回す回転になる
    g3::mat4f ToMatrix(const FaceFrame& frame) noexcept
    {
        const g3::vec3f column[3] = { frame.x, frame.y, frame.normal };
        auto ret = g3::mat4f::identity();
        for (int i = 0; i < 3; i++)
        {
            ret.m[i * 4 + 0] = column[i].x;
            ret.m[i * 4 + 1] = column[i].y;
            ret.m[i * 4 + 2] = column[i].z;
        }
        return ret;
    }

    // 角の丸みの半径 (キューブの半分の大きさが1)
    constexpr float CornerRadius = 0.28f;

    // 法線を外へ傾ける量。形は平らなまま、わずかにふくらんだ鏡のように映る範囲が広がる
    constexpr float Bulge = 0.3f;

}

    Cube::Cube(const ModeSwitch& mode, const CubeMotion& motion, const Room& room) noexcept
    : m_Mode(mode)
    , m_Motion(motion)
    {
        m_Material = {};
        m_Material.diffuse = { 1, 1, 1, 1 };
        m_Material.texture = &room.GetEnvironmentMap();
        m_Material.flags = g3::MaterialFlags::TEXTURE | g3::MaterialFlags::ENV_MAP;

        BuildFace();
    }

    // 手前 (+z) を向いた面を1つ作る。ほかの5面は、これを回して描く
    void Cube::BuildFace() noexcept
    {
        constexpr float Inner = 1 - CornerRadius; // 平らな部分の端

        // 面を格子に切る位置 (-1から1)。平らな部分は等間隔、丸い部分は角度が等間隔
        float grid[FaceSide];
        for (int i = 0; i <= CornerDivisions; i++)
        {
            const float angle = 0.785398f * (CornerDivisions - i) / CornerDivisions; // 45度から0度
            grid[i] = -Inner - CornerRadius * std::tan(angle);
            grid[FaceSide - 1 - i] = -grid[i];
        }
        for (int i = 1; i < FlatDivisions; i++)
        {
            grid[CornerDivisions + i] = -Inner + 2 * Inner * i / FlatDivisions;
        }

        for (int j = 0; j < FaceSide; j++)
        {
            for (int i = 0; i < FaceSide; i++)
            {
                // 角の立ったキューブの表面の点 p を、ひと回り小さい箱の最も近い点 q から
                // CornerRadius の位置へ引き寄せる。その向きが、丸い角の法線になる
                const g3::vec3f p = { grid[i], grid[j], 1 };
                const g3::vec3f q = {
                    std::min(std::max(p.x, -Inner), Inner),
                    std::min(std::max(p.y, -Inner), Inner),
                    Inner
                };
                const auto normal = g3::normalize(p - q);

                auto& vertex = m_Vertices[j * FaceSide + i];
                vertex.position = q + normal * CornerRadius;
                vertex.normal = g3::normalize(normal + p * Bulge);
                vertex.uv = { 0, 0 }; // ENV_MAP の材質では使われない
                vertex.color = g3::VERTEX_WHITE;
            }
        }

        // 四角形を三角形2枚にする。表は、見る側から反時計回り
        int count = 0;
        for (int j = 0; j < FaceSide - 1; j++)
        {
            for (int i = 0; i < FaceSide - 1; i++)
            {
                const int a = j * FaceSide + i;
                for (const int offset : { 0, 1, FaceSide + 1, 0, FaceSide + 1, FaceSide })
                {
                    m_Indices[count++] = static_cast<uint16_t>(a + offset);
                }
            }
        }
    }

    void Cube::BuildScene(g3::Graphics3D& g3d) noexcept
    {
        // 部屋より後にレイヤーを開くので、必ず手前に描かれる。角の丸いキューブはへこみのない
        // 形なので、裏を向いた三角形を除けば重なりがなく、奥行きの比較も要らない
        g3d.beginLayer(g3::LayerFlags::NO_DEPTH);
        g3d.pushState();
        g3d.transform(m_Motion.GetMatrix());

        const g3::VertexBuffer vertexBuffer = { FaceSide * FaceSide, m_Vertices };
        const g3::Primitive primitive = {
            g3::PrimitiveType::TRIANGLES, 0, IndexCount, &vertexBuffer, m_Indices, &m_Material
        };
        for (const auto& frame : FaceFrames)
        {
            g3d.pushState();
            g3d.transform(ToMatrix(frame));
            // uv は渡していない。視線を法線で折り返した方向をライブラリが頂点ごとに計算し、
            // その方向に見える部屋の色を環境マップから引く
            g3d.putPrimitive(primitive);
            g3d.popState();
        }

        g3d.popState();
        g3d.endLayer();
    }

    InputEvent::InputEvent(IInput* pInput, ModeSwitch& mode, LifeControl& metalLife, LifeControl& classicLife) noexcept
        : m_pInput(pInput)
        , m_Mode(mode)
        , m_MetalLife(metalLife)
        , m_ClassicLife(classicLife)
    {
    }

    void InputEvent::Execute(int iconKind) noexcept
    {
        if (iconKind == detail::StartIconContext.kind || iconKind == detail::PauseIconContext.kind)
        {
            // 切り替えたら動きだした、とならないように、両方のモードにまとめて効かせる
            const bool paused = iconKind == detail::PauseIconContext.kind;
            m_MetalLife.SetPaused(paused);
            m_ClassicLife.SetPaused(paused);
        }
        else if (iconKind == detail::RandomizeIconContext.kind)
        {
            // 配置し直すのは、見えているほうだけ
            (m_Mode.Get() == Mode::Metal ? m_MetalLife : m_ClassicLife).RequestRandomize();
        }
        else if (iconKind == detail::ModeIconContext.kind)
        {
            m_Mode.Toggle();
        }
    }

    void InputEvent::Update() noexcept
    {
        switch (m_pInput->Get())
        {
            case InputFlag::Select:
                g_SelectedIconKind = g_SelectedIconKind == detail::ModeIconContext.kind ? -1 : g_SelectedIconKind + 1;
                break;
            case InputFlag::Enter:
                Execute(g_SelectedIconKind);
                break;
            case InputFlag::Cancel:
                g_SelectedIconKind = -1;
                break;
            default:
                break;
        }

        g_LastMove = m_pInput->GetTouchMove();
    }

}
