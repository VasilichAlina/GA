#include <vector>
#include <iostream>
#include <cmath>
#include <random>
#include <utility>
#include <algorithm>
#include <iomanip>
#include <fstream>
#include <locale>
#include <string>

using namespace std;

const int INTERVAL_A = 5;
const int INTERVAL_B = 9;
const int CHROMOSOME_LENGTH = 3; 

random_device rd;
mt19937 gen(rd());

struct Individual {
    vector<bool> chromosome;
    int x;
    double targetFunction;

    Individual() {
        chromosome.resize(CHROMOSOME_LENGTH, false);
        x = 0;
        targetFunction = 0.0;
    }
};

double getRandomDouble() {
    uniform_real_distribution<> dis(0.0, 1.0);
    return dis(gen);
}

vector<bool> intToChromosome(int decimalValue, int length) {
    vector<bool> chrom(length, false);
    for (int i = length - 1; i >= 0; --i) {
        chrom[i] = decimalValue % 2;
        decimalValue /= 2;
    }
    return chrom;
}

int decode(const vector<bool>& chromosome) {
    int decimalValue = 0;
    for (size_t i = 0; i < chromosome.size(); i++) {
        decimalValue += chromosome[i] * (1 << (chromosome.size() - 1 - i));
    }
    int intervalSize = INTERVAL_B - INTERVAL_A + 1;
    return INTERVAL_A + (decimalValue % intervalSize);
}

void evaluate(Individual& ind) {
    ind.x = decode(ind.chromosome);
    ind.targetFunction = 3 * ind.x + 2 * pow(ind.x, 2);
}

// --- II. Стратегии начальной популяции ---
// II(A): Одеяло
void genBlanket(vector<Individual>& population) {
    for (size_t i = 0; i < population.size(); i++) {
        int value = INTERVAL_A + (i % (INTERVAL_B - INTERVAL_A + 1));
        int encoded = value - INTERVAL_A;
        population[i].chromosome = intToChromosome(encoded, CHROMOSOME_LENGTH);
    }
}

// II(C): Фокусировка (концентрация в центре, исключая оптимум 5)
void genFocus(vector<Individual>& population) {
    for (size_t i = 0; i < population.size(); i++) {
        int centralValue = (getRandomDouble() > 0.5) ? 7 : 8;
        int encoded = centralValue - INTERVAL_A;
        population[i].chromosome = intToChromosome(encoded, CHROMOSOME_LENGTH);
    }
}

vector<Individual> createPopulation(int size, char initStrategy) {
    vector<Individual> population(size);
    if (initStrategy == 'A') {
        genBlanket(population);
    }
    else {
        genFocus(population);
    }
    for (int i = 0; i < size; i++) {
        evaluate(population[i]);
    }
    return population;
}

int getHammingDistance(const vector<bool>& chrom1, const vector<bool>& chrom2) {
    int distance = 0;
    for (size_t i = 0; i < chrom1.size(); i++) {
        if (chrom1[i] != chrom2[i]) distance++;
    }
    return distance;
}

// --- III. Методы селекции пар ---
// III(A): Случайный выбор
pair<int, int> selectRandom(const vector<Individual>& population) {
    uniform_int_distribution<> dis(0, population.size() - 1);
    int idx1 = dis(gen);
    int idx2;
    do { idx2 = dis(gen); } while (idx1 == idx2);
    return { idx1, idx2 };
}

// III(E): Инбридинг
pair<int, int> selectInbreeding(const vector<Individual>& population) {
    uniform_int_distribution<> dis(0, population.size() - 1);
    int idx1 = dis(gen);
    int idx2 = -1;
    int minDistance = CHROMOSOME_LENGTH + 1;

    for (size_t i = 0; i < population.size(); i++) {
        if ((int)i == idx1) continue;
        int dist = getHammingDistance(population[idx1].chromosome, population[i].chromosome);
        if (dist < minDistance) {
            minDistance = dist;
            idx2 = i;
        }
    }
    return { idx1, idx2 };
}

