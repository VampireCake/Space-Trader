#include "World.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>

namespace space
{
    bool bounded(double value, double low, double high)
    {
        return std::isfinite(value) && value >= low && value <= high;
    }

    bool validVector(Vec2 value, double limit)
    {
        return bounded(value._x, -limit, limit) && bounded(value._y, -limit, limit);
    }

    void writeShip(std::ostream& stream, const Ship& ship)
    {
        stream << ship._id << ' ' << std::quoted(ship._name) << ' ' << static_cast<int>(ship._faction) << ' ' << ship._position._x << ' ' << ship._position._y << ' ' << ship._velocity._x << ' ' << ship._velocity._y << ' ' << ship._heading << ' ' << ship._hull << ' ' << ship._shield << ' ' << ship._cooldown << ' ' << ship._spreadCooldown << ' ' << ship._respawn << ' ' << ship._hitTime << ' ' << ship._destination << ' ' << ship._targetId << ' ' << ship._dwell << ' ' << ship._lastAttacker << '\n';
    }

    // load broda i provjera procitanih vrijednosti
    bool readShip(std::istream& stream, Ship& ship, int version)
    {
        int faction = 0;
        stream >> ship._id >> std::quoted(ship._name) >> faction >> ship._position._x >> ship._position._y >> ship._velocity._x >> ship._velocity._y >> ship._heading >> ship._hull >> ship._shield >> ship._cooldown;
        if (version >= 7)
        {
            stream >> ship._spreadCooldown;
        }
        else
        {
            ship._spreadCooldown = 0.0;
        }
        stream >> ship._respawn >> ship._hitTime >> ship._destination >> ship._targetId >> ship._dwell >> ship._lastAttacker;

        if (!stream || faction < 0 || faction > 4 || ship._name.size() > 80 || !validVector(ship._position, 7000) || !validVector(ship._velocity, 2000) || !bounded(ship._heading, -100, 100) || !bounded(ship._hull, 0, config::MaximumHull) || !bounded(ship._shield, 0, std::max(config::BaseShield + config::MaxUpgradeLevel * config::ShieldUpgrade, config::PatrolShield)) || !bounded(ship._cooldown, 0, 2) || !bounded(ship._spreadCooldown, 0, config::PlayerSpreadFireCooldown) || !bounded(ship._respawn, -1, 100) || !bounded(ship._hitTime, 0, config::HitCooldown) || ship._destination < 0 || ship._destination >= PortCount || ship._targetId < -1 || ship._targetId > config::NpcCount || !bounded(ship._dwell, 0, 5) || ship._lastAttacker < -1 || ship._lastAttacker > config::NpcCount)//Din-editovano
        {
            return false;
        }

        if (version == 4)
        {
            ship._dwell = 0.0;
        }

        ship._faction = static_cast<Faction>(faction);
        return true;
    }


