#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <clocale>

class DataValidator
{
private:
    std::vector<std::string> fields;
    std::vector<double> minValues;
    std::vector<double> maxValues;
    std::vector<std::string> report;
    int checks;
    int validChecks;

    bool checkValue(const std::string& field, const std::string& name, double value, std::string& error)
    {
        for (int i = 0; i < fields.size(); i++)
        {
            if (fields[i] == field)
            {
                std::ostringstream ss;
                ss << std::fixed << std::setprecision(1);
                if (value > maxValues[i])
                {
                    ss << name << " " << value << " превышает максимум " << maxValues[i];
                    error = ss.str();
                    return false;
                }
                if (value < minValues[i])
                {
                    ss << name << " " << value << " ниже минимума " << minValues[i];
                    error = ss.str();
                    return false;
                }
            }
        }
        return true;
    }

    bool addResult(const std::string& title, bool ok, const std::string& error)
    {
        checks++;
        if (ok)
        {
            validChecks++;
            report.push_back(title + ": OK");
        }
        else
        {
            report.push_back(title + ": ОШИБКА - " + error);
        }
        return ok;
    }

public:
    DataValidator()
    {
        checks = 0;
        validChecks = 0;
    }

    void addValidationRule(const std::string& field, double min, double max)
    {
        fields.push_back(field);
        minValues.push_back(min);
        maxValues.push_back(max);
    }

    bool validateCoordinates(double x, double y, double z)
    {
        std::string error;
        bool ok = checkValue("x", "координата x", x, error)
               && checkValue("y", "координата y", y, error)
               && checkValue("z", "высота", z, error);
        return addResult("Координаты", ok, error);
    }

    bool validateSpeed(double speed)
    {
        std::string error;
        bool ok = checkValue("speed", "скорость", speed, error);
        return addResult("Скорость", ok, error);
    }

    bool validateAcceleration(double acceleration)
    {
        std::string error;
        bool ok = checkValue("acceleration", "ускорение", acceleration, error);
        return addResult("Ускорение", ok, error);
    }

    double getValidationScore()
    {
        if (checks == 0)
            return 0;
        return 100.0 * validChecks / checks;
    }

    void generateValidationReport()
    {
        std::ofstream fout("validation_report.txt");

        fout << "Отчет валидации:\n";
        std::cout << "Отчет валидации:\n";
        for (int i = 0; i < report.size(); i++)
        {
            fout << report[i] << "\n";
            std::cout << report[i] << "\n";
        }
        fout << "Общий результат: " << std::fixed << std::setprecision(0) << getValidationScore() << "% данных валидны\n";
        std::cout << "Общий результат: " << std::fixed << std::setprecision(0) << getValidationScore() << "% данных валидны\n";

        fout.close();
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    DataValidator validator;
    validator.addValidationRule("x", -10000.0, 10000.0);
    validator.addValidationRule("y", -10000.0, 10000.0);
    validator.addValidationRule("z", 0.0, 5000.0);
    validator.addValidationRule("speed", 0.0, 300.0);
    validator.addValidationRule("acceleration", -20.0, 20.0);

    validator.validateCoordinates(5000.5, 3000.2, 10000.0);
    validator.validateSpeed(350.0);
    validator.validateAcceleration(25.0);

    validator.generateValidationReport();

    return 0;
}