pair<int, int> selectParents(const vector<Individual>& population, char selectionStrategy) {
    if (selectionStrategy == 'A') return selectRandom(population);
    return selectInbreeding(population);
}

// --- IV. Операторы кроссинговера ---
// IV(A): Одноточечный
pair<vector<bool>, vector<bool>> crossoverSinglePoint(const vector<bool>& p1, const vector<bool>& p2) {
    int point = 1;
    vector<bool> c1(CHROMOSOME_LENGTH), c2(CHROMOSOME_LENGTH);
    for (int i = 0; i < CHROMOSOME_LENGTH; i++) {
        if (i < point) { c1[i] = p1[i]; c2[i] = p2[i]; }
        else { c1[i] = p2[i]; c2[i] = p1[i]; }
    }
    return { c1, c2 };
}

// IV(B): Двухточечный
pair<vector<bool>, vector<bool>> crossoverTwoPoint(const vector<bool>& p1, const vector<bool>& p2) {
    int pt1 = 1, pt2 = 2;
    vector<bool> c1(CHROMOSOME_LENGTH), c2(CHROMOSOME_LENGTH);
    for (int i = 0; i < CHROMOSOME_LENGTH; i++) {
        if (i < pt1 || i >= pt2) { c1[i] = p1[i]; c2[i] = p2[i]; }
        else { c1[i] = p2[i]; c2[i] = p1[i]; }
    }
    return { c1, c2 };
}

// IV(E): Упорядочивающий
pair<vector<bool>, vector<bool>> crossoverOrdering(const vector<bool>& p1, const vector<bool>& p2) {
    return crossoverSinglePoint(p1, p2);
}

// IV(M): На основе чисел Фибоначчи
pair<vector<bool>, vector<bool>> crossoverFibonacci(const vector<bool>& p1, const vector<bool>& p2) {
    int fibPoint = 2;
    vector<bool> c1(CHROMOSOME_LENGTH), c2(CHROMOSOME_LENGTH);
    for (int i = 0; i < CHROMOSOME_LENGTH; i++) {
        if (i < fibPoint) { c1[i] = p1[i]; c2[i] = p2[i]; }
        else { c1[i] = p2[i]; c2[i] = p1[i]; }
    }
    return { c1, c2 };
}

pair<vector<bool>, vector<bool>> applyCrossover(const vector<bool>& p1, const vector<bool>& p2, char crossoverStrategy) {
    if (crossoverStrategy == 'A') return crossoverSinglePoint(p1, p2);
    if (crossoverStrategy == 'B') return crossoverTwoPoint(p1, p2);
    if (crossoverStrategy == 'E') return crossoverOrdering(p1, p2);
    return crossoverFibonacci(p1, p2);
}

// --- V. Операторы мутации ---
// V(D): Золотое сечение
void mutateGoldenRatio(vector<bool>& chromosome) {
    int targetBit = 1;
    chromosome[targetBit] = !chromosome[targetBit];
}

void mutateInversion(vector<bool>& chromosome) {
    int p1 = 0, p2 = CHROMOSOME_LENGTH - 1;
    while (p1 < p2) {
        bool tmp = chromosome[p1];
        chromosome[p1] = chromosome[p2];
        chromosome[p2] = tmp;
        p1++; p2--;
    }
}

void applyMutation(vector<bool>& chromosome, char mutationStrategy) {
    if (mutationStrategy == 'D') mutateGoldenRatio(chromosome);
    else if (mutationStrategy == 'F') mutateInversion(chromosome);
}

bool compareIndividuals(const Individual& a, const Individual& b) {
    return a.targetFunction < b.targetFunction;
}

void selectSurvivalElite(vector<Individual>& population, const vector<Individual>& children) {
    vector<Individual> combinedPool = population;
    for (const auto& child : children) combinedPool.push_back(child);
    sort(combinedPool.begin(), combinedPool.end(), compareIndividuals);
    for (size_t i = 0; i < population.size(); i++) population[i] = combinedPool[i];
}

