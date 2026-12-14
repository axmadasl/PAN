// =============================================================
// Семинар 6. Задача 4. Обработчик Waypoints
//
//   Класс WaypointManager хранит маршрут — упорядоченный список
//   точек (ID, координаты, заданная скорость, описание),
//   читает/пишет его в текстовый файл, считает длину маршрута
//   и отслеживает, какая точка текущая, а какая следующая.
//
//   Длина маршрута — сумма длин отрезков между соседними точками:
//   d = sqrt(dx^2 + dy^2 + dz^2)
//
//   Точка считается достигнутой, если ЛА подошёл к ней ближе,
//   чем на радиус захвата (tolerance).
//
//   Формат строки файла: id,x,y,z,speed,description
//   Входной файл: waypoints.txt, сохранение: route_saved.txt
// =============================================================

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
    double x, y, z;          // м
    double speed;            // м/с, заданная скорость на участке
    std::string description;
};

std::vector<std::string> split(const std::string& line, char delimiter)
{
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string part;
    while (std::getline(ss, part, delimiter))
        parts.push_back(part);
    return parts;
}

// Перевод строки в число через поток (точка — всегда десятичный разделитель)
bool toNumber(const std::string& text, double& value)
{
    std::istringstream ss(text);
    ss >> value;
    return !ss.fail();
}

double distanceBetween(double x1, double y1, double z1, double x2, double y2, double z2)
{
    return std::sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1) + (z2 - z1) * (z2 - z1));
}

class WaypointManager
{
private:
    std::vector<Waypoint> route;
    std::string routeFile;     // откуда читаем маршрут
    std::string saveFile;      // куда сохраняем
    size_t currentIndex;       // индекс текущей (последней пройденной) точки
    double tolerance;          // радиус захвата точки, м

public:
    WaypointManager(const std::string& routeFile, const std::string& saveFile, double tolerance = 5.0)
    {
        this->routeFile = routeFile;
        this->saveFile = saveFile;
        this->tolerance = tolerance;
        currentIndex = 0;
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
        std::ofstream fout(saveFile);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << saveFile << " для записи\n";
            return false;
        }

        fout << std::fixed << std::setprecision(1);
        for (const Waypoint& w : route)
            fout << w.id << "," << w.x << "," << w.y << "," << w.z << "," << w.speed << "," << w.description << "\n";

        fout.close();
        return true;
    }

    bool loadRoute()
    {
        std::ifstream fin(routeFile);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << routeFile << "\n";
            return false;
        }

        route.clear();
        currentIndex = 0;

        std::string line;
        while (std::getline(fin, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.empty())
                continue;

            std::vector<std::string> f = split(line, ',');
            double id, x, y, z, speed;
            if (f.size() != 6 || !toNumber(f[0], id) || !toNumber(f[1], x) || !toNumber(f[2], y) ||
                !toNumber(f[3], z) || !toNumber(f[4], speed))
            {
                std::cerr << "Пропущена некорректная строка: " << line << "\n";
                continue;
            }
            addWaypoint((int)id, x, y, z, speed, f[5]);
        }

        fin.close();
        return !route.empty();
    }

    double calculateTotalDistance()
    {
        double total = 0.0;
        for (size_t i = 1; i < route.size(); i++)
        {
            total += distanceBetween(route[i - 1].x, route[i - 1].y, route[i - 1].z,
                                     route[i].x, route[i].y, route[i].z);
        }
        return total;
    }

    size_t getWaypointCount() const
    {
        return route.size();
    }

    Waypoint getCurrentWaypoint()
    {
        return route[currentIndex];
    }

    // Следующая точка маршрута. Если маршрут пройден — последняя точка
    Waypoint getNextWaypoint()
    {
        if (currentIndex + 1 < route.size())
            return route[currentIndex + 1];
        return route.back();
    }

    bool isRouteFinished() const
    {
        return currentIndex + 1 >= route.size();
    }

    // Проверка: долетел ли ЛА из точки (x, y, z) до следующей точки.
    // Если да — следующая точка становится текущей
    bool checkWaypointReached(double x, double y, double z)
    {
        if (isRouteFinished())
            return false;

        Waypoint next = getNextWaypoint();
        double d = distanceBetween(x, y, z, next.x, next.y, next.z);
        if (d <= tolerance)
        {
            currentIndex++;
            return true;
        }
        return false;
    }
};

void printWaypoint(const Waypoint& w)
{
    std::cout << w.description << " (" << w.x << ", " << w.y << ", " << w.z << ")";
}

void printState(WaypointManager& manager)
{
    std::cout << "Текущая точка: ";
    printWaypoint(manager.getCurrentWaypoint());
    std::cout << "\nСледующая точка: ";
    if (manager.isRouteFinished())
        std::cout << "нет, маршрут пройден";
    else
        printWaypoint(manager.getNextWaypoint());
    std::cout << "\n";
}

int main()
{
    setlocale(LC_ALL, "Russian");

    WaypointManager manager("waypoints.txt", "route_saved.txt", 5.0);
    if (!manager.loadRoute())
        return 1;

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Маршрут загружен: " << manager.getWaypointCount() << " точек\n";
    // В условии в примере вывода указано 273.8 м, но по координатам точек
    // каждый отрезок равен sqrt(100^2 + 50^2 + 50^2) = 122.47 м,
    // поэтому длина маршрута 2 * 122.47 = 244.9 м
    std::cout << "Общее расстояние: " << manager.calculateTotalDistance() << " метров\n";
    printState(manager);

    // Имитация полёта: позиции ЛА по ходу движения
    double positions[4][3] = {
        { 50.0, 25.0, 125.0 },    // середина пути к CheckpointA
        { 98.0, 49.0, 148.0 },    // ~3 м до CheckpointA — точка достигнута
        { 150.0, 75.0, 175.0 },
        { 200.0, 100.0, 199.0 }   // 1 м до CheckpointB
    };

    for (int i = 0; i < 4; i++)
    {
        double x = positions[i][0], y = positions[i][1], z = positions[i][2];
        std::cout << "\nПозиция ЛА (" << x << ", " << y << ", " << z << "): ";
        if (manager.checkWaypointReached(x, y, z))
        {
            std::cout << "точка достигнута\n";
            printState(manager);
        }
        else
        {
            std::cout << "в пути\n";
        }
    }

    // Добавляем точку возврата и сохраняем маршрут
    manager.addWaypoint(4, 0.0, 0.0, 100.0, 25.0, "Return");
    if (manager.saveRoute())
        std::cout << "\nМаршрут из " << manager.getWaypointCount() << " точек сохранён в route_saved.txt\n";

    return 0;
}
