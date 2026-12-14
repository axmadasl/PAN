// =============================================================
// Семинар 6. Задача 3. Система логирования телеметрии
//
//   Класс TelemetryLogger пишет записи TelemetryData в БИНАРНЫЙ
//   файл: каждая запись — это байты структуры целиком
//   (5 чисел double = 40 байт), без пробелов и переводов строк.
//
//   Ротация: когда в текущем файле набралось maxRecordsPerFile
//   записей, файл закрывается и открывается следующий:
//   telemetry_001.bin -> telemetry_002.bin -> ...
//   Так один длинный полёт не превращается в один огромный файл.
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <clocale>

struct TelemetryData
{
    double time;      // с
    double altitude;  // м
    double speed;     // м/с
    double heading;   // град (курс)
    double fuel;      // % (остаток топлива)
};

class TelemetryLogger
{
private:
    std::string prefix;       // начало имени файла, например "telemetry"
    int fileIndex;            // номер текущего файла: 1, 2, 3...
    int recordsInFile;        // сколько записей уже в текущем файле
    int maxRecordsPerFile;    // предел записей на один файл
    int totalRecords;
    std::ofstream fout;

    // "telemetry" + 1 -> "telemetry_001.bin"
    std::string makeFileName(int index) const
    {
        std::ostringstream name;
        name << prefix << "_" << std::setw(3) << std::setfill('0') << index << ".bin";
        return name.str();
    }

    bool openCurrentFile()
    {
        // trunc: при новом запуске программы старый файл перезаписывается
        fout.open(makeFileName(fileIndex), std::ios::binary | std::ios::trunc);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << makeFileName(fileIndex) << "\n";
            return false;
        }
        return true;
    }

public:
    TelemetryLogger(const std::string& prefix = "telemetry", int maxRecordsPerFile = 1000)
    {
        this->prefix = prefix;
        this->maxRecordsPerFile = maxRecordsPerFile;
        fileIndex = 1;
        recordsInFile = 0;
        totalRecords = 0;
        openCurrentFile();
    }

    ~TelemetryLogger()
    {
        if (fout.is_open())
            fout.close();
    }

    std::string getCurrentFileName() const
    {
        return makeFileName(fileIndex);
    }

    bool logData(double time, double altitude, double speed, double heading, double fuel)
    {
        rotateFileIfNeeded();
        if (!fout.is_open())
            return false;

        TelemetryData data = { time, altitude, speed, heading, fuel };

        // Пишем байты структуры как есть
        fout.write(reinterpret_cast<const char*>(&data), sizeof(TelemetryData));
        fout.flush(); // сразу на диск: при сбое на борту данные не потеряются
        if (!fout.good())
            return false;

        recordsInFile++;
        totalRecords++;
        return true;
    }

    void rotateFileIfNeeded()
    {
        if (recordsInFile < maxRecordsPerFile)
            return;

        fout.close();
        fileIndex++;
        recordsInFile = 0;
        openCurrentFile();
        std::cout << "Ротация: новый файл " << makeFileName(fileIndex) << "\n";
    }

    std::vector<TelemetryData> readLogFile(const std::string& filename)
    {
        std::vector<TelemetryData> records;

        std::ifstream fin(filename, std::ios::binary);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return records;
        }

        TelemetryData data;
        while (fin.read(reinterpret_cast<char*>(&data), sizeof(TelemetryData)))
            records.push_back(data);

        fin.close();
        return records;
    }

    void printLogSummary()
    {
        std::vector<TelemetryData> all;
        for (int i = 1; i <= fileIndex; i++)
        {
            std::vector<TelemetryData> part = readLogFile(makeFileName(i));
            all.insert(all.end(), part.begin(), part.end());
        }

        std::cout << "Сводка телеметрии:\n";
        std::cout << "  Файлов: " << fileIndex << " (" << makeFileName(1);
        if (fileIndex > 1)
            std::cout << " ... " << makeFileName(fileIndex);
        std::cout << ")\n";
        std::cout << "  Записей: " << all.size() << " (размер записи " << sizeof(TelemetryData) << " байт)\n";

        if (all.empty())
            return;

        double minAlt = all[0].altitude, maxAlt = all[0].altitude, maxSpeed = all[0].speed;
        for (const TelemetryData& d : all)
        {
            if (d.altitude < minAlt) minAlt = d.altitude;
            if (d.altitude > maxAlt) maxAlt = d.altitude;
            if (d.speed > maxSpeed) maxSpeed = d.speed;
        }

        std::cout << std::fixed << std::setprecision(1);
        std::cout << "  Время: " << all.front().time << " ... " << all.back().time << " с\n";
        std::cout << "  Высота: " << minAlt << " ... " << maxAlt << " м\n";
        std::cout << "  Максимальная скорость: " << maxSpeed << " м/с\n";
        std::cout << "  Расход топлива: " << all.front().fuel - all.back().fuel << " %\n";
    }
};

void printRecord(const TelemetryData& d)
{
    std::cout << std::fixed << std::setprecision(1)
              << "Time: " << d.time << ", Altitude: " << d.altitude << ", Speed: " << d.speed
              << ", Heading: " << d.heading << ", Fuel: " << d.fuel << "\n";
}

int main()
{
    setlocale(LC_ALL, "Russian");

    // 1. Запись телеметрии
    TelemetryLogger logger("telemetry", 1000);
    logger.logData(0.0, 100.0, 25.0, 45.0, 80.0);
    logger.logData(1.0, 105.0, 27.0, 46.0, 79.5);
    logger.logData(2.0, 110.0, 29.0, 47.0, 79.0);
    std::cout << "Телеметрия записана в " << logger.getCurrentFileName() << "\n\n";

    // 2. Чтение бинарного файла обратно
    std::vector<TelemetryData> records = logger.readLogFile("telemetry_001.bin");
    std::cout << "Прочитано из telemetry_001.bin: " << records.size() << " записи\n";
    for (const TelemetryData& d : records)
        printRecord(d);
    std::cout << "\n";

    logger.printLogSummary();

    // 3. Проверка ротации: предел 2 записи на файл
    std::cout << "\nПроверка ротации (не более 2 записей в файле):\n";
    TelemetryLogger small("telemetry_rotation", 2);
    small.logData(0.0, 100.0, 25.0, 45.0, 80.0);
    small.logData(1.0, 105.0, 27.0, 46.0, 79.5);
    small.logData(2.0, 110.0, 29.0, 47.0, 79.0);
    small.printLogSummary();

    return 0;
}
