#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>
#include <clocale>

const double g = 9.81;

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
        return count == 6;
    }

    double getThrust(double rho)
    {
        return P * rho / 1.225;
    }

    double getDrag(double V, double rho)
    {
        return Cx * rho * V * V / 2 * S;
    }

    double getFuel(double thrust, double dt)
    {
        return Cp * thrust * dt / 3600;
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

struct TrajectoryPoint
{
    double time;
    double V;
    double H;
    double x;
    double fuel;
};

class Trajectory
{
public:
    std::vector<TrajectoryPoint> points;
    double totalTime;

    Trajectory()
    {
        totalTime = 0;
    }

    void addPoint(TrajectoryPoint p)
    {
        points.push_back(p);
        totalTime = p.time;
    }

    bool saveToCSV(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        fout << "time,velocity,altitude,distance,fuel\n";
        for (int i = 0; i < points.size(); i++)
        {
            fout << std::fixed << std::setprecision(1) << points[i].time << "," << points[i].V << ","
                 << points[i].H << "," << points[i].x << "," << std::setprecision(2) << points[i].fuel << "\n";
        }
        fout.close();
        return true;
    }

    void generatePlotScript(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return;
        }

        fout << "set datafile separator ','\n";
        fout << "set terminal pngcairo size 1000,700\n";
        fout << "set output 'trajectory.png'\n";
        fout << "set title 'H(V)'\n";
        fout << "set xlabel 'V, m/s'\n";
        fout << "set ylabel 'H, m'\n";
        fout << "set grid\n";
        fout << "plot 'trajectory.csv' using 2:3 skip 1 with linespoints title 'H(V)'\n";
        fout.close();
    }

    void saveReport(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return;
        }

        TrajectoryPoint last = points[points.size() - 1];
        fout << std::fixed << std::setprecision(1);
        fout << "Total flight time: " << totalTime << " s\n";
        fout << "Total fuel consumed: " << last.fuel << " kg\n";
        fout << "Average velocity: " << last.x / totalTime << " m/s\n";
        fout.close();
    }

    void print()
    {
        std::cout << "t, с\tV, м/с\tH, м\tx, м\tтопливо, кг\n";
        for (int i = 0; i < points.size(); i++)
        {
            std::cout << std::fixed << std::setprecision(1) << points[i].time << "\t" << points[i].V << "\t"
                      << points[i].H << "\t" << points[i].x << "\t" << std::setprecision(2) << points[i].fuel << "\n";
        }
    }
};

class DynamicProgrammingSolver
{
private:
    std::string criterion;
    double V0, Vk, H0, Hk;
    int n;
    std::vector<std::vector<TrajectoryPoint>> grid;
    std::vector<std::vector<double>> cost;
    std::vector<std::vector<int>> from;

    double getCost(TrajectoryPoint p)
    {
        if (criterion == "minTime")
            return p.time;
        return p.fuel;
    }

    bool accelerate(Aircraft& ac, Environment& env, TrajectoryPoint a, double V2, TrajectoryPoint& b)
    {
        double rho = env.getDensity(a.H);
        double Vm = (a.V + V2) / 2;
        double thrust = ac.getThrust(rho);
        double acc = (thrust * g - ac.getDrag(Vm, rho)) / ac.mass;
        if (acc <= 0)
            return false;

        double dt = (V2 - a.V) / acc;
        b = a;
        b.V = V2;
        b.time = a.time + dt;
        b.x = a.x + Vm * dt;
        b.fuel = a.fuel + ac.getFuel(thrust, dt);
        return true;
    }

