#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <clocale>

double toDouble(const std::string& s)
{
    std::stringstream ss(s);
    double value = 0;
    ss >> value;
    return value;
}

class TelemetryFilter
{
private:
    std::vector<std::vector<std::string>> data;
    std::string header;
    int loaded;
    int removed;

public:
    TelemetryFilter()
    {
        loaded = 0;
        removed = 0;
    }

    bool loadFromCSV(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        data.clear();
        std::getline(fin, header);

        std::string line;
        while (std::getline(fin, line))
        {
            if (line.empty())
                continue;

            std::vector<std::string> row;
            std::stringstream ss(line);
            std::string value;
            while (std::getline(ss, value, ','))
                row.push_back(value);

            data.push_back(row);
        }

        fin.close();
        loaded = data.size();
        return true;
    }

    void filterData()
    {
        auto isValidAltitude = [](double alt) { return alt >= 0 && alt <= 20000; };
        auto isValidSpeed = [](double speed) { return speed >= 0 && speed <= 500; };

        std::vector<std::vector<std::string>> result;
        for (int i = 0; i < data.size(); i++)
        {
            double altitude = toDouble(data[i][1]);
            double speed = toDouble(data[i][2]);

            if (!isValidAltitude(altitude))
            {
                std::cout << "Удалена запись time=" << data[i][0] << ": неверная высота " << altitude << "\n";
                removed++;
            }
            else if (!isValidSpeed(speed))
            {
                std::cout << "Удалена запись time=" << data[i][0] << ": неверная скорость " << speed << "\n";
                removed++;
            }
            else
            {
                result.push_back(data[i]);
            }
        }
        data = result;
    }

    bool saveToCSV(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
            return false;

        fout << header << "\n";
        for (int i = 0; i < data.size(); i++)
        {
            for (int j = 0; j < data[i].size(); j++)
            {
                fout << data[i][j];
                if (j < data[i].size() - 1)
                    fout << ",";
            }
            fout << "\n";
        }
        fout.close();
        return true;
    }

    void printFilteredStats()
    {
        std::cout << "\nЗагружено записей: " << loaded << "\n";
        std::cout << "Удалено: " << removed << "\n";
        std::cout << "Осталось: " << data.size() << "\n";
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    TelemetryFilter filter;
    if (!filter.loadFromCSV("telemetry.csv"))
        return 1;

    filter.filterData();
    filter.printFilteredStats();

    if (filter.saveToCSV("telemetry_filtered.csv"))
        std::cout << "Результат записан в telemetry_filtered.csv\n";

    return 0;
}
