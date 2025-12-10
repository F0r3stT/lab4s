#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <algorithm>
#include <mutex>
#include <random>

using namespace std;

class Dish {
public:
    string name;
    vector<string> ingredients;
};

// Проверка: содержит ли блюдо запрещенный ингредиент
bool hasIngredient(const Dish& dish, const string& forbidden) {
    for (const auto& ing : dish.ingredients) {
        if (ing == forbidden) return true;
    }
    return false;
}

//однопоточная обработка
vector<Dish> processSingleThread(const vector<Dish>& data, const string& forbidden) {
    vector<Dish> results;
    results.reserve(data.size() / 2); //оптимизация памяти
    for (const auto& dish : data) {
        if (!hasIngredient(dish, forbidden)) {
            results.push_back(dish);
        }
    }
    return results;
}

//функция для обработки одного потока
void threadWorker(const vector<Dish>& data, 
                  int startIdx, int endIdx, 
                  const string& forbidden, 
                  vector<Dish>& resultBuffer) {
    for (int i = startIdx; i < endIdx; ++i) {
        if (!hasIngredient(data[i], forbidden)) {
            resultBuffer.push_back(data[i]);
        }
    }
}

//многопоточная обработка
vector<Dish> processMultiThread(const vector<Dish>& data, const string& forbidden, int numThreads) {
    vector<thread> threads;
    // Вектор векторов для хранения результатов каждого потока отдельно 
    vector<vector<Dish>> threadResults(numThreads);
    
    int n = data.size();
    int chunk = n / numThreads; // Размер порции данных на поток

    for (int i = 0; i < numThreads; ++i) {
        int start = i * chunk;
        int end = (i == numThreads - 1) ? n : (i + 1) * chunk; // Последний поток берет остаток
        
        threads.emplace_back(threadWorker, cref(data), start, end, cref(forbidden), ref(threadResults[i]));
    }

    // Ожидание завершения потоков
    for (auto& t : threads) {
        t.join();
    }

    // Объединение результатов
    vector<Dish> finalResults;
    for (const auto& vec : threadResults) {
        finalResults.insert(finalResults.end(), vec.begin(), vec.end());
    }
    return finalResults;
}

vector<Dish> generateData(int size) {
    vector<Dish> data(size);
    vector<string> dictionary = {"Лук", "Картофель", "Морковь", "Перец", "Соль", "Сахар", "Томат", "Курица"};
    
    mt19937 rng(42); //фиксированный seed для повторяемости
    uniform_int_distribution<int> ingCountDist(2, 5);
    uniform_int_distribution<int> dictDist(0, dictionary.size() - 1);

    for (int i = 0; i < size; ++i) {
        data[i].name = "Блюдо #" + to_string(i);
        int ingCount = ingCountDist(rng);
        for (int j = 0; j < ingCount; ++j) {
            data[i].ingredients.push_back(dictionary[dictDist(rng)]);
        }
    }
    return data;
}

int main() {

    int N, K;
    string forbiddenProduct;

    cout << "Введите количество блюд (рекомендуется > 1 000 000 для заметной разницы): ";
    cin >> N;
    cout << "Введите количество потоков: ";
    cin >> K;
    cout << "Введите продукт, который нужно ИСКЛЮЧИТЬ (например, Лук): ";
    cin >> forbiddenProduct;

    cout << "\nГенерация данных (" << N << " элементов)...\n";
    auto data = generateData(N);
    cout << "Генерация завершена.\n" << endl;

    auto startSingle = chrono::high_resolution_clock::now();
    auto resultSingle = processSingleThread(data, forbiddenProduct);
    auto endSingle = chrono::high_resolution_clock::now();
    chrono::duration<double> durationSingle = endSingle - startSingle;

    cout << "ОДНОПОТОЧНЫЙ режим:" << endl;
    cout << "Найдено блюд: " << resultSingle.size() << endl;
    cout << "Время: " << durationSingle.count() << " сек.\n" << endl;

    auto startMulti = chrono::high_resolution_clock::now();
    auto resultMulti = processMultiThread(data, forbiddenProduct, K);
    auto endMulti = chrono::high_resolution_clock::now();
    chrono::duration<double> durationMulti = endMulti - startMulti;

    cout << "МНОГОПОТОЧНЫЙ режим (" << K << " потоков):" << endl;
    cout << "Найдено блюд: " << resultMulti.size() << endl;
    cout << "Время: " << durationMulti.count() << " сек.\n" << endl;

    if (durationSingle.count() > 0) {
        cout << "Ускорение: в " << durationSingle.count() / durationMulti.count() << " раз(а)." << endl;
    }

    cout << "\n Примеры найденных блюд (первые 5)" << endl;
    for (size_t i = 0; i < min((size_t)5, resultMulti.size()); ++i) {
        cout << resultMulti[i].name << " (Состав: ";
        for (const auto& ing : resultMulti[i].ingredients) cout << ing << " ";
        cout << ")" << endl;
    }

    return 0;
}