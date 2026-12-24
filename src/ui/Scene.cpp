#include "Scene.h"
#include "CasinoView.h"
#include "PauseMenu.h"

#include <algorithm>
#include <cmath>

namespace space
{

    namespace
    {
        // Deterministicki sum u [0, 1] za retro treperenje vatre bez dinamickih alokacija
        double blockNoise(int a, int b, int c)
        {
            std::uint32_t h = static_cast<std::uint32_t>(a) * 374761393u
                            ^ static_cast<std::uint32_t>(b) * 668265263u
                            ^ static_cast<std::uint32_t>(c) * 2147483647u;
            h = (h ^ (h >> 13)) * 1274126177u;
            h ^= (h >> 16);
            return static_cast<double>(h & 0xffffu) / 65535.0;
        }
    }

    std::uint32_t factionColor(Faction faction)
    {
        switch (faction)
        {
        case Faction::Player:
            return colors::White;
        case Faction::Trader:
            return colors::Cyan;
        case Faction::Merchant:
            return colors::Gold;
        case Faction::Pirate:
            return colors::Red;
        case Faction::Patrol:
            return colors::Violet;
        }

        return colors::White;
    }




    // Provjera da li tacka pripada pravougaoniku ili krugu dugmeta
    bool HitBox::contains(Vec2 point) const
    {
        if (_circular)
        {
            Vec2 center{ _position._x + _size._x * 0.5, _position._y + _size._y * 0.5 };
            double radius = std::min(_size._x, _size._y) * 0.5;
            return distance(point, center) <= radius;
        }
        return point._x >= _position._x && point._x <= _position._x + _size._x && point._y >= _position._y && point._y <= _position._y + _size._y;
    }
    bool SliderHitBox::contains(Vec2 point) const               //dodao vedo
    {
            return point._x >= _position._x
            && point._x <= _position._x + _size._x
            && point._y >= _position._y
            && point._y <= _position._y + _size._y;
    }


    // Dodavanje ispunjenog pravougaonika u listu naredbi
    void Scene::rectangle(double x, double y, double width, double height, std::uint32_t color)
    {
        DrawCommand command;
        command._kind = Primitive::Rectangle;
        command._position = { x, y };
        command._extent = { width, height };
        command._color = color;
        _commands.push_back(std::move(command));
    }

    // Dodavanje ispunjenog kruga ili kruznice
    void Scene::circle(Vec2 center, double radius, std::uint32_t color, bool filled, double width)
    {
        DrawCommand command;
        command._kind = Primitive::Circle;
        command._position = center;
        command._radius = radius;
        command._color = color;
        command._filled = filled;
        command._width = width;
        _commands.push_back(std::move(command));
    }

    // Dodavanje linije //------------------------------------------------------------
    void Scene::line(Vec2 first, Vec2 second, std::uint32_t color, double width)
    {
        DrawCommand command;
        command._kind = Primitive::Line;
        command._position = first;
        command._extent = second;
        command._color = color;
        command._width = width;
        _commands.push_back(std::move(command));
    }
    //---------------------------------------------------------------------------------

    // Dodavanje poligona opisanog nizom vrhova
    void Scene::polygon(const std::vector<Vec2>& points, std::uint32_t color)
    {
        DrawCommand command;
        command._kind = Primitive::Polygon;
        command._points = points;
        command._color = color;
        _commands.push_back(std::move(command));
    }

    // Dodavanje teksta sa pozicijom bojom i velicinom fonta
    void Scene::text(double x, double y, const std::string& value, std::uint32_t color, int size, bool centered)//Din
    {
        DrawCommand command;
        command._kind = Primitive::Text;
        command._position = { x, y };
        command._text = value;
        command._color = color;
        command._fontSize = size;
        command._centeredText = centered;
        _commands.push_back(std::move(command));
    }

    void Scene::arc(double x, double y, double radius, double startAngle, double endAngle, std::uint32_t color, bool filled, double width)//Din
    {
        DrawCommand command;
        command._kind = Primitive::Arc;
        command._position = { x, y };
        command._radius = radius;
        command._color = color;
        command._filled = filled;
        command._width = width;
        command._extent = { startAngle, endAngle };
        _commands.push_back(std::move(command));
    }
	//Iscrtavanje tooltipa uz planete
    void Scene::setTooltip(Vec2 position, std::vector<std::string> lines)
    {
        _tooltip._position = position;
        _tooltip._lines = std::move(lines);
    }

    void Scene::drawTooltip()
    {
        if (_tooltip._lines.empty()
            || _view._help
            || _view._market
            || _view._casino
            || _view._confirmation != 0)
        {
            return;
        }

        constexpr double Padding = 8.0;
        constexpr double LineHeight = 17.0;
        constexpr double FontSize = 11.0;

        std::size_t longestLine = 0;
        for (const auto& line : _tooltip._lines)
        {
            longestLine = std::max(longestLine, line.size());
        }

        const double width = std::max(
            120.0,
            Padding * 2.0 + static_cast<double>(longestLine) * 7.0);

        const double height =
            Padding * 2.0 + static_cast<double>(_tooltip._lines.size()) * LineHeight;

        double x = _tooltip._position._x + 16.0;
        double y = _tooltip._position._y + 16.0;

        if (x + width > _view._width - 8.0)
        {
            x = _tooltip._position._x - width - 16.0;
        }

        if (y + height > _view._height - FooterHeight)
        {
            y = _tooltip._position._y - height - 16.0;
        }

        x = std::clamp(x, 8.0, std::max(8.0, _view._width - width - 8.0));
        y = std::clamp(
            y,
            FlightTop + 4.0,
            std::max(FlightTop + 4.0, _view._height - FooterHeight - height - 4.0));

        rectangle(x, y, width, height, colors::DarkPanel);
        rectangle(x, y, width, 1.0, colors::Border);

        for (std::size_t i = 0; i < _tooltip._lines.size(); ++i)
        {
            text(
                x + Padding,
                y + Padding + static_cast<double>(i) * LineHeight,
                _tooltip._lines[i],
                colors::Text,
                static_cast<int>(FontSize));
        }
    }

