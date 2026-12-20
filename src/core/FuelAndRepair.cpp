#include "FuelAndRepair.h"
#include "World.h"

#include <algorithm>
#include <cmath>

namespace space
{
    namespace
    {
        std::uint32_t nextRandom(std::uint32_t& state)
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return state;
        }

        double nextUnit(std::uint32_t& state)
        {
            return static_cast<double>(nextRandom(state)) / 4294967295.0;
        }
    }

    void PickupSystem::reset(std::uint32_t seed)
    {
        _items.clear();
        std::uint32_t rng = seed == 0 ? 1 : seed + 99991;

        for (int i = 0; i < InitialFuelCount; ++i)
        {
            Vec2 pos = direction(nextUnit(rng) * 2.0 * Pi) * (1200.0 + nextUnit(rng) * 2800.0);
            _items.push_back({ pos, PickupKind::Fuel, true });
        }

        for (int i = 0; i < InitialRepairCount; ++i)
        {
            Vec2 pos = direction(nextUnit(rng) * 2.0 * Pi) * (1200.0 + nextUnit(rng) * 2800.0);
            _items.push_back({ pos, PickupKind::Repair, true });
        }
    }

    void PickupSystem::update(const Ship& player, int dockedPort, double& fuel, double& hull, std::string& outMessage)
    {
        if (hull <= 0.0 || dockedPort >= 0)
        {
            return;
        }

        for (auto& item : _items)
        {
            if (!item._active)
            {
                continue;
            }

            if (distance(item._position, player._position) <= PickupRange)
            {
                if (item._kind == PickupKind::Fuel)
                {
                    fuel = std::min(config::MaximumFuel, fuel + config::MaximumFuel * FuelPercent);
                    outMessage = "Fuel cell collected: +10% fuel.";
                }
                else
                {
                    hull = std::min(config::MaximumHull, hull + config::MaximumHull * RepairPercent);
                    outMessage = "Repair kit collected: +20% hull.";
                }
                item._active = false;
            }
        }
    }

    void PickupSystem::collectManual(const Ship& player, int dockedPort, double& fuel, double& hull, std::string& outMessage)
    {
        if (hull <= 0.0 || dockedPort >= 0)
        {
            return;
        }

        for (auto& item : _items)
        {
            if (!item._active)
            {
                continue;
            }

            if (distance(item._position, player._position) <= config::SalvageRange)
            {
                if (item._kind == PickupKind::Fuel)
                {
                    fuel = std::min(config::MaximumFuel, fuel + config::MaximumFuel * FuelPercent);
                    outMessage = "Fuel cell collected: +10% fuel.";
                }
                else
                {
                    hull = std::min(config::MaximumHull, hull + config::MaximumHull * RepairPercent);
                    outMessage = "Repair kit collected: +20% hull.";
                }
                item._active = false;
            }
        }
    }

    const std::vector<PickupItem>& PickupSystem::items() const
    {
        return _items;
    }
}
