// =============================================================
// Семинар 6. Задача 9. Загрузка параметров ЛА и атмосферы
//                      из конфигурационных файлов
//
//   Aircraft::loadFromFile("aircraft_params.txt")
//     формат "ключ=значение", по одному параметру в строке;
//     строки с '#' — комментарии.
//
//   Environment::loadAtmosphereTable("atmosphere.csv")
//     таблица: высота, плотность, давление.
//     Значения между строками таблицы — линейная интерполяция:
//       f(H) = f1 + (f2 - f1) * (H - H1) / (H2 - H1),  H1 <= H <= H2
//     За пределами таблицы берётся крайнее значение.
//
//   Единицы в aircraft_params.txt (как принято в авиации):
//     mass                 — кг
//     wing_area            — м^2
//     Cx                   — коэффициент лобового сопротивления
//     Cy                   — производная Cy по углу атаки, 1/рад
//     max_thrust           — кгс (14500 кгс = 142 кН)
//     specific_consumption — кг/(кгс*ч)
//   Таблица атмосферы — стандартная атмосфера (ГОСТ 4401-81),
//   строки 0–2000 м взяты из условия.
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <clocale>

const double G = 9.81;

// Перевод строки в число через поток (точка — всегда десятичный разделитель,
// в отличие от std::stod после setlocale(LC_ALL, "Russian"))
bool toNumber(const std::string& text, double& value)
{
    std::istringstream ss(text);
    ss >> value;
    return !ss.fail();
}

// Удаление пробелов и '\r' по краям строки
std::string trim(const std::string& s)
{
    size_t begin = s.find_first_not_of(" \t\r");
    if (begin == std::string::npos)
        return "";
    size_t end = s.find_last_not_of(" \t\r");
    return s.substr(begin, end - begin + 1);
}

class Aircraft
{
public:
    double mass = 0;       // кг
    double S = 0;          // площадь крыла, м^2
    double Cx = 0;         // коэффициент лобового сопротивления
    double Cy = 0;         // производная Cy по углу атаки, 1/рад
    double P = 0;          // максимальная тяга, кгс
    double Cp = 0;         // удельный расход топлива, кг/(кгс*ч)

    bool loadFromFile(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return false;
        }

        // Флаги: какие обязательные параметры уже прочитаны
        bool hasMass = false, hasS = false, hasCx = false, hasCy = false, hasP = false, hasCp = false;

        std::string line;
        int lineNumber = 0;
        while (std::getline(fin, line))
        {
            lineNumber++;
            line = trim(line);
            if (line.empty() || line[0] == '#')
                continue;

            size_t eq = line.find('=');
            double value;
            if (eq == std::string::npos || !toNumber(trim(line.substr(eq + 1)), value))
            {
                std::cerr << "Строка " << lineNumber << " пропущена: " << line << "\n";
                continue;
            }

            std::string key = trim(line.substr(0, eq));
            if (key == "mass")                      { mass = value; hasMass = true; }
            else if (key == "wing_area")            { S = value;    hasS = true; }
            else if (key == "Cx")                   { Cx = value;   hasCx = true; }
            else if (key == "Cy")                   { Cy = value;   hasCy = true; }
            else if (key == "max_thrust")           { P = value;    hasP = true; }
            else if (key == "specific_consumption") { Cp = value;   hasCp = true; }
            else
                std::cerr << "Неизвестный параметр: " << key << "\n";
        }
        fin.close();

        if (!(hasMass && hasS && hasCx && hasCy && hasP && hasCp))
        {
            std::cerr << "Ошибка: в " << filename << " заданы не все параметры\n";
            return false;
        }
        return true;
    }

    // Сила лобового сопротивления X = Cx * rho * V^2 / 2 * S, Н
    double computeDrag(double V, double rho) const
    {
        return Cx * rho * V * V / 2.0 * S;
    }

    // Расход топлива за dt секунд при тяге P_kgf, кг
    double consumeFuel(double dt) const
    {
        return Cp * P * dt / 3600.0;
    }

    void printParameters() const
    {
        std::cout << "Параметры ЛА:\n";
        std::cout << "  Масса m = " << mass << " кг\n";
        std::cout << "  Площадь крыла S = " << S << " м^2\n";
        std::cout << "  Cx = " << Cx << ", Cy_alpha = " << Cy << " 1/рад\n";
        std::cout << "  Тяга P = " << P << " кгс (" << P * G / 1000.0 << " кН)\n";
        std::cout << "  Удельный расход Cp = " << Cp << " кг/(кгс*ч)\n";
    }
};