    // Dugme Canvasa se sastoji od grafike teksta i zone klika
    void Scene::button(double x, double y, double width, const std::string& label, int action, bool active, bool enabled)
    {
        // Isti pravougaonik koristimo za crtanje dugmeta i detekciju klika
        enabled = enabled && _buttonsEnabled;
        HitBox box{ {x, y}, {width, ButtonHeight}, action };

        // Boja zavisi od dostupnosti aktivnog stanja i polozaja misa
        bool hovered = box.contains(_view._mouse);
        std::uint32_t background = colors::Button;
        std::uint32_t foreground = colors::Text;
        if (!enabled)
        {
            background = colors::DarkButton;
            foreground = colors::DarkText;
        }
        else if (active)
        {
            background = colors::Active;
            foreground = colors::Green;
        }
        else if (hovered)
        {
            background = colors::Hover;
        }


        rectangle(x, y, width, ButtonHeight, background);
        rectangle(x, y + ButtonHeight - 1, width, 1, enabled && active ? colors::Green : colors::Border);
        text(x + 10, y + 7, label, foreground, 12);

        // Nedostupno dugme je nacrtano ali nema aktivnu zonu klika
        if (enabled)
        {
            _buttons.push_back(box);
        }
    }

    // Gauge koristi popunjeni dio proporcionalan vrijednosti //---------------------------------------------------------------
    void Scene::slider(double x, double y, double width, double value, double minValue, double maxValue, bool enabled){ //dodao Vedo
    
        if (maxValue <= minValue)
        {
            return;
        }

        enabled = enabled && _buttonsEnabled;

        const double trackX = x + 8.0;
        const double trackWidth = std::max(1.0, width - 16.0);
        const double trackY = y + 15.0;

        SliderHitBox box{
            { trackX, y + 5.0 },
            { trackWidth, 20.0 },
            minValue,
            maxValue
        };

        const double fraction = std::clamp(
            (value - minValue) / (maxValue - minValue),
            0.0,
            1.0);

        const double thumbX = trackX + fraction * trackWidth;
        const bool hovered = box.contains(_view._mouse);

        line({ trackX, trackY },
            { trackX + trackWidth, trackY },
            enabled ? colors::Border : colors::DarkButton,
            4.0);

        line({ trackX, trackY },
            { thumbX, trackY },
            enabled ? colors::Green : colors::Muted,
            4.0);

        circle({ thumbX, trackY },
            hovered ? 8.0 : 7.0,
            enabled ? (hovered ? colors::Hover : colors::Green) : colors::Muted);

        if (enabled)
        {
            _sliders.push_back(box);
        }
    }

    // Gauge koristi popunjeni dio proporcionalan vrijednosti
    void Scene::gauge(double x, double y, double width, const std::string& label, double fraction, std::uint32_t color)
    {
        fraction = std::clamp(fraction, 0.0, 1.0);
        text(x, y, label, colors::Muted, 11);
        rectangle(x, y + 21, width, 4, colors::Button);
        rectangle(x, y + 21, width * fraction, 4, color);
    }
    //---------------------------------------------------------------------------------------------------------------------------

    // Oduzimamo poziciju kamere zatim skaliramo i dodajemo centar ekrana
    Vec2 Scene::worldToScreen(Vec2 point) const
    {
        return _origin + (point - _camera) * _scale;
    }
    // Inverzna transformacija pretvara ekransku tacku u koordinate svijeta
    Vec2 Scene::screenToWorld(Vec2 point) const
    {
        return _camera + (point - _origin) / _scale;
    }

    // Provjera da li se tacka nalazi u prostoru leta bez okolnih panela
    bool Scene::inViewport(Vec2 point) const //__________________TREBA MI__________
    {
        return point._x >= 0.0 && point._x < _viewportWidth && point._y >= FlightTop && point._y < _view._height - FooterHeight;
    }

    double Scene::scale() const
    {
        return _scale;
    }

    const std::vector<HitBox>& Scene::buttons() const
    {
        return _buttons;
    }
    const std::vector<SliderHitBox>& Scene::sliders() const {           //dodao Vedo
        return _sliders;
    }


 // Crtanje traga
    void Scene:: drawTrace(const World& world) {  // DODATAK MUKI MEISTER
        
        const auto& positions = world.GetTraces();
        for (size_t i = 1; i < positions.size(); i++) {

            const Vec2 first = worldToScreen(positions[i - 1]);
            const Vec2 second = worldToScreen(positions[i]);

            if (inViewport(first) || inViewport(second))
           line(first, second, colors::Orange, 1.0);
        }
   
    }

// Pravljenje scene
    const std::vector<DrawCommand>& Scene::compose(const World& world, const ViewState& state, const BlackjackGame* blackjack, const CasinoAnimator* casinoAnimator)
    {
        _sliders.clear();           //dodao vedo
        _tooltip._lines.clear();    //dodao vedo
        _commands.clear();
        _buttons.clear();
        _view = state;
        
		_playerPosition = world.player()._position; //beli
		_shieldMaxium = world.shieldMaximum(); //beli

        // Od ukupne sirine oduzimamo desni panel i racunamo centar prostora leta
        _viewportWidth = state._width - SidebarWidth;
        _origin = { _viewportWidth * 0.5, FlightTop + (state._height - FlightTop - FooterHeight) * 0.5 };

        // Mapa prikazuje cijeli sistem dok lokalni prikaz prati kameru igraca
        _scale = state._map ? std::min(_viewportWidth / 11900.0, (state._height - FlightTop - FooterHeight - 52.0) / 11900.0) : state._zoom;
        _camera = state._map ? Vec2{} : state._camera;

        // Redoslijed je vazan jer kasnije naredbe prekrivaju ranije
        rectangle(0, 0, state._width, state._height, colors::Background);
        drawSpace(world);
        //zad 1
        drawRadar(world);

        //Crtamo tooltips dodao vedo
        drawTooltip();

        // Dok je panel otvoren osnovni interfejs se vidi ali dugmad nisu aktivna
        _buttonsEnabled = !state._market && !state._help && !state._stats && state._confirmation == 0;
        drawHud(world);
        _buttonsEnabled = true;

        // Crtamo samo panel sa najvecim prioritetom jer prekriva centralni prostor
        if (state._confirmation != 0)
        {
            drawConfirmation();
        }
        else if (state._help)
        {
            drawHelp();
        }
        else if (state._stats)
        {
            drawStats(world);
        }
        else if (state._casino && blackjack != nullptr)
        {
            _buttons.clear();
            _sliders.clear();
            static const CasinoAnimator idleAnimator;
            CasinoView::compose(state._width, state._height, world, *blackjack, casinoAnimator ? *casinoAnimator : idleAnimator, state, _commands, _buttons);
        }
        else if (state._market)
        {
            drawMarket(world);
        }

        if (state._paused)
        {
            _buttons.clear();
            _sliders.clear();
            if (state._stats)
            {
                drawStats(world);
            }
            else
            {
                PauseMenu::compose(state._width, state._height, state, _commands, _buttons);
            }
        }

        return _commands;
    }

