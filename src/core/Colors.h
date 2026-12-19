#pragma once

#include <array>
#include <cstdint>

namespace space::colors
{
inline constexpr std::uint32_t Background = 0x080f1b;
inline constexpr std::uint32_t Panel = 0x172738;
inline constexpr std::uint32_t Button = 0x263746;
inline constexpr std::uint32_t Hover = 0x40566b;
inline constexpr std::uint32_t Active = 0x356b65;
inline constexpr std::uint32_t Border = 0x304458;
inline constexpr std::uint32_t Muted = 0x829bb1;
inline constexpr std::uint32_t Text = 0xdce8ef;
inline constexpr std::uint32_t White = 0xf0f7ff;
inline constexpr std::uint32_t Cyan = 0x52d2d6;
inline constexpr std::uint32_t LightCyan = 0x8de5ff;
inline constexpr std::uint32_t Green = 0x7ae0c4;
inline constexpr std::uint32_t Gold = 0xe6bd6a;
inline constexpr std::uint32_t Red = 0xf47786;
inline constexpr std::uint32_t Violet = 0x8e9cff;
inline constexpr std::uint32_t Blue = 0x468cdb;
inline constexpr std::uint32_t Orange = 0xde7857;
inline constexpr std::uint32_t Brown = 0x9b8370;
inline constexpr std::uint32_t Gray = 0x615b58;
inline constexpr std::uint32_t LightGray = 0xbac5d0;
inline constexpr std::uint32_t Star = 0x526b83;
inline constexpr std::uint32_t SafeZone = 0x356f65;
inline constexpr std::uint32_t DangerZone = 0x804655;
inline constexpr std::uint32_t Orbit = 0x40566a;
inline constexpr std::uint32_t DarkText = 0x4f6275;
inline constexpr std::uint32_t DarkPanel = 0x101d2b;
inline constexpr std::uint32_t DarkButton = 0x111d29;
inline constexpr std::uint32_t Black = 0x000000;
inline constexpr std::uint32_t FireCore = 0xfff3a1;
inline constexpr std::uint32_t FireYellow = 0xffcf40;
inline constexpr std::uint32_t FireOrange = 0xff7722;
inline constexpr std::uint32_t FireRed = 0xd63324;
inline constexpr std::uint32_t FireEmber = 0x8f241e;

inline constexpr std::array All = {
    Background, Panel, Button, Hover, Active, Border, Muted, Text, White, Cyan, LightCyan, Green, Gold, Red, Violet, Blue, Orange, Brown, Gray, LightGray, Star, SafeZone, DangerZone, Orbit, DarkText, DarkPanel, DarkButton, Black, FireCore, FireYellow, FireOrange, FireRed, FireEmber
};
}
