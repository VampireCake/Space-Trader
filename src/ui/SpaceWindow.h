#pragma once

#include "SpaceCanvas.h"

#include <gui/Window.h>
#include <memory>

namespace space
{
class WindowStorage
{
protected:
    std::unique_ptr<SpaceCanvas> _canvas;
};

class SpaceWindow final : private WindowStorage, public gui::Window
{
public:
    SpaceWindow() : gui::Window(gui::Geometry(50, 35, 1360, 900))
    {
        setTitle("Space Trader V4");
        _canvas = std::make_unique<SpaceCanvas>();
        setCentralView(_canvas.get());
        enableFocusEvents(); 
    }

    ~SpaceWindow() override
    {
        _canvas->stopAnimation();
    }

protected:
    // Gubitak fokusa prozora pauzira simulaciju
    void onFocusLost() override
    {
        _canvas->suspend();
    }

    void onClose() override
    {
        _canvas->stopAnimation();
        gui::Window::onClose();
    }
};
}
