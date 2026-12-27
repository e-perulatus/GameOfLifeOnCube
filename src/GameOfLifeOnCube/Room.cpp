#include "Room.h"
#include "../Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace g2 = shapoco::gfx2d;
namespace g3 = shapoco::gfx3d;

namespace Gol3d {

    const FaceFrame FaceFrames[Life::FaceCount] = {
        { {  0,  0,  1 }, {  1,  0,  0 }, { 0, 1,  0 } }, // 手前 (カメラの後ろ)
        { {  1,  0,  0 }, {  0,  0, -1 }, { 0, 1,  0 } }, // 右
        { {  0,  0, -1 }, { -1,  0,  0 }, { 0, 1,  0 } }, // 奥
        { { -1,  0,  0 }, {  0,  0,  1 }, { 0, 1,  0 } }, // 左
        { {  0, -1,  0 }, {  1,  0,  0 }, { 0, 0,  1 } }, // 床
        { {  0,  1,  0 }, {  1,  0,  0 }, { 0, 0, -1 } }, // 天井
    };

namespace {

    constexpr int BehindCamera = 0; // カメラの後ろの壁。映り込みだけに使い、直接は描かない
    constexpr int Floor = 4;
    constexpr int Ceiling = 5;

    // カメラの位置と、縦の視野角 (ラジアン。約45度)。どちらに回しても、キューブが
    // 描き直す範囲 (高さ200ピクセル) とアイコンの間に収まる大きさにしてある
    const g3::vec3f CameraPosition = { 0, 0.7f, 4.6f };
    const g3::vec3f CameraTarget = { 0, 0, 0 };
    constexpr float FieldOfViewY = 0.79f;

    // 部屋の半分の大きさ (キューブの半分は1)。変わるのは直接見える壁だけで、映り込みは
    // 変わらない。環境マップは、壁が無限に遠いものとして反射の向きだけで色を決めるため
    constexpr float RoomHalfSize = 5.0f;

    // 壁を分ける数。手前の面 (near) をまたぐ三角形は丸ごと描かれないので、
    // カメラの横まで続く壁は、分けておかないと見えるはずの部分まで消える
    constexpr int WallDivisions = 4;

    struct Rgb
    {
        float r;
        float g;
        float b;
    };

    Rgb Mix(const Rgb& a, const Rgb& b, float t) noexcept
    {
        return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t };
    }

    // 液晶が受け取るバイト順の RGB565 にする。描き込み先と同じ形式の絵は、画素を
    // 変換せずに写すだけで済むので速い
    uint16_t ToPixel(const Rgb& color, float brightness) noexcept
    {
        const auto quantize = [brightness](float value, int max)
        {
            return static_cast<int>(std::min(value * brightness, 1.0f) * max + 0.5f);
        };
        const int pixel = quantize(color.r, 31) << 11 | quantize(color.g, 63) << 5 | quantize(color.b, 31);
        return static_cast<uint16_t>(pixel >> 8 | pixel << 8);
    }

    const Rgb White = { 1, 1, 1 };
    const Rgb Afterglow = { 0.20f, 0.22f, 0.27f };
    const Rgb FaceColors[Life::FaceCount] = {
        { 1.0f, 0.25f, 0.2f },
        { 0.3f, 1.0f, 0.35f },
        { 0.3f, 0.5f, 1.0f },
        { 1.0f, 0.85f, 0.2f },
        { 0.2f, 0.9f, 1.0f },
        { 1.0f, 0.35f, 0.95f },
    };

    Rgb GetGlowColor(int face, int glow) noexcept
    {
        const Rgb& color = FaceColors[face];
        if (glow <= Life::GlowAlive)
        {
            return Mix(Afterglow, color, static_cast<float>(glow) / Life::GlowAlive);
        }
        return Mix(color, White, static_cast<float>(glow - Life::GlowAlive) / (Life::GlowBorn - Life::GlowAlive));
    }

    // 光っていないマスの色。金属らしさは、映り込む明るさの差で決まる。真っ黒な壁では
    // キューブが沈んで見えるので、上ほど明るい壁、暗い床、照明のある天井と、継ぎ目を描く
    Rgb GetWallColor(int face, int cell) noexcept
    {
        constexpr int Size = Life::Size;
        const int x = cell % Size;
        const int y = cell / Size;

        float value;
        if (face == Floor)
        {
            value = 0.10f;
        }
        else if (face == Ceiling)
        {
            const bool isLamp = std::abs(2 * x + 1 - Size) < Size * 7 / 16 &&
                                std::abs(2 * y + 1 - Size) < Size * 7 / 16;
            value = isLamp ? 0.90f : 0.36f;
        }
        else
        {
            value = 0.12f + 0.26f * (y + 0.5f) / Size;
        }
        if (x % (Size / 4) == 0 || y % (Size / 4) == 0)
        {
            value += 0.09f;
        }
        return { value * 0.88f, value * 0.96f, value * 1.12f };
    }