    // Snimanje kompletnog stanja u privremenu datoteku prije zamjene prethodne
    bool World::save(const std::string& path)
    {
        namespace fs = std::filesystem;
        std::error_code error;
        fs::path destination(path);
        if (destination.has_parent_path())
        {
            fs::create_directories(destination.parent_path(), error);
        }

        if (error)
        {
            message("Save failed: cannot create save directory.");
            return false;
        }

        fs::path temporary = destination;
        temporary += ".tmp";
        std::ofstream stream(temporary, std::ios::trunc);
        stream << std::setprecision(std::numeric_limits<double>::max_digits10);
        stream << "SPACE_TRADER_CANVAS 8\n";
        stream << _random << ' ' << _time << ' ' << _fuel << ' ' << _marketClock << ' ' << _grace << ' ' << _credits << ' ' << _dockedPort << ' ' << _partner << ' ' << _reputation << ' ' << _kills << ' ' << _won << '\n';
        stream << _statistics._distanceTravelled << ' ' << _statistics._fuelConsumed << ' ' << _statistics._projectilesFired << ' ' << _statistics._projectilesHit << ' ' << _statistics._shipsDestroyed << ' ' << _statistics._tradeEarnings << '\n';
        stream << _autopilot << ' ' << _course._x << ' ' << _course._y << ' ' << _courseBody << '\n';
        writeShip(stream, _player);

        for (int value : _cargo)
        {
            stream << value << ' ';
        }

        for (int value : _levels)
        {
            stream << value << ' ';
        }

        stream << '\n' << _contract._destination << ' ' << _contract._good << ' ' << _contract._quantity << ' ' << _contract._reward << ' ' << _contract._deadline << '\n';
        for (const auto& market : _markets)
        {
            for (int i = 0; i < GoodsCount; ++i)
            {
                stream << market._stock[i] << ' ' << market._price[i] << ' ';
            }

            stream << '\n';
        } //DODATAK MERJEM
        for (const auto& market : _markets)
        {
            for (const auto& history : market._priceHistory)
            {
                stream << history.size() << '\n';
                for (const auto& sample : history)
                {
                    stream << sample._time << ' ' << sample._price << '\n';
                }
            }
        }
        stream << _ships.size() << '\n';
        for (const auto& ship : _ships)
        {
            writeShip(stream, ship);
        }

        stream << _shots.size() << '\n';
        for (const auto& shot : _shots)
        {
            stream << shot._position._x << ' ' << shot._position._y << ' ' << shot._velocity._x << ' ' << shot._velocity._y << ' ' << shot._life << ' ' << shot._owner << ' ' << static_cast<int>(shot._faction) << ' ' << shot._damage << ' ' << static_cast<int>(shot._weapon) << '\n';
        }

        stream << _salvage.size() << '\n';
        for (const auto& crate : _salvage)
        {
            stream << crate._position._x << ' ' << crate._position._y << ' ' << crate._good << ' ' << crate._quantity << ' ' << crate._life << '\n';
        }

        stream << _asteroids.size() << '\n';
        for (const auto& rock : _asteroids)
        {
            stream << rock._position._x << ' ' << rock._position._y << ' ' << rock._velocity._x << ' ' << rock._velocity._y << ' ' << rock._radius << ' ' << rock._angle << ' ' << rock._spin << '\n';
        }

        stream << "END\n";
        stream.close();
        if (!stream)
        {
            message("Save failed while writing. Existing save was not replaced.");
            return false;
        }

        // Cuvamo sigurnosnu kopiju jer preimenovanje na Windowsu ne prepisuje postojecu datoteku
        fs::path backup = destination;
        backup += ".bak";
        bool existed = fs::exists(destination, error);
        if (existed && !error)
        {
            fs::remove(backup, error);
            if (!error)
            {
                fs::rename(destination, backup, error);
            }
        }

        if (!error)
        {
            fs::rename(temporary, destination, error);
        }

        if (error)
        {
            std::error_code restoreError;
            if (existed && !fs::exists(destination, restoreError))
            {
                fs::rename(backup, destination, restoreError);
            }

            message("Save replacement failed. Previous save or .bak retained.");
            return false;
        }

        message("Voyage saved.");
        return true;
    }

