#include <Arduino.h>

// M5Core2.h は BLACK や RED などを #define する。ShapoGFX にも同じ名前の定数があり、
// 後から読むとコンパイルエラーになるため、ShapoGFX を使うヘッダーを先に読む
#include "MFrameWork.h"
#include "GameOfLifeOnCube.h"
#include "Renderer.h"

#include <M5Core2.h>

#define LGFX_M5STACK_CORE2
#include <LovyanGFX.hpp>
#include <LGFX_AUTODETECT.hpp>

namespace {
    LGFX g_Lcd;
    Renderer g_Renderer;

    // 世代と回転は1コマに1回進む。描画が速くなっても動きの速さが変わらないように、
    // コマの間隔を固定する (毎秒25回)
    constexpr uint32_t FrameInterval = 1000000 / 25; // マイクロ秒
}

namespace {

    class InputImpl : public Gol3d::IInput
    {
    public:
        virtual Gol3d::InputFlag Get() const noexcept final
        {
            auto flag = static_cast<uint8_t>(Gol3d::InputFlag::None);
            if (M5.BtnA.wasPressed())
            {
                flag |= static_cast<uint8_t>(Gol3d::InputFlag::Select);
            }
            if (M5.BtnB.wasPressed())
            {
                flag |= static_cast<uint8_t>(Gol3d::InputFlag::Enter);
            }
            if (M5.BtnC.wasPressed())
            {
                flag |= static_cast<uint8_t>(Gol3d::InputFlag::Cancel);
            }
            return static_cast<Gol3d::InputFlag>(flag);
        }
        virtual Gol3d::Position GetTouchMove() const noexcept final
        {
            Gol3d::Position ret = {};
            auto pressPoint = M5.Touch.getPressPoint();
            if ((pressPoint.x != -1 && pressPoint.y != -1) &&
                (m_PrevPressPoint.x != -1 && m_PrevPressPoint.y != -1))
            {
                ret = { pressPoint.x - m_PrevPressPoint.x, m_PrevPressPoint.y - pressPoint.y };
            }
            m_PrevPressPoint = pressPoint;
            return ret;
        }
    private:
        mutable Point m_PrevPressPoint;
    } g_Input;

    // 描き終わった帯を液晶に送る
    class LcdOutput : public Renderer::Output
    {
    public:
        void Initialize() noexcept
        {
            m_Mutex = xSemaphoreCreateMutex();
        }

        virtual void Send(int x, int y, int width, int rows, const uint16_t* pPixels) noexcept final
        {
            // 液晶への線は1本なので、2つのコアが同時に使わないようにする
            xSemaphoreTake(m_Mutex, portMAX_DELAY);

            // 1つ前の帯が送り終わるのを待ってから、DMAで転送を始める。
            // 転送はCPUを使わずに進むので、その間に次の帯を描ける
            g_Lcd.waitDMA();
            g_Lcd.pushImageDMA(x, y, width, rows, reinterpret_cast<const lgfx::swap565_t*>(pPixels));

            xSemaphoreGive(m_Mutex);
        }

    private:
        SemaphoreHandle_t m_Mutex = nullptr;
    } g_LcdOutput;

    // loop() はコア1で動く。コア0ではこのタスクが、同じコマの帯を手分けして描く
    TaskHandle_t g_DrawTask = nullptr;
    SemaphoreHandle_t g_DrawTaskDone = nullptr;

