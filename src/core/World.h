#pragma once

#include "Colors.h"
#include "GameConfig.h"
#include "FuelAndRepair.h"

#include <array>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>
#include <deque>

namespace space
{
constexpr double Pi = 3.14159265358979323846;
constexpr int GoodsCount = 5;
constexpr int PortCount = 6;
constexpr int CasinoPort = 5;

struct Vec2
{
    double _x = 0.0;
    double _y = 0.0;

    Vec2 operator+(Vec2 value) const;
    Vec2 operator-(Vec2 value) const;
    Vec2 operator*(double value) const;
    Vec2 operator/(double value) const;
    Vec2& operator+=(Vec2 value);
    double length() const;
    Vec2 unit() const;
};

double dot(Vec2 first, Vec2 second);
double distance(Vec2 first, Vec2 second);
Vec2 direction(double angle);
double wrapAngle(double angle);

enum class Faction
{
    Player,
    Trader,
    Merchant,
    Pirate,
    Patrol
};

struct Body
{
    std::string _name;
    int _parent = -1;
    double _orbit = 0.0;
    double _radius = 0.0;
    double _phase = 0.0;
    double _period = 1.0;
    std::uint32_t _color = colors::Black;
    int _port = -1;
    Vec2 _position;
    Vec2 _velocity;
};

struct Ship
{
    int _id = 0;
    std::string _name;
    Faction _faction = Faction::Trader;
    Vec2 _position;
    Vec2 _velocity;
    double _heading = 0.0;
    double _hull = config::MaximumHull;
    double _shield = config::BaseShield;
    double _cooldown = 0.0;
    double _spreadCooldown = 0.0;//Din
    double _respawn = 0.0;
    double _hitTime = 0.0;
    int _destination = 0;
    int _targetId = -1;
    double _dwell = 0.0;
    bool _thrusting = false;
    int _lastAttacker = -1;
   
};

enum WeaponType
{
    Cannon,
    Spread
};

struct Shot
{
    Vec2 _position;
    Vec2 _velocity;
    double _life = 0.0;
    int _owner = 0;
    Faction _faction = Faction::Player;
    double _damage = 12.0;
    WeaponType _weapon = WeaponType::Cannon;
};

struct Particle
{
    Vec2 _position;
    Vec2 _velocity;
    double _life = 0.0;
    double _maximumLife = 1.0;
    std::uint32_t _color = colors::Black;
};

struct Salvage
{
    Vec2 _position;
    int _good = 0;
    int _quantity = 0;
    double _life = 0.0;
};

struct Asteroid
{
    Vec2 _position;
    Vec2 _velocity;
    double _radius = 0.0;
    double _angle = 0.0;
    double _spin = 0.0;
};

struct AsteroidExplosion
{
    Vec2 _position;
    Vec2 _velocity;
    double _radius = 8.0;
    double _life = 0.0;
    double _maximumLife = 0.48;
    int _seed = 0;
};
//  Jedan vremenski uzorak cijene za linijski grafikon.
struct PriceSample
{
    double _time = 0.0;
    int _price = 0;
};
struct Market
{
    std::array<int, GoodsCount> _stock{};
    std::array<int, GoodsCount> _price{};
    //Zasebna ogranicena historija za svaku robu na trzistu.
        std::array<std::deque<PriceSample>, GoodsCount> _priceHistory;
};

struct Contract
{
    int _destination = -1;
    int _good = 0;
    int _quantity = 0;
    int _reward = 0;
    double _deadline = 0.0;
};

struct Input
{
    bool _thrust = false;
    bool _brake = false;
    bool _left = false;
    bool _right = false;
    bool _boost = false;
    bool _fire = false;
    bool _spreadFire = false;//Din
};

struct GameStats
{
    double _distanceTravelled = 0.0;
    double _fuelConsumed = 0.0;
    int _projectilesFired = 0;
    int _projectilesHit = 0;
    int _shipsDestroyed = 0;
    int _tradeEarnings = 0;
};

class World
{
public:
    World();

    World(bool homeWorld); //novi konstruktor koji izostavlja solarni sistem
    

    void reset(std::uint32_t seed = 16012026);
    void resetSecond(std::uint32_t seed = 16012026); // reset koristen za mega sisteme
    void step(double delta, const Input& input);
    void setCourse(Vec2 position, int body = -1, bool info = true);
    void cancelCourse();
    void dockOrLaunch();
    void hail();
    void collectSalvage();
    void trade(int good, int quantity, bool buy);
    void service(bool repair);
    void upgrade(int type);
    void acceptContract();
    void emergencyTow();
    void trace(int n);
    void setAsteroidsActive(bool active);
    bool save(const std::string& path);
    bool load(const std::string& path);
    void message(const std::string& text);
    bool adjustCredits(int delta);
    

