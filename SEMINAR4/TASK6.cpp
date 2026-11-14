#include <iostream>
#include <iomanip>
#include <clocale>

class RocketStage
{
private:
    double thrust;
    double burnTime;
    double mass;

public:
    RocketStage(double t, double bt, double m)
    {
        thrust = t;
        burnTime = bt;
        mass = m;
    }

    double getDeltaV()
    {
        return thrust * burnTime / mass;
    }

    void printInfo()
    {
        std::cout << "Тяга: " << thrust << " Н | Время работы: " << burnTime
                  << " с | Масса: " << mass << " кг | Приращение скорости: "
                  << std::fixed << std::setprecision(2) << getDeltaV() << " м/с\n";
        std::cout << std::defaultfloat << std::setprecision(6);
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    RocketStage s1(5000, 10, 1000);
    RocketStage s2(7000, 8, 900);
    RocketStage s3(9000, 6, 800);

    s1.printInfo();
    s2.printInfo();
    s3.printInfo();

    double totalV = s1.getDeltaV() + s2.getDeltaV() + s3.getDeltaV();

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Итоговая скорость ракеты: " << totalV << " м/с\n";

    return 0;
}
