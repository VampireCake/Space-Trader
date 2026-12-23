#include "World.h"

#include <algorithm>
#include <cmath>

namespace space
{

    // Skalarni proizvod dva vektora
    double dot(Vec2 first, Vec2 second)
    {
        return first._x * second._x + first._y * second._y;
    }

    // Polozaj brodova u odnosu na centar nebeskog tijela, ideja je da ako vise brodova dolazi do planete istrovrmeno, ne dodju svi u istu tacku, vec budu rasporedjeni uniformno oko planete
    Vec2 approachOffset(const Ship& ship, const Body& body)
    {
        constexpr double GoldenAngle = 2.399963229728653;

        double angle = ship._id * GoldenAngle;
        double distance = body._radius + config::ApproachOffset;

        return direction(angle) * distance;
    }

    // Biramo stabilnu stranu za zaobilazak najblize prepreke sa sigurnosnim razmakom
    // Odredjuje privremenu destinaciju broda radi izbjegavanja prepreka
// Ako nema prepreka, vraca originalnu destinaciju
    Vec2 clearCourse(const Ship& ship, Vec2 goal,
        const std::vector<Body>& bodies,
        const std::vector<Asteroid>& rocks,
        int courseBody)
    {
        constexpr double BaseLookAhead = 180.0;
        constexpr double SpeedLookAheadFactor = 2.0;
        constexpr double BodyPredictionTime = 0.35;

        constexpr double SunSafetyRadius = 310.0;
        constexpr double BodySafetyMargin = 32.0;
        constexpr double AsteroidSafetyMargin = 22.0;

        constexpr double RadialClearance = 45.0;
        constexpr double TangentialClearance = 80.0;

        // Vektor od trenutne pozicije broda do destinacije
        Vec2 routeVector = goal - ship._position;

        // Udaljenost na kojoj brod provjerava prisustvo prepreka
        // Brodovi koji se brze krecu moraju ranije uociti prepreke
        double shipSpeed = ship._velocity.length();
        double detectionDistance = BaseLookAhead + shipSpeed * SpeedLookAheadFactor;

        // Nema potrebe provjeravati prepreke iza destinacije
        double lookAhead = std::min(routeVector.length(), detectionDistance);

        Vec2 forwardDirection = routeVector.unit();

        double closestObstacleDistance = 1e10;

        // Ako nema prepreka, brod nastavlja prema originalnoj destinaciji
        Vec2 temporaryGoal = goal;

        auto avoidObstacle = [&](Vec2 obstacleCenter, double obstacleRadius)
            {
                // Vektor od pozicije broda do centra prepreke
                Vec2 obstacleVector = obstacleCenter - ship._position;

                // Projekcija centra prepreke na pravac kretanja broda
                double projectedDistance = dot(obstacleVector, forwardDirection);

                // Ogranicavamo projekciju na dio putanje koji trenutno provjeravamo
                double nearestDistance = std::clamp(projectedDistance, 0.0, lookAhead);

                // Tacka na putanji koja je najbliza centru prepreke
                Vec2 closestPoint = ship._position + forwardDirection * nearestDistance;

                // Najkrace rastojanje izmedju putanje i centra prepreke
                double distanceFromRoute = distance(closestPoint, obstacleCenter);

                // Zanemarujemo prepreke koje ne presijecaju putanju
                // one koje su potpuno iza broda ili izvan dometa provjere
                if (distanceFromRoute >= obstacleRadius ||
                    projectedDistance < -obstacleRadius ||
                    projectedDistance > lookAhead + obstacleRadius)
                {
                    return;
                }

                // Rastojanje od broda do povrsine prepreke
                // Ako je brod unutar prepreke, rastojanje je nula
                double distanceToObstacle = std::max(0.0, obstacleVector.length() - obstacleRadius);

                // Prednost pri izbjegavanju ima najbliza prepreka
                if (distanceToObstacle >= closestObstacleDistance)
                {
                    return;
                }

                closestObstacleDistance = distanceToObstacle;

                // Jedinicni vektor od centra prepreke prema brodu
                Vec2 radialDirection = (ship._position - obstacleCenter).unit();

                // Ako je brod prakticno u centru prepreke,
                // biramo rezervni pravac na osnovu identifikatora broda
                if (radialDirection.length() < 0.1)
                {
                    radialDirection = direction(ship._id * 2.4);
                }

                // Parni i neparni identifikatori brodova odredjuju
                // razlicite strane za obilazak prepreke
                double avoidanceSide = 1.0;

                if (ship._id % 2 != 0)
                {
                    avoidanceSide = -1.0;
                }

                // Rotacijom radijalnog vektora za 90 stepeni dobijamo pravac za obilazak prepreke
                Vec2 tangentDirection
                {
                    -radialDirection._y * avoidanceSide,
                     radialDirection._x * avoidanceSide
                };

                // Radijalni pomak udaljava brod od centra prepreke
                Vec2 radialOffset = radialDirection * (obstacleRadius + RadialClearance);

                // Tangencijalni pomak usmjerava brod prema jednoj strani prepreke
                Vec2 tangentOffset = tangentDirection * (obstacleRadius + TangentialClearance);

                // Nova privremena destinacija za obilazak prepreke
                temporaryGoal = obstacleCenter + radialOffset + tangentOffset;
            };

        // Provjeravamo sva nebeska tijela
        for (std::size_t index = 0; index < bodies.size(); ++index)
        {
            //Odredisna planeta nije prepreka brodu igraca.
                if (ship._id == 0 && courseBody >= 0 &&
                    static_cast<int>(index) == courseBody)
                {
                    continue;
                }

   
            const auto& body = bodies[index];

            // Procjenjujemo buducu poziciju tijela jer se i ono krece
            Vec2 predictedPosition = body._position + body._velocity * BodyPredictionTime;

            double safetyRadius = body._radius + BodySafetyMargin;

            // Sunce je prvo tijelo u vektoru i ima poseban sigurnosni radijus
            if (index == 0)
            {
                safetyRadius = SunSafetyRadius;
            }

            avoidObstacle(predictedPosition, safetyRadius);
        }

        // Provjeravamo sve asteroide
        for (const auto& rock : rocks)
        {
            double safetyRadius = rock._radius + AsteroidSafetyMargin;
            Vec2 predictedPosition = rock._position + rock._velocity * BodyPredictionTime; // MERJEM
            avoidObstacle(rock._position, safetyRadius);
        }

        return temporaryGoal;
    }