    // Crtanje pozadine
    void Scene::drawSpace(const World& world)
    {
        // Zvijezde imaju stalne pozicije na ekranu i ne zavise od kamere ni vremena
        for (int i = 0; i < 330; ++i)
        {
            double x = std::fmod(i * 127.731 + 41.0, _viewportWidth);
            double y = FlightTop + std::fmod(i * 71.173 + 23.0, _view._height - FlightTop - FooterHeight);
            circle({ x, y }, 0.8, colors::Star);
        }

        // Orbite su krugovi oko planete sa poluprecnikom u pikselima
        for (const auto& body : world.bodies())
        {
            if (!_view._visibility._orbits || body._parent < 0 || (body._parent != 0 && _view._map))
            {
                continue;
            }

            Vec2 center = worldToScreen(world.bodies()[body._parent]._position);
            double radius = body._orbit * _scale;
            if (radius > 12000.0 || center._x + radius < 0 || center._x - radius > _viewportWidth || center._y + radius < FlightTop || center._y - radius > _view._height - FooterHeight)
            {
                continue;
            }

            circle(center, radius, colors::Orbit, false);
        }


        // Iscrtavamo samo asteroide ciji je centar u vidljivom prostoru
        // Asteroide i njihove vatrene tragove prikazujemo samo u rezimu kontrole broda (freeroam / flight view)
        if (_view._visibility._asteroids && !_view._map && world.dockedPort() < 0)
        {
            const auto& rocks = world.asteroids();
            const double asteroidTime = world.asteroidTime();
            for (std::size_t i = 0; i < rocks.size(); ++i)
            {
                drawAsteroid(rocks[i], static_cast<int>(i), asteroidTime);
            }
        }

        for (std::size_t i = 0; i < world.bodies().size(); ++i)
        {
            drawBody(world.bodies()[i], static_cast<int>(i));
        }

        // Salvage prikazujemo kao romb
        for (const auto& crate : world.salvage())
        {
            Vec2 point = worldToScreen(crate._position);
            if (inViewport(point))
            {
                double size = _view._map ? 2.0 : 5.0;
                polygon({ point + Vec2{0, -size}, point + Vec2{size, 0}, point + Vec2{0, size}, point + Vec2{-size, 0} }, colors::Green);
                if (!_view._map && distance(crate._position, world.player()._position) < 160.0)
                {
                    text(point._x + 10, point._y - 7, "SALVAGE", colors::Green, 11);
                }
            }
        }

        // Ikonice goriva (+10%) i popravke (+20%)
        for (const auto& item : world.pickups().items())
        {
            if (!item._active)
            {
                continue;
            }

            Vec2 point = worldToScreen({ item._x, item._y });
            if (!inViewport(point))
            {
                continue;
            }

            double size = _view._map ? 2.5 : 6.0;
            bool showLabel = !_view._map && distance({ item._x, item._y }, world.player()._position) < 160.0;

            if (item._kind == PickupKind::Fuel)
            {
                rectangle(point._x - size * 0.7, point._y - size, size * 1.4, size * 2.0, colors::Gold);
                rectangle(point._x - size * 0.3, point._y - size * 1.35, size * 0.6, size * 0.35, colors::Orange);
                if (showLabel)
                {
                    text(point._x + 10, point._y - 7, "FUEL +10%", colors::Gold, 11);
                }
            }
            else
            {
                double thick = size * 0.55;
                rectangle(point._x - size, point._y - thick * 0.5, size * 2.0, thick, colors::Green);
                rectangle(point._x - thick * 0.5, point._y - size, thick, size * 2.0, colors::Green);
                if (showLabel)
                {
                    text(point._x + 10, point._y - 7, "REPAIR +20%", colors::Green, 11);
                }
            }
        }

        // Aktivna navigacija dobija liniju do cilja i oznaku ciljne tacke
        if (world.autopilot())
        {
            Vec2 target = worldToScreen(world.course());
            line(worldToScreen(world.player()._position), target, colors::SafeZone);
            circle(target, 12, colors::Green, false);
            line(target + Vec2{ -18, 0 }, target + Vec2{ 18, 0 }, colors::Green);
            line(target + Vec2{ 0, -18 }, target + Vec2{ 0, 18 }, colors::Green);
        }

        for (const auto& ship : world.ships())
        {
            drawShip(ship, false, world.time());
        }

        drawShip(world.player(), true, world.time());

        for (const auto& shot : world.shots())
        {
            Vec2 point = worldToScreen(shot._position);
            if (inViewport(point))
            {
                // Svaki projektil je jedna linija obojena prema vlasniku
                double length = 13.0;
                double width = 2.2;
                std::uint32_t color = colors::Cyan;
                if (shot._owner == 0)
                {
                    length = 23.0;
                    width = 2.0;
                    color = colors::Gold;
                    if (shot._weapon == WeaponType::Spread)
                    {
                        // Posebna obrada za spread projektile
                        length = 30.0;
                        width = 5.0;
                        color = colors::Violet;
                    }
                }
                else if (shot._faction == Faction::Pirate)
                {
                    color = colors::Red;
                }
                if (_view._map)
                {
                    length = shot._owner == 0 ? 9.0 : 3.0;
                    width = shot._owner == 0 ? 1.5 : 1.0;
                }
                Vec2 tail = point - shot._velocity.unit() * length;
                line(point, tail, color, width);
            }
        }

        if(_view._viewTrace) drawTrace(world);

        // Cestice se smanjuju kako im istice vrijeme zivota
        for (const auto& particle : world.particles())
        {
            Vec2 point = worldToScreen(particle._position);
            if (inViewport(point))
            {
                circle(point, std::max(0.7, particle._life / particle._maximumLife * 3.0), particle._color);
            }
        }

        // Blokovske eksplozije asteroida prikazujemo samo u rezimu kontrole broda (freeroam)
        if (_view._visibility._asteroids && !_view._map && world.dockedPort() < 0)
        {
            for (const auto& explosion : world.asteroidExplosions())
            {
                drawAsteroidExplosion(explosion);
            }
        }

        // Za cilj izvan ekrana prikazujemo strelicu na rubu vidljivog prostora
        if (_view._selectedBody >= 0 && _view._selectedBody < static_cast<int>(world.bodies().size()))
        {
            const auto& selected = world.bodies()[_view._selectedBody];
            Vec2 point = worldToScreen(selected._position);
            if (!inViewport(point))
            {
                constexpr double HorizontalMargin = 34.0;
                constexpr double VerticalMargin = 30.0;

                constexpr double ArrowFrontLength = 9.0;
                constexpr double ArrowBackLength = 7.0;
                constexpr double ArrowHalfWidth = 5.0;

                // Vektor od centra prikaza do odabranog objekta
                Vec2 offset = point - _origin;

                // Maksimalna horizontalna i vertikalna udaljenost indikatora od centra prikaza
                double horizontalLimit = _viewportWidth * 0.5 - HorizontalMargin;

                double viewportHeight = _view._height - FlightTop - FooterHeight;
                double verticalLimit = viewportHeight * 0.5 - VerticalMargin;

                // Faktori skaliranja potrebni da indikator ostane unutar prikaza
                // std::max sprjecava dijeljenje nulom ili veoma malim brojem
                double horizontalScale = horizontalLimit / std::max(1.0, std::abs(offset._x));
                double verticalScale = verticalLimit / std::max(1.0, std::abs(offset._y));

                // Biramo manji faktor kako indikator ne bi presao
                // ni horizontalnu ni vertikalnu granicu prikaza
                double scale = std::min(horizontalScale, verticalScale);

                // Nova pozicija indikatora na rubu prikaza
                point = _origin + offset * scale;

                Vec2 forwardDirection = offset.unit();

                Vec2 sideDirection
                {
                    -forwardDirection._y,
                     forwardDirection._x
                };

                // Odredjujemo tri vrha trougla koji predstavlja strelicu
                Vec2 arrowTip = point + forwardDirection * ArrowFrontLength;
                Vec2 arrowBase = point - forwardDirection * ArrowBackLength;

                Vec2 arrowLeft = arrowBase + sideDirection * ArrowHalfWidth;
                Vec2 arrowRight = arrowBase - sideDirection * ArrowHalfWidth;

                polygon({ arrowTip, arrowLeft, arrowRight }, colors::Green);

                // Pozicioniramo naziv objekta ispod strelice
                // Ogranicavamo horizontalnu poziciju teksta na rubove prikaza
                double textX = std::clamp(point._x - 35.0, 12.0, _viewportWidth - 150.0);
                double textY = point._y + 16.0;

                text(textX, textY, selected._name, colors::Green, 11);
            }
        }

        bool hasTarget = false; //beli
        Vec2 targetPosition; //beli
        std::string targetLabel; //beli
        std::uint32_t targetColor = colors::Green; //beli

        if (_view._selectedBody >= 0 && _view._selectedBody < static_cast<int>(world.bodies().size()))//beli
        {
            const auto& selected = world.bodies()[_view._selectedBody];
            targetPosition = selected._position;
            targetLabel = selected._name + "  " + std::to_string(static_cast<int>(distance(selected._position, world.player()._position))) + " u";
            hasTarget = true;
        }
        else if (_view._selectedShip >= 0)//beli
        {
            for (const auto& ship : world.ships())//beli
            {
                if (ship._id == _view._selectedShip && ship._hull > 0.0)
                {
                    targetPosition = ship._position;
                    targetLabel = std::string(World::factionName(ship._faction)) + "  " + std::to_string(static_cast<int>(distance(ship._position, world.player()._position))) + " u";
                    targetColor = factionColor(ship._faction);
                    hasTarget = true;
                    break;
                }
            }
        }

        if (hasTarget) //beli
        {
            Vec2 point = worldToScreen(targetPosition); //beli
            if (!inViewport(point)) //beli
            {
                constexpr double HorizontalMargin = 34.0;
                constexpr double VerticalMargin = 30.0;

                constexpr double ArrowFrontLength = 9.0;
                constexpr double ArrowBackLength = 7.0;
                constexpr double ArrowHalfWidth = 5.0;

                Vec2 offset = point - _origin;

                double horizontalLimit = _viewportWidth * 0.5 - HorizontalMargin;

                double viewportHeight = _view._height - FlightTop - FooterHeight;
                double verticalLimit = viewportHeight * 0.5 - VerticalMargin;

                double horizontalScale = horizontalLimit / std::max(1.0, std::abs(offset._x));
                double verticalScale = verticalLimit / std::max(1.0, std::abs(offset._y));

                double scale = std::min(horizontalScale, verticalScale);

                point = _origin + offset * scale;

                Vec2 forwardDirection = offset.unit();

                Vec2 sideDirection
                {
                    -forwardDirection._y,
                     forwardDirection._x
                };

                Vec2 arrowTip = point + forwardDirection * ArrowFrontLength;
                Vec2 arrowBase = point - forwardDirection * ArrowBackLength;

                Vec2 arrowLeft = arrowBase + sideDirection * ArrowHalfWidth;
                Vec2 arrowRight = arrowBase - sideDirection * ArrowHalfWidth;

                polygon({ arrowTip, arrowLeft, arrowRight }, targetColor);

                double textX = std::clamp(point._x - 35.0, 12.0, _viewportWidth - 150.0);
                double textY = point._y + 16.0;

                text(textX, textY, targetLabel, targetColor, 11);
            }
        }
    }

