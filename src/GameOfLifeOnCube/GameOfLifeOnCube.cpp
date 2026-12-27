#include <array>
#include <cstddef>
#include <cstring>
#include <random>
#include "Type.h"
#include "../GameOfLifeOnCube.h"

namespace g2 = shapoco::gfx2d;
namespace g3 = shapoco::gfx3d;

namespace Gol3d{

namespace {

    static const int GameOfLifeDimension = 6;

    template <int Col, int Row>
    class GameOfLifeImpl
    {
    public:
        static const int Dimension = GameOfLifeDimension;

        GameOfLifeImpl(long seed) noexcept
        : m_Rnd(seed)
        {        
            Randomize();
        }

        void Next() noexcept
        {
            if ((m_State & 0x0010) == 0x0010)
            {
                Randomize();
                m_State = (m_State & 0x0001);
                return;
            }
            else if ((m_State & 0x0001) == 0x0001)
            {
                return;
            }

            for (int d = Dimension - 1; d >= 0; d--)
            {
                for (int y = 0; y < Row; y++)
                {
                    for (int x = 0; x < Col; x++)
                    {
                        int neighborAliveCount = 0;
                        {
                            const int ul = WrapAround(y - 1, Row) * Col + WrapAround(x - 1, Col);
                            const int um = WrapAround(y - 1, Row) * Col + WrapAround(x    , Col);
                            const int ur = WrapAround(y - 1, Row) * Col + WrapAround(x + 1, Col);
                            const int ml = WrapAround(y    , Row) * Col + WrapAround(x - 1, Col);
                            const int mr = WrapAround(y    , Row) * Col + WrapAround(x + 1, Col);
                            const int dl = WrapAround(y + 1, Row) * Col + WrapAround(x - 1, Col);
                            const int dm = WrapAround(y + 1, Row) * Col + WrapAround(x    , Col);
                            const int dr = WrapAround(y + 1, Row) * Col + WrapAround(x + 1, Col);

                            if (m_Current[d][ul]) neighborAliveCount++;
                            if (m_Current[d][um]) neighborAliveCount++;
                            if (m_Current[d][ur]) neighborAliveCount++;
                            if (m_Current[d][ml]) neighborAliveCount++;
                            if (m_Current[d][mr]) neighborAliveCount++;
                            if (m_Current[d][dl]) neighborAliveCount++;
                            if (m_Current[d][dm]) neighborAliveCount++;
                            if (m_Current[d][dr]) neighborAliveCount++;
                        }

                        if (m_Current[d][y * Col + x] &&
                            (neighborAliveCount == 2 || neighborAliveCount == 3))
                        {
                            m_Next[d][y * Col + x] = true;
                        }
                        else if (!m_Current[d][y * Col + x] &&
                                neighborAliveCount == 3)
                        {
                            m_Next[d][y * Col + x] = true;
                        }
                        else if (m_Current[d][y * Col + x] &&
                                neighborAliveCount > 3)
                        {
                            m_Next[d][y * Col + x] = false;
                        }
                        else if (m_Current[d][y * Col + x] &&
                                neighborAliveCount > 3)
                        {
                            m_Next[d][y * Col + x] = false;
                        }
                        else
                        {
                            m_Next[d][y * Col + x] = false;
                        }
                    }
                }
            }

            std::memcpy(m_Current, m_Next, sizeof(m_Current));
        }

        const bool* GetCurrent(int d) const noexcept
        {
            return m_Current[d];
        }

        void SetState(int state) noexcept
        {
            switch (state)
            {
                case 0:
                    m_State = m_State & 0x1110;
                    return;
                case 1:
                    m_State = m_State | 0x0001;
                    return;
                case 2:
                    m_State = m_State | 0x0010;
                    return;
                default:
                    return;
            }
        }

    private:
        void Randomize() noexcept
        {
            for (int y = 0; y < Row; y++)
            {
                for (int x = 0; x < Col; x++)
                {
                    for (int d = 0; d < Dimension; d++)
                    {
                        m_Current[d][y * Col + x] = (m_Rnd() % 100) < 10;
                    }
                }
            }
        }

