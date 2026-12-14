#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>
#include <clocale>

struct Waypoint
{
    int id;
    double x, y, z;
    double speed;
    std::string description;
};

double getDistance(double x1, double y1, double z1, double x2, double y2, double z2)
{
    return sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1) + (z2 - z1) * (z2 - z1));
}

class WaypointManager
{
private:
    std::vector<Waypoint> route;
    std::string filename;
    int currentIndex;
    double radius;

public:
    WaypointManager(const std::string& filename)
    {
        this->filename = filename;
        currentIndex = 0;
        radius = 5.0;
    }

    void addWaypoint(int id, double x, double y, double z, double speed, const std::string& desc)
    {
        Waypoint w;
        w.id = id;
        w.x = x;
        w.y = y;
        w.z = z;
        w.speed = speed;
        w.description = desc;
        route.push_back(w);
    }

    bool saveRoute()
    {
        std::ofstream fout("route_saved.txt");
        if (!fout.is_open())
            return false;

        fout << std::fixed << std::setprecision(1);
        for (int i = 0; i < route.size(); i++)
        {
            fout << route[i].id << "," << route[i].x << "," << route[i].y << "," << route[i].z << ","
                 << route[i].speed << "," << route[i].description << "\n";
        }
        fout.close();
        return true;
    }

    bool loadRoute()
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        route.clear();
        std::string line;
        while (std::getline(fin, line))
        {
            for (int i = 0; i < line.size(); i++)
            {
                if (line[i] == ',')
                    line[i] = ' ';
            }

            std::stringstream ss(line);
            Waypoint w;
            if (ss >> w.id >> w.x >> w.y >> w.z >> w.speed >> w.description)
                route.push_back(w);
        }
        fin.close();
        return true;
    }

    double calculateTotalDistance()
    {
        double total = 0;
        for (int i = 1; i < route.size(); i++)
            total += getDistance(route[i - 1].x, route[i - 1].y, route[i - 1].z, route[i].x, route[i].y, route[i].z);
        return total;
    }

    int getCount()
    {
        return route.size();
    }

    Waypoint getCurrentWaypoint()
    {
        return route[currentIndex];
    }

    Waypoint getNextWaypoint()
    {
        if (currentIndex + 1 < route.size())
            return route[currentIndex + 1];
        return route[currentIndex];
    }

    bool checkWaypointReached(double x, double y, double z)
    {
        if (currentIndex + 1 >= route.size())
            return false;

        Waypoint next = getNextWaypoint();
        if (getDistance(x, y, z, next.x, next.y, next.z) <= radius)
        {
            currentIndex++;
            return true;
        }
        return false;
    }
};

void printPoint(Waypoint w)
{
    std::cout << w.description << " (" << w.x << ", " << w.y << ", " << w.z << ")\n";
}

int main()
{
    setlocale(LC_ALL, "Russian");

    WaypointManager manager("waypoints.txt");
    if (!manager.loadRoute())
        return 1;

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Маршрут загружен: " << manager.getCount() << " точек\n";
    std::cout << "Общее расстояние: " << manager.calculateTotalDistance() << " метров\n";
    std::cout << "Текущая точка: ";
    printPoint(manager.getCurrentWaypoint());
    std::cout << "Следующая точка: ";
    printPoint(manager.getNextWaypoint());

    std::cout << "\nЛА в точке (98.0, 49.0, 148.0)\n";
    if (manager.checkWaypointReached(98.0, 49.0, 148.0))
    {
        std::cout << "Точка достигнута\n";
        std::cout << "Текущая точка: ";
        printPoint(manager.getCurrentWaypoint());
        std::cout << "Следующая точка: ";
        printPoint(manager.getNextWaypoint());
    }

    manager.addWaypoint(4, 0.0, 0.0, 100.0, 25.0, "Return");
    if (manager.saveRoute())
        std::cout << "\nМаршрут сохранен в route_saved.txt\n";

    return 0;
}
