#include <iostream>
#include <iomanip>
#include <clocale>

class Engine
{
private:
    double thrust;
    double fuelFlow;
    double fuel;

public:
    Engine(double t, double flow, double f)
    {
        thrust = t;
        fuelFlow = flow;
        fuel = f;
    }

    double getThrust()
    {
        return thrust;
    }

    double getFuel()
    {
        return fuel;
    }

    bool hasFuel()
    {
        return fuel > 0;
    }

    void burn(double dt)
    {
        if (hasFuel())
        {
            fuel -= fuelFlow * dt;

            if (fuel < 0)
                fuel = 0;
        }
    }
};

class Navigation
{
private:
    double altitude;
    double velocity;
    double acceleration;
    double mass;

public:
    Navigation(double alt, double vel, double m)
    {
        altitude = alt;
        velocity = vel;
        acceleration = 0;
        mass = m;
    }

    double getAltitude()
    {
        return altitude;
    }

    void update(double thrust, double dt)
    {
        acceleration = thrust / mass - 9.81;
        altitude += velocity * dt;
        velocity += acceleration * dt;
    }

    void printStatus(double time)
    {
        std::cout << "t=" << time << "с | h=" << altitude << "м | v=" << velocity
                  << "м/с | a=" << acceleration << "м/с²\n";
    }
};

class AutonomousFlightSystem
{
private:
    Engine engine;
    Navigation nav;
    double time;

public:
    AutonomousFlightSystem(Engine e, Navigation n) : engine(e), nav(n)
    {
        time = 0;
    }

    void simulate(double dt, double totalTime)
    {
        while (time < totalTime && engine.hasFuel())
        {
            engine.burn(dt);
            nav.update(engine.getThrust(), dt);
            nav.printStatus(time);
            time += dt;
        }
    }

    void printSummary()
    {
        std::cout << "--- Полет завершен ---\n";
        std::cout << "Высота: " << nav.getAltitude() << " м\n";
        std::cout << std::defaultfloat << "Оставшееся топливо: " << engine.getFuel() << " кг\n";
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    std::cout << std::fixed << std::setprecision(2);

    Engine engine(20000, 10, 50);
    Navigation nav(0, 0, 1000);

    AutonomousFlightSystem system(engine, nav);

    system.simulate(1.0, 100.0);
    system.printSummary();

    return 0;
}