class Environment
{
private:
    struct AtmosphereRow
    {
        double H;       // м
        double rho;     // кг/м^3
        double p;       // Па
    };
    std::vector<AtmosphereRow> table;

    // Линейная интерполяция столбца по высоте.
    // column = 0 — плотность, 1 — давление
    double interpolate(double H, int column) const
    {
        if (table.empty())
            return 0.0;

        auto value = [column](const AtmosphereRow& r) { return column == 0 ? r.rho : r.p; };

        if (H <= table.front().H)
            return value(table.front());
        if (H >= table.back().H)
            return value(table.back());

        for (size_t i = 1; i < table.size(); i++)
        {
            if (H <= table[i].H)
            {
                const AtmosphereRow& a = table[i - 1];
                const AtmosphereRow& b = table[i];
                return value(a) + (value(b) - value(a)) * (H - a.H) / (b.H - a.H);
            }
        }
        return value(table.back());
    }

public:
    bool loadAtmosphereTable(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return false;
        }

        table.clear();
        std::string line;
        std::getline(fin, line); // заголовок altitude,density,pressure

        while (std::getline(fin, line))
        {
            std::stringstream ss(line);
            AtmosphereRow row;
            char comma;
            if (ss >> row.H >> comma >> row.rho >> comma >> row.p)
            {
                if (!table.empty() && row.H <= table.back().H)
                {
                    std::cerr << "Ошибка: высоты в таблице должны возрастать\n";
                    return false;
                }
                table.push_back(row);
            }
        }
        fin.close();

        if (table.size() < 2)
        {
            std::cerr << "Ошибка: в таблице атмосферы меньше двух строк\n";
            return false;
        }
        return true;
    }

    double getDensity(double altitude) const
    {
        return interpolate(altitude, 0);
    }

    double getAtmosphericPressure(double altitude) const
    {
        return interpolate(altitude, 1);
    }

    size_t getRowCount() const
    {
        return table.size();
    }

    double getMaxAltitude() const
    {
        return table.empty() ? 0.0 : table.back().H;
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    Aircraft ac;
    if (!ac.loadFromFile("aircraft_params.txt"))
        return 1;
    ac.printParameters();

    Environment env;
    if (!env.loadAtmosphereTable("atmosphere.csv"))
        return 1;
    std::cout << "\nТаблица атмосферы загружена: " << env.getRowCount()
              << " строк, 0 ... " << env.getMaxAltitude() << " м\n\n";

    // Интерполяция на промежуточных высотах
    std::cout << std::fixed;
    std::cout << "   H, м    rho, кг/м^3    p, Па\n";
    double heights[] = { 0, 500, 1000, 1500, 2500, 4250, 7777, 12000 };
    for (double H : heights)
    {
        std::cout << std::setw(7) << std::setprecision(0) << H
                  << std::setw(13) << std::setprecision(4) << env.getDensity(H)
                  << std::setw(12) << std::setprecision(0) << env.getAtmosphericPressure(H) << "\n";
    }
    std::cout << "(12000 м выше таблицы — взято значение для 11000 м)\n";

    // Пример использования загруженных данных: сопротивление на H = 1500 м, V = 250 м/с
    double H = 1500.0, V = 250.0;
    double X = ac.computeDrag(V, env.getDensity(H));
    std::cout << std::setprecision(1);
    std::cout << "\nСопротивление при H = " << H << " м, V = " << V << " м/с: X = "
              << X / 1000.0 << " кН\n";
    std::cout << "Тяга P = " << ac.P * G / 1000.0 << " кН, избыток тяги P - X = "
              << (ac.P * G - X) / 1000.0 << " кН\n";
    std::cout << "Расход топлива за 60 с на полной тяге: " << ac.consumeFuel(60.0) << " кг\n";

    return 0;
}
