// =============================================================
// Семинар 6. Задача 10. Запись результатов траектории в файлы
//            (вместе с задачей 9: загрузка параметров из файлов)
//
//   Полный цикл семестрового задания:
//   1. Aircraft и Environment загружают параметры из файлов (задача 9).
//   2. DynamicProgrammingSolver ищет оптимальную траекторию набора
//      высоты и скорости методом динамического программирования.
//   3. Trajectory сохраняет результат:
//        results/trajectory.csv  — точки траектории
//        results/plot.gp         — скрипт gnuplot для графика H(V)
//        results/report.txt      — итоги полёта
//      DynamicProgrammingSolver сохраняет results/optimization_info.txt.
//
//   ПОСТАНОВКА (классическая задача о наборе высоты и скорости)
//   ЛА переходит из состояния (V0, H0) в (Vk, Hk). Диапазоны скорости
//   и высоты делятся на nV и nH шагов — получается сетка узлов (V_i, H_j).
//   Из каждого узла есть два перехода:
//     разгон  (i, j) -> (i+1, j): скорость +dV на постоянной высоте
//     подъём  (i, j) -> (i, j+1): высота   +dH на постоянной скорости
//   Любой путь из (0, 0) в (nV, nH) состоит из nV разгонов и nH подъёмов
//   в каком-то порядке. ДП находит порядок с минимальным расходом
//   топлива (minFuel) или временем (minTime).
//
//   Принцип оптимальности Беллмана: лучший путь в узел (i, j)
//   продолжает лучший путь в один из соседей:
//     J(i, j) = min( J(i-1, j) + dJ_разгон,  J(i, j-1) + dJ_подъём )
//
//   ФИЗИКА ПЕРЕХОДОВ (m — текущая масса, q = rho * V^2 / 2)
//   Тяга падает с высотой пропорционально плотности:
//     P(H) = P0 * rho(H) / rho0
//   Сопротивление: X = Cx * q * S
//   Разгон:  a = (P - X) / m,   dt = dV / a,   dx = V_ср * dt
//   Подъём:  sin(theta) = (P - X) / (m * g)   — избыток тяги идёт на подъём
//            Vy = V * sin(theta),  dt = dH / Vy,  dx = V * cos(theta) * dt
//   Топливо: dm = Cp * P[кгс] * dt / 3600
//   Угол атаки (справочно): alpha = Cy_потр / Cy_alpha,
//            Cy_потр = m * g * cos(theta) / (q * S)
//
//   Единицы в aircraft_params.txt: масса — кг, площадь — м^2,
//   тяга — кгс, удельный расход — кг/(кгс*ч), Cy — производная по
//   углу атаки, 1/рад. Таблица атмосферы — ГОСТ 4401-81.
//
//   Построить график: перейти в папку results и выполнить
//   gnuplot plot.gp  (появится trajectory.png)
//
//   Нужен C++17 (std::filesystem) — включён в свойствах проекта.
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <limits>      // std::numeric_limits — "бесконечная" стоимость
#include <filesystem>  // создание папки results
#include <iomanip>
#include <clocale>

const double G = 9.81;
const double PI = 3.14159265358979;
const double INF = std::numeric_limits<double>::infinity();

// ------------------------- Вспомогательные функции -------------------------

bool toNumber(const std::string& text, double& value)
{
    std::istringstream ss(text);
    ss >> value;
    return !ss.fail();
}

std::string trim(const std::string& s)
{
    size_t begin = s.find_first_not_of(" \t\r");
    if (begin == std::string::npos)
        return "";
    size_t end = s.find_last_not_of(" \t\r");
    return s.substr(begin, end - begin + 1);
}

// Создать папку для файла, если её нет: "results/plot.gp" -> results
void ensureParentDirectory(const std::string& filename)
{
    std::filesystem::path parent = std::filesystem::path(filename).parent_path();
    if (!parent.empty())
        std::filesystem::create_directories(parent);
}

// ------------------------------- Aircraft ----------------------------------

class Aircraft
{
public:
    double mass = 0;   // кг, начальная масса
    double S = 0;      // м^2
    double Cx = 0;
    double Cy = 0;     // 1/рад
    double P = 0;      // кгс, тяга у земли
    double Cp = 0;     // кг/(кгс*ч)