    Vec2 World::clearCourse(const Ship& ship, Vec2 goal) const
    {
        return ::space::clearCourse(ship, goal, _bodies, _asteroids, _courseBody);
    }

// Provjerava da li se izmedju broda i mete nalazi nebesko tijelo
    bool clearShot(Vec2 from, Vec2 to, const std::vector<Body>& bodies)
    {
        constexpr double SafetyMargin = 5.0;

        // Vektor od pozicije broda do pozicije mete
        Vec2 shotVector = to - from;

        // Kvadrat duzine vektora bez racunanja korijena
        double shotLengthSquared = dot(shotVector, shotVector);

        for (const auto& body : bodies)
        {
            // Vektor od pozicije broda do centra nebeskog tijela
            Vec2 bodyVector = body._position - from;

            double projection = 0.0;

            // Izbjegavamo dijeljenje nulom ako su brod i meta na istoj poziciji
            if (shotLengthSquared > 0.0)
            {
                // Projekcija centra tijela na pravac pucanja
                projection = dot(bodyVector, shotVector) / shotLengthSquared;

                // Ogranicavamo projekciju na duz izmedju broda i mete
                // 0 predstavlja poziciju broda, a 1 poziciju mete
                projection = std::clamp(projection, 0.0, 1.0);
            }

            // T float? Tacka na duzi koja je najbliza centru nebeskog tijela
            Vec2 closestPoint = from + shotVector * projection;

            // Najkrace rastojanje centra tijela od putanje projektila
            double closestDistance = distance(closestPoint, body._position);

            // Uvecavamo radijus tijela radi dodatne sigurnosti
            double collisionRadius = body._radius + SafetyMargin;

            // Ako putanja prolazi kroz tijelo, pucanje nije moguce
            if (closestDistance < collisionRadius)
            {
                return false;
            }
        }

        // Nijedno nebesko tijelo ne blokira putanju projektila
        return true;
    }

