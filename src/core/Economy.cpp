#include "World.h"
#include "PortCatalog.h"

#include <algorithm>
#include <cmath>

namespace space
{
// Pocetne cijene i zalihe robe racunamo za svaku planetu
void World::rebuildMarkets()
{
    static const int base[] = {25, 45, 85, 110, 160};

    for (int port = 0; port < PortCount; ++port)
    {
        const auto& factors = portCatalog[port]._pricePercent;
        for (int good = 0; good < GoodsCount; ++good)
        {
            int priceVariation = 70 + static_cast<int>(random() % 61);
            _markets[port]._stock[good] = 25 + static_cast<int>(random() % 45);
            _markets[port]._price[good] = std::max(1, base[good] * factors[good] * priceVariation / 10000);
        }
    }
}

// Obnavljanje zaliha, provjera rokova dostave 
void World::updateEconomy(double delta)
{
    _marketClock += delta;
    if (_marketClock >= config::MarketRestockInterval)
    {
        _marketClock -= config::MarketRestockInterval;
        for (auto& market : _markets)
        {
            for (auto& stock : market._stock)
            {
                stock = std::min(config::MarketRestockCap, stock + 2 + static_cast<int>(random() % 5));
            }
        }
    }

    if (_contract._destination >= 0 && _time > _contract._deadline)
    {
        _cargo[_contract._good] = std::max(0, _cargo[_contract._good] - _contract._quantity);
        _contract = {};
        _reputation = std::max(-100, _reputation - 3);
        message("Delivery expired. Bonded cargo reclaimed; reputation -3.");
    }

    if (!_won && _credits >= config::VictoryCredits)
    {
        _won = true;
        message("FREE CAPTAIN! You reached " + std::to_string(config::VictoryCredits) + " credits. The system remains open for exploration.");
    }
}

// Trgovina je dozvoljena aktivnom brodu na planeti ili ako je pored trgovackog broda
bool World::canTrade() const
{
    return _player._hull > 0.0 && (_dockedPort >= 0 || _partner >= 0);
}

// Kupovna cijena zavisi od planete i vrste trgovackog broda 
int World::buyPrice(int good) const
{
    if (good < 0 || good >= GoodsCount)
    {
        return 0;
    }

    int port = _dockedPort >= 0 ? _dockedPort : nearestPort();
    int price = _markets[port]._price[good];
    return _dockedPort >= 0 ? price : price * config::MerchantBuyPercent / 100 + 1;
}

// Prodajna cijena je manja od kupovne cijene
int World::sellPrice(int good) const
{
    if (good < 0 || good >= GoodsCount)
    {
        return 0;
    }

    int port = _dockedPort >= 0 ? _dockedPort : nearestPort();
    return _markets[port]._price[good] * (_dockedPort >= 0 ? config::PortSellPercent : config::MerchantSellPercent) / 100;
}

// Kupovina i prodaja uz provjeru kredita zaliha i tereta
void World::trade(int good, int quantity, bool buy)
{
    if (!canTrade() || good < 0 || good >= GoodsCount || quantity <= 0 || quantity > config::MaximumTradeQuantity)
    {
        message("Dock or hail a nearby merchant before trading.");
        return;
    }

    int port = _dockedPort >= 0 ? _dockedPort : nearestPort();
    auto& market = _markets[port];
    if (buy)
    {
        int cost = buyPrice(good) * quantity;
        if (market._stock[good] < quantity || _credits < cost || cargoUsed() + quantity > cargoCapacity())
        {
            message("Purchase refused: check credits, stock and free cargo space.");
            return;
        }

        _credits -= cost;
        _cargo[good] += quantity;
        market._stock[good] -= quantity;
    }
    else
    {
        int reserved = _contract._destination >= 0 && _contract._good == good ? _contract._quantity : 0;
        if (_cargo[good] - reserved < quantity)
        {
            message("Not enough unreserved cargo. Bonded delivery goods cannot be sold.");
            return;
        }

        const int proceeds = sellPrice(good) * quantity;
        _credits = std::min(config::MaximumCredits, _credits + proceeds);
        _statistics._tradeEarnings = std::min(config::MaximumCredits, _statistics._tradeEarnings + proceeds);
        _cargo[good] -= quantity;
        market._stock[good] = std::min(10000, market._stock[good] + quantity);
    }

    message(std::string(buy ? "Bought " : "Sold ") + std::to_string(quantity) + " " + goodName(good) + ".");
}

// Popravka broda ili dopuna goriva 
void World::service(bool repair)
{
    if (_dockedPort < 0)
    {
        message("Ship services require docking.");
        return;
    }

    double missing = repair ? config::MaximumHull - _player._hull : config::MaximumFuel - _fuel;
    int cost = static_cast<int>(std::ceil(missing * (repair ? config::RepairCost : config::RefuelCost)));
    if (_credits < cost)
    {
        message("Not enough credits. Service costs " + std::to_string(cost) + " cr.");
        return;
    }

    _credits -= cost;
    if (repair)
    {
        _player._hull = config::MaximumHull;
    }
    else
    {
        _fuel = config::MaximumFuel;
    }

    message(std::string(repair ? "Hull repaired" : "Fuel tanks filled") + " for " + std::to_string(cost) + " cr.");
}

// Cijena nadogradnje zavisi od trenutnog nivoa
int World::upgradePrice(int type) const
{
    return type >= 0 && type < 4 ? config::UpgradeCost + _levels[type] * config::UpgradeCost : 0;
}

// Kupovina nadogradnje
void World::upgrade(int type)
{
    if (_dockedPort < 0 || type < 0 || type >= 4)
    {
        message("Dock at a port to install ship upgrades.");
        return;
    }

    if (_levels[type] >= config::MaxUpgradeLevel)
    {
        message("This module is already at maximum level.");
        return;
    }

    int cost = upgradePrice(type);
    if (_credits < cost)
    {
        message("Upgrade requires " + std::to_string(cost) + " cr.");
        return;
    }

    _credits -= cost;
    ++_levels[type];
    message("Module installed. Ship capability improved.");
}

// Prihvatanje dostave sa rezervisanim teretom i rokom
void World::acceptContract()
{
    if (_dockedPort < 0 || _contract._destination >= 0)
    {
        message("Dock to take a contract; finish your active delivery first.");
        return;
    }

    int quantity = config::ContractQuantity;
    if (cargoCapacity() - cargoUsed() < quantity)
    {
        message("A delivery requires " + std::to_string(config::ContractQuantity) + " free cargo slots.");
        return;
    }

    _contract._destination = (_dockedPort + 1 + static_cast<int>(random() % (PortCount - 1))) % PortCount;
    _contract._good = static_cast<int>(random() % GoodsCount);
    _contract._quantity = quantity;
    _contract._reward = config::ContractBaseReward + static_cast<int>(distance(_player._position, _bodies[bodyForPort(_contract._destination)]._position) * config::ContractDistanceReward);
    _contract._deadline = _time + config::ContractDuration;
    _cargo[_contract._good] += quantity;
    message(std::string("Delivery accepted: ") + portName(_contract._destination) + ", " + std::to_string(static_cast<int>(config::ContractDuration)) + " seconds, " + std::to_string(_contract._reward) + " cr.");
}

// Zavrsetak dostave
void World::finishContract()
{
    if (_contract._destination != _dockedPort || _contract._destination < 0)
    {
        return;
    }

    if (_time <= _contract._deadline && _cargo[_contract._good] >= _contract._quantity)
    {
        _cargo[_contract._good] -= _contract._quantity;
        _credits = std::min(config::MaximumCredits, _credits + _contract._reward);
        _reputation = std::min(100, _reputation + 5);
        message("Delivery complete! +" + std::to_string(_contract._reward) + " cr, reputation +5.");
        _contract = {};
    }
}
}
