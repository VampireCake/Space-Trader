#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace space
{
    struct Vec2;
    struct Ship;

    enum class PickupKind
    {
        Fuel,   // +10% goriva
        Repair  // +20% trupa (hull)
    };

    struct PickupItem
    {
        Vec2 _position;
        PickupKind _kind = PickupKind::Fuel;
        bool _active = true;
    };

    class PickupSystem
    {
    public:
        static constexpr int InitialFuelCount = 6;
        static constexpr int InitialRepairCount = 6;
        static constexpr double PickupRange = 45.0;
        static constexpr double FuelPercent = 0.10;
        static constexpr double RepairPercent = 0.20;

        void reset(std::uint32_t seed = 16012026);
        void update(const Ship& player, int dockedPort, double& fuel, double& hull, std::string& outMessage);
        void collectManual(const Ship& player, int dockedPort, double& fuel, double& hull, std::string& outMessage);

        const std::vector<PickupItem>& items() const;

    private:
        std::vector<PickupItem> _items;
    };
}