        int WrapAround(int value, int max)
        {
            return value < 0 ? max - 1 :
                   value >= max ? 0 : value;
        }

    private:
        bool m_Current[Dimension][Row * Col] = {};
        bool m_Next[Dimension][Row * Col] = {};
        std::mt19937 m_Rnd;
        int m_State; // bit1: 0 = Start, 1 = Pause, bit2: Randomize
    };

    constexpr const int GameOfLifeCol = 32;
    constexpr const int GameOfLifeRow = 32;
    typedef GameOfLifeImpl<GameOfLifeCol, GameOfLifeRow> GameOfLife;

    GameOfLife& GetGameOfLife(long seed)
    {
        static GameOfLife s_GameOfLife(seed);
        return s_GameOfLife;
    }

    GameOfLife& GetGameOfLife()
    {
        return GetGameOfLife(0);
    }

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
    IconBase<Context>::IconBase(Position position) noexcept
        : m_Position(position)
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
        g2d.drawImage(m_Selected ? Context.imageForOn : Context.imageForOff, m_Position.x, m_Position.y);
    }

    constexpr static const int IconWidth = 36;
    constexpr static const int IconHeight = 36;

    // アイコンの元データ (RGB565、上位と下位のバイトが逆) を ARGB4444 に変換する。
    // 濃さを画素ごとに持たせておくと、drawImage() だけで半透明に重なる。
    // constexpr なのでコンパイル時に計算され、結果はフラッシュに置かれる
    template <std::size_t Size>
    constexpr std::array<uint16_t, Size> ToArgb4444(const uint16_t (&source)[Size])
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
            const uint16_t alpha = color == 0 ? 6 : 9; // 黒は 6/15、ほかは 9/15 の濃さ
            const uint16_t r = color >> 12;
            const uint16_t g = (color >> 7) & 0xF;
            const uint16_t b = (color >> 1) & 0xF;
            ret[i] = static_cast<uint16_t>(alpha << 12 | r << 8 | g << 4 | b);
        }
        return ret;
    }

    template <std::size_t Size>
    g2::Texture MakeIconTexture(const std::array<uint16_t, Size>& image)
    {
        return g2::makeTexture(g2::PixelFormat::ARGB4444, IconWidth, IconHeight, image.data());
    }

    constexpr static const uint16_t StartIconOnSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/StartOn.h"
    };
    constexpr static const auto StartIconOnImage = ToArgb4444(StartIconOnSource);

    constexpr static const uint16_t StartIconOffSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/StartOff.h"
    };
    constexpr static const auto StartIconOffImage = ToArgb4444(StartIconOffSource);

    const IconContext StartIconContext = { 0, MakeIconTexture(StartIconOnImage), MakeIconTexture(StartIconOffImage) };

    constexpr static const uint16_t PauseIconOnSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/PauseOn.h"
    };
    constexpr static const auto PauseIconOnImage = ToArgb4444(PauseIconOnSource);

    constexpr static const uint16_t PauseIconOffSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/PauseOff.h"
    };
    constexpr static const auto PauseIconOffImage = ToArgb4444(PauseIconOffSource);

    const IconContext PauseIconContext = { 1, MakeIconTexture(PauseIconOnImage), MakeIconTexture(PauseIconOffImage) };

    constexpr static const uint16_t RandomizeIconOnSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/RandomizeOn.h"
    };
    constexpr static const auto RandomizeIconOnImage = ToArgb4444(RandomizeIconOnSource);

    constexpr static const uint16_t RandomizeIconOffSource[IconWidth * IconHeight] = {
#include "GameOfLifeOnCube/Data/Icon/RandomizeOff.h"
    };
    constexpr static const auto RandomizeIconOffImage = ToArgb4444(RandomizeIconOffSource);

    const IconContext RandomizeIconContext = { 2, MakeIconTexture(RandomizeIconOnImage), MakeIconTexture(RandomizeIconOffImage) };

}

namespace {

    constexpr static const uint16_t BackGroundImageL[36 * 200] =
    {
#include "GameOfLifeOnCube/Data/BackGround/L.h"
    };

