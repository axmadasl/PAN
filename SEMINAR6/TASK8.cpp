// =============================================================
// Семинар 6. Задача 8. Анализатор расхода топлива
//
//   Класс FuelAnalyzer читает CSV (время, расход топлива, обороты
//   двигателя), считает средний расход и ищет аномалии — замеры,
//   где расход больше опорного значения в threshold = 1.5 раза.
//
//   Почему опорное значение — МЕДИАНА, а не среднее:
//   выброс сам завышает среднее. Здесь среднее = 829 / 6 = 138.2,
//   порог 138.2 * 1.5 = 207.3 > 200, и аномалия при t = 3 не нашлась бы.
//   Медиана (середина упорядоченного ряда) от одного выброса почти
//   не меняется: медиана = 127.0, порог = 190.5 < 200 — аномалия найдена.
//
//   Вход:  fuel_data.csv
//   Отчёт: fuel_report.txt
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>  // std::sort
#include <iomanip>
#include <clocale>

class FuelAnalyzer
{
private:
    std::vector<double> time_data;
    std::vector<double> fuel_data;
    std::vector<double> rpm_data;
    std::vector<size_t> anomalies;   // номера строк с аномалиями
    double threshold = 1.5;

    double calculateMedianConsumption() const
    {
        if (fuel_data.empty())
            return 0.0;

        std::vector<double> sorted = fuel_data;
        std::sort(sorted.begin(), sorted.end());
        size_t n = sorted.size();
        if (n % 2 == 1)
            return sorted[n / 2];
        return (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;
    }

public:
    bool loadData(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << "\n";
            return false;
        }

        time_data.clear();
        fuel_data.clear();
        rpm_data.clear();
        anomalies.clear();

        std::string line;
        std::getline(fin, line); // заголовок
        while (std::getline(fin, line))
        {
            size_t comment = line.find("//"); // на случай комментариев в данных
            if (comment != std::string::npos)
                line = line.substr(0, comment);

            std::stringstream ss(line);
            double t, fuel, rpm;
            char comma;
            if (ss >> t >> comma >> fuel >> comma >> rpm)
            {
                time_data.push_back(t);
                fuel_data.push_back(fuel);
                rpm_data.push_back(rpm);
            }
        }

        fin.close();
        return !fuel_data.empty();
    }

    double calculateAverageConsumption()
    {
        if (fuel_data.empty())
            return 0.0;

        double sum = 0.0;
        for (double f : fuel_data)
            sum += f;
        return sum / fuel_data.size();
    }

    void detectAnomalies()
    {
        anomalies.clear();

        // Лямбда из условия; в avg захватывается медиана (см. комментарий в начале)
        auto isAnomaly = [avg = calculateMedianConsumption(), threshold = threshold](double consumption)
        {
            return consumption > avg * threshold;
        };

        for (size_t i = 0; i < fuel_data.size(); i++)
        {
            if (isAnomaly(fuel_data[i]))
                anomalies.push_back(i);
        }

        std::cout << std::fixed << std::setprecision(1);
        std::cout << "Найдено аномалий: " << anomalies.size() << "\n";
        for (size_t i : anomalies)
        {
            std::cout << "  t = " << time_data[i] << " с: расход " << fuel_data[i]
                      << " при " << rpm_data[i] << " об/мин\n";
        }
    }

    void generateReport(const std::string& filename)
    {
        std::ofstream fout(filename);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << filename << " для записи\n";
            return;
        }

        double avg = calculateAverageConsumption();
        double median = calculateMedianConsumption();

        // Средний расход без аномальных замеров
        double sumNormal = 0.0;
        size_t countNormal = 0;
        for (size_t i = 0; i < fuel_data.size(); i++)
        {
            if (std::find(anomalies.begin(), anomalies.end(), i) == anomalies.end())
            {
                sumNormal += fuel_data[i];
                countNormal++;
            }
        }

        fout << std::fixed << std::setprecision(1);
        fout << "Отчет по расходу топлива\n";
        fout << "Количество замеров: " << fuel_data.size() << "\n";
        fout << "Средний расход: " << avg << "\n";
        fout << "Медиана расхода: " << median << "\n";
        fout << "Порог аномалии: " << median << " * " << threshold << " = " << median * threshold << "\n";
        if (countNormal > 0)
            fout << "Средний расход без аномалий: " << sumNormal / countNormal << "\n";
        fout << "Аномалии: " << anomalies.size() << "\n";
        for (size_t i : anomalies)
        {
            fout << "  time=" << time_data[i] << ", fuel_consumption=" << fuel_data[i]
                 << ", engine_rpm=" << rpm_data[i]
                 << " (+" << (fuel_data[i] / median - 1.0) * 100.0 << "% к медиане)\n";
        }
        fout.close();
    }
};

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

    FuelAnalyzer analyzer;
    if (!analyzer.loadData("fuel_data.csv"))
        return 1;

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Средний расход: " << analyzer.calculateAverageConsumption() << "\n";
    analyzer.detectAnomalies();

    analyzer.generateReport("fuel_report.txt");
    std::cout << "\nОтчёт fuel_report.txt:\n";
    printFile("fuel_report.txt");

    return 0;
}