    // Задача 9: загрузка из файла "ключ=значение"
    bool loadFromFile(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return false;
        }

        bool hasMass = false, hasS = false, hasCx = false, hasCy = false, hasP = false, hasCp = false;
        std::string line;
        while (std::getline(fin, line))
        {
            line = trim(line);
            if (line.empty() || line[0] == '#')
                continue;

            size_t eq = line.find('=');
            double value;
            if (eq == std::string::npos || !toNumber(trim(line.substr(eq + 1)), value))
            {
                std::cerr << "Строка пропущена: " << line << "\n";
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

    // Тяга на высоте с плотностью rho, кгс
    double thrustKgf(double rho, double rho0) const
    {
        return P * rho / rho0;
    }

    // Сопротивление, Н
    double computeDrag(double V, double rho) const
    {
        return Cx * rho * V * V / 2.0 * S;
    }

    // Расход топлива за dt при тяге P_kgf, кг
    double consumeFuel(double P_kgf, double dt) const
    {
        return Cp * P_kgf * dt / 3600.0;
    }

    // Потребный угол атаки для горизонтального полёта/подъёма, град
    double angleOfAttack(double m, double V, double rho, double theta) const
    {
        double q = rho * V * V / 2.0;
        double CyNeeded = m * G * std::cos(theta) / (q * S);
        return CyNeeded / Cy * 180.0 / PI;
    }
};

// ------------------------------ Environment --------------------------------

class Environment
{
private:
    struct AtmosphereRow
    {
        double H, rho, p;
    };
    std::vector<AtmosphereRow> table;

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
    // Задача 9: загрузка таблицы атмосферы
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
        std::getline(fin, line); // заголовок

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
        return table.size() >= 2;
    }

    double getDensity(double altitude) const
    {
        return interpolate(altitude, 0);
    }

    double getAtmosphericPressure(double altitude) const
    {
        return interpolate(altitude, 1);
    }

    double getSeaLevelDensity() const
    {
        return table.empty() ? 1.225 : table.front().rho;
    }
};

// ---------------------------- TrajectoryPoint ------------------------------

struct TrajectoryPoint
{
    double time = 0;    // с, от начала манёвра
    double V = 0;       // м/с
    double H = 0;       // м
    double x = 0;       // м, горизонтальная дальность
    double fuel = 0;    // кг, израсходовано с начала
    double theta = 0;   // град, угол наклона траектории на последнем участке
    double alpha = 0;   // град, угол атаки
    double path = 0;    // м, длина пути вдоль траектории (для средней скорости)
};

// ------------------------------- Trajectory --------------------------------

class Trajectory
{
private:
    std::vector<TrajectoryPoint> points;
    std::string criterion;
    std::string csvFile = "trajectory.csv";

public:
    double totalTime = 0;

    void setCriterion(const std::string& c)
    {
        criterion = c;
    }

    void addPoint(const TrajectoryPoint& p)
    {
        points.push_back(p);
        totalTime = p.time;
    }

    const std::vector<TrajectoryPoint>& getPoints() const
    {
        return points;
    }

    double getTotalFuel() const
    {
        return points.empty() ? 0.0 : points.back().fuel;
    }

    // Средняя скорость = путь вдоль траектории / время
    double getAverageVelocity() const
    {
        if (points.empty() || totalTime <= 0)
            return 0.0;
        return points.back().path / totalTime;
    }

    bool saveToCSV(const std::string& filename)
    {
        ensureParentDirectory(filename);
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return false;
        }

        fout << "time,velocity,altitude,distance,fuel\n";
        for (const TrajectoryPoint& p : points)
        {
            fout << std::fixed << std::setprecision(1)
                 << p.time << "," << p.V << "," << p.H << "," << p.x << ","
                 << std::setprecision(2) << p.fuel << "\n";
        }
        fout.close();

        csvFile = std::filesystem::path(filename).filename().string();
        return true;
    }

    // Скрипт gnuplot. CSV ищется рядом со скриптом, поэтому запускать
    // gnuplot нужно из папки, где лежат оба файла
    void generatePlotScript(const std::string& filename)
    {
        ensureParentDirectory(filename);
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return;
        }