    const Ship& player() const;
    const std::vector<Body>& bodies() const;
    const std::vector<Body>& megaBodies() const; //vraca vektor novih random tijela
    const std::vector<Body>& jumpGates() const;  //privremena ideja, ne znam hocu li ovo koristiti
    const std::vector<Ship>& ships() const;
    const std::vector<Shot>& shots() const;
    const std::vector<Particle>& particles() const;
    const std::vector<Salvage>& salvage() const;
    const std::vector<Asteroid>& asteroids() const;
    const std::vector<AsteroidExplosion>& asteroidExplosions() const;
    const std::deque<std::string>& log() const;
    const std::array<int, GoodsCount>& cargo() const;
    const Contract& contract() const;
    const Market& market(int port) const;
    const std::deque <Vec2>& GetTraces() const;
    const std::deque<PriceSample>& priceHistory(int port, int good) const; // dodatak Merjem
    const PickupSystem& pickups() const { return _pickups; }  //DODATAK BUZA
    int credits() const;
    const GameStats& stats() const;
    int dockedPort() const;
    bool isDockedAtCasino() const;
    int tradingPartner() const;
    int reputation() const;
    int kills() const;
    double distanceTraveled() const;
    double fuelUsed() const;
    int shotsFired() const;
    int shotsHit() const;
    int shipsDestroyed() const;
    int tradeProfit() const;
    int cargoUsed() const;
    int cargoCapacity() const;
    int level(int type) const;
    int upgradePrice(int type) const;
    double remainingboost() const;
    double fuel() const;
    double time() const;
    double asteroidTime() const;
    bool asteroidsActive() const;
    double shieldMaximum() const;
    bool autopilot() const;
    Vec2 course() const;
    int courseBody() const;
    int nearestPort(double* range = nullptr) const;
    int bodyForPort(int port) const;
    int buyPrice(int good) const;
    int sellPrice(int good) const;
    bool canTrade() const;
    bool inSafeZone(Vec2 position) const;
    static const char* goodName(int good);
    static const char* portName(int port);
    static const char* factionName(Faction faction);

    void teleportPlayer();

private:
    Ship _player;
    PickupSystem _pickups; //DODATAK BUZA
    std::deque<Vec2> _traces; // DODATAK MUKI
    std::vector<Body> _bodies;
	std::vector<Body> _megaBodies;
    std::vector<Body> _jumpGates;
    std::vector<Ship> _ships;
    std::vector<Shot> _shots;
    std::vector<Particle> _particles;
    std::vector<Salvage> _salvage;
    std::vector<Asteroid> _asteroids;
    std::vector<AsteroidExplosion> _asteroidExplosions;
    std::deque<std::string> _log;
    std::array<Market, PortCount> _markets;
    std::array<int, GoodsCount> _cargo{};
    std::array<int, 4> _levels{};
    Contract _contract;
    std::uint32_t _random = 1;
    double _time = 0.0;
    double _asteroidTime = 0.0;
    double _fuel = config::MaximumFuel;
    double _marketClock = 0.0;
    double _priceHistoryClock = 0.0; // MERJEM
    double _grace = config::StartingGrace;
    double _remainingboost = config::BoostDuration; // DODATAK MUKI 
    double _boostcooldown = config::BoostCooldown; // DODATAK MUKI 
    double _lasttimeused = 0.0; // DODATAK MUKI 
    int _traceStepCounter = 0.0; // MUKISTOR
    int _credits = config::StartingCredits;
    int _dockedPort = 0;
    int _partner = -1;
    int _reputation = 0;
    int _kills = 0;
    GameStats _stats;
    bool _autopilot = false;
    bool _asteroidsActive = true;
    Vec2 _course;
    int _courseBody = -1;
    bool _won = false;
    double _distanceTraveled = 0.0;
    double _fuelUsed = 0.0;
    int _shotsFired = 0;
    int _shotsHit = 0;
    int _shipsDestroyed = 0;
    int _tradeProfit = 0;

    std::uint32_t random();
    double randomUnit();
    std::vector<std::string> fileHelper(const std::string& fileName);
    void createMegaSystem();
    void createSystem();
    void updateOrbits();
    void updateMegaOrbits();
    void createTraffic();
    void createAsteroids();
    void updateAsteroids(double delta);
    void destroyAsteroid(Asteroid& rock);
    void respawnAsteroid(Asteroid& rock);
    bool asteroidSpotSafe(Vec2 position, double radius, double playerClearance) const;
    Vec2 randomAsteroidVelocity(double radius);
    void updatePlayer(double delta, const Input& input);
    void updateTraffic(double delta);
    void updateCombat(double delta);
    void updateEffects(double delta);
    void updateEconomy(double delta);
    int marketPrice(int port, int good) const; //MERJEM
    void recordMarketPrice(int port, int good);
    void sampleMarketPrices();    // MERJEM
    Vec2 clearCourse(const Ship& ship, Vec2 goal) const; //MERJEM
    void steer(Ship& ship, Vec2 destination, double speed, double delta);
    void fire(Ship& ship);
    void spreadFire(Ship& ship);//Din
    void hit(Ship& ship, double damage, int attacker);
    void destroy(Ship& ship);
    void burst(Vec2 position, std::uint32_t color, int count);
    void collide(Ship& ship, double delta);
    Ship* findShip(int id);
    const Ship* findShip(int id) const;
    bool hostile(const Ship& first, const Ship& second) const;
    void finishContract();
    void rebuildMarkets();
    bool readSave(const std::string& path);
    void rechargeBoost(double delta);
    
};
}
