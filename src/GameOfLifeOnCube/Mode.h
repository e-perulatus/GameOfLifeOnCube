#pragma once

namespace Gol3d {

enum class Mode
{
    Metal,   // 部屋が映り込む金属のキューブ
    Classic, // 宇宙の背景と半透明のキューブ
};

// 今どちらのモードを表示しているか。メニューが切り替え、各オブジェクトは IsActive() で見る
class ModeSwitch
{
public:
    Mode Get() const noexcept
    {
        return m_Mode;
    }

    void Toggle() noexcept
    {
        m_Mode = m_Mode == Mode::Metal ? Mode::Classic : Mode::Metal;
    }

private:
    Mode m_Mode = Mode::Metal;
};

}