        fout << "# Optimal climb trajectory, criterion: " << criterion << "\n";
        fout << "# Usage: gnuplot " << std::filesystem::path(filename).filename().string() << "\n";
        fout << "set datafile separator ','\n";
        fout << "set terminal pngcairo size 1000,700\n";
        fout << "set output 'trajectory.png'\n";
        fout << "set title 'Optimal trajectory H(V), criterion: " << criterion << "'\n";
        fout << "set xlabel 'Velocity V, m/s'\n";
        fout << "set ylabel 'Altitude H, m'\n";
        fout << "set grid\n";
        fout << "set key top left\n";
        fout << "set offsets 5, 5, 200, 200\n";
        fout << "plot '" << csvFile << "' using 2:3 skip 1 with linespoints lw 2 pt 7 title 'H(V)'\n";
        fout.close();
    }

    void saveReport(const std::string& filename)
    {
        ensureParentDirectory(filename);
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return;
        }

        fout << std::fixed << std::setprecision(1);
        fout << "Total flight time: " << totalTime << " s\n";
        fout << "Total fuel consumed: " << getTotalFuel() << " kg\n";
        fout << "Average velocity: " << getAverageVelocity() << " m/s\n";
        if (!points.empty())
        {
            fout << "Horizontal distance: " << points.back().x << " m\n";
            fout << "Start: V = " << points.front().V << " m/s, H = " << points.front().H << " m\n";
            fout << "End: V = " << points.back().V << " m/s, H = " << points.back().H << " m\n";
        }
        fout << "Criterion: " << criterion << "\n";
        fout << "Trajectory points: " << points.size() << "\n";
        fout.close();
    }

    void print() const
    {
        std::cout << "   t, с    V, м/с     H, м     x, м  топливо, кг  theta, °  alpha, °\n";
        for (const TrajectoryPoint& p : points)
        {
            std::cout << std::fixed << std::setprecision(1)
                      << std::setw(7) << p.time << std::setw(10) << p.V << std::setw(9) << p.H
                      << std::setw(9) << p.x << std::setw(13) << std::setprecision(2) << p.fuel
                      << std::setw(10) << std::setprecision(1) << p.theta
                      << std::setw(10) << p.alpha << "\n";
        }
    }
};

// ------------------------ DynamicProgrammingSolver -------------------------

class DynamicProgrammingSolver
{
private:
    std::string criterion;   // "minFuel" или "minTime"
    double V0, Vk, H0, Hk;   // начальное и конечное состояние
    int nV, nH;              // число шагов по скорости и высоте

    // grid[i][j] — лучшее найденное состояние в узле (V_i, H_j)
    std::vector<std::vector<TrajectoryPoint>> grid;
    std::vector<std::vector<double>> cost;   // J(i, j)
    std::vector<std::vector<char>> from;     // откуда пришли: 'V' — разгон, 'H' — подъём, 'S' — старт

    double getV(int i) const { return V0 + (Vk - V0) * i / nV; }
    double getH(int j) const { return H0 + (Hk - H0) * j / nH; }

    double costOf(const TrajectoryPoint& p) const
    {
        return criterion == "minTime" ? p.time : p.fuel;
    }

    // Разгон на постоянной высоте: from -> скорость V2.
    // false — разгон невозможен (сопротивление >= тяги)
    bool accelerate(const Aircraft& ac, const Environment& env,
                    const TrajectoryPoint& a, double V2, TrajectoryPoint& b) const
    {
        double rho = env.getDensity(a.H);
        double m = ac.mass - a.fuel;
        double Vm = (a.V + V2) / 2.0;
        double P_kgf = ac.thrustKgf(rho, env.getSeaLevelDensity());
        double acc = (P_kgf * G - ac.computeDrag(Vm, rho)) / m;
        if (acc <= 0)
            return false;

        double dt = (V2 - a.V) / acc;
        b = a;
        b.V = V2;
        b.time += dt;
        b.x += Vm * dt;
        b.path += Vm * dt;
        b.fuel += ac.consumeFuel(P_kgf, dt);
        b.theta = 0.0;
        b.alpha = ac.angleOfAttack(m, V2, rho, 0.0);
        return true;
    }

