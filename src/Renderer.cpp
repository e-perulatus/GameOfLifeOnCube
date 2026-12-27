#include "Renderer.h"
#include "MFrameWork.h"

namespace g2 = shapoco::gfx2d;
namespace g3 = shapoco::gfx3d;

bool Renderer::Initialize() noexcept
{
    auto config = g3::defaultConfig(ScreenWidth, ScreenHeight, m_Arena, sizeof(m_Arena));
    config.renderContexts = CoreCount; // render() を同時に呼ぶ数
    m_Graphics3D.init(config);

    // 遠近のない平行投影。画面の中心が原点で、3D空間の1が画面の1ピクセルになる
    m_Graphics3D.setOrthographicProjection(
        -ScreenWidth / 2.0f, ScreenWidth / 2.0f,
        -ScreenHeight / 2.0f, ScreenHeight / 2.0f,
        1.0f, 1000.0f);

    // 3Dのない所を塗りつぶさず、先に描いた2Dの背景を残す
    m_Graphics3D.disableClear();

    return m_Graphics3D.isInitialized();
}

void Renderer::BeginFrame() noexcept
{
    // 面の登録。頂点の座標変換はここで済み、結果が作業メモリに残る
    m_Graphics3D.beginScene();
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
