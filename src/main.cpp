#include "ui/SpaceWindow.h"

#include <gui/Application.h>
#include <gui/WinMain.h>

namespace space
{
class SpaceApplication final : public gui::Application
{
public:
    SpaceApplication(int argc, const char** argv) : gui::Application(argc, argv)
    {
    }

protected:
    gui::Window* createInitialWindow() override
    {
        return new SpaceWindow();
    }
};
}

int main(int argc, const char* argv[])
{
    space::SpaceApplication application(argc, argv);
    application.init("EN");
    return application.run();
}
