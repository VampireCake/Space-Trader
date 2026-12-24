#include "Controller.h"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <utility>

namespace space
{
    // Kontroler povezuje simulaciju stanje prikaza i ulazne dogadjaje
    Controller::Controller(std::string savePath) : _savePath(std::move(savePath))
    {
        _universe.push_back(_world);
        
        _view._camera = _world.player()._position;
        _view._map = true;
        _world.setAsteroidsActive(false);
    }

    void Controller::interstellar(int destination)
    {
        if (destination < 0)
        {
            return;
        }

        _universe[_currentWorld] = _world;
        _currentWorld = destination;
        _world = _universe[_currentWorld];

        _world.teleportPlayer();

        _view._camera = _world.player()._position;
        _view._map = true;
    }

    void Controller::checkJump()
    {
        if (distance(_world.player()._position, { -4000,-4000 }) < 200)
        {
            World noviSvijet(false);
            _universe.push_back(noviSvijet);
            interstellar(_universe.size()-1);
            return;
        }

        if (distance(_world.player()._position, { 4000,4000 }) < 200)
        {
            World noviSvijet(false);
            _universe.push_back(noviSvijet);
            interstellar(_universe.size() - 1);
            return;
        }
    }

    // Provjeravamo da li su rucne komande leta trenutno dozvoljene
    bool Controller::flightBlocked() const
    {
        return _view._paused || _view._help || _view._confirmation != 0 || _view._market || _view._casino || _view._stats;
    }

    // Azuriranje se poziva iz svakog ciklusa iscrtavanja
    void Controller::tick(double elapsed)
    {
        if (!std::isfinite(elapsed) || elapsed < 0.0)
        {
            return;
        }

        // Akumuliramo vrijeme i simuliramo jednake korake bez obzira na brzinu crtanja
        // Ogranicenje vremena sprjecava veliki skok nakon zastoja programa
        if (!_view._paused && !_view._help && !_view._stats && _view._confirmation == 0)
        {
            _world.setAsteroidsActive(!_view._map && !_view._market && !_view._casino);
            if (_view._casino)
            {
                _casinoAnim.update(elapsed);
            }

            _accumulator += std::min(elapsed, 0.15) * _view._simulationSpeed;
            constexpr double fixedStep = config::FixedStep;
            while (_accumulator >= fixedStep)
            {
                // Market i Casino prozor ne zaustavljaju svijet ali blokiraju rucne komande leta
                _world.step(fixedStep, (_view._market || _view._casino) ? Input{} : _input);
                _accumulator -= fixedStep;

                checkJump();
            }

            if(_view._followShip >= 0) {
                updateFollow(); //beli
			}
        }
        else
        {
            _accumulator = 0.0;
        }

        // Kamera prati igraca samo u lokalnom prikazu; sistemska mapa se pomjera misem.
        if (!_view._map && !_draggingMap)
        {
            _view._camera += (_world.player()._position - _view._camera) * (1.0 - std::exp(-std::min(elapsed, 0.15) * 8.0));
        }
    }

    // Logicke dimenzije nikad nisu manje od prostora potrebnog za interfejs
    void Controller::resize(double width, double height)
    {
        _view._width = std::max(MinCanvasWidth, width);
        _view._height = std::max(MinCanvasHeight, height);
    }

    void Controller::clearInput()
    {
        _input = {};
        _held.fill(false);
        _draggingMap = false;
        _mapWasDragged = false;
        _view._mouseDown = false;
    }

    // Gubitak fokusa zaustavlja igru i sprjecava zaglavljivanje komandi
    void Controller::loseFocus()
    {
        clearInput();
        _view._paused = true;
        _accumulator = 0.0;
    }

