#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <clocale>

struct Target
{
    int id;
    std::string name;
    double x, y, z;
    double priority;
    double distance;
};

bool compareByDistance(const Target& a, const Target& b)
{
    return a.distance < b.distance;
}

class TargetManager
{
private:
    std::vector<Target> targets;
    std::string inputFile;
    std::string outputFile;

public:
    TargetManager(const std::string& inputFile, const std::string& outputFile)
    {
        this->inputFile = inputFile;
        this->outputFile = outputFile;
    }

    void addTarget(int id, const std::string& name, double x, double y, double z,
                   double priority, double distance)
    {
        Target t;
        t.id = id;
        t.name = name;
        t.x = x;
        t.y = y;
        t.z = z;
        t.priority = priority;
        t.distance = distance;
        targets.push_back(t);
    }

    bool removeTarget(int target_id)
    {
        for (int i = 0; i < targets.size(); i++)
        {
            if (targets[i].id == target_id)
            {
                targets.erase(targets.begin() + i);
                return true;
            }
        }
        return false;
    }

    void saveTargetsToFile()
    {
        std::ofstream fout(outputFile);
        if (!fout.is_open())
        {
            std::cout << "Ошибка открытия файла " << outputFile << "\n";
            return;
        }

        fout << std::fixed << std::setprecision(1);
        for (int i = 0; i < targets.size(); i++)
        {
            fout << targets[i].id << "," << targets[i].name << "," << targets[i].x << ","
                 << targets[i].y << "," << targets[i].z << "," << targets[i].priority << ","
                 << targets[i].distance << "\n";
        }
        fout.close();
    }

    void loadTargetsFromFile()
    {
        std::ifstream fin(inputFile);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << inputFile << "\n";
            return;
        }

        targets.clear();
        std::string line;
        while (std::getline(fin, line))
        {
            for (int i = 0; i < line.size(); i++)
            {
                if (line[i] == ',')
                    line[i] = ' ';
            }

            std::stringstream ss(line);
            Target t;
            if (ss >> t.id >> t.name >> t.x >> t.y >> t.z >> t.priority >> t.distance)
                targets.push_back(t);
        }
        fin.close();
    }

    std::vector<Target> getHighPriorityTargets(double min_priority)
    {
        std::vector<Target> result;
        for (int i = 0; i < targets.size(); i++)
        {
            if (targets[i].priority >= min_priority)
                result.push_back(targets[i]);
        }
        return result;
    }

    void sortByDistance()
    {
        std::sort(targets.begin(), targets.end(), compareByDistance);
    }

    void printTargets()
    {
        printList(targets);
    }

    void printList(const std::vector<Target>& list)
    {
        std::cout << std::fixed << std::setprecision(1);
        for (int i = 0; i < list.size(); i++)
        {
            std::cout << "ID: " << list[i].id << ", " << list[i].name
                      << ", Position: (" << list[i].x << ", " << list[i].y << ", " << list[i].z << ")"
                      << ", Priority: " << list[i].priority
                      << ", Distance: " << list[i].distance << "\n";
        }
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    TargetManager manager("targets.txt", "targets_saved.txt");
    manager.loadTargetsFromFile();
    manager.addTarget(4, "Name4", 200.0, 100.0, 20.0, 0.7, 1800.0);

    std::cout << "Цели в системе:\n";
    manager.printTargets();
    manager.saveTargetsToFile();

    std::cout << "\nЦели с приоритетом >= 0.75:\n";
    manager.printList(manager.getHighPriorityTargets(0.75));

    manager.sortByDistance();
    std::cout << "\nЦели по дальности:\n";
    manager.printTargets();

    manager.removeTarget(3);
    std::cout << "\nПосле удаления цели 3:\n";
    manager.printTargets();

    return 0;
}