    //zad 1
    void Scene::drawRadar(const World& world)
    {
        constexpr double RadarRadius = 85.0;
        constexpr double DetectionRange = 1000.0;
        Vec2 center
        {
            _viewportWidth - RadarRadius - 24.0,
            FlightTop + RadarRadius + 24.0
        };

        circle(center, RadarRadius, colors::Background);
        circle(center, RadarRadius, colors::Green, false, 1.5);

        
        circle(center, RadarRadius * 0.5, colors::Orbit, false, 1.0);

        const Vec2 playerPosition = world.player()._position;

        auto radarPosition = [&](Vec2 position, Vec2& result) -> bool
            {
                Vec2 offset = position - playerPosition;
                double distanceFromPlayer = offset.length();

                if (distanceFromPlayer > DetectionRange)
                {
                    return false;
                }

                result = center + offset / DetectionRange * RadarRadius;
                return true;
            };

        for (const auto& body : world.bodies())
        {
            Vec2 point;
            if (radarPosition(body._position, point))
            {
                circle(point, 3.0, colors::Gold);
            }
        }


        if (_view._visibility._asteroids && !_view._map && world.dockedPort() < 0)
        {
            for (const auto& asteroid : world.asteroids())
            {
                Vec2 point;
                if (radarPosition(asteroid._position, point))
                {
                    circle(point, 2.0, colors::Gray);
                }
            }
        }

        
        for (const auto& ship : world.ships())
        {
            Vec2 point;
            if (radarPosition(ship._position, point))
            {
                std::uint32_t color = colors::Cyan;

                if (ship._faction == Faction::Pirate)
                {
                    color = colors::Red;
                }

                circle(point, 3.0, color);
            }
        }

		//ZA ZADATAK 18 I 19
        for (const auto& item : world.pickups().items())
        {
            if (!item._active)
            {
                continue;
            }
            Vec2 point;
            if (radarPosition({ item._x, item._y }, point))
            {
                std::uint32_t color = (item._kind == PickupKind::Fuel) ? colors::Gold : colors::Green;
                circle(point, 2.5, color);
            }
        }
        
        circle(center, 4.0, colors::White);
    }

