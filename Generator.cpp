#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <random>
#include <algorithm>
#include <limits>
#include <cstdlib>
#include <utility>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <iomanip>
#include <iterator>
#include <stdexcept>
#include <set>
#include <cctype>
#include <string_view>
// Підключення заголовку
#include "csv_parser/csv_parser.h"

// Максимальні розміри даних
const int MAX_TASKS = 1000, MAX_TASK_LENGTH = 500, MAX_VARIANTS = 100, MAX_TASKS_PER_VARIANT = 50;
// Масив текстів завдань
char tasks[MAX_TASKS][MAX_TASK_LENGTH];
// Матриця індексів завдань для варіантів
int variants[MAX_VARIANTS][MAX_TASKS_PER_VARIANT];
// Кількість завдань, зчитаних із файлу
int taskCount = 0;
bool hasValidNumber = false;
bool invalidData = false;
// Функція для завантаження завдань із файлу

bool loadTasks(const char* filename,char tasks[][MAX_TASK_LENGTH],int& taskCount) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "ERROR: Не вдалося відкрити файл.\n";
        return false;
    }
    std::string data((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
    if (file.bad()) {
        std::cerr << "ERROR: Помилка читання файлу.\n";
        return false;
    }
    taskCount = 0;
    bool invalidData = false;
    std::set<unsigned long long> usedNumbers;
    std::size_t currentRow = 0;
    int fieldCount = 0;
    unsigned long long currentNumber = 0;
    std::string currentTask;
    auto finishRow = [&]() {
        if (fieldCount != 2 ||currentTask.empty() ||taskCount >= MAX_TASKS ||!usedNumbers.insert(currentNumber).second) {
            invalidData = true;
            return;
        }
        std::memcpy(tasks[taskCount],currentTask.data(),currentTask.size());
        tasks[taskCount][currentTask.size()] = '\0';
        ++taskCount;
    };
    Csv::Parser parser;
    try {
        parser.parse(data,[&](std::size_t row,std::size_t column,std::string_view value,Csv::CellTypeHint /*hint*/) {
            if (invalidData) return;
            if (row != currentRow) {
                finishRow();
                if (invalidData) return;
                currentRow = row;
                fieldCount = 0;
                currentNumber = 0;
                currentTask.clear();
            }

            if (column > 1) {
                invalidData = true;
                return;
            }

            ++fieldCount;

            if (column == 0) {
                if (value.empty()) {
                    invalidData = true;
                    return;
                }
                for (char ch : value) {
                    if (!std::isdigit(static_cast<unsigned char>(ch))) {
                        invalidData = true;
                         return;
                    }
                }
                try {
                    currentNumber =std::stoull(std::string(value));
                }
                catch (const std::exception&) {
                    invalidData = true;
                    return;
                }
                if (currentNumber == 0) {
                    invalidData = true;
                }
            }
            else if (column == 1) {
                if (value.empty() ||value.size() >= MAX_TASK_LENGTH) {
                    invalidData = true;
                    return;
                }
                currentTask.assign(value.data(), value.size());
            }
        }
    );
    }
    catch (const std::exception& ex) {
        std::cerr << "ERROR: Помилка CSV: "
                  << ex.what() << '\n';
        return false;
    }

    if (!invalidData && fieldCount > 0) {
        finishRow();
    }

    if (invalidData || taskCount == 0) {
        taskCount = 0;
        std::cerr << "ERROR: Некоректний банк завдань.\n";
        return false;
    }

    std::cout << "Повідомлення: Завантажено завдань: "
              << taskCount << "\n\n";

    return true;
}

int readPositiveInteger(const char* prompt, int minValue, int maxValue) {
    int value;

    while (true) {
        std::cout << prompt;
        if (!(std::cin >> value)) {
            if (std::cin.eof()) {
                std::cerr << "ERROR: Введення недоступне.\n";
                std::exit(1);
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cerr << "ERROR: Помилка: введіть ціле число.\n";
            continue;
        }
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );
        if (value < minValue || value > maxValue) {
            std::cerr << "ERROR: Введіть число від "<< minValue << " до " << maxValue << ".\n";
            continue;
        }
        return value;
    }
}
// Функція для виведення параметрів генерації
bool printParameters(int variantCount, int tasksPerVariant, int taskCount) {
    if (variantCount != 0 && tasksPerVariant != 0 && taskCount != 0) {
        std::cout << "\nПараметри генерації:\n";
        std::cout << "Кількість варіантів: "<< variantCount << '\n';
        std::cout << "Завдань у кожному варіанті: "<< tasksPerVariant << '\n';
        return true;
    } else {
        std::cerr << "ERROR: Параметри генерації не встановлені.\n";
        return false;
    }
}

bool selectUnique(int N, int K, int result[], std::mt19937& rng)
{
    // Перевірка вхідних даних
    if (N < 1 || N > 1000 || K < 1 || K > N || result == nullptr)
        return false;

    // Масив для позначення вибраних елементів
    bool selected[1000] = {};

    int count = 0;

    for (int j = N - K; j < N; ++j)
    {
        // Генерація випадкового індексу
        std::uniform_int_distribution<int> dist(0, j);
        int index = dist(rng);

        // Якщо індекс уже вибраний, використовуємо j
        if (selected[index])
            index = j;

        // Позначення та збереження вибраного індексу
        selected[index] = true;
        result[count++] = index;
    }

    return true;
}

// Функція для генерації варіантів
bool generateVariants(int variants[][MAX_TASKS_PER_VARIANT],int taskStats[][2],int variantCount,int tasksPerVariant,int taskCount) {
    if (taskCount < tasksPerVariant) {
        std::cout << "Помилка: недостатньо завдань у банку для формування варіанта.\n";
        return false;
    }
    int indexes[MAX_TASKS];
    // Ініціалізація статистики завдань
    for (int i = 0; i < taskCount; i++) {
        taskStats[i][0] = i;
        taskStats[i][1] = 0;
    }
    // Ініціалізація рандомайзера
    std::random_device rand;
    std::mt19937 generator(rand());
    for (int i = 0; i < variantCount; i++) {
    // Випадковий вибір індексів без повторень
    if (!selectUnique(taskCount, taskCount, indexes, generator)) {
        return false;
    }

    // Відновлення випадкового порядку вибраних індексів
    std::shuffle(indexes, indexes + taskCount, generator);
    // Розміщуємо найменш використані завдання першими
    std::stable_sort(indexes, indexes + taskCount,[&](int a, int b) {return taskStats[a][1] < taskStats[b][1];});
    // Формуємо варіант і оновлюємо статистику
    for (int j = 0; j < tasksPerVariant; j++) {
        int taskIndex = indexes[j];
        variants[i][j] = taskIndex;
        taskStats[taskIndex][1]++;
    }
    }

    return true;

}
// Функція для виведення варіантів у консоль
void printVariants(const int variants[][MAX_TASKS_PER_VARIANT],int variantCount,int tasksPerVariant,const char tasks[][MAX_TASK_LENGTH]) {
    for (int i = 0; i < variantCount; i++) {
        std::cout << "\n========================================\n"<< "             ВАРІАНТ №" << i + 1 << '\n'<< "========================================\n";
        for (int j = 0; j < tasksPerVariant; j++) {
            int taskIndex = variants[i][j];
            std::cout << "\nЗавдання " << j + 1
                      << " (№" << taskIndex + 1
                      << " у банку):\n";
            std::cout << tasks[taskIndex] << "\n";
        }
    }
    std::cout << "\n========================================\n"<< "Генерацію завершено.\n";
}
bool saveVariants(const char* filename,const int variants[][MAX_TASKS_PER_VARIANT],int variantCount,int tasksPerVariant,const char tasks[][MAX_TASK_LENGTH]) {
    // Відкриваємо файл для запису та перевіряємо його відкриття
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "ERROR: Помилка створення файлу: "<< filename << '\n';
        return false;
    }
    // Записуємо результати у файл
    file << "ГЕНЕРАТОР ВАРІАНТІВ КОНТРОЛЬНОЇ РОБОТИ\n"<< "========================================\n\n"<< "Кількість варіантів: "<< variantCount << '\n'<< "Завдань у кожному варіанті: "<< tasksPerVariant << "\n\n";
    for (int i = 0; i < variantCount; i++) {
        file << "========================================\n"<< "ВАРІАНТ №" << i + 1 << '\n'<< "========================================\n";
        for (int j = 0; j < tasksPerVariant; j++) {
            int taskIndex = variants[i][j];
            file << "\nЗавдання " << j + 1<< " (№" << taskIndex + 1<< " у банку):\n"<< tasks[taskIndex] << '\n';
        }
        file << '\n';
    }
    // Перевірка на помилки запису
    file.flush();
    if (!file) {
        std::cerr << "ERROR: Помилка запису у файл: "<< filename << '\n';
        return false;
    }
    //Закриваємо файл
    file.close();
    // Перевірка на помилки закриття файлу
    if (file.fail()) {
        std::cerr << "ERROR: Помилка завершення запису файлу.\n";
        return false;
    }
    std::cout << "\nПовідомлення: Результат збережено у файл variants.txt\n";
    return true;
}
void printStatistics(const int taskStats[][2], int taskCount,int variantCount, int tasksPerVariant) {
    int minUsage = taskStats[0][1];
    int maxUsage = taskStats[0][1];
    int totalUsage = variantCount * tasksPerVariant;

    for (int i = 0; i < taskCount; i++) {
        if (taskStats[i][1] < minUsage) minUsage = taskStats[i][1];
        if (taskStats[i][1] > maxUsage) maxUsage = taskStats[i][1];
    }

    std::cout << "\n========== СТАТИСТИКА ГЕНЕРАЦІЇ ==========\n\n";
    std::cout << "Завдань у банку: " << taskCount << '\n';
    std::cout << "Усього використань: " << totalUsage << '\n';
    std::cout << "Мінімум / максимум: " << minUsage << " / " << maxUsage << '\n';
    std::cout << "Середнє використання: "<< std::fixed << std::setprecision(2)<< static_cast<double>(totalUsage) / taskCount << '\n';
    std::cout << "\nРозподіл:\n";

    for (int usage = minUsage; usage <= maxUsage; usage++) {
        int count = 0;

        for (int i = 0; i < taskCount; i++) {
            if (taskStats[i][1] == usage) {
                count++;
            }
        }

        if (count > 0) {
            std::cout << usage << " використання(ь) — " << count << " завдання(ь)\n";
        }
    }

    std::cout << "\n==============КІНЕЦЬ СТАТИСТИКИ====================\n";
}
int main() {
    // Встановлення кодування консолі на UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    std::cout << "--Генератор варіантів контрольної роботи--\n\n";
    // Завантаження завдань із файлу
    if (!loadTasks("task.txt", tasks, taskCount)) {return 1;}
    // Зчитування параметрів генерації
    int variantCount = readPositiveInteger("Введіть кількість варіантів (1-100): ", 1, MAX_VARIANTS);
    int tasksPerVariant = readPositiveInteger("Введіть кількість завдань у кожному варіанті (1-50): ", 1, MAX_TASKS_PER_VARIANT);
    // Виведення параметрів генерації
    if (!printParameters(variantCount, tasksPerVariant, taskCount)) {return 1;}
    int taskStats[MAX_TASKS][2] = {};
    // Генерація варіантів
    if (!generateVariants(variants, taskStats, variantCount, tasksPerVariant, taskCount)) {
        return 1;
    }
    // Виведення варіантів у консоль
    printVariants(variants,variantCount,tasksPerVariant,tasks);
    // Виведення статистики використання завдань
    printStatistics(taskStats, taskCount, variantCount, tasksPerVariant);
    // Збереження варіантів у файл
    if (!saveVariants("variants.txt",variants,variantCount,tasksPerVariant,tasks)) {return 1;}
    return 0;
}