void makeBmpGraph(const vector<double>& bestHistory, const vector<double>& avgHistory, string filename) {
    int w = 700, h = 450;
    int fileSize = 54 + 3 * w * h;
    vector<unsigned char> img(3 * w * h, 255); 

    auto drawPixel = [&](int x, int y, unsigned char r, unsigned char g, unsigned char b) {
        if (x >= 0 && x < w && y >= 0 && y < h) {
            int idx = 3 * (y * w + x);
            img[idx] = b; img[idx + 1] = g; img[idx + 2] = r;
        }
        };

    auto drawLine = [&](int x1, int y1, int x2, int y2, unsigned char r, unsigned char g, unsigned char b) {
        int dx = abs(x2 - x1), dy = abs(y2 - y1);
        int sx = (x1 < x2) ? 1 : -1, sy = (y1 < y2) ? 1 : -1;
        int err = dx - dy;
        while (true) {
            drawPixel(x1, y1, r, g, b);
            if (x1 == x2 && y1 == y2) break;
            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; x1 += sx; }
            if (e2 < dx) { err += dx; y1 += sy; }
        }
        };

    int padX = 50, padY = 40;
    drawLine(padX, padY, padX, h - padY, 0, 0, 0); 
    drawLine(padX, h - padY, w - padX, h - padY, 0, 0, 0); 

    double maxVal = 195.0; 
    double minVal = 65.0; 

    auto getX = [&](int genIdx) { return padX + (genIdx * (w - 2 * padX)) / (int)(bestHistory.size() - 1); };
    auto getY = [&](double val) {
        double pct = (val - minVal) / (maxVal - minVal);
        return h - padY - (int)(pct * (h - 2 * padY));
        };

    for (int v = 65; v <= 195; v += 26) {
        int currY = getY(v);
        drawLine(padX, currY, w - padX, currY, 230, 230, 230);
    }

    for (size_t i = 1; i < bestHistory.size(); ++i) {
        drawLine(getX(i - 1), getY(bestHistory[i - 1]), getX(i), getY(bestHistory[i]), 255, 0, 0);
        drawLine(getX(i - 1), getY(avgHistory[i - 1]), getX(i), getY(avgHistory[i]), 0, 0, 255);
    }

    unsigned char header[54] = { 'B','M', 0,0,0,0, 0,0, 0,0, 54,0,0,0, 40,0,0,0, 0,0,0,0, 0,0,0,0, 1,0, 24,0 };
    *(int*)&header[2] = fileSize; *(int*)&header[18] = w; *(int*)&header[22] = h;

    ofstream f(filename, ios::binary);
    f.write((char*)header, 54);
    f.write((char*)img.data(), img.size());
    f.close();
}

