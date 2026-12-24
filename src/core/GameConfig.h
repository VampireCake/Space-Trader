#pragma once

namespace space::config
{

inline constexpr int StartingCredits = 2500;
inline constexpr int VictoryCredits = 25000;
inline constexpr int MaximumCredits = 100000000;
inline constexpr double StartingGrace = 8.0;
inline constexpr double LaunchGrace = 5.0;
inline constexpr double MaximumHull = 100.0;
inline constexpr double MaximumFuel = 100.0;
inline constexpr double BaseShield = 60.0;
inline constexpr int BaseCargoCapacity = 40;
inline constexpr int MaxUpgradeLevel = 3;
inline constexpr double MaxSimulationStep = 1.0 / 30.0;
inline constexpr double FixedStep = 1.0 / 60.0;
inline constexpr double NavigationLimit = 5900.0;
inline constexpr double SystemBoundary = 6100.0;
inline constexpr int AsteroidCount = 100;
inline constexpr double AsteroidMinRadius = 5.5;
inline constexpr double AsteroidMaxRadius = 13.5;
inline constexpr double AsteroidMinSpeed = 30.0;
inline constexpr double AsteroidMaxSpeed = 105.0;
inline constexpr double AsteroidMaxSpin = 1.8;
inline constexpr double AsteroidSafeClearance = 55.0;
inline constexpr double AsteroidPlayerSpawnClearance = 420.0;
inline constexpr double AsteroidWrapPlayerClearance = 520.0;
inline constexpr int InitialSalvageCount = 9;
inline constexpr int NpcCount = 26;
inline constexpr int TraderCount = 11;
inline constexpr int MerchantCount = 4;
inline constexpr int PirateCount = 7;


// Let i nadogradnje
inline constexpr double BaseSpeed = 225.0;
inline constexpr double SpeedUpgrade = 25.0;
inline constexpr double BoostSpeedMultiplier = 1.8;
inline constexpr double ReserveSpeed = 65.0;
inline constexpr double ThrustAcceleration = 190.0;
inline constexpr double BoostAcceleration = 330.0;
inline constexpr double ReserveAcceleration = 40.0;
inline constexpr double TurnRate = 2.8;
inline constexpr double SteeringTurnRate = 2.4;
inline constexpr double FuelConsumption = 0.065;
inline constexpr double BoostFuelConsumption = 0.9;
inline constexpr double BoostDuration = 3; // DODATAK
inline constexpr double BoostCooldown = 5; // DODATAK
inline constexpr double RechargeRate = 2; // DODATAK
inline constexpr double BrakeDrag = 3.8;
inline constexpr double FlightDrag = 0.22;
inline constexpr double ShieldRecharge = 4.0;
inline constexpr double DockShieldRecharge = 12.0;
inline constexpr double ShieldUpgrade = 30.0;
inline constexpr int CargoUpgrade = 20;
inline constexpr int HowFine = 30; // MUKIIIII
inline constexpr int Interval = 10;



// planete, trgovina i dostave
inline constexpr double DockOffset = 42.0;
inline constexpr double ApproachOffset = 65.0;
inline constexpr double LaunchOffset = 125.0;
inline constexpr double DockRange = 150.0;
inline constexpr double DockSpeed = 100.0;
inline constexpr double SafeZoneRadius = 160.0;
inline constexpr double TradeRange = 210.0;
inline constexpr double SalvageRange = 95.0;
inline constexpr double MarketRestockInterval = 90.0;
inline constexpr int MarketRestockCap = 120;
// [HISTORIJA CIJENA] Uzorak svake 2 sekunde, cuvamo do 120 uzoraka po robi.
inline constexpr double PriceHistoryInterval = 2.0;
inline constexpr int PriceHistoryCapacity = 120;
inline constexpr int MerchantBuyPercent = 115;
inline constexpr int PortSellPercent = 85;
inline constexpr int MerchantSellPercent = 72;
inline constexpr int MaximumTradeQuantity = 100;
inline constexpr double RepairCost = 6.0;
inline constexpr double RefuelCost = 3.0;
inline constexpr int UpgradeCost = 900;
inline constexpr int ContractQuantity = 5;
inline constexpr int ContractBaseReward = 700;
inline constexpr double ContractDistanceReward = 0.16;
inline constexpr double ContractDuration = 480.0;
inline constexpr int MinimumRescueFee = 250;
inline constexpr int RescueCreditDivisor = 5;
inline constexpr int TowFee = 500;
inline constexpr double RescueHull = 60.0;
inline constexpr double RescueFuel = 30.0;


// Borba i npc brodovi
inline constexpr double PirateHull = 65.0;
inline constexpr double PatrolShield = 80.0;
inline constexpr double NpcShield = 35.0;
inline constexpr double NpcShieldRecharge = 2.0;
inline constexpr double PirateDetectionRange = 640.0;
inline constexpr double PatrolDetectionRange = 780.0;
inline constexpr double NpcTargetRetentionRange = 850.0;
inline constexpr double NpcSpeed = 145.0;
inline constexpr double MerchantSpeed = 82.0;
inline constexpr double PirateSpeed = 180.0;
inline constexpr double NpcEscapeSpeed = 175.0;
inline constexpr double NpcDockDuration = 4.0;
inline constexpr double NpcFireRange = 500.0;
inline constexpr double NpcFireAngle = 0.18;
inline constexpr int MaxProjectiles = 256;
inline constexpr int MaxParticles = 600;
inline constexpr double ProjectileSpeed = 680.0;
inline constexpr double ProjectileLifetime = 1.15;
inline constexpr double PlayerDamage = 16.0;
inline constexpr double DamageUpgrade = 5.0;
inline constexpr double NpcDamage = 9.0;
inline constexpr double PlayerFireCooldown = 0.22;
inline constexpr double PlayerSpreadFireCooldown = 1.2;//Din
inline constexpr double NpcFireCooldown = 0.72;
inline constexpr double HitCooldown = 4.0;
inline constexpr double RespawnDelay = 60.0;
inline constexpr double RespawnVariation = 35.0;
inline constexpr double DroppedSalvageLifetime = 240.0;
inline constexpr int PirateBounty = 350;

inline constexpr double FollowShipRadius = 150.0; //beli
inline constexpr double FollowShipDistance = 30.0;	//beli
}
