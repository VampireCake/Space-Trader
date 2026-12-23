#pragma once

#include "Controller.h"

#include <gui/Canvas.h>
#include <gui/Font.h>
#include <chrono>
#include <map>
#include <memory>
#include <unordered_map>

namespace space
{
    class SpaceCanvas final : public gui::Canvas
    {
    public:
        SpaceCanvas();
        ~SpaceCanvas() override = default;
        void suspend();

    protected:
        // natID poziva ove metode pri crtanju i ulaznim dogadjajima
        void onInitialAppearance() override;
        void onClose() override;
        void onDraw(const gui::Rect& dirty) override;
        void onResize(const gui::Size& size) override;
        bool onKeyPressed(const gui::Key& key) override;
        bool onKeyReleased(const gui::Key& key) override;
        void onPrimaryButtonPressed(const gui::InputDevice& device) override;
        void onPrimaryButtonReleased(const gui::InputDevice& device) override;
        void onSecondaryButtonPressed(const gui::InputDevice& device) override;
        void onCursorMoved(const gui::InputDevice& device) override;
        void onCursorDragged(const gui::InputDevice& device) override;
        bool onScroll(const gui::InputDevice& device) override;
        void onFocusOut() override;

    private:
        // Kontroler ne zavisi od natID biblioteke
        Controller _controller;

        std::chrono::steady_clock::time_point _lastFrame;


        std::unordered_map<std::uint32_t, td::ColorID> _colors;
        std::map<int, std::unique_ptr<gui::Font>> _fonts;

        // Faktor izmedju logicke velicine scene i stvarne velicine Canvasa
        double _displayScale = 1.0;


        void initializeColors();
        const gui::Font* font(int size);
        void paint(const DrawCommand& command);
        char translateKey(const gui::Key& key) const;
        Vec2 pointerPosition(const gui::InputDevice& device) const;
        static std::string savePath();
    };
}
