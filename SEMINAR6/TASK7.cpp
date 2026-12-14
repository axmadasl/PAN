#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <clocale>

class WaypointSorter
{
private:
    struct Waypoint
    {
        int id;
        double x, y, z;
        std::string name;
        double distance;
    };
    std::vector<Waypoint> waypoints;

public:
    bool loadWaypoints(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        waypoints.clear();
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
            if (ss >> w.id >> w.x >> w.y >> w.z >> w.name)
            {
                w.distance = 0;
                waypoints.push_back(w);
            }
        }
        fin.close();
        return true;
    }

    void calculateDistances(double current_x, double current_y, double current_z)
    {
        for (int i = 0; i < waypoints.size(); i++)
        {
            double dx = waypoints[i].x - current_x;
            double dy = waypoints[i].y - current_y;
            double dz = waypoints[i].z - current_z;
            waypoints[i].distance = sqrt(dx * dx + dy * dy + dz * dz);
        }
    }

    void sortByDistance()
    {
        auto compareByDistance = [](const Waypoint& a, const Waypoint& b) {
            return a.distance < b.distance;
        };
        std::sort(waypoints.begin(), waypoints.end(), compareByDistance);
    }

    void saveSortedWaypoints(const std::string& filename)
    {
        std::ofstream fout(filename);
        fout << std::fixed << std::setprecision(1);
        for (int i = 0; i < waypoints.size(); i++)
        {
            fout << waypoints[i].id << "," << waypoints[i].x << "," << waypoints[i].y << ","
                 << waypoints[i].z << "," << waypoints[i].name << "," << waypoints[i].distance << "\n";
        }
        fout.close();
    }

    void printWaypoints()
    {
        std::cout << std::fixed << std::setprecision(1);
        for (int i = 0; i < waypoints.size(); i++)
        {
            std::cout << waypoints[i].id << ". " << waypoints[i].name << " - "
                      << waypoints[i].distance << " м\n";
        }
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    WaypointSorter sorter;
    if (!sorter.loadWaypoints("waypoints_task7.txt"))
        return 1;

    sorter.calculateDistances(800, 600, 1800);
    std::cout << "Текущая позиция ЛА: x=800, y=600, z=1800\n\n";

    std::cout << "До сортировки:\n";
    sorter.printWaypoints();

    sorter.sortByDistance();
    std::cout << "\nПосле сортировки:\n";
    sorter.printWaypoints();

    sorter.saveSortedWaypoints("sorted_waypoints.txt");
    std::cout << "\nРезультат записан в sorted_waypoints.txt\n";

    return 0;
}