    // Ucitavanje i provjera formata i svih podataka snimljene igre
    bool World::readSave(const std::string& path)
    {
        std::error_code error;
        auto size = std::filesystem::file_size(path, error);
        if (error || size > 250000)
        {
            return false;
        }

        std::ifstream stream(path);
        std::string magic;
        int version = 0;
        stream >> magic >> version;
        if (magic != "SPACE_TRADER_CANVAS" || (version != 4 && version != 5 && version != 6 && version != 7 && version != 8))
        {
            return false;
        }

        stream >> _random >> _time >> _fuel >> _marketClock >> _grace >> _credits >> _dockedPort >> _partner >> _reputation >> _kills >> _won;
        _statistics = {};
        if (version >= 8)
        {
            stream >> _statistics._distanceTravelled >> _statistics._fuelConsumed >> _statistics._projectilesFired >> _statistics._projectilesHit >> _statistics._shipsDestroyed >> _statistics._tradeEarnings;
        }
        stream >> _autopilot >> _course._x >> _course._y >> _courseBody;
        if (!stream || _random == 0 || !bounded(_time, 0, 1e9) || !bounded(_fuel, 0, config::MaximumFuel) || !bounded(_marketClock, 0, config::MarketRestockInterval) || !bounded(_grace, 0, config::StartingGrace) || !bounded(_statistics._distanceTravelled, 0, 1e12) || !bounded(_statistics._fuelConsumed, 0, 1e12) || _statistics._projectilesFired < 0 || _statistics._projectilesHit < 0 || _statistics._projectilesHit > _statistics._projectilesFired || _statistics._shipsDestroyed < 0 || _statistics._tradeEarnings < 0 || _statistics._tradeEarnings > config::MaximumCredits || _credits < 0 || _credits > config::MaximumCredits || _dockedPort < -1 || _dockedPort >= PortCount || _partner < -1 || _partner > config::NpcCount || _reputation < -100 || _reputation > 100 || _kills < 0 || _kills > 10000000 || !validVector(_course, 7000) || _courseBody < -1 || _courseBody >= static_cast<int>(_bodies.size()))
        {
            return false;
        }

        if (!readShip(stream, _player, version) || _player._id != 0 || _player._faction != Faction::Player)
        {
            return false;
        }

        for (int& value : _cargo)
        {
            stream >> value;
            if (value < 0 || value > config::BaseCargoCapacity + config::MaxUpgradeLevel * config::CargoUpgrade)
            {
                return false;
            }
        }

        for (int& value : _levels)
        {
            stream >> value;
            if (value < 0 || value > config::MaxUpgradeLevel)
            {
                return false;
            }
        }

        if (cargoUsed() > cargoCapacity() || _player._shield > shieldMaximum() || (_dockedPort >= 0 && _player._hull <= 0.0))
        {
            return false;
        }

        stream >> _contract._destination >> _contract._good >> _contract._quantity >> _contract._reward >> _contract._deadline;
        if (!stream || _contract._destination < -1 || _contract._destination >= PortCount || _contract._good < 0 || _contract._good >= GoodsCount || _contract._quantity < 0 || _contract._quantity > 100 || _contract._reward < 0 || _contract._reward > 10000 || !bounded(_contract._deadline, 0, 1e9 + config::ContractDuration))
        {
            return false;
        }

        if (_contract._destination >= 0 && (_contract._quantity != config::ContractQuantity || _cargo[_contract._good] < _contract._quantity))
        {
            return false;
        }
        // Ucitavanje podrzava stare saveove i verziju 7 sa historijom.
        for (auto& market : _markets)
        {
            for (int i = 0; i < GoodsCount; ++i)
            {
                stream >> market._stock[i] >> market._price[i];
                if (market._stock[i] < 0 || market._stock[i] > 10000 || market._price[i] < 1 || market._price[i] > 1000)
                {
                    return false;
                }
            }
        }
        // dodatak [HISTORIJA CIJENA] Verzije 5/6 dobijaju pocetni uzorak; verzija 7 ucitava historiju.
        if (version >= 7)
        {
            for (auto& market : _markets)
            {
                for (auto& history : market._priceHistory)
                {
                    std::size_t historyCount = 0;
                    stream >> historyCount;
                    if (!stream || historyCount == 0 || historyCount > config::PriceHistoryCapacity)
                    {
                        return false;
                    }

                    double previousTime = -1.0;
                    for (std::size_t i = 0; i < historyCount; ++i)
                    {
                        PriceSample sample;
                        stream >> sample._time >> sample._price;
                        if (!stream || !bounded(sample._time, 0.0, _time) || sample._time <= previousTime || sample._price < 1 || sample._price > 1500)
                        {
                            return false;
                        }

                        previousTime = sample._time;
                        history.push_back(sample);
                    }
                }
            }
        }
        else
        {
            for (int port = 0; port < PortCount; ++port)
            {
                for (int good = 0; good < GoodsCount; ++good)
                {
                    recordMarketPrice(port, good);
                }
            }
        }
        _priceHistoryClock = 0.0;
        std::size_t count = 0;
        stream >> count;
        if (!stream || count != config::NpcCount)
        {
            return false;
        }

        _ships.resize(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            if (!readShip(stream, _ships[i], version) || _ships[i]._id != static_cast<int>(i + 1) || _ships[i]._faction == Faction::Player)
            {
                return false;
            }
        }

        if (_partner >= 0)
        {
            const Ship* partner = findShip(_partner);
            if (!partner || partner->_hull <= 0.0 || (partner->_faction != Faction::Trader && partner->_faction != Faction::Merchant))
            {
                return false;
            }
        }

        stream >> count;
        if (!stream || count > config::MaxProjectiles)
        {
            return false;
        }

        _shots.resize(count);
        for (auto& shot : _shots)//Din
        {
            int faction = 0;
            int weapon = 0;
            stream >> shot._position._x >> shot._position._y >> shot._velocity._x >> shot._velocity._y >> shot._life >> shot._owner >> faction >> shot._damage;
            if (version >= 7)
            {
                stream >> weapon;
            }
            if (!stream || !validVector(shot._position, 8500) || !validVector(shot._velocity, 2000) || !bounded(shot._life, 0, config::ProjectileLifetime) || shot._owner < 0 || shot._owner > config::NpcCount || faction < 0 || faction > 4 || !bounded(shot._damage, 0, std::max(40.0, config::PlayerDamage + config::MaxUpgradeLevel * config::DamageUpgrade)) || weapon < 0 || weapon > 1)
            {
                return false;
            }

            shot._faction = static_cast<Faction>(faction);
            shot._weapon = static_cast<WeaponType>(weapon);
        }

        stream >> count;
        if (!stream || count > 2048)
        {
            return false;
        }

        _salvage.resize(count);
        for (auto& crate : _salvage)
        {
            stream >> crate._position._x >> crate._position._y >> crate._good >> crate._quantity >> crate._life;
            if (!stream || !validVector(crate._position, 7000) || crate._good < 0 || crate._good >= GoodsCount || crate._quantity < 0 || crate._quantity > 100 || !bounded(crate._life, 0, 3600))
            {
                return false;
            }
        }

        stream >> count;
        if (!stream || count != config::AsteroidCount)
        {
            return false;
        }

        _asteroids.resize(count);
        for (auto& rock : _asteroids)
        {
            if (version >= 6)
            {
                stream >> rock._position._x >> rock._position._y >> rock._velocity._x >> rock._velocity._y >> rock._radius >> rock._angle >> rock._spin;
                if (!stream || !validVector(rock._position, config::SystemBoundary + 200.0) || !validVector(rock._velocity, config::AsteroidMaxSpeed * 2.0) || !bounded(rock._radius, 5, 15) || !bounded(rock._angle, -100, 100) || !bounded(rock._spin, -10, 10))
                {
                    return false;
                }
            }
            else
            {
                stream >> rock._position._x >> rock._position._y >> rock._radius;
                if (!stream || !validVector(rock._position, config::SystemBoundary + 200.0) || !bounded(rock._radius, 5, 15))
                {
                    return false;
                }
                rock._velocity = randomAsteroidVelocity(rock._radius);
                rock._angle = randomUnit() * 2.0 * Pi;
                rock._spin = (randomUnit() * 2.0 - 1.0) * config::AsteroidMaxSpin;
            }
        }

        stream >> magic;
        if (!stream || magic != "END")
        {
            return false;
        }

        stream >> std::ws;
        if (!stream.eof())
        {
            return false;
        }

        _particles.clear();
        _asteroidExplosions.clear();
        updateOrbits();
        return true;
    }

    bool World::load(const std::string& path)
    {
        World candidate;
        if (!candidate.readSave(path))
        {
            message("Load refused: missing, incompatible or damaged save. Current voyage unchanged.");
            return false;
        }

        *this = std::move(candidate);
        _log.clear();
        message("Voyage restored.");
        return true;
    }
}