    // Obrada kontinuiranih komandi leta i jednokratnih akcija tastature
    void Controller::key(char character, bool pressed)
    {
        unsigned char code = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(character)));
        bool repeated = _held[code];
        _held[code] = pressed;

        // Ista pravila mapiranja koristimo za pritisak i pustanje tipke
        if (!pressed || !flightBlocked())
        {
            if(pressed && (code == 'w' || code == 'a' || code == 's' || code == 'd')) { //beli
                _view._followShip = -1;
            }
            switch (code)
            {
            case 'w':
                _input._thrust = pressed;
                return;
            case 's':
                _input._brake = pressed;
                return;
            case 'a':
                _input._left = pressed;
                return;
            case 'd':
                _input._right = pressed;
                return;
            case 'x':
                _input._boost = pressed;
                return;
            case ' ':
            case 'j':
                // Pucanje traje dok je pritisnuta barem jedna od dvije tipke
                _input._fire = pressed || _held[static_cast<unsigned char>(' ')] || _held[static_cast<unsigned char>('j')];
                return;
            case 'q'://Din
                _input._spreadFire = pressed;
                return;
            }
        }

        if (!pressed)
        {
            return;
        }

        if (code == 27 && !repeated)
        {
            if (_view._paused)
            {
                action(Resume);
            }
            else if (_view._casino)
            {
                action(CasinoClose);
            }
            else
            {
                action(ClosePanel);
            }
            return;
        }

        // Jednokratne akcije izvrsavamo samo pri prvom pritisku tipke
        if (repeated || _view._confirmation != 0)
        {
            return;
        }

        if (_view._casino && !_view._paused)
        {
            switch (code)
            {
            case ' ':
            case '\r':
            case '\n':
                action(CasinoDeal);
                break;
            case 'h':
                action(CasinoHit);
                break;
            case 's':
                action(CasinoStand);
                break;
            case 'd':
                action(CasinoDouble);
                break;
            case 'p':
                action(CasinoSplit);
                break;
            case 'c':
                action(CasinoClose);
                break;
            }
            return;
        }
        if (_view._stats && code != 't')
        {
            return;
        }

        if ((_view._help || _view._market) && code != 'b' && code != '?' && code != 'p')
        {
            return;
        }

        switch (code)
        {
        case 't':
            action(Trace);
            break;
        case 'm':
            action(Map);
            break;
        case 'b':
            action(MarketPanel);
            break;
        case 'v': 
            action(Stats);
            break;
        case 'p':
            action(Pause);
            break;
        case 'e':
            action(Dock);
            break;
        case 'c':
            if (_world.isDockedAtCasino())
            {
                action(CasinoOpen);
            }
            break;
        case 'f':
            action(Approach);
            break;
        case 'h':
            action(Hail);
            break;
        case 'g':
            action(SalvageAction);
            break;
        case 'k':
            action(Save);
            break;
        case 'l':
            action(Load);
            break;
        case 'r':
            action(Tow);
            break;
        case '+':                               //ovo je cudno samo
        case '=':
            action(ZoomIn);
            break;
        case '-':
            action(ZoomOut);
            break;
        case '?':
            action(Help);
            break;
            //dodao vedo
        case ';':
            action(PreviousShip);
            break;

        case ':':
            action(NextShip);
            break;

        case '<':
            action(PreviousPort);
            break;

        case '>':
            action(NextPort);
            break;
        }
    }

    // Polozaj misa koristimo za vizuelnu povratnu informaciju na dugmadima
    void Controller::pointer(Vec2 position)
    {
        _view._mouse = position;
    }

    void Controller::scrollLog(int direction)
    {
        const std::size_t logSize = _world.log().size();
        if (logSize == 0)
        {
            _view._logOffset = 0;
            return;
        }

        const int maximumOffset = static_cast<int>(logSize > 2 ? logSize - 2 : 0);
        _view._logOffset = std::clamp(_view._logOffset + direction, 0, maximumOffset);
    }

    void Controller::beginMapDrag(Vec2 position)
    {
        _view._mouse = position;

        if (_view._paused)
        {
            click(position, false);
            return;
        }

        if (_view._casino)
        {
            _view._mouseDown = true;
            return;
        }

        if (!_scene.inViewport(position))
        {
            click(position, false);
            return;
        }

        _draggingMap = true;
        _mapWasDragged = false;
        _dragStartMouse = position;
        _dragStartCamera = _view._camera;
    }

    void Controller::updateMapDrag(Vec2 position)
    {
        _view._mouse = position;

        if (!_draggingMap)
        {
            return;
        }

        Vec2 mouseDelta = position - _dragStartMouse;
        if (mouseDelta.length() > 3.0)
        {
            _mapWasDragged = true;
        }

        _view._camera = _dragStartCamera - mouseDelta / _scene.scale();
    }

    void Controller::endMapDrag()
    {
        if (_view._casino)
        {
            bool wasDown = _view._mouseDown;
            _view._mouseDown = false;
            if (wasDown)
            {
                click(_view._mouse, false);
            }
            return;
        }

        if (!_draggingMap)
        {
            return;
        }

        if (!_mapWasDragged)
        {
            click(_dragStartMouse, false);
        }

        _draggingMap = false;
        _mapWasDragged = false;
        _view._mouseDown = false;
    }

    // Obrada klika prvo provjerava dugmad pa tek onda objekte svijeta
    void Controller::click(Vec2 position, bool secondary)
    {
        _view._mouse = position;
        // Ponovo sastavljamo scenu da pravougaonici dugmadi odgovaraju trenutnom stanju
        _scene.compose(_world, _view, &_blackjack, &_casinoAnim);
        if (!secondary)
        {
            _view._followShip = -1; //beli
            for (const auto& slider : _scene.sliders())                 //dodao vedo
            {
                if (slider.contains(position))
                {
                    setZoomFromSlider(position, slider);
                    return;
                }
            }

            // Nakon akcije odmah izlazimo jer novo iscrtavanje moze promijeniti listu dugmadi
            for (const auto& button : _scene.buttons())
            {
                if (button.contains(position))
                {
                    int selectedAction = button._action;
                    action(selectedAction);
                    return;
                }
            }
        }

        if (_view._paused || _view._casino)
        {
            return;
        }

        // Otvoreni paneli i podrucja izvan prostora leta ne primaju komande svijeta
        if (_view._help || _view._market || _view._stats || _view._confirmation != 0 || !_scene.inViewport(position))
        {
            return;
        }

        if (secondary)
        {
            if (!_view._paused)
            {
                // Pozicija misa je na ekranu pa je prvo pretvaramo u koordinate svijeta
                _world.setCourse(_scene.screenToWorld(position));
            }

            return;
        }

        // Trazenje najblizeg tijela
        double closest = 22.0;
        int selected = -1;
        for (std::size_t i = 0; i < _world.bodies().size(); ++i)
        {
            const auto& body = _world.bodies()[i];
            double range = distance(position, _scene.worldToScreen(body._position));
            double radius = std::max(15.0, body._radius * _scene.scale());
            if (range < radius + 7.0 && range - radius < closest)
            {
                selected = static_cast<int>(i);
                closest = range - radius;
            }
        }

        if (selected >= 0)
        {
            _view._selectedBody = selected;
            _view._selectedShip = -1;
            return;
        }


        // Ako nije izabrano tijelo trazimo najblizi aktivni brod
        closest = 24.0; 
        for (const auto& ship : _world.ships())
        {
            double range = distance(position, _scene.worldToScreen(ship._position));
            if (ship._hull > 0.0 && range < closest)
            {
                _view._selectedShip = ship._id;
                _view._selectedBody = -1;
                closest = range;
            }
        }


    }

    // Zajednicke akcije za dugmad i precice tastature
    void Controller::action(int selectedAction)
    {
        // Brisemo komande leta ali pamtimo pritisnute tipke da ponavljanje ne aktivira akciju vise puta
        _input = {};

        if (selectedAction >= PortBase && selectedAction < PortBase + PortCount)
        {
            _view._selectedBody = _world.bodyForPort(selectedAction - PortBase);
            _view._selectedShip = -1;
            return;
        }

        if (selectedAction >= BuyBase && selectedAction < BuyBase + GoodsCount)
        {
            _world.trade(selectedAction - BuyBase, _view._tradeQuantity, true);
            return;
        }

        if (selectedAction >= SellBase && selectedAction < SellBase + GoodsCount)
        {
            _world.trade(selectedAction - SellBase, _view._tradeQuantity, false);
            return;
        }

        if (selectedAction >= UpgradeBase && selectedAction < UpgradeBase + 4)
        {
            _world.upgrade(selectedAction - UpgradeBase);
            return;
        }

        switch (selectedAction)
        {
        case QuantityOne:
            _view._tradeQuantity = 1;
            break;
        case QuantityFive:
            _view._tradeQuantity = 5;
            break;
        case QuantityTen:
            _view._tradeQuantity = 10;
            break;
        case SortMarketByName:
        case SortMarketByPrice:
        case SortMarketByQuantity:
        {
            MarketSortBy requested = MarketSortBy::Name;
            if (selectedAction == SortMarketByPrice)
            {
                requested = MarketSortBy::Price;
            }
            else if (selectedAction == SortMarketByQuantity)
            {
                requested = MarketSortBy::Quantity;
            }

            if (_view._marketSortBy == requested)
            {
                _view._marketSortAscending = !_view._marketSortAscending;
            }
            else
            {
                _view._marketSortBy = requested;
                _view._marketSortAscending = true;
            }
            break;
        }
        case ToggleMarketSortOrder:
            _view._marketSortAscending = !_view._marketSortAscending;
            break;
        case Map:
            _view._map = !_view._map;
            _view._camera = _view._map ? Vec2{} : _world.player()._position;
            break;
        case Pause:
            _view._paused = !_view._paused;
            if (!_view._paused)
            {
                _view._stats = false;
            }
            break;
        case Resume:
            _view._paused = false;
            _view._stats = false;
            break;
        case SimulationSpeed1:
            _view._simulationSpeed = 1;
            break;
        case SimulationSpeed2:
            _view._simulationSpeed = 2;
            break;
        case SimulationSpeed4:
            _view._simulationSpeed = 4;
            break;
        case ExitGame:
            _exitRequested = true;
            break;
        case ToggleOrbits:
            _view._visibility._orbits = !_view._visibility._orbits;
            break;
        case ToggleShipNames:
            _view._visibility._shipNames = !_view._visibility._shipNames;
            break;
        case ToggleSafeZones:
            _view._visibility._safeZones = !_view._visibility._safeZones;
            break;
        case ToggleAsteroids:
            _view._visibility._asteroids = !_view._visibility._asteroids;
            break;
        case Dock:
			_view._followShip = -1;   //beli
            _world.dockOrLaunch();
            if (_world.isDockedAtCasino())
            {
                _view._casino = true;
                _view._market = false;
                _blackjack.syncCredits(_world.credits());
            }
            else
            {
                _view._casino = false;
                _view._market = _world.dockedPort() >= 0;
                if (_world.dockedPort() < 0)
                {
                    _blackjack.reset();
                    _casinoAnim.reset();
                    _view._map = false;
                    _view._camera = _world.player()._position;
                }
            }

            break;
        case MarketPanel:
            _view._casino = false;
            _casinoAnim.reset();
            _view._market = !_view._market;
            break;
        case CasinoOpen:
            if (_world.isDockedAtCasino())
            {
                _view._market = false;
                _view._help = false;
                _view._casino = true;
                _blackjack.syncCredits(_world.credits());
            }
            break;
        case CasinoClose:
            _view._casino = false;
            _view._mouseDown = false;
            _casinoAnim.reset();
            break;
        case CasinoBetMinus10:
            if (!_casinoAnim.isAnimating())
            {
                _blackjack.adjustBet(-10, _world.credits());
            }
            break;
        case CasinoBetPlus10:
            if (!_casinoAnim.isAnimating())
            {
                _blackjack.adjustBet(10, _world.credits());
            }
            break;
        case CasinoBetPlus50:
            if (!_casinoAnim.isAnimating())
            {
                _blackjack.adjustBet(50, _world.credits());
            }
            break;
        case CasinoBetPlus100:
            if (!_casinoAnim.isAnimating())
            {
                _blackjack.adjustBet(100, _world.credits());
            }
            break;
        case CasinoBetPlus500:
            if (!_casinoAnim.isAnimating())
            {
                _blackjack.adjustBet(500, _world.credits());
            }
            break;
        case CasinoBetPlus1000:
            if (!_casinoAnim.isAnimating())
            {
                _blackjack.adjustBet(1000, _world.credits());
            }
            break;
        case CasinoBetClear:
            if (!_casinoAnim.isAnimating())
            {
                _blackjack.clearBet();
            }
            break;
        case CasinoBetMax:
            if (!_casinoAnim.isAnimating())
            {
                _blackjack.maxBet(_world.credits());
            }
            break;
        case CasinoDeal:
            if (!_casinoAnim.isAnimating())
            {
                int creditsAfterWager = _world.credits() - _blackjack.pendingBet();
                if (_blackjack.deal(_world))
                {
                    _casinoAnim.onDeal(_blackjack, creditsAfterWager);
                }
            }
            break;
        case CasinoHit:
            if (!_casinoAnim.isAnimating())
            {
                int handIdx = _blackjack.activeHandIndex();
                int newCardIdx = (handIdx >= 0 && handIdx < static_cast<int>(_blackjack.playerHands().size()))
                    ? static_cast<int>(_blackjack.playerHands()[handIdx]._cards.size())
                    : 0;
                bool prevHoleHidden = _blackjack.dealerHoleHidden();
                int prevDealerCount = static_cast<int>(_blackjack.dealerHand()._cards.size());
                int creditsBefore = _world.credits();
                if (_blackjack.hit(_world))
                {
                    _casinoAnim.onHitOrDouble(_blackjack, handIdx, newCardIdx, prevHoleHidden, prevDealerCount, creditsBefore);
                }
            }
            break;
        case CasinoStand:
            if (!_casinoAnim.isAnimating())
            {
                bool prevHoleHidden = _blackjack.dealerHoleHidden();
                int prevDealerCount = static_cast<int>(_blackjack.dealerHand()._cards.size());
                int creditsBefore = _world.credits();
                if (_blackjack.stand(_world))
                {
                    _casinoAnim.onStand(_blackjack, prevHoleHidden, prevDealerCount, creditsBefore);
                }
            }
            break;
        case CasinoDouble:
            if (!_casinoAnim.isAnimating())
            {
                int handIdx = _blackjack.activeHandIndex();
                int newCardIdx = (handIdx >= 0 && handIdx < static_cast<int>(_blackjack.playerHands().size()))
                    ? static_cast<int>(_blackjack.playerHands()[handIdx]._cards.size())
                    : 0;
                int extraWager = (handIdx >= 0 && handIdx < static_cast<int>(_blackjack.playerHands().size()))
                    ? _blackjack.playerHands()[handIdx]._bet
                    : 0;
                bool prevHoleHidden = _blackjack.dealerHoleHidden();
                int prevDealerCount = static_cast<int>(_blackjack.dealerHand()._cards.size());
                int creditsAfterWager = _world.credits() - extraWager;
                if (_blackjack.doubleDown(_world))
                {
                    _casinoAnim.onHitOrDouble(_blackjack, handIdx, newCardIdx, prevHoleHidden, prevDealerCount, creditsAfterWager);
                }
            }
            break;
        case CasinoSplit:
            if (!_casinoAnim.isAnimating())
            {
                int extraWager = _blackjack.playerHands().empty() ? 0 : _blackjack.playerHands()[0]._bet;
                bool prevHoleHidden = _blackjack.dealerHoleHidden();
                int prevDealerCount = static_cast<int>(_blackjack.dealerHand()._cards.size());
                int creditsAfterWager = _world.credits() - extraWager;
                if (_blackjack.split(_world))
                {
                    _casinoAnim.onSplit(_blackjack, prevHoleHidden, prevDealerCount, creditsAfterWager);
                }
            }
            break;
        case Approach:
            if (_view._selectedBody >= 0)
            {
                _view._followShip = -1; //beli
                _world.setCourse( //beli
                    _world.bodies()[_view._selectedBody]._position, //beli
                    _view._selectedBody); //beli
            }
            else if (_view._selectedShip >= 0 && _world.dockedPort() < 0) //beli
            {
                for (const auto& ship : _world.ships()) //beli
                {
                    if (ship._id == _view._selectedShip && ship._hull > 0.0) //beli
                    {
                        _view._followShip = ship._id; //beli
                        _world.setCourse(ship._position, -1, false); //beli
                        _world.message("Following " + ship._name + "."); //beli
                        break;
                    }
                }
            }
            break;
        case Hail:
            _world.hail();
            _view._market = _world.tradingPartner() >= 0;
            break;
        case SalvageAction:
            _world.collectSalvage();
            break;
        case Trace:
            if (!_view._viewTrace) _view._viewTrace = true;
            else _view._viewTrace = false;                         // ------- xXMUKIXx -----------
            break;   
        case Save:
            _world.save(_savePath);
            break;
        case Load:
            if (_world.load(_savePath))
            {
                _view._followShip = -1;
                _view._camera = _world.player()._position;
                _view._market = false;
                _view._casino = false;
                _blackjack.reset();
                _casinoAnim.reset();
                _view._selectedShip = -1;
                _view._selectedBody = _world.bodyForPort(_world.nearestPort());
            }

            break;
        case Help:
            _view._help = !_view._help;
            break;
        case Stats:
            _view._stats = !_view._stats;
            if (_view._stats)
            {
                _view._market = false;
                _view._help = false;
            }

            break;
        case ZoomIn:                                        //dodao vedo
            //_view._map = false;
            //_view._zoom = std::min(1.8, _view._zoom * 1.25);
            setZoomLevel(zoomLevel() + 1);
            break;
        case ZoomOut:
            //_view._map = false;
            //_view._zoom = std::max(0.12, _view._zoom / 1.25);
            setZoomLevel(zoomLevel() - 1);
            break;
        case ClosePanel:
            if (_view._stats)
            {
                _view._stats = false;
                break;
            }
            if (_view._paused)
            {
                _view._paused = false;
            }
            _view._market = false;
            _view._casino = false;
            _casinoAnim.reset();
            _view._help = false;
            _view._confirmation = 0;
            break;
        case Repair:
            _world.service(true);
            break;
        case Refuel:
            _world.service(false);
            break;
        case ContractAction:
            _world.acceptContract();
            break;
        case Tow:
        case NewGame:
            _view._confirmation = selectedAction;
            break;
        case ConfirmTow:
            _view._followShip = -1; //beli
            _view._confirmation = 0;
            _world.emergencyTow();
            _view._camera = _world.player()._position;
            break;

        case PreviousShip:              //dodao vedo
            cycleShip(-1);
            break;

        case NextShip:
            cycleShip(1);
            break;

        case PreviousPort:
            cyclePort(-1);
            break;

        case NextPort:
            cyclePort(1);
            break;
        case ConfirmNew:
        {
            // Nova igra ponistava stanje ali zadrzava trenutne dimenzije prozora
            double width = _view._width;
            double height = _view._height;
            _world.reset();
            _blackjack.reset();
            _casinoAnim.reset();
            _view = {};
            _view._width = width;
            _view._height = height;
            _view._map = true;
            _view._camera = _world.player()._position;
            _accumulator = 0.0;
            clearInput();
            break;
        }
        case Cancel:
            _view._confirmation = 0;
            break;
        }

        _world.setAsteroidsActive(!_view._map && !_view._market && !_view._casino);
    }

    // Prikaz dobija listu naredbi iz trenutnog stanja igre
    const std::vector<DrawCommand>& Controller::draw()
    {
        return _scene.compose(_world, _view, &_blackjack, &_casinoAnim);
    }

    const World& Controller::world() const
    {
        return _world;
    }

    const ViewState& Controller::view() const
    {
        return _view;
    }

    bool Controller::exitRequested() const
    {
        return _exitRequested;
    }

    void Controller::preview(bool map, bool market)
    {
        _view._map = map;
        _view._market = market;
        _world.setAsteroidsActive(!_view._map && !_view._market && !_view._casino);
    }

    int Controller::zoomLevel() const                   //dodao vedo
    {
        const double fraction = std::clamp(
            (_view._zoom - MinZoom) / (MaxZoom - MinZoom),
            0.0,
            1.0);

        return static_cast<int>(
            std::lround(fraction * (ZoomPositionCount - 1)));
    }

    void Controller::setZoomLevel(int level)
    {
        level = std::clamp(level, 0, ZoomPositionCount - 1);

        _view._map = false;
        _world.setAsteroidsActive(!_view._map && !_view._market && !_view._casino);
        _view._zoom = MinZoom
            + (MaxZoom - MinZoom)
            * static_cast<double>(level)
            / (ZoomPositionCount - 1);
    }

    void Controller::setZoomFromSlider(
        Vec2 position,
        const SliderHitBox& slider)
    {
        if (slider._size._x <= 0.0)
        {
            return;
        }

        const double fraction = std::clamp(
            (position._x - slider._position._x) / slider._size._x,
            0.0,
            1.0);

        const int level = static_cast<int>(
            std::lround(fraction * (ZoomPositionCount - 1)));

        setZoomLevel(level);
    }

    //implementacija vedad
    void Controller::cycleShip(int direction)
    {
        _scene.compose(_world, _view);

        std::vector<const Ship*> nearbyShips;
        for (const auto& ship : _world.ships())
        {
            if (ship._hull > 0.0
                && _scene.inViewport(_scene.worldToScreen(ship._position)))
            {
                nearbyShips.push_back(&ship);
            }
        }

        std::sort(nearbyShips.begin(), nearbyShips.end(),
            [this](const Ship* first, const Ship* second)
            {
                return distance(first->_position, _world.player()._position)
                    < distance(second->_position, _world.player()._position);
            });

        if (nearbyShips.empty())
        {
            return;
        }

        int current = direction > 0 ? -1 : 0;
        for (int i = 0; i < static_cast<int>(nearbyShips.size()); ++i)
        {
            if (nearbyShips[i]->_id == _view._selectedShip)
            {
                current = i;
                break;
            }
        }

        const int count = static_cast<int>(nearbyShips.size());
        const int next = (current + direction + count) % count;

        _view._selectedShip = nearbyShips[next]->_id;
        _view._selectedBody = -1;
    }

    void Controller::cyclePort(int direction)
    {
        int currentPort = -1;

        if (_view._selectedBody >= 0
            && _view._selectedBody < static_cast<int>(_world.bodies().size()))
        {
            currentPort = _world.bodies()[_view._selectedBody]._port;
        }

        // Ako trenutno nije odabrana luka, prvo biramo najbližu.
        if (currentPort < 0)
        {
            currentPort = _world.nearestPort();
        }
        else
        {
            currentPort = (currentPort + direction + PortCount) % PortCount;
        }

        _view._selectedBody = _world.bodyForPort(currentPort);
        _view._selectedShip = -1;
    }
    void Controller::updateFollow() { //beli
        const Ship* target = nullptr;
        for (const auto& ship : _world.ships())
        {
            if (ship._id == _view._followShip)
            {
                target = &ship;
                break;
            }
        }

        if (!target || target->_hull <= 0.0)
        {
            _view._followShip = -1;
            _world.message("Target lost.");
            return;
        }

        if (_world.dockedPort() >= 0 || _world.player()._hull <= 0.0)
        {
            _view._followShip = -1;
            return;
        }

        if (distance(_world.player()._position, target->_position) <= config::FollowShipRadius)
        {
            _world.cancelCourse();
            _world.message("Arrived near " + target->_name + ".");
            _view._followShip = -1;
            return;
        }

        if (!_world.autopilot() || distance(_world.course(), target->_position) > config::FollowShipDistance)
        {
            _world.setCourse(target->_position, -1, false);
        }
    }
}
