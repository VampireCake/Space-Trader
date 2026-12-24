#pragma once

#include "core/BlackjackGame.h"
#include "core/World.h"
#include "VisibilityOptions.h"

#include <string>
#include <vector>

namespace space
{
    class CasinoAnimator;

    // Dimenzije raznih dijelova interfejsa
    constexpr double MinCanvasWidth = 1100.0;
    constexpr double MinCanvasHeight = 780.0;
    constexpr double HeaderHeight = 74.0;
    constexpr double FlightTop = 134.0;
    constexpr double FooterHeight = 94.0;
    constexpr double SidebarWidth = 300.0;
    constexpr double ButtonHeight = 30.0;
    constexpr double ButtonGap = 8.0;
    constexpr double MinZoom = 0.12;                    //dodao Vedad
    constexpr double MaxZoom = 1.8;
    constexpr int ZoomPositionCount = 10;

    enum class Primitive
    {
        Rectangle,
        Circle,
        Line,
        Polygon,
        Text,
        Arc//Din
    };

    // Jedna naredba opisuje oblik ili tekst bez zavisnosti od natID biblioteke
    // Polja koja nisu potrebna za datu vrstu naredbe ostaju na pocetnim vrijednostima
    struct DrawCommand
    {
        Primitive _kind = Primitive::Rectangle;
        Vec2 _position;
        Vec2 _extent;
        double _radius = 0.0;
        double _width = 1.0;
        std::uint32_t _color = colors::White;
        bool _filled = true;
        std::vector<Vec2> _points;
        std::string _text;
        int _fontSize = 13;
        bool _centeredText = false;//Din
    };

    // Zona klika povezuje pravougaonik ili krug na ekranu sa identifikatorom akcije
    struct HitBox
    {
        Vec2 _position;
        Vec2 _size;
        int _action = 0;
        bool _circular = false;

        bool contains(Vec2 point) const;
    };

    struct SliderHitBox                      //dodao Vedad
    {
        Vec2 _position;
        Vec2 _size;
        double _minValue = 0.0;
        double _maxValue = 1.0;

        bool contains(Vec2 point) const;
    };


    struct TooltipData                  //dodao vedo
    {
        Vec2 _position;
        std::vector<std::string> _lines;
    };

    // Identifikatori povezuju nacrtana dugmad sa akcijama kontrolera
    enum Action
    {
        Map = 1,
        Pause,
        Dock,
        MarketPanel,
        Approach,
        Hail,
        SalvageAction,
        Save,
        Load,
        Help,
        Stats,
        ZoomIn,                 
        ZoomOut,
        ClosePanel,
        Repair,
        Refuel,
        ContractAction,
        Tow,
        Trace,                  //------MUKINATOR------
        ConfirmTow,
        NewGame,
        ConfirmNew,
        Cancel,
        QuantityOne,
        QuantityFive,
        QuantityTen,
        PreviousShip,               //dodao vedad (jako je vazno da bude zadnje prije zadanih vrijednosti da se ne poremeti ako se enum koristio po broju (to ne treba raditi))
        NextShip,
        PreviousPort,
        NextPort,
        Resume,
        ExitGame,
        ToggleOrbits,
        ToggleShipNames,
        ToggleSafeZones,
        ToggleAsteroids,
        SimulationSpeed1,
        SimulationSpeed2,
        SimulationSpeed4,
        SortMarketByName,
        SortMarketByPrice,
        SortMarketByQuantity,
        ToggleMarketSortOrder,
        BuyBase = 100,
        SellBase = 110,
        UpgradeBase = 120,
        PortBase = 200,
        CasinoOpen = 300,
        CasinoClose,
        CasinoBetMinus10,
        CasinoBetPlus10,
        CasinoBetPlus50,
        CasinoBetPlus100,
        CasinoBetPlus500,
        CasinoBetPlus1000,
        CasinoBetClear,
        CasinoBetMax,
        CasinoDeal,
        CasinoHit,
        CasinoStand,
        CasinoDouble,
        CasinoSplit
    };