    // Подъём на постоянной скорости: from -> высота H2
    bool climb(const Aircraft& ac, const Environment& env,
               const TrajectoryPoint& a, double H2, TrajectoryPoint& b) const
    {
        double Hm = (a.H + H2) / 2.0;
        double rho = env.getDensity(Hm);
        double m = ac.mass - a.fuel;
        double P_kgf = ac.thrustKgf(rho, env.getSeaLevelDensity());
        double sinTheta = (P_kgf * G - ac.computeDrag(a.V, rho)) / (m * G);
        if (sinTheta <= 0)
            return false;
        if (sinTheta > 1.0)
            sinTheta = 1.0; // вертикальный подъём

        double theta = std::asin(sinTheta);
        double dt = (H2 - a.H) / (a.V * sinTheta);
        b = a;
        b.H = H2;
        b.time += dt;
        b.x += a.V * std::cos(theta) * dt;
        b.path += a.V * dt;
        b.fuel += ac.consumeFuel(P_kgf, dt);
        b.theta = theta * 180.0 / PI;
        b.alpha = ac.angleOfAttack(m, a.V, rho, theta);
        return true;
    }

public:
    DynamicProgrammingSolver(const std::string& criterion = "minFuel",
                             double V0 = 200.0, double Vk = 300.0, int nV = 10,
                             double H0 = 1000.0, double Hk = 6000.0, int nH = 10)
    {
        this->criterion = criterion;
        this->V0 = V0;
        this->Vk = Vk;
        this->nV = nV;
        this->H0 = H0;
        this->Hk = Hk;
        this->nH = nH;
    }

    Trajectory computeOptimalTrajectory(Aircraft& ac, Environment& env)
    {
        grid.assign(nV + 1, std::vector<TrajectoryPoint>(nH + 1));
        cost.assign(nV + 1, std::vector<double>(nH + 1, INF));
        from.assign(nV + 1, std::vector<char>(nH + 1, ' '));

        // Начальный узел
        grid[0][0].V = getV(0);
        grid[0][0].H = getH(0);
        grid[0][0].alpha = ac.angleOfAttack(ac.mass, grid[0][0].V, env.getDensity(grid[0][0].H), 0.0);
        cost[0][0] = 0.0;
        from[0][0] = 'S';

        // Обход узлов так, чтобы оба соседа-предшественника уже были посчитаны
        for (int i = 0; i <= nV; i++)
        {
            for (int j = 0; j <= nH; j++)
            {
                if (i == 0 && j == 0)
                    continue;

                TrajectoryPoint candidate;

                // Вариант 1: пришли разгоном из (i-1, j)
                if (i > 0 && cost[i - 1][j] < INF &&
                    accelerate(ac, env, grid[i - 1][j], getV(i), candidate) &&
                    costOf(candidate) < cost[i][j])
                {
                    cost[i][j] = costOf(candidate);
                    grid[i][j] = candidate;
                    from[i][j] = 'V';
                }

                // Вариант 2: пришли подъёмом из (i, j-1)
                if (j > 0 && cost[i][j - 1] < INF &&
                    climb(ac, env, grid[i][j - 1], getH(j), candidate) &&
                    costOf(candidate) < cost[i][j])
                {
                    cost[i][j] = costOf(candidate);
                    grid[i][j] = candidate;
                    from[i][j] = 'H';
                }
            }
        }

        if (cost[nV][nH] == INF)
        {
            std::cerr << "Ошибка: конечное состояние недостижимо (не хватает тяги)\n";
            return Trajectory();
        }

        return traceBack();
    }

    // Обратный ход: от конечного узла по меткам from до начального
    Trajectory traceBack()
    {
        std::vector<TrajectoryPoint> reversed;
        int i = nV, j = nH;
        while (true)
        {
            reversed.push_back(grid[i][j]);
            if (from[i][j] == 'S')
                break;
            if (from[i][j] == 'V')
                i--;
            else
                j--;
        }

        Trajectory trajectory;
        trajectory.setCriterion(criterion);
        for (int k = (int)reversed.size() - 1; k >= 0; k--)
            trajectory.addPoint(reversed[k]);
        return trajectory;
    }