    // Crtanje pokretnog asteroida sa piksel/blokovskom vatrom i vatrenim tragom
    void Scene::drawAsteroid(const Asteroid& rock, int index, double time)
    {
        Vec2 point = worldToScreen(rock._position);
        double speed = rock._velocity.length();
        double speedNorm = std::clamp(
            (speed - config::AsteroidMinSpeed) / (config::AsteroidMaxSpeed - config::AsteroidMinSpeed),
            0.0,
            1.0);
        Vec2 forward = speed > 0.01 ? rock._velocity / speed : Vec2{ 1.0, 0.0 };
        Vec2 back = forward * -1.0;
        Vec2 side{ -forward._y, forward._x };

        auto drawBlock = [&](Vec2 center, double size, std::uint32_t color)
        {
            double half = size * 0.5;
            if (center._x + half < 0.0 || center._x - half > _viewportWidth
                || center._y + half < FlightTop || center._y - half > _view._height - FooterHeight)
            {
                return;
            }
            rectangle(center._x - half, center._y - half, size, size, color);
        };

        // Na sistemskoj mapi asteroidi su skriveni
        if (_view._map)
        {
            return;
        }

        double screenRadius = std::max(3.5, rock._radius * _scale);
        double trailLength = screenRadius * (2.8 + speedNorm * 4.2);
        double cullMargin = trailLength + screenRadius * 2.0 + 18.0;
        if (point._x < -cullMargin || point._x > _viewportWidth + cullMargin
            || point._y < FlightTop - cullMargin || point._y > _view._height - FooterHeight + cullMargin)
        {
            return;
        }

        // Kvantizovani koraci daju karakteristican retro/piksel treptaj plamena
        int frame = static_cast<int>(std::floor(time * (14.0 + speedNorm * 8.0))) + index * 17;
        double pixel = std::max(2.4, screenRadius * 0.44);

        // 1. Odvojene varnice i zar na kraju vatrenog repa
        int sparkCount = 2 + static_cast<int>(std::round(speedNorm * 2.0));
        for (int e = 0; e < sparkCount; ++e)
        {
            double drift = std::fmod(time * (1.8 + speedNorm * 1.4) + blockNoise(index, e, 91), 1.0);
            double dist = screenRadius * 0.8 + trailLength * (0.65 + 0.85 * drift);
            double sway = (blockNoise(index, e, frame / 2) - 0.5) * screenRadius * (1.1 + 0.5 * drift);
            Vec2 emberPos = point + back * dist + side * sway;
            double emberSize = std::max(1.8, pixel * (0.58 - 0.25 * drift));
            drawBlock(emberPos, emberSize, drift < 0.45 ? colors::FireOrange : colors::FireEmber);
        }

        // 2. Blokovski vatreni trag suprotno od vektora brzine (od repa ka jezgru)
        int segments = 6 + static_cast<int>(std::round(speedNorm * 5.0));
        for (int s = segments - 1; s >= 0; --s)
        {
            double u = static_cast<double>(s + 1) / static_cast<double>(segments);
            double jitterLong = (blockNoise(index, s, frame) - 0.5) * pixel * 0.7;
            double jitterLat = (blockNoise(index, s + 31, frame) - 0.5) * screenRadius * (0.65 - 0.35 * u);
            double pulse = 0.82 + 0.36 * blockNoise(index, s + 67, frame);
            double dist = screenRadius * 0.45 + u * trailLength + jitterLong;
            double size = std::max(2.0, pixel * (1.35 - 0.78 * u) * pulse * (0.9 + 0.25 * speedNorm));

            std::uint32_t color = colors::FireEmber;
            if (u < 0.24)
            {
                color = colors::FireYellow;
            }
            else if (u < 0.52)
            {
                color = colors::FireOrange;
            }
            else if (u < 0.80)
            {
                color = colors::FireRed;
            }

            drawBlock(point + back * dist + side * jitterLat, size, color);

            // Brzi asteroidi dobijaju siri, nazubljeni dvostruki plamen u prednjem dijelu traga
            if (u < 0.62)
            {
                double sideSign = (s % 2 == 0) ? 1.0 : -1.0;
                double flareOffset = screenRadius * (0.35 + 0.32 * speedNorm) * (1.0 - 0.55 * u) * sideSign;
                double flareSize = std::max(1.8, size * (0.62 + 0.25 * speedNorm));
                drawBlock(point + back * (dist + pixel * 0.15) + side * flareOffset, flareSize,
                    u < 0.32 ? colors::FireOrange : colors::FireRed);
            }
        }

        // 3. Treperava blokovska vatrena aura oko tijela asteroida
        for (int k = 0; k < 8; ++k)
        {
            double theta = static_cast<double>(k) * (Pi * 0.25);
            Vec2 dir = direction(theta);
            double frontBias = std::max(0.0, dot(dir, forward));
            double flicker = blockNoise(index, k + 113, frame);
            double reach = screenRadius * (0.72 + 0.34 * flicker + 0.14 * speedNorm * frontBias);
            double auraSize = std::max(2.2, pixel * (0.82 + 0.42 * flicker + 0.18 * speedNorm));
            std::uint32_t auraColor = (frontBias > 0.45 || flicker > 0.62) ? colors::FireOrange : colors::FireRed;
            drawBlock(point + dir * reach, auraSize, auraColor);
        }

        double heading = std::atan2(forward._y, forward._x);
        for (int k = 0; k < 5; ++k)
        {
            double theta = heading + (static_cast<double>(k) - 2.0) * 0.72;
            double flicker = blockNoise(index, k + 157, frame);
            double reach = screenRadius * (0.55 + 0.24 * flicker);
            double hotSize = std::max(2.0, pixel * (0.72 + 0.30 * flicker));
            drawBlock(point + direction(theta) * reach, hotSize, colors::FireYellow);
        }

        // 4. Rotirajuce piksel-kamenito jezgro asteroida sa usijanim prednjim rubom
        drawBlock(point, screenRadius * 1.48, colors::DarkPanel);
        drawBlock(point, screenRadius * 1.24, colors::Gray);
        for (int f = 0; f < 3; ++f)
        {
            double facetAngle = rock._angle + static_cast<double>(f) * (2.0 * Pi / 3.0);
            Vec2 facetPos = point + direction(facetAngle) * (screenRadius * 0.34);
            drawBlock(facetPos, std::max(2.0, screenRadius * 0.56), f == 0 ? colors::Brown : colors::Gray);
        }
        drawBlock(point + direction(rock._angle + 1.1) * (screenRadius * 0.22), std::max(1.6, screenRadius * 0.34), colors::DarkPanel);

        double noseFlicker = 0.85 + 0.30 * blockNoise(index, 211, frame);
        drawBlock(point + forward * (screenRadius * 0.62), std::max(2.0, pixel * (0.56 + 0.22 * speedNorm) * noseFlicker), colors::FireCore);
    }

