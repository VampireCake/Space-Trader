#include "World.h"
#include "PortCatalog.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>
#include <fstream>
#include <string>
#include <chrono>

namespace space
{
Vec2 Vec2::operator+(Vec2 value) const
{
    return {_x + value._x, _y + value._y};
}

Vec2 Vec2::operator-(Vec2 value) const
{
    return {_x - value._x, _y - value._y};
}

Vec2 Vec2::operator*(double value) const
{
    return {_x * value, _y * value};
}

Vec2 Vec2::operator/(double value) const
{
    return {_x / value, _y / value};
}

Vec2& Vec2::operator+=(Vec2 value)
{
    _x += value._x;
    _y += value._y;
    return *this;
}

double Vec2::length() const
{
    return std::hypot(_x, _y);
}

Vec2 Vec2::unit() const
{
    double size = length();
    return size > 0.00001 ? *this / size : Vec2{};
}

double distance(Vec2 first, Vec2 second)
{
    return (first - second).length();
}

Vec2 direction(double angle)
{
    return {std::cos(angle), std::sin(angle)};
}

double wrapAngle(double angle)
{
    return std::remainder(angle, 2.0 * Pi);
}

World::World()
{
    reset();
}

World::World(bool  homeWorld)
{
	if (homeWorld)
    {
        reset();
	}
	else
	{
        //morao sam dodati malo bolji random zato sto je onaj prijasnji bez ovog seeda uvijek pravio isti svijet
        //i ne bih mogao imati random generisane nove svjetove 
		auto seed = static_cast<std::uint32_t> (std::chrono::steady_clock::now().time_since_epoch().count());
        resetSecond(seed);
	}
}

// Generator random brojeva sa xorshift-om 
std::uint32_t World::random()
{
    _random ^= _random << 13;
    _random ^= _random >> 17;
    _random ^= _random << 5;
    return _random;
}

double World::randomUnit()
{
    return static_cast<double>(random()) / 4294967295.0;
}

void World::reset(std::uint32_t seed)
{
    _random = seed == 0 ? 1 : seed;
    _time = 0.0;
    _asteroidTime = 0.0;
    _fuel = config::MaximumFuel;
    _marketClock = 0.0;
    _grace = config::StartingGrace;
    _remainingboost = config::BoostDuration; // DODATAK MUKI 
    _boostcooldown = config::BoostCooldown; // DODATAK MUKI 
    _lasttimeused = 0.0; // DODATAK MUKI  MUKI 
    _traceStepCounter = 0; // IKUM
    _traces = {}; //DODATAK MUKI  MUKI  MUKI
    _credits = config::StartingCredits;
    _dockedPort = 0;
    _partner = -1;
    _reputation = 0;
    _kills = 0;
    _statistics = {};
    _autopilot = false;
    _courseBody = -1;
    _won = false;
    _cargo.fill(0);
    _levels.fill(0);
    _contract = {};
    _player = {};
    _player._id = 0;
    _player._name = "Captain";
    _player._faction = Faction::Player;
    _shots.clear();
    _particles.clear();
    _salvage.clear();
    _asteroids.clear();
    _asteroidExplosions.clear();
    _log.clear();

    createSystem();
    updateOrbits();
    _player._position = _bodies[bodyForPort(0)]._position + Vec2{_bodies[bodyForPort(0)]._radius + config::DockOffset, 0.0};
    _course = _player._position;
    createTraffic();
    rebuildMarkets();
    createAsteroids();

    for (int i = 0; i < config::InitialSalvageCount; ++i)
    {
        _salvage.push_back({direction(randomUnit() * 2.0 * Pi) * (1500.0 + randomUnit() * 2300.0), i % GoodsCount, 2 + i % 4, 3600.0});
    }

    _pickups.reset(seed); //DODATAK BUZA

    message("Welcome aboard Captain. E launches from Earth Station.");
    message("Buy cargo or take a delivery. Earn " + std::to_string(config::VictoryCredits) + " credits to become a Free Captain.");
}

//reset za ostale sisteme

void World::resetSecond(std::uint32_t seed)
{

    _random = seed == 0 ? 1 : seed;
    _time = 0.0;
    _fuel = config::MaximumFuel;
    _marketClock = 0.0;
    // MERJEM [HISTORIJA CIJENA] Reset uzorkovanja za novu igru.
    _priceHistoryClock = 0.0;
    _grace = config::StartingGrace;
    _credits = config::StartingCredits;
    _dockedPort = 0;
    _partner = -1;
    _reputation = 0;
    _kills = 0;
    _statistics = {};
    _autopilot = false;
    _courseBody = -1;
    _won = false;
    _cargo.fill(0);
    _levels.fill(0);
    _contract = {};
    _player = {};
    _player._id = 0;
    _player._name = "Captain";
    _player._faction = Faction::Player;
    _shots.clear();
    _particles.clear();
    _salvage.clear();
    _asteroids.clear();
    _log.clear();

    createMegaSystem();
    updateMegaOrbits();

    _bodies = _megaBodies;

    _player._position = _megaBodies[bodyForPort(0)]._position + Vec2{ _megaBodies[bodyForPort(0)]._radius + config::DockOffset, 0.0 };
    _course = _player._position;
    createTraffic();
    rebuildMarkets();

    for (int i = 0; i < config::AsteroidCount; ++i)
    {
        _asteroids.push_back({ direction(randomUnit() * 2.0 * Pi) * (1810.0 + randomUnit() * 250.0), 5.0 + randomUnit() * 10.0 });
    }

    for (int i = 0; i < config::InitialSalvageCount; ++i)
    {
        _salvage.push_back({ direction(randomUnit() * 2.0 * Pi) * (1500.0 + randomUnit() * 2300.0), i % GoodsCount, 2 + i % 4, 3600.0 });
    }

    message("Welcome aboard Captain. E launches from Earth Station.");
    message("Buy cargo or take a delivery. Earn " + std::to_string(config::VictoryCredits) + " credits to become a Free Captain.");
}

//pomocna funkcija za pretvaranje tekstualnog fajla u vektor stringova

std::vector<std::string> World::fileHelper(const std::string& fileName)
{
    std::ifstream file(fileName);
    std::vector<std::string> result;

    if (file)
    {
        for (int i = 0; i < 415; i++)
        {
            std::string name;
            if (std::getline(file, name))
            {
                result.push_back(name);
            }
        }
    }

    file.close();
    return result;
}

//zamjenska funkcija za createSystem() koja ce generisati dosta vece sisteme i vjv ce vracati neku vrijednost da bi se 
//moglo proceduralno generisati vise sistema

void World::createMegaSystem()
{
    
    //napravio sam (Claude i gemini su napravili) 4 tekstualna fajla sa puno imena zvijezda, planeta, prirodnih satelita 
    //i sazvijezdja (koja vjv necemo koristit) 

    //pretvaram fajlove u vektore stringove jer se necu patiti sa radom sa fajlovima i ovo je brze za runtime kreiranje sistema

    std::vector<std::string> starNames = fileHelper("./res/official_star_names.txt");
    std::vector<std::string> satelliteNames = fileHelper("./res/natural_planet_satellites.txt");
    std::vector<std::string> consNames = fileHelper("./res/constellationNames.txt");
    std::vector<std::string> planetNames = fileHelper("./res/official_planet_names.txt");


    //-------------------------------------------------------
    //ovo je isto kao i u staroj funkciji
    _megaBodies.clear();

    auto add = [this](const char* name, int parent, double orbit, double radius, double phase, double period, std::uint32_t color, int port = -1)
    {
        Body body;
        body._name = name;
        body._parent = parent;
        body._orbit = orbit;
        body._radius = radius;
        body._phase = phase;
        body._period = period;
        body._color = color;
        body._port = port;
        _megaBodies.push_back(body);
    };

    static constexpr std::array<std::uint32_t, 12> PlanetColors = {
        colors::Blue, colors::Brown, colors::Cyan, colors::Gold,
        colors::Gray, colors::Green, colors::LightCyan, colors::LightGray,
        colors::Orange, colors::Red, colors::Violet, colors::White
    };

    //-------------------------------------------------------

    int brojPlaneta = PortCount + static_cast<int>(randomUnit() * (15 - PortCount));
    std::vector<int> planetOrder(brojPlaneta);
    std::iota(planetOrder.begin(), planetOrder.end(), 0);
    for (int port = 0; port < PortCount; ++port)
    {
        int selected = port + static_cast<int>(random() % (brojPlaneta - port));
        std::swap(planetOrder[port], planetOrder[selected]);
    }

    std::vector<int> planetPorts(brojPlaneta, -1);
    for (int port = 0; port < PortCount; ++port)
    {
        planetPorts[planetOrder[port]] = port;
    }

    //napravi zvijezdu pretpostaljvam da je parent -1 zvijezda, kasnije bi se to moglo prosiriti sa -2 za galaksije itd...
    std::string currentStar = starNames[static_cast<int>(randomUnit() * starNames.size())];
    add(currentStar.c_str(), -1, 0, static_cast<int>(80 + randomUnit() * 1000), 0, 1, colors::Gold);


    //za zvijezdu dodajem nasumicno generisane planete
    const double orbitSlot = 6000.0 / brojPlaneta;
    for (int i = 0; i < brojPlaneta; i++)
    {
        std::string currentPlanet = planetNames[static_cast<int>(randomUnit() * planetNames.size())];

        double orbitJitter = (randomUnit() - 0.5) * 0.6;
        double orbita = 300.0 + (i + 0.5 + orbitJitter) * orbitSlot;
        double radijus = static_cast<int>(10 + randomUnit() * 40);
        double faza = randomUnit() * 2.0 * Pi;
        double period = static_cast<int>(orbita * 0.5 + randomUnit() * orbita * 2.0);
        std::uint32_t color = PlanetColors[random() % PlanetColors.size()];

        add(currentPlanet.c_str(), 0, orbita, radijus, faza, period, color, planetPorts[i]);
    }

    //za svaku planetu nasumicno nasumicni sateliti (uglavnom 0)

    for (int i = 0; i < brojPlaneta; i++)
    {
        int brojSatelita = static_cast<int>(7 - randomUnit() * 10);
        if (brojSatelita < 1) break;

        for (int i = 0; i < brojSatelita; i++)
        {
			std::string currentSatellite = satelliteNames[static_cast<int>(randomUnit() * satelliteNames.size())];
			double orbita = static_cast<int>(50 + randomUnit() * 200);
			double radijus = static_cast<int>(5 + randomUnit() * 20);
			double faza = randomUnit() * 2.0 * Pi;
			double period = static_cast<int>(orbita * 0.5 + randomUnit() * orbita * 2.0);
			std::uint32_t color = PlanetColors[random() % PlanetColors.size()];
			add(currentSatellite.c_str(), i + 1, orbita, radijus, faza, period, color);
        }
    }
}

void World::teleportPlayer()
{
    _player._position = { 3500, 3500 };
    _player._velocity = { 0, 0 };
    _autopilot = false;
}

// Kreiranje planeta mjeseca i stanica sa parametrima orbita
void World::createSystem()
{
    _bodies.clear();

    auto add = [this](const char* name, int parent, double orbit, double radius, double phase, double period, std::uint32_t color, int port = -1)
        {
            Body body;
            body._name = name;
            body._parent = parent;
            body._orbit = orbit;
            body._radius = radius;
            body._phase = phase;
            body._period = period;
            body._color = color;
            body._port = port;
            _bodies.push_back(body);
        };

    add("SOL", -1, 0, 135, 0, 1, colors::Gold);
    add("Mercury", 0, 440, 17, 2.4, 480, colors::Brown);
    add("Venus", 0, 740, 31, 4.1, 780, colors::Gold);
    add("Earth", 0, 1080, 38, 0.25, 1100, colors::Blue, 0);
    add("Luna", 3, 115, 11, 2.3, 150, colors::LightGray);
    add("Mars", 0, 1480, 28, 1.05, 1600, colors::Orange, 1);
    add("Phobos", 5, 65, 5, 0.6, 60, colors::Brown);
    add("Deimos", 5, 96, 4, 3.0, 105, colors::Brown);
    add("Jupiter", 0, 2360, 87, 2.0, 2700, colors::Brown);
    add("Io", 8, 138, 12, 0.2, 170, colors::Gold);
    add("Europa", 8, 196, 13, 2.5, 220, colors::LightCyan, 2);
    add("Ganymede", 8, 260, 18, 4.5, 310, colors::Brown);
    add("Callisto", 8, 320, 16, 3.4, 430, colors::Gray);
    add("Saturn", 0, 3300, 73, 3.65, 3600, colors::Gold);
    add("Enceladus", 13, 160, 9, 4.0, 190, colors::White);
    add("Titan", 13, 230, 20, 0.7, 310, colors::Gold, 3);
    add("Rhea", 13, 290, 12, 2.9, 420, colors::LightGray);
    add("Iapetus", 13, 355, 11, 5.0, 540, colors::Brown);
    add("Uranus", 0, 4260, 53, 5.0, 4600, colors::Cyan);
    add("Titania", 18, 130, 12, 2.6, 220, colors::LightGray);
    add("Oberon", 18, 185, 11, 0.3, 340, colors::LightGray);
    add("Neptune", 0, 5180, 51, 5.9, 5600, colors::Blue);
    add("Triton", 21, 133, 14, 1.7, -260, colors::LightCyan);
    add("Kepler Haven", 0, 3920, 20, 0.15, 4100, colors::Green, 4);
    add("Casino", 0, 1680, 26, 5.75, 1950, colors::Violet, CasinoPort);
}


// Racunanje polozaja i brzine tijela prema vremenu simulacije
void World::updateOrbits()
{
    for (auto& body : _bodies)
    {
        if (body._parent < 0)
        {
            body._position = {};
            body._velocity = {};
            continue;
        }

        // Polozaj i brzina mjeseca ukljucuju kretanje roditelja 
        const auto& parent = _bodies[body._parent];
        double speed = 2.0 * Pi / body._period;
        double angle = body._phase + _time * speed;
        body._position = parent._position + direction(angle) * body._orbit;
        body._velocity = parent._velocity + direction(angle + Pi / 2.0) * (body._orbit * speed);
    }
}

void World::updateMegaOrbits()
{
    for (auto& body : _megaBodies)
    {
        if (body._parent < 0)
        {
            body._position = {};
            body._velocity = {};
            continue;
        }

        // Polozaj i brzina mjeseca ukljucuju kretanje roditelja 
        const auto& parent = _megaBodies[body._parent];
        double speed = 2.0 * Pi / body._period;
        double angle = body._phase + _time * speed;
        body._position = parent._position + direction(angle) * body._orbit;
        body._velocity = parent._velocity + direction(angle + Pi / 2.0) * (body._orbit * speed);
    }
}

// Kreiranje npc-eva
void World::createTraffic()
{
    _ships.clear();
    const char* names[] =
    {
        "Atlas", "Orion", "Starship", "Horizon",
        "Pioneer", "Discovery", "Voyager", "Enterprise"
    };

    for (int i = 0; i < config::NpcCount; ++i)
    {
        Ship ship;
        ship._id = i + 1;
        if (i < config::TraderCount)
        {
            ship._faction = Faction::Trader;
        }
        else if (i < config::TraderCount + config::MerchantCount)
        {
            ship._faction = Faction::Merchant;
        }
        else if (i < config::TraderCount + config::MerchantCount + config::PirateCount)
        {
            ship._faction = Faction::Pirate;
        }
        else
        {
            ship._faction = Faction::Patrol;
        }
        std::string name = names[i % 8];
        if (ship._faction == Faction::Pirate)
        {
            name = "Pirate ";
        }
        else if (ship._faction == Faction::Patrol)
        {
            name = "Marshal ";
        }
        ship._name = name + " " + std::to_string(i + 1);
        ship._destination = (i + 1) % PortCount;
        ship._position = _bodies[bodyForPort(i % PortCount)]._position + direction(randomUnit() * 2.0 * Pi) * (350.0 + randomUnit() * 550.0);
        ship._heading = randomUnit() * 2.0 * Pi;
        ship._hull = ship._faction == Faction::Pirate ? config::PirateHull : config::MaximumHull;
        ship._shield = ship._faction == Faction::Patrol ? config::PatrolShield : config::NpcShield;
        _ships.push_back(ship);
    }
}

// Provjera da li je pozicija asteroida sigurna od Sunca, planeta, luka i igraca
bool World::asteroidSpotSafe(Vec2 position, double radius, double playerClearance) const
{
    double fromOrigin = position.length();
    if (fromOrigin < 360.0 + radius || fromOrigin > config::SystemBoundary - 40.0)
    {
        return false;
    }

    if (playerClearance > 0.0 && distance(position, _player._position) < playerClearance + radius)
    {
        return false;
    }

    for (const auto& body : _bodies)
    {
        double clearance = body._port >= 0
            ? body._radius + config::SafeZoneRadius + config::AsteroidSafeClearance + radius
            : body._radius + config::AsteroidSafeClearance + radius;
        if (distance(position, body._position) < clearance)
        {
            return false;
        }
    }

    return true;
}

// Brzina asteroida zavisi od velicine uz nasumicnu varijaciju i smjer
Vec2 World::randomAsteroidVelocity(double radius)
{
    double sizeFactor = std::clamp(
        (radius - config::AsteroidMinRadius) / (config::AsteroidMaxRadius - config::AsteroidMinRadius),
        0.0,
        1.0);
    // Manji asteroidi su u prosjeku nesto brzi, ali svi ostaju u postenom rasponu za izbjegavanje
    double baseSpeed = config::AsteroidMinSpeed + (1.0 - sizeFactor * 0.45) * (config::AsteroidMaxSpeed - config::AsteroidMinSpeed) * (0.35 + 0.65 * randomUnit());
    double speed = std::clamp(baseSpeed, config::AsteroidMinSpeed, config::AsteroidMaxSpeed);
    return direction(randomUnit() * 2.0 * Pi) * speed;
}

// Generisanje pokretnih asteroida u pojasu i sirom sistema uz sigurne zone oko luka i igraca
void World::createAsteroids()
{
    _asteroids.clear();
    _asteroids.reserve(config::AsteroidCount);

    for (int i = 0; i < config::AsteroidCount; ++i)
    {
        double radius = config::AsteroidMinRadius + randomUnit() * (config::AsteroidMaxRadius - config::AsteroidMinRadius);
        Vec2 position;
        bool placed = false;

        for (int attempt = 0; attempt < 32; ++attempt)
        {
            double orbitRadius = 0.0;
            if (i < config::AsteroidCount * 55 / 100)
            {
                // Glavni asteroidni pojas izmedju Marsa i Jupitera
                orbitRadius = 1720.0 + randomUnit() * 440.0;
            }
            else if (i < config::AsteroidCount * 75 / 100)
            {
                // Unutrasnje i srednje prometne rute (Zemlja - Mars)
                orbitRadius = 620.0 + randomUnit() * 1050.0;
            }
            else
            {
                // Vanjski solarni sistem
                orbitRadius = 2250.0 + randomUnit() * 3150.0;
            }

            Vec2 candidate = direction(randomUnit() * 2.0 * Pi) * orbitRadius;
            if (asteroidSpotSafe(candidate, radius, config::AsteroidPlayerSpawnClearance))
            {
                position = candidate;
                placed = true;
                break;
            }
        }

        if (!placed)
        {
            position = direction(randomUnit() * 2.0 * Pi) * (1810.0 + randomUnit() * 250.0);
        }

        Asteroid rock;
        rock._position = position;
        rock._velocity = randomAsteroidVelocity(radius);
        rock._radius = radius;
        rock._angle = randomUnit() * 2.0 * Pi;
        rock._spin = (randomUnit() * 2.0 - 1.0) * config::AsteroidMaxSpin;
        _asteroids.push_back(rock);
    }
}

void World::setAsteroidsActive(bool active)
{
    _asteroidsActive = active;
}

bool World::asteroidsActive() const
{
    return _asteroidsActive && _dockedPort < 0;
}

// Ponovno postavljanje unistenog asteroida daleko od igraca, brodova i sigurnih zona
void World::respawnAsteroid(Asteroid& rock)
{
    constexpr double RespawnPlayerClearance = 680.0;
    constexpr double RespawnShipClearance = 180.0;
    double radius = config::AsteroidMinRadius + randomUnit() * (config::AsteroidMaxRadius - config::AsteroidMinRadius);
    Vec2 position;
    bool placed = false;

    auto clearOfShips = [&](Vec2 candidate)
    {
        for (const auto& ship : _ships)
        {
            if (ship._hull > 0.0 && distance(candidate, ship._position) < RespawnShipClearance + radius)
            {
                return false;
            }
        }
        return true;
    };

    for (int attempt = 0; attempt < 32; ++attempt)
    {
        double orbitRadius = attempt < 16
            ? 1650.0 + randomUnit() * 650.0
            : 650.0 + randomUnit() * 4650.0;
        Vec2 candidate = direction(randomUnit() * 2.0 * Pi) * orbitRadius;
        if (asteroidSpotSafe(candidate, radius, RespawnPlayerClearance) && clearOfShips(candidate))
        {
            position = candidate;
            placed = true;
            break;
        }
    }

    if (placed)
    {
        rock._position = position;
        rock._velocity = randomAsteroidVelocity(radius);
    }
    else
    {
        Vec2 awayDir = _player._position.length() > 1.0 ? (_player._position.unit() * -1.0) : Vec2{1.0, 0.0};
        double rimAngle = std::atan2(awayDir._y, awayDir._x) + (randomUnit() * 2.0 - 1.0) * 0.6;
        double speed = randomAsteroidVelocity(radius).length();
        rock._position = direction(rimAngle) * (config::SystemBoundary - 70.0);
        rock._velocity = direction(rimAngle + Pi + (randomUnit() * 2.0 - 1.0) * 0.6) * speed;
    }

    rock._radius = radius;
    rock._angle = randomUnit() * 2.0 * Pi;
    rock._spin = (randomUnit() * 2.0 - 1.0) * config::AsteroidMaxSpin;
}

// Eksplozija asteroida i njegovo cisto premjestanje izvan podrucja igraca
void World::destroyAsteroid(Asteroid& rock)
{
    if (_asteroidExplosions.size() < 64)
    {
        AsteroidExplosion explosion;
        explosion._position = rock._position;
        explosion._velocity = rock._velocity * 0.25;
        explosion._radius = rock._radius;
        explosion._maximumLife = 0.48;
        explosion._life = explosion._maximumLife;
        explosion._seed = static_cast<int>(random() & 0x7fffffffu);
        _asteroidExplosions.push_back(explosion);
    }

    respawnAsteroid(rock);
}

// Kontinuirano azuriranje pokretnih asteroida; aktivno samo u rezimu kontrole broda (freeroam)
void World::updateAsteroids(double delta)
{
    if (!asteroidsActive())
    {
        return;
    }

    _asteroidTime += delta;
    constexpr double SunClearance = 270.0;

    for (auto& rock : _asteroids)
    {
        rock._position += rock._velocity * delta;
        rock._angle = wrapAngle(rock._angle + rock._spin * delta);

        // Odbijanje od Sunca
        double sunDist = rock._position.length();
        double minSunDist = SunClearance + rock._radius;
        if (sunDist < minSunDist)
        {
            Vec2 normal = sunDist > 0.1 ? rock._position / sunDist : Vec2{1.0, 0.0};
            rock._position = normal * (minSunDist + 2.0);
            double inward = dot(rock._velocity, normal);
            if (inward < 0.0)
            {
                rock._velocity = rock._velocity - normal * (2.0 * inward);
            }
        }

        // Odbijanje od planeta i sigurnih zona luka kako asteroidi ne bi ulazili u pristane
        for (std::size_t i = 1; i < _bodies.size(); ++i)
        {
            const auto& body = _bodies[i];
            double minDist = body._port >= 0
                ? body._radius + config::SafeZoneRadius + rock._radius
                : body._radius + rock._radius + 4.0;
            Vec2 offset = rock._position - body._position;
            double dist = offset.length();
            if (dist < minDist)
            {
                Vec2 normal = dist > 0.1 ? offset / dist : Vec2{1.0, 0.0};
                rock._position = body._position + normal * (minDist + 2.0);
                double inward = dot(rock._velocity, normal);
                if (inward < 0.0)
                {
                    rock._velocity = rock._velocity - normal * (2.0 * inward);
                }
            }
        }

        // Obrada granica solarnog sistema bez pojavljivanja direktno ispred igraca
        double boundDist = rock._position.length();
        if (boundDist > config::SystemBoundary)
        {
            Vec2 radial = rock._position / boundDist;
            Vec2 wrapped = radial * -(config::SystemBoundary - 50.0);
            if (asteroidSpotSafe(wrapped, rock._radius, config::AsteroidWrapPlayerClearance))
            {
                rock._position = wrapped;
            }
            else
            {
                double speed = std::clamp(rock._velocity.length(), config::AsteroidMinSpeed, config::AsteroidMaxSpeed);
                for (int attempt = 0; attempt < 16; ++attempt)
                {
                    double rimAngle = randomUnit() * 2.0 * Pi;
                    Vec2 candidate = direction(rimAngle) * (config::SystemBoundary - 60.0);
                    if (asteroidSpotSafe(candidate, rock._radius, config::AsteroidWrapPlayerClearance))
                    {
                        rock._position = candidate;
                        // Usmjeravamo asteroid nazad ka unutrasnjosti sistema uz blagi ugao
                        double inwardAngle = rimAngle + Pi + (randomUnit() * 2.0 - 1.0) * 0.85;
                        rock._velocity = direction(inwardAngle) * speed;
                        break;
                    }
                }
            }
        }
    }
}

// Jedan korak simulacije sa ulaznim komandama igraca
void World::step(double delta, const Input& input)
{
    if (!std::isfinite(delta) || delta <= 0.0)
    {
        return;
    }

    delta = std::min(delta, config::MaxSimulationStep);
    _time += delta;
    _grace = std::max(0.0, _grace - delta);
    // Redoslijed azuriranja od kretanja do borbe efekata i ekonomije

    
    updateOrbits();
    updateAsteroids(delta);
    updatePlayer(delta, input);
    trace(config::HowFine); // -------------  Muky4132  ------------
    updateTraffic(delta);
    updateCombat(delta);
    updateEffects(delta);
    updateEconomy(delta);

    if (_partner >= 0)
    {
        const auto* partner = findShip(_partner);
        if (!partner || partner->_hull <= 0.0 || distance(partner->_position, _player._position) > config::TradeRange)
        {
            _partner = -1;
            message("Trading link lost: merchant out of range.");
        }
    }
}

// Postavljanje cilja automatske navigacije
void World::setCourse(Vec2 position, int body)
{
    if (!std::isfinite(position._x) || !std::isfinite(position._y) || _dockedPort >= 0 || _player._hull <= 0.0)
    {
        return;
    }

    if (position.length() > config::NavigationLimit)
    {
        position = position.unit() * config::NavigationLimit;
    }

    _course = position;
    _courseBody = body >= 0 && body < static_cast<int>(_bodies.size()) ? body : -1;
    _autopilot = true;
    message(_courseBody >= 0 ? "Approach set: " + _bodies[_courseBody]._name + ". E to dock." : "Waypoint set.");
}

// Iskljucivanje automatske navigacije
void World::cancelCourse()
{
    _autopilot = false;
    _courseBody = -1;
}

// Usmjeravanje broda prema odredistu uz ogranicenu promjenu brzine
void World::steer(Ship& ship, Vec2 destination, double speed, double delta)
{
    Vec2 difference = destination - ship._position;
    double targetAngle = std::atan2(difference._y, difference._x);
    double turn = wrapAngle(targetAngle - ship._heading);
    ship._heading = wrapAngle(ship._heading + std::clamp(turn, -config::SteeringTurnRate * delta, config::SteeringTurnRate * delta));

    Vec2 desired = difference.unit() * std::min(speed, difference.length() * 1.2);
    ship._velocity += (desired - ship._velocity) * std::min(1.0, delta * 2.2);
    ship._thrusting = difference.length() > 35.0;
}

double World::remainingboost() const { // DODATAK MUKI 
return _remainingboost;
}

void World::trace(int n) {
   
   
    if (n <= 0 || ++_traceStepCounter < config::Interval) 
        return;
    
    _traceStepCounter = 0;
    _traces.push_front(player()._position);

    if (_traces.size() > n) _traces.pop_back();
       
    

}

const std::deque <Vec2>& World:: GetTraces() const { return _traces; }


//------------- Punjenje Boosta ---------------
void World:: rechargeBoost(double delta) {
    if (time() - _lasttimeused >= _boostcooldown)
        _remainingboost = std::clamp(_remainingboost + config::RechargeRate * delta, 0.0, config::BoostDuration);
}
// Azurira stanje, kretanje i akcije igraca
// delta jr vrijeme proteklo od prethodnog koraka simulacije
void World::updatePlayer(double delta, const Input& input)
{
    constexpr double SunSafetyRadius = 320.0;
    constexpr double SunAvoidanceMinDistance = 200.0;
    constexpr double SunRadialClearance = 400.0;
    constexpr double SunTangentialClearance = 400.0;
    constexpr double CourseArrivalDistance = 18.0;


    // ------------------------------------------------------------
    // 1. Azuriranje osnovnog stanja broda
    // ------------------------------------------------------------

    _player._cooldown = std::max(0.0, _player._cooldown - delta);

    _player._spreadCooldown = std::max(0.0, _player._spreadCooldown - delta);//Din

    _player._hitTime = std::max(0.0, _player._hitTime - delta);

    _player._thrusting = false;

    // Unisteni brod se ne moze kretati 
    if (_player._hull <= 0.0)
    {
        _player._velocity = {};
        return;
    }

    const Vec2 startingPosition = _player._position;

    // ------------------------------------------------------------
    // 2. Boravak na planeti
    // ------------------------------------------------------------

    if (_dockedPort >= 0)
    {
        const auto& body = _bodies[bodyForPort(_dockedPort)];

        // Pozicija za slijetanje u odnosu na centar planete
        Vec2 dockingOffset{ body._radius + config::DockOffset, 0.0 };

        // Pristali brod prati poziciju i brzinu planete
        _player._position = body._position + dockingOffset;
        _player._velocity = body._velocity;

        // Stit se u luci obnavlja brze nego tokom leta
        double rechargedShield = _player._shield + delta * config::DockShieldRecharge;

        _player._shield = std::min(shieldMaximum(), rechargedShield);

        rechargeBoost(delta);
       

        return;
    }
    double fuelAtStart = _fuel;


    // ------------------------------------------------------------
    // 3. Odredjivanje maksimalne brzine
    // ------------------------------------------------------------

    // Rucno upravljanje automatski prekida rad autopilota
    if (input._thrust || input._left || input._right || input._brake)
    {
        cancelCourse();
    }

    double topSpeed = config::BaseSpeed + config::SpeedUpgrade * _levels[0
    ];

    bool boosting = input._boost && _fuel > 0.0 && input._thrust && _remainingboost > 0;


    if (boosting)
    {
        _lasttimeused = time();
        topSpeed *= config::BoostSpeedMultiplier;
        _remainingboost = std::clamp(_remainingboost - delta, 0.0, config::BoostDuration);
    }

    rechargeBoost(delta);


    // ------------------------------------------------------------
    // 4. Automatsko upravljanje brodom
    // ------------------------------------------------------------

    if (_autopilot)
    {
        // Ako je odrediste neka planeta, njena pozicija se mijenja tokom vremena pa moramo stalno azurirati odrediste
        if (_courseBody >= 0)
        {
            const auto& body = _bodies[_courseBody];

            // Jedinicni vektor od centra nebeskog tijela prema brodu
            Vec2 approachDirection = (_player._position - body._position).unit();

            double approachDistance = body._radius + config::ApproachOffset;

            _course = body._position + approachDirection * approachDistance;
        }

        // Privremeno odrediste koje se moze promijeniti ukoliko je potrebno zaobici Sunce
        Vec2 target = _course;

        // Vektor od trenutne pozicije broda do odredista
        Vec2 routeVector = _course - _player._position;

        double routeLength = routeVector.length();
        double projection = 0.0;

        // --------------------------------------------------------
        // Provjera da li sunce blokira putanju broda
        // --------------------------------------------------------

        // Sunce se nalazi u koordinati(0, 0)
        Vec2 toSun = _player._position * -1.0;

        if (routeLength > 0.0)
        {
            double routeLengthSquared = routeLength * routeLength;

            // Projekcija centra Sunca na pravac kretanja broda
            projection = dot(toSun, routeVector) / routeLengthSquared;


            projection = std::clamp(projection, 0.0, 1.0);
        }

        // Tacka na planiranoj putanji koja je najbliza centru Sunca
        Vec2 closestPoint = _player._position + routeVector * projection;

        // Kako je Sunce u koordinatnom pocetku, duzina ovog vektora
        // predstavlja rastojanje najblize tacke putanje od centra Sunca
        double distanceFromSun = closestPoint.length();

        // --------------------------------------------------------
        // Izbjegavanje Sunca
        // --------------------------------------------------------

        if (distanceFromSun < SunSafetyRadius &&
            routeLength > SunAvoidanceMinDistance)
        {
            // Jedinicni vektor od centra Sunca prema brodu
            Vec2 radialDirection = _player._position.unit();

            // Z komponenta vektorskog proizvoda dva 2D vektora
            // Predznak odredjuje stranu na kojoj se nalazi destinacija
            double crossProduct = _player._position._x * _course._y - _player._position._y * _course._x;

            // Biramo stranu za obilazak Sunca
            double avoidanceSide = 1.0;

            if (crossProduct < 0.0)
            {
                avoidanceSide = -1.0;
            }

            Vec2 tangentDirection
            {
                -radialDirection._y,
                 radialDirection._x
            };

            // Brod se ne treba dodatno priblizavati Suncu
            double radialDistance = std::max(SunRadialClearance, _player._position.length());

            // Radijalni pomak udaljava brod od centra Sunca
            Vec2 radialOffset = radialDirection * radialDistance;

            // Tangencijalni pomak usmjerava brod oko Sunca
            Vec2 tangentOffset =
                tangentDirection * (SunTangentialClearance * avoidanceSide);

            target = radialOffset + tangentOffset;
        }
        // MERJEM Izbjegavamo planete i asteroide istom logikom kao NPC brodovi
       // [POBOLJSANI AUTOPILOT] Izbjegava planete i asteroide istom logikom kao NPC brodovi.
        target = clearCourse(_player, target);

        // --------------------------------------------------------
        // Kretanje prema odredistu
        // --------------------------------------------------------

        double autopilotSpeed = config::ReserveSpeed;

        // Bez goriva brod se moze kretati samo sporom brzinom
        if (_fuel > 0.0)
        {
            autopilotSpeed = topSpeed;
        }

        // Automatski prilagodjavamo orijentaciju i brzinu broda
        steer(_player, target, autopilotSpeed, delta);

        const double consumed = std::min(_fuel, delta * config::FuelConsumption);
        _fuel -= consumed;
        _statistics._fuelConsumed = std::min(1.0e12, _statistics._fuelConsumed + consumed);

        // Ako je odrediste fiksna tacka i brod je dovoljno blizu, prekidamo rad autopilota
        // Ako pratimo nebesko tijelo, autopilot ostaje aktivan
        if (distance(_player._position, _course) < CourseArrivalDistance &&
            _courseBody < 0)
        {
            cancelCourse();
        }
    }


    // ------------------------------------------------------------
    // 5. Rucno upravljanje brodom
    // ------------------------------------------------------------

    else
    {
        // Pozitivna vrijednost oznacava rotaciju udesno
        // Negativna vrijednost oznacava rotaciju ulijevo
        double turnDirection = 0.0;

        if (input._right)
        {
            turnDirection += 1.0;
        }

        if (input._left)
        {
            turnDirection -= 1.0;
        }

        // Ako su obje tipke pritisnute, rotacije se ponistavaju
        double rotation = turnDirection * delta * config::TurnRate;

        // Odrzavamo ugao unutar odgovarajuceg intervala
        _player._heading = wrapAngle(_player._heading + rotation);

        // --------------------------------------------------------
        // Ubrzavanje broda
        // --------------------------------------------------------

        if (input._thrust)
        {
            // Bez goriva brod koristi pomocni pogon
            double acceleration = config::ReserveAcceleration;

            if (boosting)
            {
                acceleration = config::BoostAcceleration;
            }
            else if (_fuel > 0.0)
            {
                acceleration = config::ThrustAcceleration;
            }

            Vec2 thrustDirection = direction(_player._heading);

            Vec2 velocityChange = thrustDirection * (acceleration * delta);

            _player._velocity += velocityChange;

            double fuelConsumption = config::FuelConsumption;
            if (boosting)
            {
                fuelConsumption = config::BoostFuelConsumption;
            }

            const double consumed = std::min(_fuel, delta * fuelConsumption);
            _fuel -= consumed;
            _statistics._fuelConsumed = std::min(1.0e12, _statistics._fuelConsumed + consumed);

            _player._thrusting = true;
        }

        // --------------------------------------------------------
        // Usporavanje broda
        // --------------------------------------------------------

        double drag = config::FlightDrag;

        if (input._brake)
        {
            drag = config::BrakeDrag;
        }

        // Eksponencijalno smanjenje brzine
        // Omogucava postepeno usporavanje nezavisno od velicine vremenskog koraka simulacije kada je koeficijent konstantan -> izgleda prirodnije
        double velocityMultiplier = std::exp(-delta * drag);
        _player._velocity = _player._velocity * velocityMultiplier;
    }

    _fuelUsed += fuelAtStart - _fuel;

    // ------------------------------------------------------------
    // 6. Ogranicavanje maksimalne brzine
    // ------------------------------------------------------------

    if (_fuel <= 0.0)
    {
        topSpeed = config::ReserveSpeed;
    }

    if (_player._velocity.length() > topSpeed)
    {
        _player._velocity = _player._velocity.unit() * topSpeed;
    }


    // ------------------------------------------------------------
    // 7. Azuriranje pozicije i obrada sudara
    // ------------------------------------------------------------
    _distanceTraveled += _player._velocity.length() * delta;
    _player._position += _player._velocity * delta;

    collide(_player, delta);
    _statistics._distanceTravelled = std::min(1.0e12, _statistics._distanceTravelled + distance(startingPosition, _player._position));


    // ------------------------------------------------------------
    // 8. Obnavljanje stita
    // ------------------------------------------------------------

    if (_player._hitTime <= 0.0)
    {
        double rechargedShield = _player._shield + delta * config::ShieldRecharge;

        _player._shield = std::min(shieldMaximum(), rechargedShield);
    }


    // ------------------------------------------------------------
    // 9. Pucanje
    // ------------------------------------------------------------

    if (input._fire && !inSafeZone(_player._position))
    {
        fire(_player);
    }

    if (input._spreadFire && !inSafeZone(_player._position) && _player._spreadCooldown <= 0.0)
    {
        spreadFire(_player);
        _player._spreadCooldown = config::PlayerSpreadFireCooldown;
    }
}

// Provjera da li je pozicija unutar zastitne zone planete
bool World::inSafeZone(Vec2 position) const
{
    for (const auto& body : _bodies)
    {
        if (body._port >= 0 && distance(body._position, position) < body._radius + config::SafeZoneRadius)
        {
            return true;
        }
    }

    return false;
}

// Odredjivanje odnosa izmedju brodova, da li su nepreijatelji
bool World::hostile(const Ship& first, const Ship& second) const
{
    if (first._id == second._id)
    {
        return false;
    }

    if (first._faction == Faction::Pirate)
    {
        return second._faction != Faction::Pirate;
    }

    if (first._faction == Faction::Patrol)
    {
        return second._faction == Faction::Pirate || (second._id == 0 && _reputation < -15);
    }

    return second._faction == Faction::Pirate;
}

// Obrada sudara broda sa nebeskim tijelima i asteroidima
void World::collide(Ship& ship, double delta)
{
    if (ship._position.length() < 240.0)
    {
        hit(ship, 18.0 * delta, -1);
    }

    if (ship._position.length() > config::SystemBoundary)
    {
        ship._position = ship._position.unit() * config::SystemBoundary;
        ship._velocity = ship._velocity * -0.25;
    }

    for (const auto& body : _bodies)
    {
        double radius = body._radius + 10.0;
        if (distance(ship._position, body._position) < radius)
        {
            Vec2 normal = (ship._position - body._position).unit();
            if (normal.length() < 0.1)
            {
                normal = {1.0, 0.0};
            }

            double impact = (ship._velocity - body._velocity).length();


            ship._position = body._position + normal * (radius + 1.0);
            ship._velocity = body._velocity + normal * 25.0;

            hit(ship, std::max(0.0, impact - 65.0) * 0.035, -1);
        }
    }

    if (asteroidsActive() && ship._hull > 0.0)
    {
        for (auto& rock : _asteroids)
        {
            if (distance(ship._position, rock._position) < rock._radius + 9.0)
            {
                Vec2 normal = (ship._position - rock._position).unit();
                if (normal.length() < 0.1)
                {
                    normal = {1.0, 0.0};
                }

                double impact = (ship._velocity - rock._velocity).length();
                double damage = 8.0 + rock._radius * 0.8 + impact * 0.03;

                // Asteroid odmah eksplodira i premjesta se daleko da ne nanosi ponovljenu stetu
                destroyAsteroid(rock);
                ship._velocity += normal * 40.0;
                hit(ship, damage, -1);

                if (ship._hull <= 0.0)
                {
                    break;
                }
            }
        }
    }
}

// Kreiranje projektila kada je pucanje dozvoljeno
void World::fire(Ship& ship)
{
    if (ship._cooldown > 0.0 || ship._hull <= 0.0 || _shots.size() >= config::MaxProjectiles)
    {
        return;
    }

    Shot shot;
    shot._position = ship._position + direction(ship._heading) * 20.0;
    shot._velocity = direction(ship._heading) * config::ProjectileSpeed + ship._velocity;
    shot._life = config::ProjectileLifetime;
    shot._owner = ship._id;
    shot._faction = ship._faction;
    shot._damage = ship._id == 0 ? config::PlayerDamage + config::DamageUpgrade * _levels[1] : config::NpcDamage;

    _shots.push_back(shot);
    if (ship._id == 0)
    {
        _statistics._projectilesFired = std::min(10000000, _statistics._projectilesFired + 1);
    }
    ship._cooldown = ship._id == 0 ? config::PlayerFireCooldown : config::NpcFireCooldown;
}

void World::spreadFire(Ship& ship)//Din
{
    if (ship._cooldown > 0.0 || ship._hull <= 0.0 || _shots.size() >= config::MaxProjectiles)
    {
        return;
    }
    double spreadAngle = Pi / 12.0; // 15 degrees
    int numProjectiles = 3;
    for (int i = 0; i < numProjectiles; ++i)
    {
        double angleOffset = spreadAngle * (static_cast<double>(i) / (numProjectiles - 1) - 0.5);
        Shot shot;
        shot._position = ship._position + direction(ship._heading + angleOffset) * 20.0;
        shot._velocity = direction(ship._heading + angleOffset) * config::ProjectileSpeed + ship._velocity;
        shot._life = config::ProjectileLifetime;
        shot._owner = ship._id;
        shot._faction = ship._faction;
        shot._damage = ship._id == 0 ? config::PlayerDamage + config::DamageUpgrade * _levels[1] : config::NpcDamage;
        shot._weapon = WeaponType::Spread; // Postavljanje pucnja na tip Spread
        _shots.push_back(shot);
        if (ship._id == 0)
        {
            _statistics._projectilesFired = std::min(10000000, _statistics._projectilesFired + 1);
        }
    }
    ship._cooldown = ship._id == 0 ? config::PlayerFireCooldown : config::NpcFireCooldown;
}

void World::spreadFire(Ship& ship)//Din
{
    if (ship._cooldown > 0.0 || ship._hull <= 0.0 || _shots.size() >= config::MaxProjectiles)
    {
        return;
    }
    double spreadAngle = Pi / 12.0; // 15 degrees
    int numProjectiles = 3;
    for (int i = 0; i < numProjectiles; ++i)
    {
        double angleOffset = spreadAngle * (static_cast<double>(i) / (numProjectiles - 1) - 0.5);
        Shot shot;
        shot._position = ship._position + direction(ship._heading + angleOffset) * 20.0;
        shot._velocity = direction(ship._heading + angleOffset) * config::ProjectileSpeed + ship._velocity;
        shot._life = config::ProjectileLifetime;
        shot._owner = ship._id;
        shot._faction = ship._faction;
        shot._damage = ship._id == 0 ? config::PlayerDamage + config::DamageUpgrade * _levels[1] : config::NpcDamage;
        shot._weapon = WeaponType::Spread; // Postavljanje pucnja na tip Spread
        _shots.push_back(shot);
    }
    ship._cooldown = ship._id == 0 ? config::PlayerFireCooldown : config::NpcFireCooldown;
}

// Pogodak prvo trosi stit a zatim ostecuje brod
void World::hit(Ship& ship, double damage, int attacker)
{
    if (damage <= 0.0 || ship._hull <= 0.0 || (ship._id == 0 && (_dockedPort >= 0 || _grace > 0.0)))
    {
        return;
    }

    double absorbed = std::min(ship._shield, damage);
    ship._shield -= absorbed;
    ship._hull = std::max(0.0, ship._hull - (damage - absorbed));
    ship._hitTime = config::HitCooldown;

    if (attacker >= 0)
    {
        ship._lastAttacker = attacker;
    }

    if (attacker == 0 && ship._id != 0)
    {
        _statistics._projectilesHit = std::min(_statistics._projectilesFired, _statistics._projectilesHit + 1);
    }

    if (damage > 2.0)
    {
        burst(ship._position, absorbed > 0.0 ? colors::LightCyan : colors::Orange, 5);
    }

    if (ship._hull <= 0.0)
    {
        destroy(ship);
    }
}

// Unistenje broda 
void World::destroy(Ship& ship)
{
    burst(ship._position, colors::Orange, 30);
    ship._respawn = config::RespawnDelay + randomUnit() * config::RespawnVariation;
    ship._velocity = {};

    if (ship._id == 0)
    {
        cancelCourse();
        message("Ship disabled. Press R for rescue: lose cargo and " + std::to_string(100 / config::RescueCreditDivisor) + "% of credits; campaign continues.");
        return;
    }

    _salvage.push_back({ship._position, static_cast<int>(random() % GoodsCount), 3 + static_cast<int>(random() % 6), config::DroppedSalvageLifetime});
    if (ship._lastAttacker == 0)
    {
        _statistics._shipsDestroyed = std::min(10000000, _statistics._shipsDestroyed + 1);
        if (ship._faction == Faction::Pirate)
        {
            _credits += config::PirateBounty;
            _reputation = std::min(100, _reputation + 3);
            ++_kills;
            message("Pirate destroyed. Bounty +" + std::to_string(config::PirateBounty) + " cr. Cargo salvage available nearby (G).");
        }
        else
        {
            _reputation = std::max(-100, _reputation - 20);
            message("Civilian or patrol ship destroyed. Reputation -20. Marshals may engage you.");
        }
    }
}

// Kretanje projektila i provjera pogodaka 
void World::updateCombat(double delta)
{
    for (auto& shot : _shots)
    {
        Vec2 previous = shot._position;
        shot._position += shot._velocity * delta;
        shot._life -= delta;

        if (inSafeZone(shot._position))
        {
            shot._life = 0.0;
            continue;
        }

        auto intersects = [&](Vec2 position, double radius)
        {
            Vec2 segment = shot._position - previous;
            double lengthSquared = segment._x * segment._x + segment._y * segment._y;
            Vec2 relative = position - previous;
            double along = lengthSquared > 0.0 ? std::clamp((relative._x * segment._x + relative._y * segment._y) / lengthSquared, 0.0, 1.0) : 0.0;
            return distance(previous + segment * along, position) < radius;
        };

        for (const auto& body : _bodies)
        {
            if (intersects(body._position, body._radius))
            {
                shot._life = 0.0;
                break;
            }
        }

        // Laser unistava asteroid uz eksploziju bez nanosenja stete brodovima
        if (shot._life > 0.0 && asteroidsActive())
        {
            for (auto& rock : _asteroids)
            {
                if (intersects(rock._position, rock._radius + 4.0))
                {
                    destroyAsteroid(rock);
                    shot._life = 0.0;
                    break;
                }
            }
        }

        auto tryHit = [&](Ship& ship)
        {
            if (shot._life <= 0.0 || shot._owner == ship._id || ship._hull <= 0.0 || (ship._id == 0 && _dockedPort >= 0))
            {
                return;
            }

            // NPC brodovi ne ostecuju saveznike ali igrac moze napasti civile
            if (shot._owner != 0 && ship._id != 0 && shot._faction == ship._faction)
            {
                return;
            }

            if (intersects(ship._position, 13.0))
            {
                if (shot._owner == 0 && ship._id != 0)
                {
                    ++_shotsHit;
                }
                hit(ship, shot._damage, shot._owner);
                shot._life = 0.0;
            }
        };

        tryHit(_player);
        for (auto& ship : _ships)
        {
            tryHit(ship);
        }
    }

    _shots.erase(std::remove_if(_shots.begin(), _shots.end(), [](const Shot& shot)
    {
        return shot._life <= 0.0;
    }), _shots.end());
}

// Kreiranje cestica za vizuelni efekat pogotka
void World::burst(Vec2 position, std::uint32_t color, int count)
{
    for (int i = 0; i < count && _particles.size() < config::MaxParticles; ++i)
    {
        double life = 0.25 + randomUnit() * 0.8;
        _particles.push_back({position, direction(randomUnit() * 2.0 * Pi) * (20.0 + randomUnit() * 120.0), life, life, color});
    }
}

// Azuriranje i uklanjanje isteklih efekata i tereta
void World::updateEffects(double delta)
{
    for (auto& particle : _particles)
    {
        particle._position += particle._velocity * delta;
        particle._life -= delta;
    }

    _particles.erase(std::remove_if(_particles.begin(), _particles.end(), [](const Particle& particle)
    {
        return particle._life <= 0.0;
    }), _particles.end());

    for (auto& explosion : _asteroidExplosions)
    {
        explosion._position += explosion._velocity * delta;
        explosion._life -= delta;
    }

    _asteroidExplosions.erase(std::remove_if(_asteroidExplosions.begin(), _asteroidExplosions.end(), [](const AsteroidExplosion& explosion)
    {
        return explosion._life <= 0.0;
    }), _asteroidExplosions.end());

    for (auto& crate : _salvage)
    {
        crate._life -= delta;
    }

    _salvage.erase(std::remove_if(_salvage.begin(), _salvage.end(), [](const Salvage& crate)
    {
        return crate._life <= 0.0 || crate._quantity <= 0;
    }), _salvage.end());
    
    std::string pickupMsg;
    _pickups.update(_player, _dockedPort, _fuel, _player._hull, pickupMsg);
        if (!pickupMsg.empty()) message(pickupMsg);
}

// Pristajanje ili polijetanje u zavisnosti od trenutnog stanja broda
void World::dockOrLaunch()
{
    if (_player._hull <= 0.0)
    {
        return;
    }

    if (_dockedPort >= 0)
    {
        const auto& body = _bodies[bodyForPort(_dockedPort)];
        _player._position = body._position + Vec2{body._radius + config::LaunchOffset, 0.0};
        _player._velocity = body._velocity;
        _player._heading = 0.0;
        _dockedPort = -1;
        _grace = config::LaunchGrace;
        message("Launch clearance granted. W thrust, A/D turn, S brake, Space fire.");
        return;
    }

    double range = 0.0;
    int port = nearestPort(&range);
    const auto& body = _bodies[bodyForPort(port)];
    if (range > body._radius + config::DockRange)
    {
        message("No port in docking range. Approach a green port beacon.");
        return;
    }

    if ((_player._velocity - body._velocity).length() > config::DockSpeed)
    {
        message("Too fast to dock. Hold S to brake below 100 relative speed.");
        return;
    }

    _dockedPort = port;
    _partner = -1;
    cancelCourse();
    message(std::string("Docked at ") + portName(port) + (port == CasinoPort ? ". Welcome to the Blackjack tables!" : ". Market and ship services available."));
    finishContract();
}

// Uspostavljanje trgovinske veze sa brodom u blizini
void World::hail()
{
    if (_dockedPort >= 0 || _player._hull <= 0.0)
    {
        return;
    }

    double nearest = config::TradeRange;
    _partner = -1;
    for (const auto& ship : _ships)
    {
        if ((ship._faction == Faction::Merchant || ship._faction == Faction::Trader) && ship._hull > 0.0 && distance(ship._position, _player._position) < nearest)
        {
            _partner = ship._id;
            nearest = distance(ship._position, _player._position);
        }
    }

    if (_partner >= 0)
    {
        cancelCourse();
        _player._velocity = {};
        message("Merchant linked. Both ships hold position.");
    }
    else
    {
        message("No friendly merchant within 210 units.");
    }
}

void World::collectSalvage()
{
    if (_player._hull <= 0.0 || _dockedPort >= 0)
    {
        return;
    }

    int collected = 0;
    for (auto& crate : _salvage)
    {
        if (distance(crate._position, _player._position) <= config::SalvageRange)
        {
            int quantity = std::min(crate._quantity, cargoCapacity() - cargoUsed());
            _cargo[crate._good] += quantity;
            crate._quantity -= quantity;
            collected += quantity;
        }
    }

    message(collected > 0 ? "Recovered " + std::to_string(collected) + " cargo units." : "No salvage in range, or cargo hold full.");

    std::string pickupMsg;
    _pickups.collectManual(_player, _dockedPort, _fuel, _player._hull, pickupMsg);
        if (!pickupMsg.empty()) message(pickupMsg);
}

// Povratak broda u luku uz odgovarajuce troskove
void World::emergencyTow()
{
    if (_dockedPort >= 0)
    {
        return;
    }

    bool disabled = _player._hull <= 0.0;
    int price = disabled ? std::max(config::MinimumRescueFee, _credits / config::RescueCreditDivisor) : config::TowFee;
    if (!disabled && _credits < price)
    {
        message("Tow costs " + std::to_string(config::TowFee) + " cr. Reserve thrusters work without fuel.");
        return;
    }

    _credits = std::max(0, _credits - price);
    _dockedPort = nearestPort();
    _partner = -1;
    _player._hull = disabled ? config::RescueHull : _player._hull;
    _player._shield = 0.0;
    _player._velocity = {};
    _fuel = std::max(config::RescueFuel, _fuel);
    cancelCourse();
    _grace = config::StartingGrace;

    if (disabled)
    {
        _cargo.fill(0);
        _contract = {};
    }

    const auto& body = _bodies[bodyForPort(_dockedPort)];
    _player._position = body._position + Vec2{body._radius + config::DockOffset, 0.0};
    message("Rescue complete. Fee paid.");
    finishContract();
}

Ship* World::findShip(int id)
{
    if (id == 0)
    {
        return &_player;
    }

    for (auto& ship : _ships)
    {
        if (ship._id == id)
        {
            return &ship;
        }
    }

    return nullptr;
}

const Ship* World::findShip(int id) const
{
    if (id == 0)
    {
        return &_player;
    }

    for (const auto& ship : _ships)
    {
        if (ship._id == id)
        {
            return &ship;
        }
    }

    return nullptr;
}

void World::message(const std::string& text)
{
    _log.push_front(text);
    while (_log.size() > 6)
    {
        _log.pop_back();
    }
}

const Ship& World::player() const
{
    return _player;
}

const std::vector<Body>& World::bodies() const
{
    return _bodies;
}

const std::vector<Body>& World::megaBodies() const
{
    return _megaBodies;
}

const std::vector<Body>& World::jumpGates() const
{
    return _jumpGates;
}

const std::vector<Ship>& World::ships() const
{
    return _ships;
}

const std::vector<Shot>& World::shots() const
{
    return _shots;
}

const std::vector<Particle>& World::particles() const
{
    return _particles;
}

const std::vector<Salvage>& World::salvage() const
{
    return _salvage;
}

const std::vector<Asteroid>& World::asteroids() const
{
    return _asteroids;
}

const std::vector<AsteroidExplosion>& World::asteroidExplosions() const
{
    return _asteroidExplosions;
}

const std::deque<std::string>& World::log() const
{
    return _log;
}

const std::array<int, GoodsCount>& World::cargo() const
{
    return _cargo;
}

const Contract& World::contract() const
{
    return _contract;
}

const Market& World::market(int port) const
{
    return _markets.at(static_cast<std::size_t>(port));
}
// MERJEM [HISTORIJA CIJENA] Historija dostupna Canvas UI grafikonu.
const std::deque<PriceSample>& World::priceHistory(int port, int good) const
{
    return _markets.at(static_cast<std::size_t>(port))
        ._priceHistory.at(static_cast<std::size_t>(good));
}
int World::credits() const
{
    return _credits;
}

const Statistics& World::statistics() const
{
    return _statistics;
}

bool World::adjustCredits(int delta)
{
    if (delta < 0 && _credits + delta < 0)
    {
        return false;
    }

    _credits = std::clamp(_credits + delta, 0, config::MaximumCredits);
    return true;
}

int World::dockedPort() const
{
    return _dockedPort;
}

bool World::isDockedAtCasino() const
{
    return _dockedPort == CasinoPort;
}

int World::tradingPartner() const
{
    return _partner;
}

int World::reputation() const
{
    return _reputation;
}

int World::kills() const
{
    return _kills;
}
double World::distanceTraveled() const
{
    return _distanceTraveled;
}

double World::fuelUsed() const
{
    return _fuelUsed;
}

int World::shotsFired() const
{
    return _shotsFired;
}

int World::shotsHit() const
{
    return _shotsHit;
}

int World::shipsDestroyed() const
{
    return _shipsDestroyed;
}

int World::tradeProfit() const
{
    return _tradeProfit;
}

int World::cargoUsed() const
{
    return std::accumulate(_cargo.begin(), _cargo.end(), 0);
}

int World::cargoCapacity() const
{
    return config::BaseCargoCapacity + _levels[3] * config::CargoUpgrade;
}

int World::level(int type) const
{
    return type >= 0 && type < 4 ? _levels[type] : 0;
}

double World::fuel() const
{
    return _fuel;
}

double World::time() const
{
    return _time;
}

double World::asteroidTime() const
{
    return _asteroidTime;
}

double World::shieldMaximum() const
{
    return config::BaseShield + _levels[2] * config::ShieldUpgrade;
}

bool World::autopilot() const
{
    return _autopilot;
}

Vec2 World::course() const
{
    return _course;
}

int World::courseBody() const
{
    return _courseBody;
}


// Trazenje najblize luke 
int World::nearestPort(double* range) const
{
    double closest = 1.0e10;
    int result = 0;
    for (const auto& body : _bodies)
    {
        double candidate = distance(body._position, _player._position);
        if (body._port >= 0 && candidate < closest)
        {
            result = body._port;
            closest = candidate;
        }
    }

    if (range)
    {
        *range = closest;
    }

    return result;
}

int World::bodyForPort(int port) const
{
    for (std::size_t i = 0; i < _bodies.size(); ++i)
    {
        if (_bodies[i]._port == port)
        {
            return static_cast<int>(i);
        }
    }

    return 3;
}

const char* World::goodName(int good)
{
    static const char* names[] = {"Food", "Ore", "Medicine", "Electronics", "Luxury goods"};
    return good >= 0 && good < GoodsCount ? names[good] : "Unknown";
}

const char* World::portName(int port)
{
    return port >= 0 && port < PortCount ? portCatalog[port]._name : "Deep space";
}

const char* World::factionName(Faction faction)
{
    switch (faction)
    {
    case Faction::Player:
        return "Your ship";
    case Faction::Trader:
        return "Freighter";
    case Faction::Merchant:
        return "Mrchant";
    case Faction::Pirate:
        return "Hostile pirate";
    case Faction::Patrol:
        return "Marshal";
    }

    return "Unknown";
}
}