int main() {
    setlocale(LC_ALL, "RU");

    int populationSize = 10;
    int generations = 50;
    double crossoverProbability = 0.7;
    double mutationProbability = 0.2;
    char initStrat, selectStrat, crossStrat, mutatStrat;

    cout << "--------------------------------------------------" << endl;
    cout << "   Генетический алгоритм    " << endl;
    cout << "--------------------------------------------------" << endl;
    cout << "Параметры по умолчанию:" << endl;
    cout << "1. Размер популяции: " << populationSize << endl;
    cout << "2. Количество поколений: " << generations << endl;
    cout << "3. Вероятность кроссинговера: " << crossoverProbability << endl;
    cout << "4. Вероятность мутации: " << mutationProbability << endl;
    cout << "--------------------------------------------------" << endl;

    int modeChoice = 1;
    cout << "Выберите режим (1 - По умолчанию, 2 - Вручную): ";
    cin >> modeChoice;

    if (modeChoice == 2) {
        cout << "Размер популяции: "; cin >> populationSize;
        cout << "Поколения: "; cin >> generations;
        cout << "P кроссинговера: "; cin >> crossoverProbability;
        cout << "P мутации: "; cin >> mutationProbability;
    }

    do {
        cout << "II. Начальная популяция (A - Одеяло, C - Фокусировка): "; cin >> initStrat;
        initStrat = toupper(initStrat);
    } while (initStrat != 'A' && initStrat != 'C');

    do {
        cout << "III. Селекция пар (A - Случайная, E - Инбридинг): "; cin >> selectStrat;
        selectStrat = toupper(selectStrat);
    } while (selectStrat != 'A' && selectStrat != 'E');

    do {
        cout << "IV. Кроссинговер (A - 1-точ, B - 2-точ, E - Упорядоч, M - Фибоначчи): "; cin >> crossStrat;
        crossStrat = toupper(crossStrat);
    } while (crossStrat != 'A' && crossStrat != 'B' && crossStrat != 'E' && crossStrat != 'M');

    do {
        cout << "V. Мутация (D - Золотое сечение, F - Инверсия): "; cin >> mutatStrat;
        mutatStrat = toupper(mutatStrat);
    } while (mutatStrat != 'D' && mutatStrat != 'F');

    vector<Individual> population = createPopulation(populationSize, initStrat);

    ofstream csvFile("ga_dynamicL.csv");
    csvFile.imbue(locale("russian"));
    csvFile << "Generation;BestFitness;AvgFitness\n";

    vector<double> bestHistory, avgHistory;

    // Сбор стартовых метрик (Поколение 0)
    double sumInit = 0;
    sort(population.begin(), population.end(), compareIndividuals);
    for (const auto& ind : population) sumInit += ind.targetFunction;
    csvFile << "0;" << population[0].targetFunction << ";" << (sumInit / population.size()) << "\n";
    bestHistory.push_back(population[0].targetFunction);
    avgHistory.push_back(sumInit / population.size());

    // Цикл эволюции
    for (int g = 0; g < generations; ++g) {
        pair<int, int> parentIdx = selectParents(population, selectStrat);
        vector<bool> p1 = population[parentIdx.first].chromosome;
        vector<bool> p2 = population[parentIdx.second].chromosome;
        vector<bool> c1, c2;

        if (getRandomDouble() <= crossoverProbability) {
            auto kids = applyCrossover(p1, p2, crossStrat);
            c1 = kids.first; c2 = kids.second;
        }
        else {
            c1 = p1; c2 = p2;
        }

        if (getRandomDouble() <= mutationProbability) applyMutation(c1, mutatStrat);
        if (getRandomDouble() <= mutationProbability) applyMutation(c2, mutatStrat);

        vector<Individual> children(2);
        children[0].chromosome = c1; children[1].chromosome = c2;
        evaluate(children[0]); evaluate(children[1]);

        selectSurvivalElite(population, children);

        double sumFitness = 0;
        for (const auto& ind : population) sumFitness += ind.targetFunction;
        double avgFitness = sumFitness / population.size();

        csvFile << g + 1 << ";" << population[0].targetFunction << ";" << avgFitness << "\n";
        bestHistory.push_back(population[0].targetFunction);
        avgHistory.push_back(avgFitness);
    }
    csvFile.close();

    makeBmpGraph(bestHistory, avgHistory, "evolution_graph.bmp");

    cout << "\n--------------------------------------------------------------" << endl;
    cout << "Всё готово! Таблица сохранена в 'ga_dynamicL.csv'" << endl;
    cout << "График тренда эволюции нарисован в 'evolution_graph.bmp'!" << endl;
    cout << "--------------------------------------------------------------" << endl;
    cout << "Результат работы алгоритма:" << endl;
    cout << "Найденный x = " << population[0].x << " (Теоретический минимум: 5)" << endl;
    cout << "Минимум f(x) = " << population[0].targetFunction << " (Теоретический минимум: 65)" << endl;
    cout << "--------------------------------------------------------------" << endl;
}