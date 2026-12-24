#pragma once

#include "CasinoView.h"
#include "Scene.h"

#include <array>
#include <string>
#include <vector>

namespace space
{
    // Kontroler pretvara ulazne dogadjaje u promjene simulacije i prikaza
    class Controller
    {
    public:
        void interstellar(int destination); //generisanje i prelazak u novi sistem
        void checkJump(); //provjeravanje da li je igrac dosao do jump gatea 


        explicit Controller(std::string savePath);
        void tick(double elapsed);
        void resize(double width, double height);
        void key(char character, bool pressed);
        void pointer(Vec2 position);
        void scrollLog(int direction);
        void click(Vec2 position, bool secondary);
        void beginMapDrag(Vec2 position);
        void updateMapDrag(Vec2 position);
        void endMapDrag();
        void action(int action);
        void loseFocus();
        void clearInput();
        const std::vector<DrawCommand>& draw();
        const World& world() const;
        const ViewState& view() const;
        bool exitRequested() const;
        void preview(bool map, bool market = false);

    private:
        World _world;

        //vektor koji ce sadrzavati ostale nasumicno generisane sisteme
        int _currentWorld = 0;
        std::vector<World> _universe;

        BlackjackGame _blackjack;
        CasinoAnimator _casinoAnim;
        ViewState _view;
        Scene _scene;


        // Input cuva trenutne komande a held fizicko stanje tipki
        Input _input;
        std::array<bool, 256> _held{};
        std::string _savePath;
        bool _exitRequested = false;

        bool _draggingMap = false;
        bool _mapWasDragged = false;
        Vec2 _dragStartMouse;
        Vec2 _dragStartCamera;

        // Preostalo vrijeme koje jos nije potroseno na korak simulacije
        double _accumulator = 0.0;

        void cycleShip(int direction);
        void cyclePort(int direction);

        bool flightBlocked() const;
		int zoomLevel() const;                  //dodao vedo
        void setZoomLevel(int level);
        void setZoomFromSlider(Vec2 position, const SliderHitBox& slider);

        void updateFollow(); //beli
    };
}
