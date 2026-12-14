#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <clocale>

class Aircraft
{
public:
    double mass;
    double S;
    double Cx;
    double Cy;
    double P;
    double Cp;

    Aircraft()
    {
        mass = 0;
        S = 0;
        Cx = 0;
        Cy = 0;
        P = 0;
        Cp = 0;
    }

    bool loadFromFile(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        int count = 0;
        std::string line;
        while (std::getline(fin, line))
        {
            for (int i = 0; i < line.size(); i++)
            {
                if (line[i] == '=')
                    line[i] = ' ';
            }

            std::stringstream ss(line);
            std::string key;
            double value;
            if (!(ss >> key >> value))
                continue;

            if (key == "mass") mass = value;
            else if (key == "wing_area") S = value;
            else if (key == "Cx") Cx = value;
            else if (key == "Cy") Cy = value;
            else if (key == "max_thrust") P = value;
            else if (key == "specific_consumption") Cp = value;
            else continue;
            count++;
        }
        fin.close();

        if (count < 6)
        {
            std::cout << "В файле не хватает параметров\n";
            return false;
        }
        return true;
    }

    double computeDrag(double V, double rho)
    {
        return Cx * rho * V * V / 2 * S;
    }

    double consumeFuel(double dt)
    {
        return Cp * P * dt / 3600;
    }

    void print()
    {
        std::cout << "Масса: " << mass << " кг\n";
        std::cout << "Площадь крыла: " << S << " м^2\n";
        std::cout << "Cx: " << Cx << "\n";
        std::cout << "Cy: " << Cy << "\n";
        std::cout << "Тяга: " << P << " кгс\n";
        std::cout << "Удельный расход: " << Cp << " кг/(кгс*ч)\n";
    }
};

class Environment
{
private:
    std::vector<double> heights;
    std::vector<double> densities;
    std::vector<double> pressures;

    double interpolate(const std::vector<double>& values, double H)
    {
        if (H <= heights[0])
            return values[0];
        if (H >= heights[heights.size() - 1])
            return values[values.size() - 1];

        for (int i = 1; i < heights.size(); i++)
        {
            if (H <= heights[i])
            {
                double k = (H - heights[i - 1]) / (heights[i] - heights[i - 1]);
                return values[i - 1] + (values[i] - values[i - 1]) * k;
            }
        }
        return values[values.size() - 1];
    }

public:
    bool loadAtmosphereTable(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        std::string line;
        std::getline(fin, line);
        while (std::getline(fin, line))
        {
            for (int i = 0; i < line.size(); i++)
            {
                if (line[i] == ',')
                    line[i] = ' ';
            }

            std::stringstream ss(line);
            double H, rho, p;
            if (ss >> H >> rho >> p)
            {
                heights.push_back(H);
                densities.push_back(rho);
                pressures.push_back(p);
            }
        }
        fin.close();
        return heights.size() > 1;
    }

    double getDensity(double altitude)
    {
        return interpolate(densities, altitude);
    }

    double getAtmosphericPressure(double altitude)
    {
        return interpolate(pressures, altitude);
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    Aircraft ac;
    if (!ac.loadFromFile("aircraft_params.txt"))
        return 1;

    std::cout << "Параметры ЛА:\n";
    ac.print();

    Environment env;
    if (!env.loadAtmosphereTable("atmosphere.csv"))
        return 1;

    std::cout << "\nH, м     rho, кг/м^3   p, Па\n";
    double heights[] = { 0, 500, 1000, 1500, 2500, 4250 };
    for (int i = 0; i < 6; i++)
    {
        std::cout << std::fixed << std::setprecision(0) << heights[i] << "\t "
                  << std::setprecision(4) << env.getDensity(heights[i]) << "\t "
                  << std::setprecision(0) << env.getAtmosphericPressure(heights[i]) << "\n";
    }

    double drag = ac.computeDrag(250, env.getDensity(1500));
    std::cout << std::setprecision(1);
    std::cout << "\nСопротивление на H=1500 м, V=250 м/с: " << drag << " Н\n";
    std::cout << "Расход топлива за 60 с: " << ac.consumeFuel(60) << " кг\n";

    return 0;
}
