#include <iostream>
#include <iomanip>
#include <clocale>

class FlightComputer
{
private:
    double altitude;
    double velocity;
    double fuel;
    double thrust;
    double time;

public:
    FlightComputer(double alt, double vel, double f, double t)
    {
        altitude = alt;
        velocity = vel;
        fuel = f;
        thrust = t;
        time = 0;
    }

    void simulateStep(double dt)
    {
        velocity += thrust / 1000 - 9.8;
        altitude += velocity * dt;
        fuel -= dt * 2;
        time += dt;
    }

    void printStatus()
    {
        std::cout << "t=" << time << "с: высота=" << altitude << "м, скорость=" << velocity
                  << "м/с, топливо=" << fuel << "\n";
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    std::cout << std::fixed << std::setprecision(1);

    FlightComputer fc(0, 0, 100, 12000);

    for (int i = 0; i < 5; i++)
    {
        fc.simulateStep(0.5);
        fc.printStatus();
    }

    return 0;
}
