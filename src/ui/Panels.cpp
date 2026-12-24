#include "Scene.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <limits>
#include <numeric>
#include <sstream>

namespace space
{
    namespace
    {
        int compareNamesIgnoreCase(const char* first, const char* second)
        {
            while (*first != '\0' && *second != '\0')
            {
                unsigned char a = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(*first)));
                unsigned char b = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(*second)));
                if (a != b)
                {
                    return a < b ? -1 : 1;
                }
                ++first;
                ++second;
            }
            if (*first == *second)
            {
                return 0;
            }
            return *first == '\0' ? -1 : 1;
        }

        int compareInts(int first, int second)
        {
            return first < second ? -1 : (first > second ? 1 : 0);
        }

        std::array<int, GoodsCount> sortedMarketGoods(const World& world, const ViewState& view)
        {
            std::array<int, GoodsCount> order{};
            std::iota(order.begin(), order.end(), 0);

            int port = world.dockedPort() >= 0 ? world.dockedPort() : world.nearestPort();
            const auto& market = world.market(port);

            std::sort(order.begin(), order.end(), [&](int first, int second)
            {
                int cmp = 0;
                switch (view._marketSortBy)
                {
                case MarketSortBy::Name:
                    cmp = compareNamesIgnoreCase(World::goodName(first), World::goodName(second));
                    break;
                case MarketSortBy::Price:
                    cmp = compareInts(world.buyPrice(first), world.buyPrice(second));
                    if (cmp == 0)
                    {
                        cmp = compareInts(world.sellPrice(first), world.sellPrice(second));
                    }
                    break;
                case MarketSortBy::Quantity:
                    cmp = compareInts(market._stock[first], market._stock[second]);
                    break;
                }

                if (cmp != 0)
                {
                    return view._marketSortAscending ? (cmp < 0) : (cmp > 0);
                }

                int nameCmp = compareNamesIgnoreCase(World::goodName(first), World::goodName(second));
                if (nameCmp != 0)
                {
                    return nameCmp < 0;
                }
                return first < second;
            });

            return order;
        }
    }


    // Za prikaz zaokruzujemo na cijeli broj
    std::string integer(double value)
    {
        return std::to_string(static_cast<int>(std::round(value)));
    }


    void Scene::drawHud(const World& world)
    {
        double right = _viewportWidth;
        double bottom = _view._height - FooterHeight;
        double FuelLeft = world.fuel() / config::MaximumFuel;
        // ---------------- HEADER: title, buttons, credits -----------
        rectangle(0, 0, _view._width, HeaderHeight, colors::DarkPanel);
        rectangle(0, HeaderHeight - 1, _view._width, 1, colors::Orbit);
        text(24, 14, "SPACE TRADER", colors::White, 15);

        // Dugmad se slazu redom uz isti razmak bez rucnog racunanja svake pozicije
        double buttonX = 238;
        auto headerButton = [&](double width, const std::string& label, int action, bool active = false)
            {
                button(buttonX, 22, width, label, action, active);
                buttonX += width + ButtonGap;
            };

        headerButton(97, _view._map ? "M  Flight" : "M  System", Map, _view._map);
        headerButton(94, "B  Market", MarketPanel, _view._market);
        headerButton(86, _view._paused ? "P  Resume" : "P  Pause", Pause, _view._paused);
        headerButton(90, _view._viewTrace ? "T No Trace" : "T Trace", Trace, _view._viewTrace); // MUKIEV DODATAK
        headerButton(65, "Save", Save);
        headerButton(65, "Load", Load);
        headerButton(65, "Help", Help, _view._help);
        headerButton(60, "T  Stats", Stats, _view._stats);
        text(_view._width - 270, 18, integer(world.credits()) + " cr", colors::Gold, 22);
        text(_view._width - 270, 46, "GOAL:  " + std::to_string(config::VictoryCredits), colors::Muted, 10);

        // ---------------- VIEW BAR: mode, scale, zoom --------------------
        // Traka je iznad prostora igre pa oznake planeta ne mogu prekriti kontrole
        rectangle(0, HeaderHeight, _viewportWidth, FlightTop - HeaderHeight, colors::DarkPanel);
        rectangle(0, FlightTop - 1, _viewportWidth, 1, colors::Orbit);
        text(24, 83, _view._map ? "SOL SYSTEM" : "FLIGHT VIEW", colors::Muted, 12);
        if (_view._map)
        {
            text(24, 105, "ORBITS", colors::Muted, 11);
        }
        else
        {
            text(24, 105, "100 units", colors::Muted, 11);
            line({ 92, 113 }, { 92 + 100 * _scale, 113 }, colors::Star, 2);
        }
        if (_view._paused)
        {
            text(_viewportWidth - 290, 93, "PAUSED", colors::Green, 13);                //promjenio Vedo
        }
        if(FuelLeft < 0.10)
        {
            text(_viewportWidth - 210, 113, "CRITICAL FUEL", colors::Red, 13);
		}else if(FuelLeft < 0.20)
        {
            text(_viewportWidth - 210, 113, "LOW FUEL", colors::Gold, 13);
		}
        //button(_viewportWidth - 94, 87, 31, "+", ZoomIn);                   //------------
        //button(_viewportWidth - 55, 87, 31, "-", ZoomOut);
        text(_viewportWidth - 190, 96, "ZOOM", colors::Muted, 10);              //dodao Vedo
        slider(_viewportWidth - 145, 87, 125, _view._zoom, MinZoom, MaxZoom);

        // ---------------- SIDEBAR: ship, ports, actions ------------------
        // Desni panel je odvojen od svijeta i prikazuje stanje broda i dostupne akcije
        rectangle(right, HeaderHeight, SidebarWidth, _view._height - HeaderHeight, colors::Panel);
        rectangle(right, HeaderHeight, 1, _view._height - HeaderHeight, colors::Orbit);
        double x = right + 22;
        text(x, 96, "CAPTAIN", colors::Text, 19);
        std::string flightStatus = "MANUAL FLIGHT";
        if (world.dockedPort() >= 0)
        {
            flightStatus = "DOCKED / " + std::string(World::portName(world.dockedPort()));
        }
        else if (world.autopilot())
        {
            flightStatus = "NAV ASSIST";
        }
        text(x, 123, flightStatus, colors::Green, 10);
        gauge(x, 150, 119, "HULL " + integer(100.0 * world.player()._hull / config::MaximumHull) + "%", world.player()._hull / config::MaximumHull, world.player()._hull < 30 ? colors::Red : colors::Green);
        gauge(x + 137, 150, 119, "SHIELD " + integer(world.player()._shield), world.player()._shield / world.shieldMaximum(), colors::Violet);
        gauge(x, 190, 119, "FUEL " + integer(100.0 * world.fuel() / config::MaximumFuel) + "%", world.fuel() / config::MaximumFuel, colors::Gold);
        gauge(x + 137, 190, 119, "CARGO " + std::to_string(world.cargoUsed()) + "/" + std::to_string(world.cargoCapacity()), static_cast<double>(world.cargoUsed()) / world.cargoCapacity(), colors::Green);
        text(x, 231, "SPEED " + integer(world.player()._velocity.length()) + "  /  REP " + std::to_string(world.reputation()), colors::Muted, 11);
        drawSpeedometer(world.player()._velocity.length());
        line({ x, 257 }, { x + 256, 257 }, colors::Orbit);
        text(x, 274, "PORTS", colors::Muted, 11);
        gauge(x,190, 119, "FUEL " + integer(100.0 * world.fuel() / config::MaximumFuel) + "%", world.fuel() / config::MaximumFuel, colors::Gold);

        // Svaka luka dobija vlastito dugme u kojem pise koliko je daleko
        for (int port = 0; port < PortCount; ++port)
        {
            int index = world.bodyForPort(port);
            const auto& body = world.bodies()[index];
            double range = distance(world.player()._position, body._position);
            button(x, 293 + port * 33, 256, body._name + "   " + integer(range) + " u", PortBase + port, _view._selectedBody == index);
        }

        // Prikaz podataka o trenutno izabranom objektu
        double y = 500;
        if (_view._selectedShip >= 0)
        {
            drawShipInfo(world);
        }
        else if (_view._selectedBody >= 0)
        {
            const auto& body = world.bodies()[_view._selectedBody];
            text(x, y, body._name, colors::Text, 18);
            const char* bodyDesc = "CELESTIAL BODY / NO DOCK";
            if (body._port == CasinoPort)
            {
                bodyDesc = "CASINO / BLACKJACK / SAFE ZONE";
            }
            else if (body._port >= 0)
            {
                bodyDesc = "PORT SERVICES / TRADING";
            }
            text(x, y + 27, bodyDesc, body._port == CasinoPort ? colors::Gold : colors::Muted, 10);
            text(x, y + 44, "RANGE " + integer(distance(body._position, world.player()._position)) + " u", colors::Muted, 11);
        }

        if (world.isDockedAtCasino())
        {
            button(x, 566, 124, "C  Casino", CasinoOpen, _view._casino, true);
        }
        else
        {
            button(x, 566, 124, "F  Approach", Approach, world.autopilot(), world.dockedPort() < 0 && (_view._selectedBody >= 0 || _view._selectedShip >= 0)); //beli
        }
        button(x + 132, 566, 124, world.dockedPort() >= 0 ? "E  Launch" : "E  Dock", Dock);
        button(x, 604, 124, "H  Hail", Hail, world.tradingPartner() >= 0, world.dockedPort() < 0);
        button(x + 132, 604, 124, "G  Salvage", SalvageAction, false, world.dockedPort() < 0);

        // Kompaktan raspored dostave ostavlja razmak do donjih dugmadi i pri najmanjoj visini
        line({ x, 649 }, { x + 256, 649 }, colors::Orbit);
        if (world.contract()._destination >= 0)
        {
            text(x, 661, "ACTIVE DELIVERY", colors::Green, 11);
            text(x, 680, World::portName(world.contract()._destination), colors::Text, 14);
            text(x, 702, integer(std::max(0.0, world.contract()._deadline - world.time())) + " sec left  /  " + std::to_string(world.contract()._reward) + " cr", colors::Gold, 11);
        }
        else
        {
            text(x, 661, "NO ACTIVE DELIVERY", colors::Muted, 11);
            text(x, 680, "Courier contracts are available", colors::Muted, 11);
            text(x, 699, "from the market panel.", colors::Muted, 11);
        }

        button(x, _view._height - 50, 124, "R  Rescue", Tow);
        button(x + 132, _view._height - 50, 124, "New voyage", NewGame);

        // ---------- BOOST indicator ----------------
        // boost gauge je centriran i na dnu glavnog ekrana
        constexpr double BGwidth = 150;
        double BGx = (_viewportWidth - BGwidth) / 2.0;
        gauge(BGx, bottom - 35, BGwidth, "BOOST",
            world.remainingboost() / config::BoostDuration,
            colors::Cyan);
        // ---------------- FOOTER: log, controls, weapon status ------------
        // Donja traka sadrzi posljednju poruku
        
        rectangle(0, bottom, _viewportWidth, FooterHeight, colors::DarkPanel);
        rectangle(0, bottom, _viewportWidth, 1, colors::Orbit);
        text(24, bottom + 12, "FLIGHT RECORDER", colors::Green, 10);
        if (!world.log().empty())
        {
            const auto& log = world.log();
            const std::size_t visibleRows = 2;
            const std::size_t maximumOffset = log.size() > visibleRows ? log.size() - visibleRows : 0;
            _view._logOffset = std::clamp(_view._logOffset, 0, static_cast<int>(maximumOffset));

            for (std::size_t row = 0; row < visibleRows; ++row)
            {
                const std::size_t index = static_cast<std::size_t>(_view._logOffset) + row;
                if (index >= log.size())
                {
                    break;
                }

                std::string message = log[index];
                std::size_t maximum = static_cast<std::size_t>((_viewportWidth - 48) / 7.0);
                if (message.size() > maximum)
                {
                    message = message.substr(0, maximum - 3) + "...";
                }

                text(24, bottom + 30 + row * 22, message,
                    row == 0 ? colors::LightGray : colors::Muted, 12);
            }

            if (maximumOffset > 0)
            {
                text(_viewportWidth - 64, bottom + 12,
                    std::to_string(_view._logOffset + 1) + "/" + std::to_string(static_cast<int>(maximumOffset + 1)),
                    colors::Muted, 9);
            }
        }

        if (!_view._market && !_view._casino && !_view._help && _view._confirmation == 0)
        {
            text(24, bottom + 76, "W thrust   A/D turn   S brake   X boost   SPACE/J fire", colors::Muted, 11);
        }

        // Prikazujemo trenutno stanje oruzja bez ponavljanja komandi tastature
        std::string weaponStatus;
        if (world.player()._hull <= 0.0)
        {
            weaponStatus = "CANNON OFFLINE";
        }
        else if (_view._paused || _view._help || _view._confirmation != 0)
        {
            weaponStatus = "CANNON PAUSED";
        }
        else if (world.dockedPort() >= 0)
        {
            weaponStatus = "CANNON LOCKED / DOCKED";
        }
        else if (world.inSafeZone(world.player()._position))
        {
            weaponStatus = "CANNON LOCKED / SAFE ZONE";
        }
        else if (_view._market)
        {
            weaponStatus = "CANNON LOCKED / MARKET";
        }
        else
        {
            weaponStatus = world.player()._cooldown > 0.0 ? "CANNON COOLING DOWN" : "CANNON READY";
        }

        // ---------------- DISABLED-SHIP OVERLAY ---------------------------
        text(220, bottom + 12, weaponStatus, world.inSafeZone(world.player()._position) ? colors::Gold : colors::LightCyan, 11);

        if (world.player()._hull <= 0.0)
        {
            rectangle(40, _view._height / 2 - 60, _viewportWidth - 80, 120, colors::DangerZone);
            text(65, _view._height / 2 - 40, "CAPTAIN DISABLED", colors::Red, 22);
            text(65, _view._height / 2 - 2, "R calls a rescue tug. Cargo is lost; " + std::to_string(100 / config::RescueCreditDivisor) + "% of credits pays the recovery fee.", colors::LightGray, 12);
        }

        if (_view._followShip >= 0) //beli
        {
            for (const auto& ship : world.ships())
            {
                if (ship._id == _view._followShip)
                {
                    text(_viewportWidth * 0.5 - 150, 83, "FOLLOWING: " + ship._name + "  " + integer(distance(ship._position, world.player()._position)) + " u", colors::Green, 13);
                    break;
                }
            }
        }

    }

    void Scene::drawSpeedometer(double speed)//Din
    {
        const double radius = 128;
        double edge_of_the_track = _view._height - FooterHeight;
        double x = _viewportWidth - radius - 16;
        double y = edge_of_the_track - radius - 16;
        text(x, y - radius - 20, "SPEEDOMETER", colors::White, 11, true);
        arc(x, y, radius, 150, 390, colors::Button, false, 4.0);
        for (int i = 0; i <= 30; i++)
        {
            bool major_tick = i % 5 == 0;
            double fraction = static_cast<double>(i) / 30.0;
            double angle = (150.0 + fraction * 240.0) * Pi / 180.0;
            double outer_radius = 122.0;
            double inner_radius = major_tick ? 100.0 : 114.0;

            const Vec2 inner = { x + inner_radius * std::cos(angle), y + inner_radius * std::sin(angle) };
            const Vec2 outer = { x + outer_radius * std::cos(angle), y + outer_radius * std::sin(angle) };

            line(inner, outer, colors::Button, major_tick ? 2.5 : 1.0);
            if (major_tick)
            {
                text(x + 82.0 * std::cos(angle), y + 82.0 * std::sin(angle), std::to_string(i * 20), colors::White, 9, true);
            }
        }
        double fraction = std::clamp(speed / 600, 0.0, 1.0);
        double needle_angle = 150.0 + fraction * 240.0;
        double needlelength = 95.0;
        line({ x, y }, { x + needlelength * std::cos(needle_angle * Pi / 180.0), y + needlelength * std::sin(needle_angle * Pi / 180.0) }, colors::White, 2.0);
        circle({ x, y }, 5, colors::White, true, 0.0);
    }

    void Scene::drawMarket(const World& world)
    {
        rectangle(0, HeaderHeight, _viewportWidth, _view._height - HeaderHeight - FooterHeight, colors::DarkPanel);
        constexpr double PanelHeight = 562.0;
        double x = 26;
        double y = HeaderHeight + (_view._height - HeaderHeight - FooterHeight - PanelHeight) / 2;
        double width = _viewportWidth - 52;
        rectangle(x, y, width, PanelHeight, colors::Panel);
        rectangle(x, y, 3, PanelHeight, colors::Green);
        std::string marketTitle = "Cargo manifest";
        if (world.dockedPort() >= 0)
        {
            marketTitle = World::portName(world.dockedPort());
        }
        else if (world.tradingPartner() >= 0)
        {
            marketTitle = "Roaming merchant";
        }
        text(x + 24, y + 16, marketTitle, colors::Text, 22);
        text(x + 24, y + 48, world.canTrade() ? "EXCHANGE / Prices per unit." : "Dock at a port or hail a nearby trader to buy and sell.", colors::Muted, 11);
        button(x + width - 88, y + 16, 66, "Close", ClosePanel);

        auto drawSortArrow = [&](double cx, double cy, double halfWidth, double halfHeight, bool ascending, std::uint32_t color)
        {
            if (ascending)
            {
                polygon({ { cx, cy - halfHeight }, { cx + halfWidth, cy + halfHeight }, { cx - halfWidth, cy + halfHeight } }, color);
            }
            else
            {
                polygon({ { cx - halfWidth, cy - halfHeight }, { cx + halfWidth, cy - halfHeight }, { cx, cy + halfHeight } }, color);
            }
        };

        // Kontrole sortiranja robe (lijevo) i izbora kolicine za trgovinu (desno)
        double controlsY = y + 72;
        text(x + 24, controlsY + 9, "SORT", colors::Muted, 10);
        struct SortButtonSpec
        {
            const char* _label;
            double _width;
            int _action;
            MarketSortBy _criterion;
        };
        const SortButtonSpec sortButtons[] = {
            { "Name", 84.0, SortMarketByName, MarketSortBy::Name },
            { "Price", 82.0, SortMarketByPrice, MarketSortBy::Price },
            { "Quantity", 100.0, SortMarketByQuantity, MarketSortBy::Quantity }
        };
        double sortX = x + 64;
        for (const auto& spec : sortButtons)
        {
            bool active = _view._marketSortBy == spec._criterion;
            button(sortX, controlsY, spec._width, spec._label, spec._action, active);
            if (active)
            {
                drawSortArrow(sortX + spec._width - 15.0, controlsY + ButtonHeight * 0.5, 4.0, 3.0, _view._marketSortAscending, colors::Green);
            }
            sortX += spec._width + ButtonGap;
        }
        button(sortX, controlsY, 78.0, _view._marketSortAscending ? "Asc" : "Desc", ToggleMarketSortOrder);
        drawSortArrow(sortX + 78.0 - 15.0, controlsY + ButtonHeight * 0.5, 4.0, 3.0, _view._marketSortAscending, colors::Green);

        // Izbor kolicine je poravnat desno i odvojen od opisa trzista
        double quantityX = x + width - 24 - 3 * 44 - 2 * ButtonGap;
        text(quantityX - 34, controlsY + 9, "QTY", colors::Muted, 10);
        const int quantities[] = { 1, 5, 10 };
        for (int i = 0; i < 3; ++i)
        {
            button(quantityX + i * (44 + ButtonGap), controlsY, 44, std::to_string(quantities[i]),
                QuantityOne + i, _view._tradeQuantity == quantities[i]);
        }

        double headerY = y + 114;
        bool sortName = _view._marketSortBy == MarketSortBy::Name;
        bool sortPrice = _view._marketSortBy == MarketSortBy::Price;
        bool sortQty = _view._marketSortBy == MarketSortBy::Quantity;
        text(x + 24, headerY, "COMMODITY", sortName ? colors::Green : colors::Muted, 10);
        if (sortName)
        {
            drawSortArrow(x + 98, headerY + 5.5, 3.5, 2.5, _view._marketSortAscending, colors::Green);
        }
        text(x + 188, headerY, "HOLD", colors::Muted, 10);
        text(x + 250, headerY, "BUY / SELL", sortPrice ? colors::Green : colors::Muted, 10);
        if (sortPrice)
        {
            drawSortArrow(x + 322, headerY + 5.5, 3.5, 2.5, _view._marketSortAscending, colors::Green);
        }
        text(x + 360, headerY, "TRADE " + std::to_string(_view._tradeQuantity) + " UNITS", colors::Muted, 10);
        if (width > 680)
        {
            text(x + 540, headerY, "STOCK", sortQty ? colors::Green : colors::Muted, 10);
            if (sortQty)
            {
                drawSortArrow(x + 588, headerY + 5.5, 3.5, 2.5, _view._marketSortAscending, colors::Green);
            }
        }

        // Redovi tabele nastaju iz sortiranog poretka indeksa robe i mapiraju dugmad nazad na originalni indeks robe
        const auto goodsOrder = sortedMarketGoods(world, _view);
        int port = world.dockedPort() >= 0 ? world.dockedPort() : world.nearestPort();
        for (int rowIndex = 0; rowIndex < GoodsCount; ++rowIndex)
        {
            int good = goodsOrder[rowIndex];
            double row = y + 134 + rowIndex * 43;
            rectangle(x + 16, row - 3, width - 32, 39, rowIndex % 2 == 0 ? colors::Button : colors::Panel);
            text(x + 24, row + 7, World::goodName(good), colors::Text, 12);
            text(x + 192, row + 7, std::to_string(world.cargo()[good]), colors::Green, 12);
            text(x + 250, row + 7, std::to_string(world.buyPrice(good)) + " / " + std::to_string(world.sellPrice(good)), colors::Gold, 12);
            button(x + 360, row, 75, "Buy " + std::to_string(_view._tradeQuantity), BuyBase + good, false, world.canTrade());
            button(x + 444, row, 75, "Sell " + std::to_string(_view._tradeQuantity), SellBase + good, false, world.canTrade());
            if (width > 680)
            {
                text(x + 540, row + 7, "stock " + std::to_string(world.market(port)._stock[good]), colors::Muted, 11);
            }
        }

        text(x + 24, y + 360, "SHIP SERVICES", colors::Muted, 10);
        button(x + 24, y + 382, 151, "Repair " + integer(std::ceil((config::MaximumHull - world.player()._hull) * config::RepairCost)) + " cr", Repair, false, world.dockedPort() >= 0);
        button(x + 185, y + 382, 151, "Refuel " + integer(std::ceil((config::MaximumFuel - world.fuel()) * config::RefuelCost)) + " cr", Refuel, false, world.dockedPort() >= 0);
        button(x + 346, y + 382, 173, "Take delivery (8 min)", ContractAction, false, world.dockedPort() >= 0 && world.contract()._destination < 0);

        // Sirina modula se racuna iz sirine panela i rasporedjuje na cetiri kolone
        const char* modules[] = { "Engine", "Cannon", "Shield", "Cargo" };
        double moduleWidth = (width - 66) / 4;
        for (int type = 0; type < 4; ++type)
        {
            double moduleX = x + 24 + type * (moduleWidth + 6);
            text(moduleX, y + 434, std::string(modules[type]) + " L" + std::to_string(world.level(type)), colors::LightGray, 11);
            button(moduleX, y + 456, moduleWidth, world.level(type) >= config::MaxUpgradeLevel ? "MAX LEVEL" : std::to_string(world.upgradePrice(type)) + " cr", UpgradeBase + type, false, world.dockedPort() >= 0 && world.level(type) < config::MaxUpgradeLevel);
        }

        text(x + 24, y + 508, world.dockedPort() >= 0 ? "Bonded delivery cargo is reserved." : "Space stays LIVE during merchant trades. P pauses before opening this panel.", colors::Muted, 11);
        text(x + 24, y + 529, "Tip: Mars exports ore; Europa medicine; Kepler food and electronics.", colors::Green, 11);

    // [HISTORIJA CIJENA] Linijski graf cijena svih roba na trenutnom trzistu. - dodatak Merjem
    int chartPort = world.dockedPort() >= 0 ? world.dockedPort() : world.nearestPort();
    const std::uint32_t chartColors[] = { colors::Cyan, colors::Gold, colors::Green, colors::Orange, colors::Violet };
    text(x + 24, y + 440, "PRICE HISTORY - credits per unit", colors::Muted, 10);

    double legendWidth = (width - 48) / GoodsCount;
    for (int good = 0; good < GoodsCount; ++good)
    {
        double legendX = x + 24 + good * legendWidth;
        line({ legendX, y + 458 }, { legendX + 16, y + 458 }, chartColors[good], 2.0);
        text(legendX + 21, y + 452, World::goodName(good), chartColors[good], 9);
    }

    double plotLeft = x + 70;
    double plotRight = x + width - 24;
    double plotTop = y + 469;
    double plotBottom = y + PanelHeight - 20;
    double plotWidth = plotRight - plotLeft;
    double plotHeight = plotBottom - plotTop;
    rectangle(plotLeft, plotTop, plotWidth, plotHeight, colors::DarkPanel);

    double historyStart = world.time();
    int minimumPrice = std::numeric_limits<int>::max();
    int maximumPrice = 0;
    bool hasSamples = false;
    for (int good = 0; good < GoodsCount; ++good)
    {
        const auto& history = world.priceHistory(chartPort, good);
        if (!history.empty())
        {
            historyStart = std::min(historyStart, history.front()._time);
            for (const auto& sample : history)
            {
                minimumPrice = std::min(minimumPrice, sample._price);
                maximumPrice = std::max(maximumPrice, sample._price);
                hasSamples = true;
            }
        }
    }

    double historyEnd = world.time();
    if (historyEnd <= historyStart)
    {
        historyStart = std::max(0.0, historyEnd - config::PriceHistoryInterval);
    }
    if (maximumPrice <= minimumPrice)
    {
        minimumPrice = std::max(0, minimumPrice - 1);
        maximumPrice += 1;
    }
    double priceRange = static_cast<double>(maximumPrice - minimumPrice);

    for (int grid = 0; grid <= 3; ++grid)
    {
        double fraction = grid / 3.0;
        double gridY = plotBottom - fraction * plotHeight;
        line({ plotLeft, gridY }, { plotRight, gridY }, colors::Orbit, 0.6);
        int labelPrice = minimumPrice + static_cast<int>(priceRange * fraction);
        text(x + 24, gridY - 5, std::to_string(labelPrice), colors::Muted, 9);
    }
    text(plotLeft, plotBottom + 2, "-" + std::to_string(static_cast<int>(historyEnd - historyStart)) + "s", colors::Muted, 8);
    text(plotRight - 28, plotBottom + 2, "now", colors::Muted, 8);

    if (hasSamples)
    {
        double timeRange = std::max(config::PriceHistoryInterval, historyEnd - historyStart);
        for (int good = 0; good < GoodsCount; ++good)
        {
            const auto& history = world.priceHistory(chartPort, good);
            Vec2 previous;
            bool hasPrevious = false;
            for (const auto& sample : history)
            {
                double timeFraction = std::clamp((sample._time - historyStart) / timeRange, 0.0, 1.0);
                double priceFraction = (sample._price - minimumPrice) / priceRange;
                Vec2 point{ plotLeft + timeFraction * plotWidth, plotBottom - priceFraction * plotHeight };
                if (hasPrevious)
                {
                    line(previous, point, chartColors[good], 2.0);
                }
                else
                {
                    circle(point, 2.5, chartColors[good]);
                }
                previous = point;
                hasPrevious = true;
            }
        }
    }
    }



    void Scene::drawHelp()
    {
        rectangle(0, HeaderHeight, _viewportWidth, _view._height - HeaderHeight - FooterHeight, colors::DarkPanel);
        double x = 35;
        double y = HeaderHeight + (_view._height - HeaderHeight - FooterHeight - 550.0) / 2;
        rectangle(x, y, _viewportWidth - 70, 550, colors::Panel);
        text(x + 26, y + 22, "Captain's guide", colors::Text, 24);
        button(_viewportWidth - 133, y + 22, 72, "Close", ClosePanel);
        // Potpune upute za tastaturu i mis nalaze se samo u ovom vodicu
        const char* controls[] = { "W / Up       Thrust forward", "A / D        Turn left / right (arrow keys also work)", "S / Down     Brake; lower relative speed below 100 to dock", "X + W        Boost: faster travel, higher fuel consumption", "Space / J    Fire forward; weapons disabled inside port safe zones", "Left click   Select a body or ship", "Right click  Set a waypoint; manual controls cancel nav assist", "F            Approach selected body; moving targets are tracked", "E            Dock / launch     H  Hail trader     G  Collect salvage", "M            System map        +/-  Zoom         B  Market / cargo", "P            Pause             K  Save            L  Load", "R            Rescue tow (confirmation required)", "; / :       Previous / next nearby ship",
"< / >       Previous / next port" };           //dopunio niz vedo
        for (int i = 0; i < 14; ++i)
        {
            text(x + 26, y + 101 + i * 27, controls[i], colors::LightGray, 12);
        }

        text(x + 26, y + 479, "Cyan: traders   Gold: merchants   Red: pirates   Violet: patrols", colors::Green, 12);
        text(x + 26, y + 510, "Earn " + std::to_string(config::VictoryCredits) + " credits through trading, deliveries and pirate bounties.", colors::Gold, 12);
        text(x + 26, y + 536, "Use the tactical map to route around pirate sensor circles.", colors::Muted, 12);
    }

    // Panel zahtijeva potvrdu prije zapocinjanja nove igre ili spasavanja
    void Scene::drawConfirmation()
    {
        rectangle(0, HeaderHeight, _viewportWidth, _view._height - HeaderHeight - FooterHeight, colors::DarkPanel);
        double x = 40;
        double y = _view._height / 2 - 90;
        rectangle(x, y, _viewportWidth - 80, 180, colors::Button);
        text(x + 24, y + 22, _view._confirmation == Tow ? "Request a rescue tug?" : "Start a new voyage?", colors::Gold, 22);
        text(x + 24, y + 64, _view._confirmation == Tow ? "Tow: " + std::to_string(config::TowFee) + " cr. Disabled ship: lose cargo and " + std::to_string(100 / config::RescueCreditDivisor) + "% of credits (min " + std::to_string(config::MinimumRescueFee) + ")." : "Unsaved progress will be lost.", colors::LightGray, 12);
        text(x + 24, y + 88, _view._confirmation == Tow ? "A disabled captain is rescued." : "You will restart with " + std::to_string(config::StartingCredits) + " credits.", colors::Muted, 12);
        // Obje potvrde koriste isti raspored i razlikuju se po identifikatoru akcije
        button(x + 24, y + 128, 130, "Confirm", _view._confirmation == Tow ? ConfirmTow : ConfirmNew);
        button(x + 166, y + 128, 100, "Cancel", Cancel);
    }

    void Scene::drawShipInfo(const World& world) {
        for (const auto& ship : world.ships()) {
            if (ship._id != _view._selectedShip) {
                continue; 
            }
            double width = 270; 
            double height = 130; 
            double x = 24; 
            double y = _view._height - FooterHeight - height - 16; 

            rectangle(x, y, width, height, colors::Panel); 
            rectangle(x, y, 3, height, colors::Green); 

            text(x + 16, y + 12, ship._name, colors::Text, 15);
            text(x + 16, y + 36, World::factionName(ship._faction), colors::Muted, 11);
            text(x + 16, y + 56, "SPEED " + integer(ship._velocity.length()) + " / RANGE " + integer(distance(ship._position, world.player()._position)) + " u", colors::Muted, 11);
            gauge(x + 16, y + 84, 112, "HULL " + integer(100.0 * ship._hull / config::MaximumHull) + "%", ship._hull / config::MaximumHull, ship._hull < 30 ? colors::Red : colors::Green);
            gauge(x + 142, y + 84, 112, "SHIELD " + integer(ship._shield), std::min(1.0, ship._shield / config::BaseShield), colors::Violet);
            break;

        }
    }
    void Scene::drawStats(const World& world)
    {
        rectangle(0, HeaderHeight, _viewportWidth, _view._height - HeaderHeight - FooterHeight, colors::DarkPanel);
        double x = 35;
        double y = HeaderHeight + (_view._height - HeaderHeight - FooterHeight - 400.0) / 2;
        rectangle(x, y, _viewportWidth - 70, 400, colors::Panel);
        rectangle(x, y, 3, 400, colors::Green);
        text(x + 26, y + 22, "Statistics", colors::Text, 24);
        button(_viewportWidth - 133, y + 22, 72, "Close", ClosePanel);

        double accuracy = world.shotsFired() > 0 ? 100.0 * world.shotsHit() / world.shotsFired() : 0.0;

        const std::string labels[] = { "DISTANCE TRAVELED", "FUEL USED", "SHOTS FIRED", "ACCURACY", "SHIPS DESTROYED", "TRADE PROFIT" };
        const std::string values[] =
        {
            integer(world.distanceTraveled()) + " u",
            integer(world.fuelUsed()),
            std::to_string(world.shotsFired()),
            integer(accuracy) + "%",
            std::to_string(world.shipsDestroyed()),
            std::to_string(world.tradeProfit()) + " cr"
        };

        for (int i = 0; i < 6; ++i)
        {
            double row = y + 90 + i * 45;
            rectangle(x + 16, row - 8, _viewportWidth - 102, 38, i % 2 == 0 ? colors::Button : colors::Panel);
            text(x + 30, row, labels[i], colors::Muted, 13);
            text(x + 420, row, values[i], colors::Gold, 16);
        }
    }

    void Scene::drawStatistics(const World& world)
    {
        const auto& stats = world.stats();
        const double panelWidth = std::min(620.0, _viewportWidth - 80.0);
        const double panelHeight = 430.0;
        const double x = (_viewportWidth - panelWidth) * 0.5;
        const double y = HeaderHeight + (_view._height - HeaderHeight - FooterHeight - panelHeight) * 0.5;

        auto decimal = [](double value)
        {
            std::ostringstream stream;
            stream << std::fixed << std::setprecision(1) << value;
            return stream.str();
        };

        rectangle(0, HeaderHeight, _viewportWidth, _view._height - HeaderHeight - FooterHeight, colors::DarkPanel);
        rectangle(x, y, panelWidth, panelHeight, colors::Panel);
        rectangle(x, y, panelWidth, 3.0, colors::Gold);
        text(x + 28.0, y + 34.0, "VOYAGE STATS", colors::Gold, 22);
        button(_viewportWidth - 133.0, y + 22.0, 72.0, "Close", ClosePanel);

        const double accuracy = stats._projectilesFired > 0
            ? 100.0 * stats._projectilesHit / stats._projectilesFired
            : 0.0;
        const double left = x + 34.0;
        const double valueX = x + panelWidth - 190.0;
        const double firstY = y + 92.0;
        const double rowHeight = 46.0;

        const std::string labels[] =
        {
            "Distance travelled",
            "Fuel consumed",
            "Projectiles fired",
            "Accuracy",
            "Ships destroyed",
            "Trade earnings"
        };
        const std::string values[] =
        {
            decimal(stats._distanceTravelled) + " u",
            decimal(stats._fuelConsumed),
            std::to_string(stats._projectilesFired),
            decimal(accuracy) + "%",
            std::to_string(stats._shipsDestroyed),
            std::to_string(stats._tradeEarnings) + " cr"
        };

        for (int i = 0; i < 6; ++i)
        {
            const double rowY = firstY + i * rowHeight;
            text(left, rowY, labels[i], colors::LightGray, 14);
            text(valueX, rowY, values[i], colors::Green, 15);
            line({ left, rowY + 24.0 }, { x + panelWidth - 34.0, rowY + 24.0 }, colors::Border);
        }

        text(left, y + panelHeight - 28.0, "Accuracy = player hits / projectiles fired.", colors::Muted, 11);
    }

}
