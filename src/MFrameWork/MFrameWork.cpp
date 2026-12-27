#include <set>
#include "../MFrameWork.h"

namespace MFW {

namespace {
    typedef std::unique_ptr<IObject> ObjectPointer;
    struct ObjectPointerComparer
    {
        bool operator()(const ObjectPointer& a, const ObjectPointer& b) const
        {
            return a->GetTypeValue() < b->GetTypeValue();
        }
    };
    typedef std::multiset<ObjectPointer, ObjectPointerComparer> ObjectContainer;

    ObjectContainer g_Objects;
}

    void AddObject(std::unique_ptr<IObject>&& pObject) noexcept
    {
        g_Objects.emplace(std::move(pObject));
    }

    void Update() noexcept
    {
        for (auto& obj : g_Objects)
        {
            if (obj->IsActive())
            {
                obj->Update();
            }
        }
    }

    void DrawBackground(shapoco::gfx2d::Graphics2D& g2d) noexcept
    {
        for (auto& obj : g_Objects)
        {
            if (obj->IsActive())
            {
                obj->DrawBackground(g2d);
            }
        }
    }

    void BuildScene(shapoco::gfx3d::Graphics3D& g3d) noexcept
    {
        for (auto& obj : g_Objects)
        {
            if (obj->IsActive())
            {
                obj->BuildScene(g3d);
            }
        }
    }

    void DrawForeground(shapoco::gfx2d::Graphics2D& g2d) noexcept
    {
        for (auto& obj : g_Objects)
        {
            if (obj->IsActive())
            {
                obj->DrawForeground(g2d);
            }
        }
    }

}