    constexpr static const uint16_t BackGroundImageM[200 * 200] =
    {
#include "GameOfLifeOnCube/Data/BackGround/M.h"
    };

    constexpr static const uint16_t BackGroundImageR[36 * 200] =
    {
#include "GameOfLifeOnCube/Data/BackGround/R.h"
    };

}

    BackGround::BackGround(Position position) noexcept
    : m_Position(position)
    {
    }

    void BackGround::DrawBackground(g2::Graphics2D& g2d) noexcept
    {
        constexpr auto Format = g2::PixelFormat::RGB565_SWAPPED;
        g2d.drawImage(g2::makeTexture(Format,  36, 200, BackGroundImageL), m_Position.x,       m_Position.y);
        g2d.drawImage(g2::makeTexture(Format, 200, 200, BackGroundImageM), m_Position.x +  36, m_Position.y);
        g2d.drawImage(g2::makeTexture(Format,  36, 200, BackGroundImageR), m_Position.x + 236, m_Position.y);
    }

namespace {

    // キューブの座標は、右が+x、下が+y、画面の奥が+z
    const g3::vec3f CubeVertex[8] = {
        { -1.0,  1.0, -1.0 },
        {  1.0,  1.0, -1.0 },
        {  1.0,  1.0,  1.0 },
        { -1.0,  1.0,  1.0 },
        { -1.0, -1.0, -1.0 },
        {  1.0, -1.0, -1.0 },
        {  1.0, -1.0,  1.0 },
        { -1.0, -1.0,  1.0 }
    };

    struct CubeFace
    {
        uint8_t vertex[4];   // テクスチャの左上、右上、右下、左下に当たる頂点
        Vector3d normal;     // 面の外向き
        uint16_t aliveColor; // ARGB4444。A = 9 (9/15 の濃さ)
    };

    const CubeFace CubeFaces[6] = {
        { { 0, 1, 5, 4 }, {  0.0,  0.0, -1.0 }, 0x9F00 },
        { { 1, 2, 6, 5 }, {  1.0,  0.0,  0.0 }, 0x90F0 },
        { { 2, 3, 7, 6 }, {  0.0,  0.0,  1.0 }, 0x900F },
        { { 3, 0, 4, 7 }, { -1.0,  0.0,  0.0 }, 0x9FF0 },
        { { 3, 2, 1, 0 }, {  0.0,  1.0,  0.0 }, 0x90FF },
        { { 4, 5, 6, 7 }, {  0.0, -1.0,  0.0 }, 0x9F0F },
    };

    const uint16_t DeadColor = 0x6000; // 黒、6/15 の濃さ

