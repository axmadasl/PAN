// =============================================================
// Семинар 6. Задача 1. Система записи траектории движения
//
//   Класс TrajectoryLogger хранит точки траектории БПЛА
//   (координаты x, y, z, скорость и время), сохраняет их в CSV
//   и умеет загружать обратно.
//
//   Пройденный путь — сумма длин отрезков между соседними точками:
//   d = sqrt(dx^2 + dy^2 + dz^2)
//
//   Файл: trajectory.csv (создаётся рядом с программой)
// =============================================================

#include <iostream>   // std::cout, std::cerr
#include <fstream>    // std::ofstream, std::ifstream
#include <sstream>    // std::stringstream — разбор строки CSV
#include <string>
#include <vector>
#include <cmath>      // std::sqrt
#include <iomanip>    // std::fixed, std::setprecision
#include <clocale>    // setlocale — кириллица в консоли Windows

// Одна точка траектории
struct TrajectoryPoint
{
    double x;       // м
    double y;       // м
    double z;       // м (высота)
    double speed;   // м/с
    double time;    // с
};

class TrajectoryLogger
{
private:
    std::string filename;
    std::vector<TrajectoryPoint> points;

public:
    TrajectoryLogger(const std::string& filename)
    {
        this->filename = filename;
    }

    void addPoint(double x, double y, double z, double speed, double time)
    {
        TrajectoryPoint p;
        p.x = x;
        p.y = y;
        p.z = z;
        p.speed = speed;
        p.time = time;
        points.push_back(p);
    }

    // Запись всех точек в CSV: заголовок + одна строка на точку
    bool saveToCSV()
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть файл " << filename << " для записи\n";
            return false;
        }

        fout << std::fixed << std::setprecision(1);
        fout << "time,x,y,z,speed\n";
        for (const TrajectoryPoint& p : points)
        {
            fout << p.time << "," << p.x << "," << p.y << "," << p.z << "," << p.speed << "\n";
        }

        fout.close();
        return true;
    }

    // Чтение точек из CSV. Старые точки в памяти заменяются прочитанными
    bool loadFromCSV()
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть файл " << filename << " для чтения\n";
            return false;
        }

        points.clear();

        std::string line;
        std::getline(fin, line); // пропускаем заголовок time,x,y,z,speed

        while (std::getline(fin, line))
        {
            if (line.empty())
                continue;

            std::stringstream ss(line);
            TrajectoryPoint p;
            char comma; // сюда читаются запятые-разделители

            if (ss >> p.time >> comma >> p.x >> comma >> p.y >> comma >> p.z >> comma >> p.speed)
                points.push_back(p);
            else
                std::cerr << "Пропущена некорректная строка: " << line << "\n";
        }

        fin.close();
        return true;
    }

    // Суммарная длина ломаной, соединяющей точки по порядку
    double calculateTotalDistance()
    {
        double total = 0.0;
        for (size_t i = 1; i < points.size(); i++)
        {
            double dx = points[i].x - points[i - 1].x;
            double dy = points[i].y - points[i - 1].y;
            double dz = points[i].z - points[i - 1].z;
            total += std::sqrt(dx * dx + dy * dy + dz * dz);
        }
        return total;
    }

    double findMaxSpeed()
    {
        if (points.empty())
            return 0.0;

        double maxSpeed = points[0].speed;
        for (const TrajectoryPoint& p : points)
        {
            if (p.speed > maxSpeed)
                maxSpeed = p.speed;
        }
        return maxSpeed;
    }

    void printStatistics()
    {
        std::cout << "Статистика траектории (" << filename << "):\n";
        std::cout << "  Количество точек: " << points.size() << "\n";

        if (points.empty())
            return;

        double duration = points.back().time - points.front().time;
        double distance = calculateTotalDistance();

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  Время полёта: " << duration << " с\n";
        std::cout << "  Пройденный путь: " << distance << " м\n";
        std::cout << "  Максимальная скорость: " << findMaxSpeed() << " м/с\n";
        if (duration > 0)
            std::cout << "  Средняя путевая скорость: " << distance / duration << " м/с\n";
    }
};

// Вывод содержимого текстового файла на экран
void printFile(const std::string& filename)
{
    std::ifstream fin(filename);
    std::string line;
    while (std::getline(fin, line))
        std::cout << line << "\n";
}

int main()
{
    setlocale(LC_ALL, "Russian");

    // 1. Запись траектории
    TrajectoryLogger logger("trajectory.csv");
    logger.addPoint(10.5, 20.3, 100.0, 25.0, 0.0);
    logger.addPoint(15.2, 25.1, 105.0, 27.5, 1.5);
    logger.addPoint(20.8, 30.7, 110.0, 30.0, 3.0);

    if (!logger.saveToCSV())
        return 1;

    std::cout << "Содержимое trajectory.csv:\n";
    printFile("trajectory.csv");
    std::cout << "\n";

    // 2. Чтение траектории из файла новым объектом и статистика
    TrajectoryLogger reader("trajectory.csv");
    if (!reader.loadFromCSV())
        return 1;

    reader.printStatistics();

    return 0;
}
