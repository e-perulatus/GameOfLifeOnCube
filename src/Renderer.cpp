#include "Renderer.h"
#include "MFrameWork.h"

namespace g2 = shapoco::gfx2d;
namespace g3 = shapoco::gfx3d;

namespace {

    // カメラの位置と、縦の視野角 (ラジアン。約45度)。どちらに回しても、キューブが
    // 描き直す範囲 (高さ200ピクセル) とアイコンの間に収まる大きさにしてある
    const g3::vec3f CameraPosition = { 0, 0.7f, 4.6f };
    const g3::vec3f CameraTarget = { 0, 0, 0 };
    constexpr float FieldOfViewY = 0.79f;

}

bool Renderer::Initialize(void* pArena) noexcept
{
    if (pArena == nullptr)
    {
        return false;
    }

    // ライブラリは自分でメモリを確保しないので、作業メモリを渡す
    auto config = g3::defaultConfig(ScreenWidth, ScreenHeight, pArena, ArenaSize);
    config.renderContexts = CoreCount; // render() を同時に呼ぶ数
    m_Graphics3D.init(config);

    m_Graphics3D.setPerspectiveProjection(
        FieldOfViewY, static_cast<float>(ScreenWidth) / ScreenHeight, 0.1f, 30.0f);

    // 3Dのない所を塗りつぶさず、先に描いた2Dを残す (今は壁が全体を覆うので、塗る必要もない)
    m_Graphics3D.disableClear();

    return m_Graphics3D.isInitialized();
}

void Renderer::BeginFrame() noexcept
{
    // 面の登録。頂点の座標変換はここで済み、結果が作業メモリに残る
    m_Graphics3D.beginScene();
    // 最初に呼ぶ lookAt() は、環境マップの向きも決める。このあとキューブを回しても、
    // 映り込む部屋は回らない
    m_Graphics3D.lookAt(CameraPosition, CameraTarget);
    MFW::BuildScene(m_Graphics3D);
    m_Graphics3D.endScene();

    m_Graphics3D.beginRender();
    m_NextStrip = 0;
}

void Renderer::DrawStrips(int core, Output& output) noexcept
{
    // ここから EndFrame() までは登録した面を読むだけなので、2つのコアで同時に描ける
    while (true)
    {
        const int y = ViewY + m_NextStrip++ * StripRows;
        if (y >= ViewY + ViewHeight)
        {
            return;
        }

        const int remaining = ViewY + ViewHeight - y;
        const int rows = remaining < StripRows ? remaining : StripRows;
        uint16_t* pPixels = m_Strip[core][m_StripIndex[core]];

        // RGB565_SWAPPED は液晶が受け取るバイト順なので、そのまま転送できる
        const g2::Surface strip = g2::makeSurface(g2::PixelFormat::RGB565_SWAPPED, ViewWidth, rows, pPixels);

        // 画面の座標で描けるように、帯の左上のぶんだけずらす
        g2::Graphics2D g2d(strip);
        g2d.translate(-ViewX, -y);

        MFW::DrawBackground(g2d);
        m_Graphics3D.render(core, ViewX, y, ViewWidth, rows, strip);
        MFW::DrawForeground(g2d);

        output.Send(ViewX, y, ViewWidth, rows, pPixels);
        m_StripIndex[core] ^= 1;
    }
}

void Renderer::EndFrame() noexcept
{
    m_Graphics3D.endRender();
}