    // キューブに映る明るさ。本来は光の当たり方を頂点ごとに計算して絵の色に掛けるが、
    // ここでは絵のほうに明るさを含めておく。上を向いた所には天井が、下を向いた所には
    // 床が映るので、照明を当てたときに近い見た目になり、画素ごとの掛け算がなくなる
    float GetEnvBrightness(int face) noexcept
    {
        return face == Ceiling ? 1.2f : face == Floor ? 0.8f : 0.95f;
    }

    // 直接見える壁は、主役のキューブより暗くする
    constexpr float WallBrightness = 0.36f;

    // 部屋の中心から direction を見たときに見えるマス (盤面 * CellCount + マス)
    int GetCellInDirection(const g3::vec3f& direction) noexcept
    {
        // 向きが最も近い壁に当たる
        int face = 0;
        float distance = -1;
        for (int i = 0; i < Life::FaceCount; i++)
        {
            const float d = g3::dot(direction, FaceFrames[i].normal);
            if (d > distance)
            {
                distance = d;
                face = i;
            }
        }

        // 壁に届くまで direction を伸ばすと、壁の上の位置 (-1から1) が分かる
        const auto toIndex = [distance](float position)
        {
            const int index = static_cast<int>((position / distance + 1) * 0.5f * Life::Size);
            return std::min(std::max(index, 0), Life::Size - 1);
        };
        const int x = toIndex(g3::dot(direction, FaceFrames[face].x));
        const int y = toIndex(g3::dot(direction, FaceFrames[face].y));
        return face * Life::CellCount + y * Life::Size + x;
    }

