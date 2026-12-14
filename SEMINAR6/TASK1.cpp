#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>
#include <clocale>

struct Point
{
    double x;
    double y;
    double z;
    double speed;
    double time;
};

class TrajectoryLogger
{
private:
    std::string filename;
    std::vector<Point> points;

public:
    TrajectoryLogger(const std::string& filename)
    {
        this->filename = filename;
    }

    void addPoint(double x, double y, double z, double speed, double time)
    {
        Point p;
        p.x = x;
        p.y = y;
        p.z = z;
        p.speed = speed;
        p.time = time;
        points.push_back(p);
    }

    bool saveToCSV()
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        fout << std::fixed << std::setprecision(1);
        fout << "time,x,y,z,speed\n";
        for (int i = 0; i < points.size(); i++)
        {
            fout << points[i].time << "," << points[i].x << "," << points[i].y << ","
                 << points[i].z << "," << points[i].speed << "\n";
        }

        fout.close();
        return true;
    }

    bool loadFromCSV()
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        points.clear();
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
            Point p;
            if (ss >> p.time >> p.x >> p.y >> p.z >> p.speed)
                points.push_back(p);
        }

        fin.close();
        return true;
    }

    double calculateTotalDistance()
    {
        double total = 0;
        for (int i = 1; i < points.size(); i++)
        {
            double dx = points[i].x - points[i - 1].x;
            double dy = points[i].y - points[i - 1].y;
            double dz = points[i].z - points[i - 1].z;
            total += sqrt(dx * dx + dy * dy + dz * dz);
        }
        return total;
    }

    double findMaxSpeed()
    {
        double maxSpeed = 0;
        for (int i = 0; i < points.size(); i++)
        {
            if (points[i].speed > maxSpeed)
                maxSpeed = points[i].speed;
        }
        return maxSpeed;
    }

    void printStatistics()
    {
        std::cout << "Количество точек: " << points.size() << "\n";
        if (points.size() == 0)
            return;

        double flightTime = points[points.size() - 1].time - points[0].time;

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Время полета: " << flightTime << " с\n";
        std::cout << "Пройденный путь: " << calculateTotalDistance() << " м\n";
        std::cout << "Максимальная скорость: " << findMaxSpeed() << " м/с\n";
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    TrajectoryLogger logger("trajectory.csv");
    logger.addPoint(10.5, 20.3, 100.0, 25.0, 0.0);
    logger.addPoint(15.2, 25.1, 105.0, 27.5, 1.5);
    logger.addPoint(20.8, 30.7, 110.0, 30.0, 3.0);

    if (logger.saveToCSV())
        std::cout << "Траектория записана в trajectory.csv\n\n";

    TrajectoryLogger reader("trajectory.csv");
    if (reader.loadFromCSV())
        reader.printStatistics();

    return 0;
}