    // キューブの姿勢を、ShapoGFX の行列 (列優先) に直す。
    // ShapoGFX は上が+y、手前が+zなので、yとzの符号を反転する
    g3::mat4f ToMatrix(const Axes3d& axes) noexcept
    {
        const Vector3d column[3] = { axes.x, axes.y, axes.z };
        auto ret = g3::mat4f::identity();
        for (int i = 0; i < 3; i++)
        {
            ret.m[i * 4 + 0] =  column[i].x;
            ret.m[i * 4 + 1] = -column[i].y;
            ret.m[i * 4 + 2] = -column[i].z;
        }
        return ret;
    }

}

    Cube::Cube(Position position, int length, long seed) noexcept
    : m_Position(position)
    , m_Length(length)
    , m_Attitude{
        { 1.0, 0.0, 0.0 },
        { 0.0, 1.0, 0.0 },
        { 0.0, 0.0, 1.0 }
    }
    , m_AttitudeDelta{
        { 0.0, 0.0, 0.0 },
        { 0.0, 0.0, 0.0 },
        { 0.0, 0.0, 0.0 }
    }
    {
        GetGameOfLife(seed);

        static_assert(CellCount == GameOfLifeCol && CellCount == GameOfLifeRow, "1 cell = 1 texel");

        for (int i = 0; i < FaceCount; i++)
        {
            m_Texture[i] = g2::makeTexture(g2::PixelFormat::ARGB4444, CellCount, CellCount, m_Pixels[i]);

            auto& material = m_Material[i];
            material = {};
            material.diffuse = { 1, 1, 1, 1 }; // 照明を使わないので、テクスチャの色がそのまま出る
            material.texture = &m_Texture[i];
            material.blendMode = g3::BlendMode::ALPHA;
            // 半透明で裏側の面も透けて見えるので、両面を描く
            material.flags = g3::MaterialFlags::TEXTURE | g3::MaterialFlags::DOUBLE_SIDED;
        }
    }

    void Cube::Update() noexcept
    {
        GetGameOfLife().Next();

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

    void Cube::BuildScene(g3::Graphics3D& g3d) noexcept
    {
        g3d.pushState();
        g3d.loadIdentity();
        g3d.translate(m_Position.x, m_Position.y, -500.0f); // カメラは原点から-zを向いている
        g3d.scale(m_Length * 0.5f, m_Length * 0.5f, m_Length * 0.5f);
        g3d.transform(ToMatrix(m_Attitude));

        // 半透明は奥から順に重ねないと色が変わる。奥を向いた面のレイヤー、手前を向いた面の
        // レイヤーの順に開くと、後のレイヤーが必ず上に重なる。同じ向きの面どうしは画面上で
        // 重ならないので、奥行きの比較 (depth) は要らない
        for (const bool facesViewer : { false, true })
        {
            g3d.beginLayer(g3::LayerFlags::NO_DEPTH);
            for (int i = 0; i < FaceCount; i++)
            {
                const auto normal = Transform(m_Attitude, { 0, 0, 0 }, CubeFaces[i].normal);
                if ((normal.z < 0) == facesViewer)
                {
                    UpdateTexture(i);
                    PutFace(g3d, i);
                }
            }
        }
        g3d.endLayer();
        g3d.popState();
    }

    void Cube::UpdateTexture(int faceIndex) noexcept
    {
        const bool* pCells = GetGameOfLife().GetCurrent(faceIndex);
        for (int i = 0; i < CellCount * CellCount; i++)
        {
            m_Pixels[faceIndex][i] = pCells[i] ? CubeFaces[faceIndex].aliveColor : DeadColor;
        }
    }

    void Cube::PutFace(g3::Graphics3D& g3d, int faceIndex) noexcept
    {
        const auto& face = CubeFaces[faceIndex];
        const g3::vec3f normal = { face.normal.x, face.normal.y, face.normal.z };

        // uv はテクスチャ上の位置 (0から1)。4つの頂点に四隅を割り当てると、間はライブラリが補間する
        const g3::Vertex vertices[4] = {
            { CubeVertex[face.vertex[0]], normal, { 0, 0 }, g3::VERTEX_WHITE },
            { CubeVertex[face.vertex[1]], normal, { 1, 0 }, g3::VERTEX_WHITE },
            { CubeVertex[face.vertex[2]], normal, { 1, 1 }, g3::VERTEX_WHITE },
            { CubeVertex[face.vertex[3]], normal, { 0, 1 }, g3::VERTEX_WHITE },
        };
        static const uint16_t Indices[6] = { 0, 1, 2, 0, 2, 3 }; // 四角形を三角形2枚にする

        const g3::VertexBuffer vertexBuffer = { 4, vertices };
        const g3::Primitive primitive = {
            g3::PrimitiveType::TRIANGLES, 0, 6, &vertexBuffer, Indices, &m_Material[faceIndex]
        };
        // 変換した結果はこの中でレンダラーに写されるので、頂点はローカル変数でよい
        g3d.putPrimitive(primitive);
    }

    InputEvent::InputEvent(IInput* pInput) noexcept
        : m_pInput(pInput)
    {
    }

    void InputEvent::Update() noexcept
    {
        switch (m_pInput->Get())
        {
            case InputFlag::Select:
                g_SelectedIconKind = g_SelectedIconKind == 2 ? -1 : g_SelectedIconKind + 1;
                break;
            case InputFlag::Enter:
                GetGameOfLife().SetState(g_SelectedIconKind);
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