    enum class MarketSortBy
    {
        Name,
        Price,
        Quantity
    };

    // Stanje interfejsa je odvojeno od podataka simulacije
    struct ViewState
    {   
        bool _viewTrace = false;  // ------ SNIPERKILLER MUKI 6969 ----------
        bool _map = false;
        bool _paused = false;
        bool _market = false;
        bool _casino = false;
        bool _help = false;
        bool _stats = false;
        int _logOffset = 0;
        int _simulationSpeed = 1;
        int _confirmation = 0;
        int _tradeQuantity = 5;
		int _followShip = -1; //beli
        MarketSortBy _marketSortBy = MarketSortBy::Name;
        bool _marketSortAscending = true;
        int _selectedBody = 3;
        int _selectedShip = -1;
        double _zoom = 0.85;
        Vec2 _camera;
        double _width = 1360.0;
        double _height = 860.0;
        Vec2 _mouse;
        bool _mouseDown = false;
        VisibilityOptions _visibility;
        
    };


    class Scene
    {
    public:
        const std::vector<DrawCommand>& compose(const World& world, const ViewState& state, const BlackjackGame* blackjack = nullptr, const CasinoAnimator* casinoAnimator = nullptr);
        const std::vector<HitBox>& buttons() const;
        const std::vector<SliderHitBox>& sliders() const;       //dodao vedad
        Vec2 worldToScreen(Vec2 point) const;
        Vec2 screenToWorld(Vec2 point) const;
        bool inViewport(Vec2 point) const;
        double scale() const;
        

    private:

        // Lista naredbi odredjuje redoslijed crtanja a lista zona sluzi obradi misa
        std::vector<DrawCommand> _commands;
        std::vector<HitBox> _buttons;
        std::vector<SliderHitBox> _sliders;                     //dodao vedo

        TooltipData _tooltip;                                   //dodao vedo

        ViewState _view;

        double _scale = 1.0;
        double _viewportWidth = 1000.0;

        // Origin je centar ekrana a camera je tacka svijeta koja se u njemu prikazuje
        Vec2 _origin;
        Vec2 _camera;

		Vec2 _playerPosition;
		double _shieldMaxium = 1.0;
        void corners(Vec2 center, double half, std::uint32_t color);


        // Modalni panel privremeno blokira dugmad osnovnog interfejsa
        bool _buttonsEnabled = true;

        void rectangle(double x, double y, double width, double height, std::uint32_t color);
        void circle(Vec2 center, double radius, std::uint32_t color, bool filled = true, double width = 1.0);
        void line(Vec2 first, Vec2 second, std::uint32_t color, double width = 1.0);
        void polygon(const std::vector<Vec2>& points, std::uint32_t color);
        void text(double x, double y, const std::string& value, std::uint32_t color = colors::Text, int size = 13, bool centered = false);
        void arc(double x, double y, double radius, double startAngle, double endAngle, std::uint32_t color, bool filled = true, double width = 1.0);//Din
        void button(double x, double y, double width, const std::string& label, int action, bool active = false, bool enabled = true);
        void slider(double x, double y, double width, double value, double minValue, double maxValue, bool enabled = true);  //dodao Vedo
        void gauge(double x, double y, double width, const std::string& label, double fraction, std::uint32_t color);
        void drawSpace(const World& world);
        void drawAsteroid(const Asteroid& rock, int index, double time);
        void drawAsteroidExplosion(const AsteroidExplosion& explosion);
        void drawBody(const Body& body, int index);
        void drawShip(const Ship& ship, bool player, double time);
        void drawHud(const World& world);
        void drawShipInfo(const World& wolrd); /*dodala jasmina*/
        void drawMarket(const World& world);
        void drawHelp();
        void drawStats(const World& world);
        void drawStatistics(const World& world);
        void drawConfirmation();
        void setTooltip(Vec2 position, std::vector<std::string> lines);             //dodao vedo ovo
        void drawTooltip();
        void drawTrace(const World& world); // ------ GAMER MUKI ------
        //zad 1
		void drawRadar(const World& world);
        void drawSpeedometer(double speed);//Din
    };
}
