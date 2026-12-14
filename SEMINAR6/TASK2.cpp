// =============================================================
// Семинар 6. Задача 2. Менеджер целей наведения
//
//   Класс TargetManager хранит список целей (ID, имя, координаты,
//   приоритет, дальность), читает их из текстового файла,
//   добавляет/удаляет цели, отбирает приоритетные и сортирует
//   по дальности.
//
//   Формат строки файла: id,name,x,y,z,priority,distance
//   Входной файл:  targets.txt
//   Выходной файл: targets_saved.txt (входной не перезаписываем,
//                  чтобы программу можно было запускать повторно)
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>  // std::sort, std::remove_if
#include <iomanip>
#include <clocale>

struct Target
{
    int id;
    std::string name;
    double x, y, z;     // м
    double priority;    // 0..1
    double distance;    // м
};

// Разбиение строки по разделителю: "1,Name1,100.5" -> {"1", "Name1", "100.5"}
std::vector<std::string> split(const std::string& line, char delimiter)
{
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string part;
    while (std::getline(ss, part, delimiter))
        parts.push_back(part);
    return parts;
}

// Перевод строки в число через поток. Поток всегда понимает точку
// как десятичный разделитель, даже после setlocale(LC_ALL, "Russian")
// (std::stod/atof в русской локали ждут запятую и ошибаются)
bool toNumber(const std::string& text, double& value)
{
    std::istringstream ss(text);
    ss >> value;
    return !ss.fail();
}

class TargetManager
{
private:
    std::vector<Target> targets;
    std::string inputFile;
    std::string outputFile;

    void printTarget(const Target& t) const
    {
        std::cout << "ID: " << t.id << ", " << t.name
                  << ", Position: (" << t.x << ", " << t.y << ", " << t.z << ")"
                  << ", Priority: " << t.priority
                  << ", Distance: " << t.distance << "\n";
    }

public:
    TargetManager(const std::string& inputFile, const std::string& outputFile)
    {
        this->inputFile = inputFile;
        this->outputFile = outputFile;
    }

    void addTarget(int id, const std::string& name, double x, double y, double z,
                   double priority, double distance)
    {
        // ID должен быть уникальным
        for (const Target& t : targets)
        {
            if (t.id == id)
            {
                std::cout << "Цель с ID " << id << " уже есть, не добавлена\n";
                return;
            }
        }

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
        // remove_if с лямбдой сдвигает удаляемые элементы в конец, erase их стирает
        auto it = std::remove_if(targets.begin(), targets.end(),
            [target_id](const Target& t) { return t.id == target_id; });

        if (it == targets.end())
            return false; // такой цели не было

        targets.erase(it, targets.end());
        return true;
    }

    void saveTargetsToFile()
    {
        std::ofstream fout(outputFile);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << outputFile << " для записи\n";
            return;
        }

        fout << std::fixed << std::setprecision(1);
        for (const Target& t : targets)
        {
            fout << t.id << "," << t.name << "," << t.x << "," << t.y << "," << t.z << ","
                 << t.priority << "," << t.distance << "\n";
        }
        fout.close();
        std::cout << "Цели сохранены в файл " << outputFile << "\n";
    }

    void loadTargetsFromFile()
    {
        std::ifstream fin(inputFile);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << inputFile << "\n";
            return;
        }

        targets.clear();
        std::string line;
        while (std::getline(fin, line))
        {
            if (!line.empty() && line.back() == '\r') // файл мог быть сохранён в Windows
                line.pop_back();
            if (line.empty())
                continue;

            std::vector<std::string> f = split(line, ',');
            double id, x, y, z, priority, distance;
            if (f.size() != 7 || !toNumber(f[0], id) || !toNumber(f[2], x) || !toNumber(f[3], y) ||
                !toNumber(f[4], z) || !toNumber(f[5], priority) || !toNumber(f[6], distance))
            {
                std::cerr << "Пропущена некорректная строка: " << line << "\n";
                continue;
            }
            addTarget((int)id, f[1], x, y, z, priority, distance);
        }
        fin.close();
    }

    // Цели с приоритетом не ниже заданного
    std::vector<Target> getHighPriorityTargets(double min_priority)
    {
        std::vector<Target> result;
        for (const Target& t : targets)
        {
            if (t.priority >= min_priority)
                result.push_back(t);
        }
        return result;
    }

    // Сортировка по возрастанию дальности: ближние цели — первыми
    void sortByDistance()
    {
        std::sort(targets.begin(), targets.end(),
            [](const Target& a, const Target& b) { return a.distance < b.distance; });
    }

    void printTargets() const
    {
        std::cout << std::fixed << std::setprecision(1);
        for (const Target& t : targets)
            printTarget(t);
    }

    void printTargets(const std::vector<Target>& list) const
    {
        std::cout << std::fixed << std::setprecision(1);
        for (const Target& t : list)
            printTarget(t);
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    TargetManager manager("targets.txt", "targets_saved.txt");

    // 1. Загрузка целей из файла и добавление новой цели
    manager.loadTargetsFromFile();
    manager.addTarget(4, "Name4", 200.0, 100.0, 20.0, 0.7, 1800.0);

    std::cout << "Цели в системе:\n";
    manager.printTargets();
    manager.saveTargetsToFile();

    // 2. Приоритетные цели
    std::cout << "\nЦели с приоритетом >= 0.75:\n";
    manager.printTargets(manager.getHighPriorityTargets(0.75));

    // 3. Сортировка по дальности
    manager.sortByDistance();
    std::cout << "\nЦели по возрастанию дальности:\n";
    manager.printTargets();

    // 4. Удаление цели
    std::cout << "\nУдаление цели ID 3: " << (manager.removeTarget(3) ? "удалена" : "не найдена") << "\n";
    std::cout << "Удаление цели ID 10: " << (manager.removeTarget(10) ? "удалена" : "не найдена") << "\n";
    std::cout << "Цели в системе:\n";
    manager.printTargets();

    return 0;
}
