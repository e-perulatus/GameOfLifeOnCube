#include "Renderer.h"
#include "MFrameWork.h"

namespace g2 = shapoco::gfx2d;
namespace g3 = shapoco::gfx3d;

bool Renderer::Initialize() noexcept
{
    m_Graphics3D.init(ScreenWidth, ScreenHeight, m_Arena, sizeof(m_Arena));

    // 遠近のない平行投影。画面の中心が原点で、3D空間の1が画面の1ピクセルになる
    m_Graphics3D.setOrthographicProjection(
        -ScreenWidth / 2.0f, ScreenWidth / 2.0f,
        -ScreenHeight / 2.0f, ScreenHeight / 2.0f,
        1.0f, 1000.0f);

    // 3Dのない所を塗りつぶさず、先に描いた2Dの背景を残す
    m_Graphics3D.disableClear();

    return m_Graphics3D.isInitialized();
}

void Renderer::DrawFrame(Output& output) noexcept
{
    // 面の登録。頂点の座標変換はここで済み、結果が作業メモリに残る
    m_Graphics3D.beginScene();
    MFW::BuildScene(m_Graphics3D);
    m_Graphics3D.endScene();

    m_Graphics3D.beginRender();
    for (int y = ViewY; y < ViewY + ViewHeight; y += StripRows)
    {
        const int remaining = ViewY + ViewHeight - y;
        const int rows = remaining < StripRows ? remaining : StripRows;
        uint16_t* pPixels = m_Strip[m_StripIndex];

        // RGB565_SWAPPED は液晶が受け取るバイト順なので、そのまま転送できる
        const g2::Surface strip = g2::makeSurface(g2::PixelFormat::RGB565_SWAPPED, ViewWidth, rows, pPixels);

        // 画面の座標で描けるように、帯の左上のぶんだけずらす
        g2::Graphics2D g2d(strip);
        g2d.translate(-ViewX, -y);

        MFW::DrawBackground(g2d);
        m_Graphics3D.render(ViewX, y, ViewWidth, rows, strip);
        MFW::DrawForeground(g2d);

        output.Send(ViewX, y, ViewWidth, rows, pPixels);
        m_StripIndex ^= 1;
    }
    m_Graphics3D.endRender();
}