    // 環境マップを左上から順にたどり、同じマスが横に続く区間ごとに visit(マス, 先頭の画素, 長さ) を呼ぶ
    template <typename Visitor>
    void ForEachEnvRun(Visitor&& visit) noexcept
    {
        constexpr int Width = Room::EnvWidth;
        constexpr int Height = Room::EnvHeight;

        for (int y = 0; y < Height; y++)
        {
            // 画素が表す向きは g3::envMapDir() が決める。三角関数は遅いので、横方向は
            // 水平線 (v = 0.5) での値を1行ぶん求めておき、縦方向は行ごとに1回だけ使う
            static g3::vec3f s_Horizon[Width];
            if (y == 0)
            {
                for (int x = 0; x < Width; x++)
                {
                    s_Horizon[x] = g3::envMapDir((x + 0.5f) / Width, 0.5f);
                }
            }
            const float height = g3::envMapDir(0.5f, (y + 0.5f) / Height).y;
            const float radius = std::sqrt(1 - height * height);

            int begin = 0;
            int current = -1;
            for (int x = 0; x <= Width; x++)
            {
                const int cell = x == Width ? -1 :
                    GetCellInDirection({ s_Horizon[x].x * radius, height, s_Horizon[x].z * radius });
                if (cell != current)
                {
                    if (current >= 0)
                    {
                        visit(current, y * Width + begin, x - begin);
                    }
                    begin = x;
                    current = cell;
                }
            }
        }
    }

}

    Room::Room(const ModeSwitch& mode, Buffers& buffers, long seed) noexcept
    : m_Mode(mode)
    , m_Buffers(buffers)
    , m_Life(buffers.glow, seed)
    {
        for (int face = 0; face < Life::FaceCount; face++)
        {
            for (int glow = 0; glow < Life::GlowLevels; glow++)
            {
                const Rgb color = GetGlowColor(face, glow);
                m_EnvPalette[face][glow] = ToPixel(color, GetEnvBrightness(face));
                m_WallPalette[face][glow] = ToPixel(color, WallBrightness);
            }

            m_WallTexture[face] = g2::makeTexture(
                g2::PixelFormat::RGB565_SWAPPED, Life::Size, Life::Size, m_Buffers.wall[face]);
            auto& material = m_WallMaterial[face];
            material = {};
            material.diffuse = { 1, 1, 1, 1 }; // 照明を使わないので、絵の色がそのまま出る
            material.texture = &m_WallTexture[face];
            material.flags = g3::MaterialFlags::TEXTURE;
        }
        m_EnvTexture = g2::makeTexture(
            g2::PixelFormat::RGB565_SWAPPED, EnvWidth, EnvHeight, m_Buffers.env);

        BuildEnvRuns();
        PaintChangedCells(); // 最初は全部のマスが「変わった」ことになっている
    }

    // どのマスが環境マップのどの画素に当たるかは変わらないので、起動時に1回だけ調べる
    void Room::BuildEnvRuns() noexcept
    {
        uint16_t* pBegin = m_Buffers.envRunBegin;
        std::fill_n(pBegin, Life::FaceCount * Life::CellCount + 1, 0);

        // 1回目で、マスごとの区間の数を数えて置き場所を決め、2回目で区間を書き込む。
        // 1つ後ろにずらして数えると、書き込み終わったときに pBegin[c] がマス c の先頭になる
        ForEachEnvRun([=](int cell, int, int) { pBegin[cell + 1]++; });
        int total = 0;
        for (int cell = 0; cell <= Life::FaceCount * Life::CellCount; cell++)
        {
            total += pBegin[cell];
            pBegin[cell] = static_cast<uint16_t>(total);
        }
        EnvRun* pRuns = m_Buffers.envRuns;
        ForEachEnvRun([=](int cell, int start, int length)
        {
            pRuns[pBegin[cell]++] = { static_cast<uint32_t>(start), static_cast<uint32_t>(length) };
        });
        for (int cell = Life::FaceCount * Life::CellCount; cell > 0; cell--)
        {
            pBegin[cell] = pBegin[cell - 1];
        }
        pBegin[0] = 0;
    }

    void Room::Update() noexcept
    {
        if (++m_FrameCount < FramesPerGeneration)
        {
            return;
        }
        m_FrameCount = 0;

        m_Life.Next();
        PaintChangedCells();
    }

    void Room::PaintChangedCells() noexcept
    {
        for (int face = 0; face < Life::FaceCount; face++)
        {
            for (int y = 0; y < Life::Size; y++)
            {
                // 立っているビットを下から順に取り出す
                for (uint64_t rest = m_Life.GetChanged(face, y); rest != 0; rest &= rest - 1)
                {
                    PaintCell(face, y * Life::Size + __builtin_ctzll(rest));
                }
            }
        }
    }

    void Room::PaintCell(int face, int cell) noexcept
    {
        uint16_t envColor;
        uint16_t wallColor;
        if (const int glow = m_Life.GetGlow(face, cell))
        {
            envColor = m_EnvPalette[face][glow];
            wallColor = m_WallPalette[face][glow];
        }
        else
        {
            const Rgb color = GetWallColor(face, cell);
            envColor = ToPixel(color, GetEnvBrightness(face));
            wallColor = ToPixel(color, WallBrightness);
        }

        m_Buffers.wall[face][cell] = wallColor;

        const uint16_t* pBegin = &m_Buffers.envRunBegin[face * Life::CellCount + cell];
        for (int i = pBegin[0]; i < pBegin[1]; i++)
        {
            const EnvRun run = m_Buffers.envRuns[i];
            std::fill_n(&m_Buffers.env[run.start], static_cast<int>(run.length), envColor);
        }
    }

    void Room::BuildScene(g3::Graphics3D& g3d) noexcept
    {
        // カメラを置く。このあとに登録するキューブにも効く
        g3d.setPerspectiveProjection(
            FieldOfViewY, static_cast<float>(Renderer::ScreenWidth) / Renderer::ScreenHeight, 0.1f, 30.0f);
        // 最初に呼ぶ lookAt() は、環境マップの向きも決める。このあとキューブを回しても、
        // 映り込む部屋は回らない
        g3d.lookAt(CameraPosition, CameraTarget);

        // 壁どうしは画面上で重ならないので、奥行きの比較は要らない
        g3d.beginLayer(g3::LayerFlags::NO_DEPTH);
        for (int face = 0; face < Life::FaceCount; face++)
        {
            if (face != BehindCamera)
            {
                PutWall(g3d, face);
            }
        }
        g3d.endLayer();
    }

    void Room::PutWall(g3::Graphics3D& g3d, int face) noexcept
    {
        constexpr int Side = WallDivisions + 1;
        const FaceFrame& frame = FaceFrames[face];

        // 盤面の (0, 0) の角から順に、格子の点を並べる
        g3::Vertex vertices[Side * Side];
        for (int j = 0; j < Side; j++)
        {
            for (int i = 0; i < Side; i++)
            {
                const float u = static_cast<float>(i) / WallDivisions;
                const float v = static_cast<float>(j) / WallDivisions;
                const auto position = frame.normal + frame.x * (2 * u - 1) + frame.y * (2 * v - 1);
                vertices[j * Side + i] = { position * RoomHalfSize, -frame.normal, { u, v }, g3::VERTEX_WHITE };
            }
        }

        // 三角形の表は、見る側から反時計回り。部屋の内側から見るので、盤面の向きとは逆に回す
        uint16_t indices[WallDivisions * WallDivisions * 6];
        int count = 0;
        for (int j = 0; j < WallDivisions; j++)
        {
            for (int i = 0; i < WallDivisions; i++)
            {
                const int a = j * Side + i;
                for (const int offset : { 0, Side + 1, 1, 0, Side, Side + 1 })
                {
                    indices[count++] = static_cast<uint16_t>(a + offset);
                }
            }
        }

        const g3::VertexBuffer vertexBuffer = { Side * Side, vertices };
        g3d.putPrimitive({
            g3::PrimitiveType::TRIANGLES, 0, static_cast<uint16_t>(count), &vertexBuffer, indices, &m_WallMaterial[face]
        });
    }

}
