#ifndef TEST_DATA_GENERATOR_H
#define TEST_DATA_GENERATOR_H

#include <vector>
#include <random>
#include <algorithm>

class TestDataGenerator {
public:
    enum Pattern {
        RANDOM_ACCESS,      // Случайный доступ
        SEQUENTIAL_ACCESS,  // Последовательный доступ  
        LOCALIZED_ACCESS,   // Локализованный доступ
        ZIPF_ACCESS,        // Распределение Ципфа
        MIXED_ACCESS        // Смешанный паттерн
    };
    
    static std::vector<int> generateOperations(int count, int key_range, 
                                              Pattern pattern = RANDOM_ACCESS,
                                              double get_ratio = 0.3) {
        std::vector<int> operations;
        operations.reserve(count);
        
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<> dis(0.0, 1.0);
        
        switch (pattern) {
            case RANDOM_ACCESS:
                generateRandomOperations(operations, count, key_range, get_ratio, gen, dis);
                break;
            case SEQUENTIAL_ACCESS:
                generateSequentialOperations(operations, count, key_range, get_ratio);
                break;
            case LOCALIZED_ACCESS:
                generateLocalizedOperations(operations, count, key_range, get_ratio, gen, dis);
                break;
            case ZIPF_ACCESS:
                generateZipfOperations(operations, count, key_range, get_ratio, gen);
                break;
            case MIXED_ACCESS:
                generateMixedOperations(operations, count, key_range, get_ratio, gen, dis);
                break;
        }
        
        return operations;
    }
    
private:
    static void generateRandomOperations(std::vector<int>& operations, int count, int key_range,
                                        double get_ratio, std::mt19937& gen, 
                                        std::uniform_real_distribution<>& dis) {
        std::uniform_int_distribution<> key_dis(0, key_range - 1);
        
        for (int i = 0; i < count; ++i) {
            if (dis(gen) < get_ratio) {
                operations.push_back(-key_dis(gen)); // GET
            } else {
                operations.push_back(key_dis(gen));  // PUT
            }
        }
    }
    
    static void generateSequentialOperations(std::vector<int>& operations, int count, 
                                           int key_range, double get_ratio) {
        for (int i = 0; i < count; ++i) {
            int key = i % key_range;
            if (i % 3 == 0) { // Примерное соотношение
                operations.push_back(-key); // GET
            } else {
                operations.push_back(key);  // PUT
            }
        }
    }
    
    static void generateLocalizedOperations(std::vector<int>& operations, int count,
                                          int key_range, double get_ratio,
                                          std::mt19937& gen, 
                                          std::uniform_real_distribution<>& dis) {
        std::normal_distribution<> normal_dis(key_range / 2.0, key_range / 6.0);
        
        for (int i = 0; i < count; ++i) {
            int key = static_cast<int>(std::round(normal_dis(gen)));
            key = std::max(0, std::min(key_range - 1, key));
            
            if (dis(gen) < get_ratio) {
                operations.push_back(-key); // GET
            } else {
                operations.push_back(key);  // PUT
            }
        }
    }
    
    static void generateZipfOperations(std::vector<int>& operations, int count,
                                     int key_range, double get_ratio,
                                     std::mt19937& gen) {
        // Упрощенное распределение Ципфа
        std::vector<double> probabilities(key_range);
        double sum = 0.0;
        
        for (int i = 0; i < key_range; ++i) {
            probabilities[i] = 1.0 / (i + 2); // +2 чтобы избежать деления на 0
            sum += probabilities[i];
        }
        
        for (int i = 0; i < key_range; ++i) {
            probabilities[i] /= sum;
        }
        
        std::discrete_distribution<> zipf_dis(probabilities.begin(), probabilities.end());
        std::uniform_real_distribution<> ratio_dis(0.0, 1.0);
        
        for (int i = 0; i < count; ++i) {
            int key = zipf_dis(gen);
            if (ratio_dis(gen) < get_ratio) {
                operations.push_back(-key); // GET
            } else {
                operations.push_back(key);  // PUT
            }
        }
    }
    
    static void generateMixedOperations(std::vector<int>& operations, int count,
                                      int key_range, double get_ratio,
                                      std::mt19937& gen, 
                                      std::uniform_real_distribution<>& dis) {
        // Чередуем разные паттерны
        for (int i = 0; i < count; ++i) {
            int key;
            if (i % 1000 < 300) {
                // Случайный доступ
                key = gen() % key_range;
            } else if (i % 1000 < 600) {
                // Локализованный доступ
                key = (gen() % (key_range / 10)) + (key_range / 3);
            } else {
                // Последовательный доступ
                key = i % key_range;
            }
            
            key = std::max(0, std::min(key_range - 1, key));
            
            if (dis(gen) < get_ratio) {
                operations.push_back(-key); // GET
            } else {
                operations.push_back(key);  // PUT
            }
        }
    }
};

#endif // TEST_DATA_GENERATOR_H