    // Azurira stanje, ponasanje i kretanje svih NPC brodova
// delta predstavlja vrijeme proteklo od prethodnog koraka simulacije
    void World::updateTraffic(double delta)
    {
        constexpr double RespawnMinDistance = 2400.0;
        constexpr double RespawnDistanceRange = 2800.0;
        constexpr double DepartureSpeed = 70.0;

        constexpr double PatrolOrbitOffset = 330.0;
        constexpr double CombatDistance = 250.0;
        constexpr double CombatSideOffset = 115.0;
        constexpr double EscapeDistance = 800.0;

        constexpr double DockingDistance = 24.0;
        constexpr double DockingMaxSpeed = 60.0;
        constexpr double PatrolArrivalDistance = 90.0;

        constexpr double CombatTurnSpeed = 3.0;
        constexpr double ShipSeparationDistance = 65.0;
        constexpr double ShipSeparationStrength = 4.0;
        constexpr double ExtraSpeedLimit = 40.0;

        constexpr double DirectionAngle = 2.4;
        constexpr double DirectionThreshold = 0.1;

        for (auto& ship : _ships)
        {
            // ------------------------------------------------------------
            // 1. Revive unistenog broda
            // ------------------------------------------------------------

            if (ship._hull <= 0.0)
            {
                ship._respawn -= delta;

                if (ship._respawn <= 0.0)
                {
                    // Brod se pojavljuje na random poziciji oko Sunca
                    ship._position = direction(randomUnit() * 2.0 * Pi) * (RespawnMinDistance + randomUnit() * RespawnDistanceRange);

                    if (ship._faction == Faction::Pirate)
                    {
                        ship._hull = config::PirateHull;
                    }
                    else
                    {
                        ship._hull = config::MaximumHull;
                    }

                    // Vracamo brod u pocetno stanje
                    ship._shield = config::NpcShield;
                    ship._velocity = {};
                    ship._lastAttacker = -1;
                    ship._targetId = -1;
                    ship._dwell = 0.0;
                }

                // Unisteni i upravo obnovljeni brodovi ne izvrsavaju preostale aktivnosti u ovom koraku simulacije
                continue;
            }


            // ------------------------------------------------------------
            // 2. Azuriranje osnovnog stanja broda
            // ------------------------------------------------------------

            // Preostalo vrijeme do ponovnog pucanja
            ship._cooldown = std::max(0.0, ship._cooldown - delta);

            // Preostalo vrijeme tokom kojeg se stit ne moze obnavljati
            ship._hitTime = std::max(0.0, ship._hitTime - delta);

            ship._thrusting = false;

            // Trgovacki brodovi izbjegavaju borbu
            bool civilian = ship._faction == Faction::Trader || ship._faction == Faction::Merchant;

            // Gdje je odrediste broda
            const auto& port = _bodies[bodyForPort(ship._destination)];

            // Svaki brod ima vlastitu poziciju za slijetanje
            Vec2 dockingPosition = port._position + approachOffset(ship, port);


            // ------------------------------------------------------------
            // 3. Boravak u luci i polijetanje
            // ------------------------------------------------------------

            if (civilian && ship._dwell > 0.0)
            {
                // Brod prati poziciju i brzinu luke dok je pristao -> jer se tijelo na kojem je luka takodjer krece
                ship._position = dockingPosition;
                ship._velocity = port._velocity;
                ship._targetId = -1;

                // Smanjujemo preostalo vrijeme boravka
                ship._dwell = std::max(0.0, ship._dwell - delta);

                if (ship._dwell <= 0.0)
                {
                    // Pravac od centra nebeskog tijela prema brodu
                    Vec2 departureDirection = approachOffset(ship, port).unit();

                    // Pri polijetanju brod zadrzava brzinu luke i dobija dodatnu brzinu udaljavanja od nje
                    ship._velocity = port._velocity + departureDirection * DepartureSpeed;

                    // Biramo jednu od naredne cetiri luke
                    ship._destination = (ship._destination + 1 + static_cast<int>(random() % (PortCount - 1))) % PortCount;
                }

                continue;
            }


            // ------------------------------------------------------------
            // 4. Obnavljanje stita
            // ------------------------------------------------------------

            // Stit se obnavlja tek nakon odredjenog vremena bez pogodaka
            if (ship._hitTime <= 0.0)
            {
                double maximumShield = config::NpcShield;

                // Patrole imaju jace stitove
                if (ship._faction == Faction::Patrol)
                {
                    maximumShield = config::PatrolShield;
                }

                double rechargedShield = ship._shield + delta * config::NpcShieldRecharge;

                // Vrijednost stita ne smije preci maksimalnu
                ship._shield = std::min(maximumShield, rechargedShield);
            }


            // ------------------------------------------------------------
            // 5. Pronalazenje neprijateljskog broda
            // ------------------------------------------------------------

            const Ship* target = nullptr;

            double closestTargetDistance = config::PatrolDetectionRange;

            if (ship._faction == Faction::Pirate)
            {
                closestTargetDistance = config::PirateDetectionRange;
            }

            // Provjerava da li se drugi brod moze odabrati kao neprijatelj
            auto isValidTarget = [&](const Ship& candidate)
                {
                    // Unisteni brodovi ne mogu biti mete
                    if (candidate._hull <= 0.0)
                    {
                        return false;
                    }

                    // Brodovi koji se nalaze u luci ne mogu biti mete
                    if (candidate._dwell > 0.0)
                    {
                        return false;
                    }

                    // Provjeravamo da li brodovi pripadaju neprijateljskim stranama
                    if (!hostile(ship, candidate))
                    {
                        return false;
                    }

                    // Brodovi unutar sigurnih zona ne mogu biti napadnuti
                    if (inSafeZone(candidate._position))
                    {
                        return false;
                    }

                    // Brod sa id= 0 predstavlja igraca
                    // Igrac ne moze biti napadnut dok je pristao ili zasticen
                    if (candidate._id == 0 && (_dockedPort >= 0 || _grace > 0.0))
                    {
                        return false;
                    }

                    return true;
                };

            // Pokusavamo zadrzati prethodno odabranog protivnika -> da brod ne bi stalno mijenjao metu tokom borbe
            const Ship* previousTarget = findShip(ship._targetId);

            if (previousTarget &&
                isValidTarget(*previousTarget) &&
                distance(ship._position, previousTarget->_position) < config::NpcTargetRetentionRange)
            {
                target = previousTarget;
            }
            else
            {
                // Provjerava da li je dati brod odgovarajuca i bliza meta od prethodno pronadjene
                auto considerTarget = [&](const Ship& candidate)
                    {
                        double targetDistance = distance(ship._position, candidate._position);

                        if (isValidTarget(candidate) && targetDistance < closestTargetDistance)
                        {
                            target = &candidate;
                            closestTargetDistance = targetDistance;
                        }
                    };

                // Igrac se provjerava zajedno sa ostalim brodovima
                considerTarget(_player);

                for (const auto& other : _ships)
                {
                    considerTarget(other);
                }
            }

            // -1 oznacava da brod trenutno nema metu
            if (target)
            {
                ship._targetId = target->_id;
            }
            else
            {
                ship._targetId = -1;
            }


            // ------------------------------------------------------------
            // 6. Odredjivanje osnovne destinacije i brzine
            // ------------------------------------------------------------

            Vec2 goal;

            if (civilian)
            {
                // Trgovacki brodovi se krecu prema poziciji za pristajanje
                goal = dockingPosition;
            }
            else
            {
                // Borbeni brodovi patroliraju oko odredisne luke
                Vec2 patrolDirection = direction(ship._id * DirectionAngle);
                double patrolDistance = port._radius + PatrolOrbitOffset;

                goal = port._position + patrolDirection * patrolDistance;
            }

            // Razlicite vrste brodova imaju razlicite brzine kretanja
            double speed = config::NpcSpeed;

            if (ship._faction == Faction::Merchant)
            {
                speed = config::MerchantSpeed;
            }
            else if (ship._faction == Faction::Pirate)
            {
                speed = config::PirateSpeed;
            }

            Vec2 aimPosition;


            // ------------------------------------------------------------
            // 7. Odabir ponasanja broda
            // ------------------------------------------------------------

            if (target && !civilian)
            {
                double targetDistance = distance(ship._position, target->_position);

                // Vektor od protivnika prema nasem brodu
                Vec2 awayDirection = (ship._position - target->_position).unit();

                // Ako se brodovi nalaze na prakticno istoj poziciji, biramo rezervni pravac na osnovu ida broda
                if (awayDirection.length() < DirectionThreshold)
                {
                    awayDirection = direction(ship._id * DirectionAngle);
                }

                // Rotacijom vektora za 90 stepeni dobijamo pravac bocnog kretanja u odnosu na protivnika
                Vec2 tangentDirection
                {
                    -awayDirection._y,
                     awayDirection._x
                };

                // Brod odrzava rastojanje od protivnika i istovremeno se krece bocno kako ne bi direktno isao prema njemu
                goal = target->_position + awayDirection * CombatDistance + tangentDirection * CombatSideOffset;

                // Procjena vremena potrebnog da metak stigne do mete
                double projectileTravelTime = targetDistance / config::ProjectileSpeed;

                // Relativna brzina protivnika u odnosu na nas brod
                Vec2 relativeVelocity = target->_velocity - ship._velocity;

                // Ne gadjamo trenutnu poziciju protivnika, vec procijenjenu poziciju uzimajuci u obzir kretanje oba broda
                aimPosition = target->_position + relativeVelocity * projectileTravelTime;
            }
            else if (target)
            {
                // Civilni brod pokusava pobjeci od protivnika
                Vec2 escapeDirection = (ship._position - target->_position).unit();

                goal = ship._position + escapeDirection * EscapeDistance;
                speed = config::NpcEscapeSpeed;
            }
            else if (ship._id == _partner)
            {
                // Brod koji je partner igraca nema destinaciju
                goal = ship._position;
            }
            else if (civilian &&
                distance(ship._position, dockingPosition) < DockingDistance &&
                (ship._velocity - port._velocity).length() < DockingMaxSpeed)
            {
                // Civilni brod moze pristati ako je dovoljno blizu luke i ako je njegova relativna brzina dovoljno mala
                ship._dwell = config::NpcDockDuration;
                ship._position = dockingPosition;
                ship._velocity = port._velocity;
                ship._targetId = -1;

                continue;
            }
            else if (!civilian && distance(ship._position, goal) < PatrolArrivalDistance)
            {

                ship._destination = (ship._destination + 1 + static_cast<int>(random() % (PortCount - 1))) % PortCount;
            }


            // ------------------------------------------------------------
            // 8. Navigacija i izbjegavanje prepreka
            // ------------------------------------------------------------

            // Po potrebi mijenjamo destinaciju radi obilaska prepreka
            goal = clearCourse(ship, goal);

            // Pamtimo orijentaciju prije korekcije kretanja
            double previousHeading = ship._heading;

            // Azuriramo brzinu i orijentaciju broda prema destinaciji
            steer(ship, goal, speed, delta);


            // ------------------------------------------------------------
            // 9. Usmjeravanje oruzja i pucanje
            // ------------------------------------------------------------

            if (target && !civilian)
            {
                // Vektor od trenutne pozicije broda do tacke gadjanja
                Vec2 aimDirection = aimPosition - ship._position;

                // Pretvaramo vektor u ugao izrazen u radijanima
                double aimAngle = std::atan2(aimDirection._y, aimDirection._x);

                // Odredjujemo najkraci ugao rotacije prema meti
                double angleDifference = wrapAngle(aimAngle - previousHeading);

                // Ogranicavamo ugao rotacije u jednom koraku simulacije
                double maximumRotation = CombatTurnSpeed * delta;

                double rotation = std::clamp(angleDifference, -maximumRotation, maximumRotation);

                // U borbi brod moze biti orijentisan prema meti iako se istovremeno krece u drugom pravcu
                ship._heading = wrapAngle(previousHeading + rotation);

                double targetDistance = distance(ship._position, target->_position);

                // Razlika izmedju trenutne orijentacije i pravca pucanja
                double aimingError = std::abs(wrapAngle(aimAngle - ship._heading));

                // Pucamo samo ako je meta u dometu, brod je pravilno orijentisan, nije u sigurnoj zoni i nema prepreka
                if (targetDistance < config::NpcFireRange &&
                    aimingError < config::NpcFireAngle &&
                    !inSafeZone(ship._position) &&
                    clearShot(ship._position, aimPosition, _bodies))
                {
                    fire(ship);
                }
            }


            // ------------------------------------------------------------
            // 10. Odrzavanje razmaka izmedju brodova
            // ------------------------------------------------------------

            // Korigujemo brzinu broda kako bismo smanjili  preklapanja sa drugim brodovima
            auto separateFromShip = [&](const Ship& other)
                {
                    // Zanemarujemo vlastiti brod i unistene brodove
                    if (other._id == ship._id || other._hull <= 0.0)
                    {
                        return;
                    }

                    // Vektor koji pokazuje od drugog broda prema nasem
                    Vec2 separationVector = ship._position - other._position;

                    double shipDistance = separationVector.length();

                    if (shipDistance < ShipSeparationDistance)
                    {
                        Vec2 separationDirection;

                        if (shipDistance > DirectionThreshold)
                        {
                            // Normalizacijom dobijamo pravac udaljavanja
                            separationDirection = separationVector / shipDistance;
                        }
                        else
                        {
                            // Ako se brodovi preklapaju, biramo drugi pravac udaljavanja
                            separationDirection = direction(ship._id * DirectionAngle);
                        }

                        // Sto su brodovi blizi, korekcija brzine je veca
                        double missingDistance = ShipSeparationDistance - shipDistance;

                        double velocityCorrection =  missingDistance * delta * ShipSeparationStrength;

                        ship._velocity += separationDirection * velocityCorrection;
                    }
                };

            // Odrzavamo razmak od igraca i svih ostalih NPC brodova
            separateFromShip(_player);

            for (const auto& other : _ships)
            {
                separateFromShip(other);
            }


            // ------------------------------------------------------------
            // 11. Ogranicavanje maksimalne brzine
            // ------------------------------------------------------------

            // Korekcije brzine radi izbjegavanja drugih brodova mogu povecati brzinu iznad uobicajene vrijednosti
            double maximumSpeed = speed + ExtraSpeedLimit;

            if (ship._velocity.length() > maximumSpeed)
            {
                // Zadrzavamo pravac kretanja, ali smanjujemo iznos brzine
                ship._velocity = ship._velocity.unit() * maximumSpeed;
            }


            // ------------------------------------------------------------
            // 12. Azuriranje pozicije i obrada sudara
            // ------------------------------------------------------------

            ship._position += ship._velocity * delta;

            collide(ship, delta);
        }
    }
}
