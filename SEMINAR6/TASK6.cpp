// =============================================================
// Семинар 6. Задача 6. Фильтрация данных телеметрии
//
//   Класс TelemetryFilter читает CSV с телеметрией ЛА, удаляет
//   записи с физически невозможными значениями и сохраняет
//   очищенные данные в новый CSV.
//
//   Критерии корректности заданы лямбда-функциями:
//     высота   0 <= altitude <= 20000 м
//     скорость 0 <= speed    <= 500 м/с
//
//   Вход:  telemetry.csv
//   Выход: telemetry_filtered.csv
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <clocale>

// Перевод строки в число через поток (точка — всегда десятичный разделитель)
bool toNumber(const std::string& text, double& value)
{
    std::istringstream ss(text);
    ss >> value;
    return !ss.fail();
}

// Удаление пробелов, '\r' и комментария "// ..." в конце строки
std::string cleanLine(std::string line)
{
    size_t comment = line.find("//");
    if (comment != std::string::npos)
        line = line.substr(0, comment);

    while (!line.empty() && (line.back() == ' ' || line.back() == '\t' || line.back() == '\r'))
        line.pop_back();
    return line;
}

class TelemetryFilter
{
private:
    std::vector<std::vector<std::string>> data;   // строки таблицы, каждая — вектор полей
    std::vector<std::string> header;              // имена столбцов
    std::vector<std::string> removedInfo;         // почему удалены записи
    size_t loadedCount = 0;

    std::vector<std::string> split(const std::string& line) const
    {
        std::vector<std::string> fields;
        std::stringstream ss(line);
        std::string field;
        while (std::getline(ss, field, ','))
            fields.push_back(field);
        return fields;
    }

    // Номер столбца по имени, -1 — если нет
    int columnIndex(const std::string& name) const
    {
        for (size_t i = 0; i < header.size(); i++)
        {
            if (header[i] == name)
                return (int)i;
        }
        return -1;
    }

public:
    bool loadFromCSV(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return false;
        }

        data.clear();
        removedInfo.clear();

        std::string line;
        std::getline(fin, line);
        header = split(cleanLine(line));

        while (std::getline(fin, line))
        {
            line = cleanLine(line);
            if (!line.empty())
                data.push_back(split(line));
        }

        fin.close();
        loadedCount = data.size();
        return true;
    }

    void filterData()
    {
        auto isValidAltitude = [](double alt) { return alt >= 0 && alt <= 20000; };
        auto isValidSpeed = [](double speed) { return speed >= 0 && speed <= 500; };

        int altCol = columnIndex("altitude");
        int speedCol = columnIndex("speed");
        if (altCol < 0 || speedCol < 0)
        {
            std::cerr << "Ошибка: в файле нет столбцов altitude/speed\n";
            return;
        }

        std::vector<std::vector<std::string>> filtered;
        for (const std::vector<std::string>& row : data)
        {
            double alt, speed;
            std::string reason;

            if (row.size() != header.size() || !toNumber(row[altCol], alt) || !toNumber(row[speedCol], speed))
                reason = "некорректный формат строки";
            else if (!isValidAltitude(alt))
                reason = "высота " + row[altCol] + " м вне диапазона [0; 20000]";
            else if (!isValidSpeed(speed))
                reason = "скорость " + row[speedCol] + " м/с вне диапазона [0; 500]";

            if (reason.empty())
                filtered.push_back(row);
            else
                removedInfo.push_back("time=" + row[0] + ": " + reason);
        }

        data = filtered;
    }

    bool saveToCSV(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << " для записи\n";
            return false;
        }

        // Строка CSV: поля через запятую
        auto writeRow = [&fout](const std::vector<std::string>& row)
        {
            for (size_t i = 0; i < row.size(); i++)
                fout << row[i] << (i + 1 < row.size() ? "," : "\n");
        };

        writeRow(header);
        for (const std::vector<std::string>& row : data)
            writeRow(row);

        fout.close();
        return true;
    }

    void printFilteredStats()
    {
        std::cout << "Статистика фильтрации:\n";
        std::cout << "  Загружено записей: " << loadedCount << "\n";
        std::cout << "  Корректных: " << data.size() << "\n";
        std::cout << "  Удалено: " << removedInfo.size() << "\n";
        for (const std::string& info : removedInfo)
            std::cout << "    " << info << "\n";

        if (data.empty())
            return;

        double sumAlt = 0, sumSpeed = 0, value;
        for (const std::vector<std::string>& row : data)
        {
            if (toNumber(row[columnIndex("altitude")], value)) sumAlt += value;
            if (toNumber(row[columnIndex("speed")], value)) sumSpeed += value;
        }

        std::cout << std::fixed << std::setprecision(1);
        std::cout << "  Средняя высота (после фильтрации): " << sumAlt / data.size() << " м\n";
        std::cout << "  Средняя скорость (после фильтрации): " << sumSpeed / data.size() << " м/с\n";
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
        std::cout << "\nОчищенные данные сохранены в telemetry_filtered.csv\n";

    return 0;
}