    void DrawTaskFunction(void*)
    {
        while (true)
        {
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY); // DrawFrame() の合図を待つ
            g_Renderer.DrawStrips(0, g_LcdOutput);
            xSemaphoreGive(g_DrawTaskDone);
        }
    }

    void DrawFrame() noexcept
    {
        g_Lcd.startWrite();
        g_Renderer.BeginFrame();

        xTaskNotifyGive(g_DrawTask);
        g_Renderer.DrawStrips(1, g_LcdOutput);
        xSemaphoreTake(g_DrawTaskDone, portMAX_DELAY); // コア0が描き終わるのを待つ

        g_Renderer.EndFrame();
        g_Lcd.waitDMA(); // 最後の帯の転送が終わるのを待つ
        g_Lcd.endWrite();
    }

    void DrawFrameRate(uint32_t drawTime) noexcept
    {
        static uint32_t s_FrameCount = 0;
        static uint32_t s_StartTime = micros();

        s_FrameCount++;
        const uint32_t now = micros();
        if (now - s_StartTime >= 1000000)
        {
            // draw は1コマの描画と転送にかかった時間。40msを超えるとfpsが25を下回る
            g_Lcd.setCursor(10, 10);
            g_Lcd.printf("fps: %2u  draw: %3u ms", (unsigned)s_FrameCount, (unsigned)(drawTime / 1000));
            s_FrameCount = 0;
            s_StartTime = now;
        }
    }

}

void setup()
{
    setCpuFrequencyMhz(240);

    // 内蔵メモリは、ほかの初期化で細切れになる前に、大きい塊を先に取っておく
    void* const pArena = heap_caps_malloc(Renderer::ArenaSize, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    M5.begin();
    ::g_Lcd.init();

    // 部屋の絵は内蔵メモリに入らないので、遅いが広い外付けの PSRAM に置く
    void* const pRoomBuffers = heap_caps_malloc(sizeof(Gol3d::Room::Buffers), MALLOC_CAP_SPIRAM);

    if (!::g_Renderer.Initialize(pArena) || pRoomBuffers == nullptr)
    {
        ::g_Lcd.println(pRoomBuffers == nullptr ? "Room: out of PSRAM" : "Renderer: out of memory");
        while (true)
        {
            delay(1000);
        }
    }

    ::g_LcdOutput.Initialize();
    ::g_DrawTaskDone = xSemaphoreCreateBinary();
    xTaskCreatePinnedToCore(DrawTaskFunction, "DrawTask", 8192, nullptr, 1, &::g_DrawTask, 0);

    const Gol3d::Position view = { Renderer::ViewX, Renderer::ViewY };
    const long seed = analogRead(26);

    static Gol3d::ModeSwitch s_Mode;
    auto* const pMotion = new Gol3d::CubeMotion();
    auto* const pRoom = new Gol3d::Room(s_Mode, *static_cast<Gol3d::Room::Buffers*>(pRoomBuffers), seed);
    auto* const pClassicCube = new Gol3d::ClassicCube(s_Mode, *pMotion, 120, seed);
    auto* const pInputEvent = new Gol3d::InputEvent(
        &::g_Input, s_Mode, pRoom->GetLife(), pClassicCube->GetLife());

    // 同じ種類 (GetTypeValue()) のオブジェクトは、足した順に処理される
    for (MFW::IObject* const pObject : std::initializer_list<MFW::IObject*>{
        pInputEvent,
        pMotion,
        pRoom,
        new Gol3d::BackGround(s_Mode, view),
        new Gol3d::StartIcon(s_Mode, { view.x, view.y + 18 }),
        new Gol3d::PauseIcon(s_Mode, { view.x, view.y + 54 }),
        new Gol3d::RandomizeIcon(s_Mode, { view.x, view.y + 90 }),
        new Gol3d::ModeIcon(s_Mode, { view.x, view.y + 126 }),
        new Gol3d::Cube(s_Mode, *pMotion, *pRoom),
        pClassicCube,
    })
    {
        MFW::AddObject(std::unique_ptr<MFW::IObject>(pObject));
    }
}

void loop()
{
    static uint32_t s_LastTime = micros();
    while (micros() - s_LastTime < FrameInterval)
    {
        delay(1);
    }
    s_LastTime += FrameInterval;
    if (micros() - s_LastTime >= FrameInterval)
    {
        s_LastTime = micros(); // 間に合わなかったぶんは取り戻さず、ここから数え直す
    }

    M5.update();
    MFW::Update();

    const uint32_t drawStart = micros();
    DrawFrame();
    DrawFrameRate(micros() - drawStart);
}