    // Blokovska/piksel eksplozija pri unistenju asteroida sudarom ili laserom
    void Scene::drawAsteroidExplosion(const AsteroidExplosion& explosion)
    {
        if (_view._map || explosion._life <= 0.0 || explosion._maximumLife <= 0.0)
        {
            return;
        }

        Vec2 point = worldToScreen(explosion._position);
        double screenRadius = std::max(5.0, explosion._radius * _scale);
        double maxReach = screenRadius * 4.2 + 20.0;
        if (point._x < -maxReach || point._x > _viewportWidth + maxReach
            || point._y < FlightTop - maxReach || point._y > _view._height - FooterHeight + maxReach)
        {
            return;
        }

        auto drawBlock = [&](Vec2 center, double size, std::uint32_t color)
        {
            double half = size * 0.5;
            if (center._x + half < 0.0 || center._x - half > _viewportWidth
                || center._y + half < FlightTop || center._y - half > _view._height - FooterHeight)
            {
                return;
            }
            rectangle(center._x - half, center._y - half, size, size, color);
        };

        double t = std::clamp(1.0 - explosion._life / explosion._maximumLife, 0.0, 1.0);
        double ease = 1.0 - (1.0 - t) * (1.0 - t);
        double pixel = std::max(2.6, screenRadius * 0.48);

        // 1. Centralni bljesak na pocetku eksplozije
        if (t < 0.35)
        {
            double flashScale = 1.0 - t / 0.35;
            double flashSize = std::max(3.0, screenRadius * (1.1 + 0.9 * flashScale));
            drawBlock(point, flashSize, colors::FireYellow);
            drawBlock(point, flashSize * 0.62, colors::FireCore);
        }

        // 2. Sireci prsten blokova vatre (zuta -> narandzasta -> crvena -> zar)
        if (t < 0.88)
        {
            std::uint32_t ringColor = colors::FireEmber;
            if (t < 0.22)
            {
                ringColor = colors::FireCore;
            }
            else if (t < 0.46)
            {
                ringColor = colors::FireYellow;
            }
            else if (t < 0.70)
            {
                ringColor = colors::FireOrange;
            }
            else
            {
                ringColor = colors::FireRed;
            }

            for (int k = 0; k < 10; ++k)
            {
                double baseAngle = static_cast<double>(k) * (2.0 * Pi / 10.0);
                double angleJitter = (blockNoise(explosion._seed, k, 17) - 0.5) * 0.35;
                double speedJitter = 0.75 + 0.55 * blockNoise(explosion._seed, k, 43);
                double dist = screenRadius * (0.35 + 2.35 * ease * speedJitter);
                double size = std::max(2.0, pixel * (1.45 - 1.15 * t) * (0.8 + 0.4 * blockNoise(explosion._seed, k, 71)));
                std::uint32_t color = (k % 2 == 0) ? ringColor : (t < 0.55 ? colors::FireOrange : colors::FireRed);
                drawBlock(point + direction(baseAngle + angleJitter) * dist, size, color);
            }
        }

        // 3. Razbacani piksel-komadi stijene i varnice
        for (int d = 0; d < 8; ++d)
        {
            double angle = static_cast<double>(d) * (2.0 * Pi / 8.0) + blockNoise(explosion._seed, d, 109) * 0.5;
            double speedJitter = 0.8 + 0.7 * blockNoise(explosion._seed, d, 137);
            double dist = screenRadius * (0.45 + 3.25 * ease * speedJitter);
            double size = std::max(1.8, pixel * (0.95 - 0.75 * t));
            std::uint32_t color = (d % 3 == 0) ? colors::Gray : ((d % 3 == 1) ? colors::Brown : colors::FireEmber);
            drawBlock(point + direction(angle) * dist, size, color);
        }
    }