    bool climb(Aircraft& ac, Environment& env, TrajectoryPoint a, double H2, TrajectoryPoint& b)
    {
        double rho = env.getDensity((a.H + H2) / 2);
        double thrust = ac.getThrust(rho);
        double sinTheta = (thrust * g - ac.getDrag(a.V, rho)) / (ac.mass * g);
        if (sinTheta <= 0)
            return false;
        if (sinTheta > 1)
            sinTheta = 1;

        double dt = (H2 - a.H) / (a.V * sinTheta);
        double cosTheta = sqrt(1 - sinTheta * sinTheta);
        b = a;
        b.H = H2;
        b.time = a.time + dt;
        b.x = a.x + a.V * cosTheta * dt;
        b.fuel = a.fuel + ac.getFuel(thrust, dt);
        return true;
    }

public:
    DynamicProgrammingSolver(std::string criterion = "minFuel")
    {
        this->criterion = criterion;
        V0 = 200;
        Vk = 300;
        H0 = 1000;
        Hk = 6000;
        n = 10;
    }

    Trajectory computeOptimalTrajectory(Aircraft& ac, Environment& env)
    {
        double dV = (Vk - V0) / n;
        double dH = (Hk - H0) / n;

        grid.assign(n + 1, std::vector<TrajectoryPoint>(n + 1));
        cost.assign(n + 1, std::vector<double>(n + 1, 1e9));
        from.assign(n + 1, std::vector<int>(n + 1, 0));

        TrajectoryPoint start;
        start.time = 0;
        start.V = V0;
        start.H = H0;
        start.x = 0;
        start.fuel = 0;
        grid[0][0] = start;
        cost[0][0] = 0;

        for (int i = 0; i <= n; i++)
        {
            for (int j = 0; j <= n; j++)
            {
                if (i == 0 && j == 0)
                    continue;

                TrajectoryPoint p;
                if (i > 0 && cost[i - 1][j] < 1e9 && accelerate(ac, env, grid[i - 1][j], V0 + i * dV, p))
                {
                    if (getCost(p) < cost[i][j])
                    {
                        cost[i][j] = getCost(p);
                        grid[i][j] = p;
                        from[i][j] = 1;
                    }
                }
                if (j > 0 && cost[i][j - 1] < 1e9 && climb(ac, env, grid[i][j - 1], H0 + j * dH, p))
                {
                    if (getCost(p) < cost[i][j])
                    {
                        cost[i][j] = getCost(p);
                        grid[i][j] = p;
                        from[i][j] = 2;
                    }
                }
            }
        }

        return traceBack();
    }

    Trajectory traceBack()
    {
        std::vector<TrajectoryPoint> path;
        int i = n;
        int j = n;
        path.push_back(grid[i][j]);
        while (i > 0 || j > 0)
        {
            if (from[i][j] == 1)
                i--;
            else
                j--;
            path.push_back(grid[i][j]);
        }

        Trajectory result;
        for (int k = path.size() - 1; k >= 0; k--)
            result.addPoint(path[k]);
        return result;
    }

    void saveOptimizationInfo(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return;
        }

        fout << std::fixed << std::setprecision(1);
        fout << "Criterion: " << criterion << "\n";
        fout << "V: " << V0 << " -> " << Vk << " m/s, H: " << H0 << " -> " << Hk << " m, steps: " << n << "\n";
        fout << "Optimal value: " << cost[n][n] << "\n\n";

        fout << "H\\V";
        for (int i = 0; i <= n; i++)
            fout << "\t" << V0 + i * (Vk - V0) / n;
        fout << "\n";

        for (int j = n; j >= 0; j--)
        {
            fout << H0 + j * (Hk - H0) / n;
            for (int i = 0; i <= n; i++)
                fout << "\t" << cost[i][j];
            fout << "\n";
        }
        fout.close();
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    Aircraft ac;
    if (!ac.loadFromFile("aircraft_params.txt"))
        return 1;

    Environment env;
    if (!env.loadAtmosphereTable("atmosphere.csv"))
        return 1;

    DynamicProgrammingSolver solver;
    Trajectory optimal_trajectory = solver.computeOptimalTrajectory(ac, env);
    optimal_trajectory.print();

    optimal_trajectory.saveToCSV("results/trajectory.csv");
    optimal_trajectory.generatePlotScript("results/plot.gp");
    optimal_trajectory.saveReport("results/report.txt");
    solver.saveOptimizationInfo("results/optimization_info.txt");

    std::cout << "\nРезультаты записаны в папку results\n";

    return 0;
}
