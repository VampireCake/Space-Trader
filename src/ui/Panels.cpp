#include "Scene.h"

#include <algorithm>
#include <cmath>

namespace space
{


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
        line({ x, 257 }, { x + 256, 257 }, colors::Orbit);
        text(x, 274, "PORTS", colors::Muted, 11);
        gauge(x,190, 119, "FUEL " + integer(100.0 * world.fuel() / config::MaximumFuel) + "%", world.fuel() / config::MaximumFuel, colors::Gold);

        // Svaka luka dobija vlastito dugme u kojem pise koliko je daleko
        for (int port = 0; port < PortCount; ++port)
        {
            int index = world.bodyForPort(port);
            double range = distance(world.player()._position, world.bodies()[index]._position);
            button(x, 293 + port * 33, 256, std::string(World::portName(port)) + "   " + integer(range) + " u", PortBase + port, _view._selectedBody == index);
        }

        // Prikaz podataka o trenutno izabranom objektu
        double y = 500;
        if (_view._selectedShip >= 0)
        {
            for (const auto& ship : world.ships())
            {
                if (ship._id == _view._selectedShip)
                {
                    text(x, y, ship._name, colors::Text, 15);
                    text(x, y + 24, World::factionName(ship._faction), colors::Muted, 11);
                    text(x, y + 43, "RANGE " + integer(distance(ship._position, world.player()._position)) + " u", colors::Muted, 11);
                    break;
                }
            }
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
            button(x, 566, 124, "F  Approach", Approach, world.autopilot(), world.dockedPort() < 0 && _view._selectedBody >= 0);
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
            // Skracujemo poruku prema raspolozivoj sirini koristeci pribliznu sirinu znaka
            std::string message = world.log().front();
            std::size_t maximum = static_cast<std::size_t>((_viewportWidth - 48) / 7.0);
            if (message.size() > maximum)
            {
                message = message.substr(0, maximum - 3) + "...";
            }

            text(24, bottom + 32, message, colors::LightGray, 12);
        }

        if (!_view._market && !_view._casino && !_view._help && _view._confirmation == 0)
        {
            text(24, bottom + 65, "W thrust   A/D turn   S brake   X boost   SPACE/J fire", colors::Muted, 11);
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
    }

    void Scene::drawMarket(const World& world)
    {
        rectangle(0, HeaderHeight, _viewportWidth, _view._height - HeaderHeight - FooterHeight, colors::DarkPanel);
        double x = 26;
        double y = HeaderHeight + (_view._height - HeaderHeight - FooterHeight - 555.0) / 2;
        double width = _viewportWidth - 52;
        rectangle(x, y, width, 555, colors::Panel);
        rectangle(x, y, 3, 555, colors::Green);
        std::string marketTitle = "Cargo manifest";
        if (world.dockedPort() >= 0)
        {
            marketTitle = World::portName(world.dockedPort());
        }
        else if (world.tradingPartner() >= 0)
        {
            marketTitle = "Roaming merchant";
        }
        text(x + 24, y + 18, marketTitle, colors::Text, 22);
        text(x + 24, y + 52, world.canTrade() ? "EXCHANGE / Prices per unit." : "Dock at a port or hail a nearby trader to buy and sell.", colors::Muted, 11);
        button(x + width - 88, y + 18, 66, "Close", ClosePanel);
        text(x + 24, y + 91, "COMMODITY", colors::Muted, 10);
        text(x + 188, y + 91, "HOLD", colors::Muted, 10);
        text(x + 250, y + 91, "BUY / SELL", colors::Muted, 10);
        text(x + 360, y + 91, "TRADE " + std::to_string(_view._tradeQuantity) + " UNITS", colors::Muted, 10);


        // Izbor kolicine je poravnat desno i odvojen od opisa trzista
        double quantityX = x + width - 24 - 3 * 44 - 2 * ButtonGap;
        const int quantities[] = { 1, 5, 10 };
        for (int i = 0; i < 3; ++i)
        {
            button(quantityX + i * (44 + ButtonGap), y + 58, 44, std::to_string(quantities[i]),
                QuantityOne + i, _view._tradeQuantity == quantities[i]);
        }

        // Redovi tabele nastaju iz podataka simulacije i imaju isti vertikalni razmak
        for (int good = 0; good < GoodsCount; ++good)
        {
            double row = y + 115 + good * 43;
            rectangle(x + 16, row - 3, width - 32, 39, good % 2 == 0 ? colors::Button : colors::Panel);
            text(x + 24, row + 7, World::goodName(good), colors::Text, 12);
            text(x + 192, row + 7, std::to_string(world.cargo()[good]), colors::Green, 12);
            text(x + 250, row + 7, std::to_string(world.buyPrice(good)) + " / " + std::to_string(world.sellPrice(good)), colors::Gold, 12);
            button(x + 360, row, 75, "Buy " + std::to_string(_view._tradeQuantity), BuyBase + good, false, world.canTrade());
            button(x + 444, row, 75, "Sell " + std::to_string(_view._tradeQuantity), SellBase + good, false, world.canTrade());
            if (width > 680)
            {
                int port = world.dockedPort() >= 0 ? world.dockedPort() : world.nearestPort();
                text(x + 540, row + 7, "stock " + std::to_string(world.market(port)._stock[good]), colors::Muted, 11);
            }
        }


        text(x + 24, y + 345, "SHIP SERVICES", colors::Muted, 10);
        button(x + 24, y + 368, 151, "Repair " + integer(std::ceil((config::MaximumHull - world.player()._hull) * config::RepairCost)) + " cr", Repair, false, world.dockedPort() >= 0);
        button(x + 185, y + 368, 151, "Refuel " + integer(std::ceil((config::MaximumFuel - world.fuel()) * config::RefuelCost)) + " cr", Refuel, false, world.dockedPort() >= 0);
        button(x + 346, y + 368, 173, "Take delivery (8 min)", ContractAction, false, world.dockedPort() >= 0 && world.contract()._destination < 0);


        // Sirina modula se racuna iz sirine panela i rasporedjuje na cetiri kolone
        const char* modules[] = { "Engine", "Cannon", "Shield", "Cargo" };
        double moduleWidth = (width - 66) / 4;
        for (int type = 0; type < 4; ++type)
        {
            double moduleX = x + 24 + type * (moduleWidth + 6);
            text(moduleX, y + 423, std::string(modules[type]) + " L" + std::to_string(world.level(type)), colors::LightGray, 11);
            button(moduleX, y + 446, moduleWidth, world.level(type) >= config::MaxUpgradeLevel ? "MAX LEVEL" : std::to_string(world.upgradePrice(type)) + " cr", UpgradeBase + type, false, world.dockedPort() >= 0 && world.level(type) < config::MaxUpgradeLevel);
        }

        text(x + 24, y + 500, world.dockedPort() >= 0 ? "Bonded delivery cargo is reserved." : "Space stays LIVE during merchant trades. P pauses before opening this panel.", colors::Muted, 11);
        text(x + 24, y + 521, "Tip: Mars exports ore; Europa medicine; Kepler food and electronics.", colors::Green, 11);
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
}
