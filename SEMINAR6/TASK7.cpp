// =============================================================
// Семинар 6. Задача 7. Сортировка waypoints по расстоянию
//
//   Класс WaypointSorter читает точки маршрута, считает расстояние
//   от текущей позиции ЛА до каждой точки
//       d = sqrt((x - x0)^2 + (y - y0)^2 + (z - z0)^2)
//   и сортирует точки от ближней к дальней с помощью std::sort
//   и лямбды-компаратора compareByDistance.
//
//   Формат строки файла: id,x,y,z,name
//   Вход:  waypoints_task7.txt (так назван, чтобы не путать
//          с waypoints.txt из задачи 4 — у них разный формат)
//   Выход: sorted_waypoints.txt
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>  // std::sort
#include <cmath>
#include <iomanip>
#include <clocale>

// Перевод строки в число через поток (точка — всегда десятичный разделитель)
bool toNumber(const std::string& text, double& value)
{
    std::istringstream ss(text);
    ss >> value;
    return !ss.fail();
}

class WaypointSorter
{
private:
    struct Waypoint
    {
        int id;
        double x, y, z;
        std::string name;
        double distance;   // до текущей позиции ЛА, м
    };
    std::vector<Waypoint> waypoints;

public:
    bool loadWaypoints(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return false;
        }

        waypoints.clear();
        std::string line;
        while (std::getline(fin, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.empty())
                continue;

            std::vector<std::string> f;
            std::stringstream ss(line);
            std::string field;
            while (std::getline(ss, field, ','))
                f.push_back(field);

            Waypoint w;
            double id;
            if (f.size() != 5 || !toNumber(f[0], id) || !toNumber(f[1], w.x) ||
                !toNumber(f[2], w.y) || !toNumber(f[3], w.z))
            {
                std::cerr << "Пропущена некорректная строка: " << line << "\n";
                continue;
            }
            w.id = (int)id;
            w.name = f[4];
            w.distance = 0.0;
            waypoints.push_back(w);
        }

        fin.close();
        return !waypoints.empty();
    }

    void calculateDistances(double current_x, double current_y, double current_z)
    {
        for (Waypoint& w : waypoints)
        {
            double dx = w.x - current_x;
            double dy = w.y - current_y;
            double dz = w.z - current_z;
            w.distance = std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    }

    void sortByDistance()
    {
        auto compareByDistance = [](const Waypoint& a, const Waypoint& b)
        {
            return a.distance < b.distance;
        };
        std::sort(waypoints.begin(), waypoints.end(), compareByDistance);
    }

    void saveSortedWaypoints(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << " для записи\n";
            return;
        }

        fout << std::fixed << std::setprecision(1);
        fout << "id,x,y,z,name,distance\n";
        for (const Waypoint& w : waypoints)
            fout << w.id << "," << w.x << "," << w.y << "," << w.z << "," << w.name << "," << w.distance << "\n";

        fout.close();
    }

    void printWaypoints() const
    {
        std::cout << std::fixed << std::setprecision(1);
        for (const Waypoint& w : waypoints)
        {
            std::cout << "  " << w.id << ". " << std::left << std::setw(12) << w.name << std::right
                      << " (" << w.x << ", " << w.y << ", " << w.z << ")  расстояние: "
                      << w.distance << " м\n";
        }
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    const double x0 = 800.0, y0 = 600.0, z0 = 1800.0;  // текущая позиция ЛА

    WaypointSorter sorter;
    if (!sorter.loadWaypoints("waypoints_task7.txt"))
        return 1;

    sorter.calculateDistances(x0, y0, z0);
    std::cout << "Текущая позиция ЛА: x=" << x0 << ", y=" << y0 << ", z=" << z0 << "\n\n";

    std::cout << "Точки в порядке из файла:\n";
    sorter.printWaypoints();

    sorter.sortByDistance();
    std::cout << "\nТочки по возрастанию расстояния:\n";
    sorter.printWaypoints();

    sorter.saveSortedWaypoints("sorted_waypoints.txt");
    std::cout << "\nРезультат сохранён в sorted_waypoints.txt\n";

    return 0;
}