    // Последовательность манёвров, например "VVHHVH..."
    std::string getManeuverSequence() const
    {
        std::string seq;
        int i = nV, j = nH;
        while (from[i][j] != 'S')
        {
            seq = from[i][j] + seq;
            if (from[i][j] == 'V')
                i--;
            else
                j--;
        }
        return seq;
    }

    void saveOptimizationInfo(const std::string& filename)
    {
        ensureParentDirectory(filename);
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return;
        }

        std::string unit = (criterion == "minTime") ? "s" : "kg";

        fout << std::fixed << std::setprecision(1);
        fout << "Dynamic programming: climb and acceleration\n";
        fout << "Criterion: " << criterion << "\n";
        fout << "Velocity: " << V0 << " -> " << Vk << " m/s, " << nV << " steps of " << (Vk - V0) / nV << " m/s\n";
        fout << "Altitude: " << H0 << " -> " << Hk << " m, " << nH << " steps of " << (Hk - H0) / nH << " m\n";
        fout << "Grid nodes: " << (nV + 1) * (nH + 1) << "\n";
        fout << "Optimal cost J = " << std::setprecision(2) << cost[nV][nH] << " " << unit << "\n";
        fout << "Maneuvers (V = accelerate, H = climb): " << getManeuverSequence() << "\n\n";

        // Таблица J(i, j): строки — высота (сверху большая), столбцы — скорость
        fout << "Cost table J(V, H), " << unit << "\n";
        fout << std::setw(8) << "H \\ V";
        for (int i = 0; i <= nV; i++)
            fout << std::setw(9) << std::setprecision(0) << getV(i);
        fout << "\n";
        for (int j = nH; j >= 0; j--)
        {
            fout << std::setw(8) << std::setprecision(0) << getH(j);
            for (int i = 0; i <= nV; i++)
            {
                if (cost[i][j] == INF)
                    fout << std::setw(9) << "-";
                else
                    fout << std::setw(9) << std::setprecision(1) << cost[i][j];
            }
            fout << "\n";
        }
        fout.close();
    }
};

// ----------------------------------- main ----------------------------------

int main()
{
    setlocale(LC_ALL, "Russian");

    // 1. Загрузка параметров из файлов (задача 9)
    Aircraft ac;
    if (!ac.loadFromFile("aircraft_params.txt"))
        return 1;

    Environment env;
    if (!env.loadAtmosphereTable("atmosphere.csv"))
        return 1;

    // 2. Расчёт траектории
    DynamicProgrammingSolver solver;   // критерий minFuel
    Trajectory optimal_trajectory = solver.computeOptimalTrajectory(ac, env);
    if (optimal_trajectory.getPoints().empty())
        return 1;

    std::cout << "Оптимальная траектория (минимум топлива):\n";
    optimal_trajectory.print();
    std::cout << "Манёвры (V — разгон, H — подъём): " << solver.getManeuverSequence() << "\n";

    // 3. Сохранение результатов в файлы (задача 10)
    optimal_trajectory.saveToCSV("results/trajectory.csv");
    optimal_trajectory.generatePlotScript("results/plot.gp");
    optimal_trajectory.saveReport("results/report.txt");
    solver.saveOptimizationInfo("results/optimization_info.txt");

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "\nВремя: " << optimal_trajectory.totalTime << " с, топливо: "
              << optimal_trajectory.getTotalFuel() << " кг, средняя скорость: "
              << optimal_trajectory.getAverageVelocity() << " м/с\n";
    std::cout << "Файлы сохранены в папку results: trajectory.csv, plot.gp, report.txt, optimization_info.txt\n";

    // Для сравнения: тот же манёвр по критерию минимума времени
    DynamicProgrammingSolver fastSolver("minTime");
    Trajectory fastest = fastSolver.computeOptimalTrajectory(ac, env);
    std::cout << "\nДля сравнения, критерий minTime: время " << fastest.totalTime << " с, топливо "
              << fastest.getTotalFuel() << " кг, манёвры " << fastSolver.getManeuverSequence() << "\n";

    return 0;
}