    // Svako nebesko tijelo prikazujemo jednim krugom
    void Scene::drawBody(const Body& body, int index)
    {
        //crtanje jump gate-ova, ovo je cisto nagadjanje i kopiranje nista ne razumijem kako ovo radi
        Vec2 jumpGate1 = { -4000, -4000 };
        Vec2 jumpGate2 = { 4000, 4000 };

		//circle(worldToScreen(jumpGate1), 12, colors::Green, false);
		circle(worldToScreen(jumpGate2), 12, colors::Green, false);

        Vec2 center = worldToScreen(body._position);
        // Na mapi koristimo uvecane simbole da mala tijela ostanu vidljiva
        double minimum = 2.0;
        if (_view._map)
        {
            minimum = body._parent == 0 ? 4.0 : 1.9;
        }
        double radius = std::max(minimum, body._radius * _scale);
        if (_view._map && (body._parent == 0 || index == 0))
        {
            radius = index == 0 ? 12.0 : 4.0 + body._radius * 0.12;
        }
        if (center._x + radius * 2 < 0 || center._x - radius * 2 > _viewportWidth || center._y + radius * 2 < FlightTop || center._y - radius * 2 > _view._height - FooterHeight)
        {
            return;
        }

        // Kontura sigurne zone prikazuje prostor u kojem je pucanje zabranjeno
        if (_view._visibility._safeZones && body._port >= 0 && !_view._map)
        {
            circle(center, (body._radius + config::SafeZoneRadius) * _scale, colors::SafeZone, false);
        }

        circle(center, radius, body._color);

        if (distance(_view._mouse, center) <= radius + 6.0)         //dodao vedad za hover planete
        {
            std::vector<std::string> lines;
            lines.push_back(body._name);

            if (body._port >= 0)
            {
                lines.push_back(
                    std::string("Port: ") + World::portName(body._port));
                lines.push_back(body._port == CasinoPort ? "Blackjack casino / Safe zone" : "Safe zone");
            }
            else
            {
                lines.push_back("No port services");
            }

            setTooltip(_view._mouse, std::move(lines));
        }

        if (index == 0)
        {
            text(center._x - 11, center._y + radius + 10, body._name, colors::Gold, 12);
            return;
        }

        bool selected = index == _view._selectedBody;
        if (selected)
        {
            corners(center, radius + 9.0, colors::Green);
        }

        if (body._port >= 0)
        {
            Vec2 beacon = center + Vec2{ radius + 9.0, -radius - 4.0 };
            circle(beacon, 3.0, colors::Green);
        }

        if (body._parent == 0 || !_view._map || selected)
        {
            double labelY = _view._map ? center._y - 8.0 : center._y - radius - 24.0;
            std::uint32_t labelColor = colors::Muted;
            if (selected)
            {
                labelColor = colors::Green;
            }
            else if (body._parent == 0)
            {
                labelColor = colors::LightGray;
            }

			std::string label = body._name;
            if (selected) {
                label += " " + std::to_string(int(distance(body._position, _playerPosition))) + " u";
            }

            text(center._x + radius + 13.0, labelY, label, labelColor, _view._map ? 11 : 12);
            if (body._port >= 0 && !_view._map)
            {
                text(center._x + radius + 13.0, labelY + 18.0,
                    body._port == CasinoPort ? "CASINO / BLACKJACK" : "PORT / SAFE ZONE",
                    body._port == CasinoPort ? colors::Gold : colors::Muted, 10);
            }
        }
    }

