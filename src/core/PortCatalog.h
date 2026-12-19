#pragma once

#include "World.h"

namespace space
{
struct PortInfo
{
    const char* _name;
    const char* _economy;
    std::array<int, GoodsCount> _pricePercent;
};

inline constexpr std::array<PortInfo, PortCount> portCatalog = {{
    {"Earth Station", "Commerce hub", {100, 120, 110, 90, 115}},
    {"Mars Colony", "Mining outpost", {150, 65, 135, 115, 140}},
    {"Europa Base", "Medical research", {130, 105, 75, 145, 105}},
    {"Titan Port", "Industrial manufacturing", {110, 80, 115, 125, 90}},
    {"Kepler Haven", "Agricultural settlement", {80, 150, 125, 70, 130}},
    {"Casino", "Luxury gambling resort", {120, 110, 115, 130, 145}}
}};
}
