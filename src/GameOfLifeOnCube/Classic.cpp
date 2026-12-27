#include "Classic.h"

#include "../GameOfLifeOnCube.h"
#include "../Renderer.h"

namespace g2 = shapoco::gfx2d;
namespace g3 = shapoco::gfx3d;

namespace Gol3d {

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

    BackGround::BackGround(const ModeSwitch& mode, Position position) noexcept
    : m_Mode(mode)
    , m_Position(position)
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
        g3::vec3f normal;    // 面の外向き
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

}

    ClassicCube::ClassicCube(const ModeSwitch& mode, const CubeMotion& motion, int length, long seed) noexcept
    : m_Mode(mode)
    , m_Motion(motion)
    , m_Length(length)
    , m_Life(m_Glow, seed)
    {
        for (int i = 0; i < ClassicLife::FaceCount; i++)
        {
            m_Texture[i] = g2::makeTexture(
                g2::PixelFormat::ARGB4444, ClassicLife::Size, ClassicLife::Size, m_Pixels[i]);

            auto& material = m_Material[i];
            material = {};
            material.diffuse = { 1, 1, 1, 1 }; // 照明を使わないので、テクスチャの色がそのまま出る
            material.texture = &m_Texture[i];
            material.blendMode = g3::BlendMode::ALPHA;
            // 半透明で裏側の面も透けて見えるので、両面を描く
            material.flags = g3::MaterialFlags::TEXTURE | g3::MaterialFlags::DOUBLE_SIDED;
        }
    }

    void ClassicCube::Update() noexcept
    {
        m_Life.Next(); // 従来と同じく、1コマに1世代
    }

    void ClassicCube::BuildScene(g3::Graphics3D& g3d) noexcept
    {
        // 遠近のない平行投影。画面の中心が原点で、3D空間の1が画面の1ピクセルになる
        g3d.setOrthographicProjection(
            -Renderer::ScreenWidth / 2.0f, Renderer::ScreenWidth / 2.0f,
            -Renderer::ScreenHeight / 2.0f, Renderer::ScreenHeight / 2.0f,
            1.0f, 1000.0f);

        const auto attitude = m_Motion.GetMatrix();
        const float scale = m_Length * 0.5f;

        g3d.pushState();
        g3d.translate(0, 0, -500.0f); // カメラは原点から-zを向いている
        g3d.transform(attitude);
        // 頂点の表は下が+y、奥が+zなので、yとzを反転して ShapoGFX の向きに合わせる
        g3d.scale(scale, -scale, -scale);

        // 半透明は奥から順に重ねないと色が変わる。奥を向いた面のレイヤー、手前を向いた面の
        // レイヤーの順に開くと、後のレイヤーが必ず上に重なる。同じ向きの面どうしは画面上で
        // 重ならないので、奥行きの比較 (depth) は要らない
        for (const bool facesViewer : { false, true })
        {
            g3d.beginLayer(g3::LayerFlags::NO_DEPTH);
            for (int i = 0; i < ClassicLife::FaceCount; i++)
            {
                const auto& normal = CubeFaces[i].normal;
                const auto direction = attitude.transformDir({ normal.x, -normal.y, -normal.z });
                if ((direction.z > 0) == facesViewer)
                {
                    UpdateTexture(i);
                    PutFace(g3d, i);
                }
            }
        }
        g3d.endLayer();
        g3d.popState();
    }

    void ClassicCube::UpdateTexture(int faceIndex) noexcept
    {
        uint16_t* pPixel = m_Pixels[faceIndex];
        for (int y = 0; y < ClassicLife::Size; y++)
        {
            const uint32_t row = m_Life.GetAlive(faceIndex, y);
            for (int x = 0; x < ClassicLife::Size; x++)
            {
                *pPixel++ = (row >> x & 1) ? CubeFaces[faceIndex].aliveColor : DeadColor;
            }
        }
    }

    void ClassicCube::PutFace(g3::Graphics3D& g3d, int faceIndex) noexcept
    {
        const auto& face = CubeFaces[faceIndex];
        const auto& normal = face.normal;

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

}