    // Crtanje broda
    void Scene::drawShip(const Ship& ship, bool player, double time)
    {
        // ------------------------------------------------------------
        // 1. Provjera vidljivosti broda
        // ------------------------------------------------------------

        // Unisteni brodovi se ne iscrtavaju
        if (ship._hull <= 0.0)
        {
            return;
        }

        // Pretvaramo poziciju iz koordinatnog sistema svijeta u koordinatni sistem ekrana
        Vec2 point = worldToScreen(ship._position);

        // Ne iscrtavamo brodove izvan vidljivog podrucja
        if (!inViewport(point))
        {
            return;
        }


        // ------------------------------------------------------------
        // 2. Odredjivanje boje i velicine broda
        // ------------------------------------------------------------

        std::uint32_t color = factionColor(ship._faction);

        double size = 12.0;

        // Na mapi se brodovi prikazuju manjim simbolima
        if (_view._map)
        {
            size = 3.5;

            if (player)
            {
                size = 6.0;
            }
        }
        else if (player)
        {
            size = 15.0;
        }
        else if (ship._faction == Faction::Merchant)
        {
            size = 16.0;
        }

        //dodao vedo hover za brod
        if (distance(_view._mouse, point) <= size + 7.0)
        {
            const int hullPercent = static_cast<int>(std::round(
                100.0 * ship._hull / config::MaximumHull));

            std::vector<std::string> lines;
            lines.push_back(ship._name);
            lines.push_back(
                std::string("Faction: ") + World::factionName(ship._faction));
            lines.push_back("Hull: " + std::to_string(hullPercent) + "%");
            lines.push_back(
                "Shield: " + std::to_string(static_cast<int>(std::round(ship._shield))));

            setTooltip(_view._mouse, std::move(lines));
        }


        // ------------------------------------------------------------
        // 3. Lokalni koordinatni sistem broda
        // ------------------------------------------------------------

        Vec2 forward = direction(ship._heading);

        // Rotacijom prednjeg vektora za 90 stepeni dobijamo bocni vektor
        Vec2 side
        {
            -forward._y,
             forward._x
        };


        // ------------------------------------------------------------
        // 4. Iscrtavanje plamena motora
        // ------------------------------------------------------------

        if (ship._thrusting && !_view._map)
        {
            // Sinusna funkcija periodicno mijenja duzinu plamena
            double flameAnimation = std::sin(time * 35.0 + ship._id);

            double flameLength = size * (1.3 + 0.3 * flameAnimation);
            double flameHalfWidth = size * 0.25;

            // Centar baze plamena nalazi se iza centra broda
            Vec2 flameBase = point - forward * size * 0.6;

            // Tri vrha trougla koji predstavlja plamen
            Vec2 flameLeft = flameBase + side * flameHalfWidth;
            Vec2 flameRight = flameBase - side * flameHalfWidth;
            Vec2 flameTip = point - forward * flameLength;

            // Igrac ima plavi, a ostali brodovi narandzasti plamen
            std::uint32_t flameColor = colors::Orange;

            if (player)
            {
                flameColor = colors::Cyan;
            }

            polygon({ flameLeft, flameTip, flameRight }, flameColor);
        }


  
        if (_view._map && ship._faction == Faction::Pirate)
        {
            // Pretvaramo radijus iz koordinata svijeta u piksele
            double detectionRadius = config::PirateDetectionRange * _scale;

            circle(point, detectionRadius, colors::DangerZone, false);
        }


        // ------------------------------------------------------------
        // 6. Iscrtavanje broda
        // ------------------------------------------------------------

        Vec2 frontPoint = point + forward * size;

        Vec2 rearPoint = point - forward * size * 0.7;

        Vec2 leftWing = rearPoint + side * size * 0.65;
        Vec2 rightWing = rearPoint - side * size * 0.65;

        Vec2 rearCenter = point - forward * size * 0.35;

        polygon({ frontPoint, leftWing, rearCenter, rightWing }, color);




        // ------------------------------------------------------------
        // 7. Dodatni detalji broda
        // ------------------------------------------------------------

        if (!_view._map)
        {
            // Linija duz centralnog dijela broda
            Vec2 lineStart = point + forward * size * 0.3;
            Vec2 lineEnd = point - forward * size * 0.4;

            line(lineStart, lineEnd, colors::Button, 2.5);

            // Nakon pogotka kratkotrajno prikazujemo stit
            double shieldDisplayThreshold = config::HitCooldown - 0.3;

            if (ship._hitTime > shieldDisplayThreshold && ship._shield > 0.0)
            {
                double shieldRadius = size + 7.0;

                circle(point, shieldRadius, colors::Cyan, false, 2.0);
            }
        }


        // ------------------------------------------------------------
        // 8. Oznaka igraca
        // ------------------------------------------------------------

        if (player)
        {
            // Dodatni krug omogucava lakse pronalazenje naseg broda
            double markerRadius = size + 10.0;

            circle(point, markerRadius, colors::Muted, false);

            if (!_view._map)
            {
                text(point._x + 24.0, point._y + 20.0, "CAPTAIN", colors::Muted, 10);
            }
        }


        // ------------------------------------------------------------
        // 9. Oznaka broda koji se nalazi u luci
        // ------------------------------------------------------------

        else if (_view._visibility._shipNames && ship._dwell > 0.0 && !_view._map)
        {
            text(point._x + size + 8.0, point._y - 8.0, "DOCKED", colors::Green, 10);
        }

        if (!player && _view._visibility._shipNames && !_view._map)
        {
            text(point._x + size + 8.0, point._y + 10.0, ship._name, colors::Muted, 10);
        }


        // ------------------------------------------------------------
        // 10. Oznaka odabranog broda
        // ------------------------------------------------------------

        if (ship._id == _view._selectedShip)
        {
            // Krug oko odabranog broda
            corners(point, size + 7.0, color);

            // Naziv odabranog broda
            std::string label = ship._name + " " + std::to_string(int(distance(ship._position, _playerPosition))) + " u";
            text(point._x + size + 10.0, point._y - 18.0, label, color, 12);
        }
        if (!_view._map) { //beli
            // Pozicija i dimenzije indikatora ostecenja broda
            constexpr double BarWidth = 44.0;
            constexpr double BarHeight = 3.0;

            double hullMaximum = ship._faction == Faction::Pirate ? config::PirateHull : config::MaximumHull;

            double shieldMaxiumum = config::NpcShield;
            if (player) {
                shieldMaxiumum = _shieldMaxium;
            }
            else if (ship._faction == Faction::Patrol) {
                shieldMaxiumum = config::PatrolShield;
            }

            double barX = point._x - BarWidth * 0.5;
            double barYhull = point._y + size + 10.0;
            double barYshield = barYhull + BarHeight + 2.0;

            // Popunjeni dio indikatora proporcionalan je stanju trupa
            double hullRatio = ship._hull / config::MaximumHull;
            double shieldRatio = ship._shield / shieldMaxiumum;
            double filledWidth = BarWidth * hullRatio;

            // Pozadina indikatora
            rectangle(barX, barYhull, BarWidth, BarHeight, colors::Button);
            rectangle(barX, barYshield, BarWidth, BarHeight, colors::Button);

            // Popunjeni dio indikatora
            rectangle(barX, barYhull, BarWidth * hullRatio, BarHeight, hullRatio < 0.3 ? colors::Red : colors::Green);
            rectangle(barX, barYshield, BarWidth * shieldRatio, BarHeight, colors::Blue);
        }
    }
    void Scene::corners(Vec2 center, double half, std::uint32_t color) {
        constexpr double Lenght = 6.0;
        for(double x : {-1.0, 1.0}) {
            for(double y : {-1.0, 1.0}) {
                Vec2 start = center + Vec2{x * half, y * half};
                Vec2 end = start + Vec2{-x * Lenght, 0};
                line(start, end, color, 1.5);
                end = start + Vec2{0, -y * Lenght};
                line(start, end, color, 1.5);
            }
        }
    }
}
