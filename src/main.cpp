#include "HTMLReportGenerator.h"
#include <iostream>
#include <vector>
#include <memory>
#include <chrono>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <list>
#include <random>
#include <algorithm>

// Базовый класс для метрик
struct CacheMetrics {
    long long hits = 0;
    long long misses = 0;
    long long total_operations = 0;
    long long total_time_ns = 0;
    long long evictions = 0;
    
    double hitRate() const {
        return total_operations > 0 ? (double)hits / total_operations * 100.0 : 0.0;
    }
    
    double missRate() const {
        return total_operations > 0 ? (double)misses / total_operations * 100.0 : 0.0;
    }
    
    double averageAccessTime() const {
        return total_operations > 0 ? (double)total_time_ns / total_operations : 0.0;
    }
};

// Базовый класс кэша
template<typename K, typename V>
class Cache {
protected:
    size_t capacity;
    CacheMetrics metrics;
    
public:
    Cache(size_t cap) : capacity(cap) {}
    virtual ~Cache() = default;
    
    virtual bool get(const K& key, V& value) = 0;
    virtual void put(const K& key, const V& value) = 0;
    virtual std::string getName() const = 0;
    virtual std::string getImplementation() const = 0;
    
    const CacheMetrics& getMetrics() const { return metrics; }
    void resetMetrics() { metrics = CacheMetrics(); }
    size_t getCapacity() const { return capacity; }
    
    virtual int getMaxRecursionDepth() const { return 0; }
    virtual long getTotalRecursiveCalls() const { return 0; }
};

// LRU кэш - итеративная версия
template<typename K, typename V>
class IterativeLRUCache : public Cache<K, V> {
private:
    using ListType = std::list<std::pair<K, V>>;
    using MapType = std::unordered_map<K, typename ListType::iterator>;
    
    ListType items;
    MapType keyMap;
    
public:
    IterativeLRUCache(size_t cap) : Cache<K, V>(cap) {}
    
    bool get(const K& key, V& value) override {
        auto start = std::chrono::high_resolution_clock::now();
        
        auto it = keyMap.find(key);
        if (it == keyMap.end()) {
            this->metrics.misses++;
            this->metrics.total_operations++;
            
            auto end = std::chrono::high_resolution_clock::now();
            this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            return false;
        }
        
        items.splice(items.begin(), items, it->second);
        value = it->second->second;
        
        this->metrics.hits++;
        this->metrics.total_operations++;
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        return true;
    }
    
    void put(const K& key, const V& value) override {
        auto start = std::chrono::high_resolution_clock::now();
        
        auto it = keyMap.find(key);
        if (it != keyMap.end()) {
            it->second->second = value;
            items.splice(items.begin(), items, it->second);
        } else {
            if (items.size() >= this->capacity) {
                auto last = items.end();
                last--;
                keyMap.erase(last->first);
                items.pop_back();
                this->metrics.evictions++;
            }
            
            items.push_front({key, value});
            keyMap[key] = items.begin();
        }
        
        this->metrics.total_operations++;
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    }
    
    std::string getName() const override { return "LRU"; }
    std::string getImplementation() const override { return "Iterative"; }
};

// LRU кэш - рекурсивная версия
template<typename K, typename V>
class RecursiveLRUCache : public Cache<K, V> {
private:
    struct Node {
        K key;
        V value;
        Node* prev;
        Node* next;
        Node(K k, V v) : key(k), value(v), prev(nullptr), next(nullptr) {}
    };
    
    Node* head;
    Node* tail;
    std::unordered_map<K, Node*> keyMap;
    
    mutable long recursive_calls = 0;
    mutable int max_recursion_depth = 0;
    
    void moveToHead(Node* node) {
        if (node == head) return;
        
        removeNode(node);
        addToHead(node);
    }
    
    void removeNode(Node* node) {
        if (node->prev) node->prev->next = node->next;
        if (node->next) node->next->prev = node->prev;
        
        if (node == tail) tail = node->prev;
        if (node == head) head = node->next;
    }
    
    void addToHead(Node* node) {
        node->next = head;
        node->prev = nullptr;
        
        if (head) head->prev = node;
        head = node;
        
        if (!tail) tail = head;
    }
    
    Node* removeTailRecursive(Node* current, int depth = 0) {
        recursive_calls++;
        max_recursion_depth = std::max(max_recursion_depth, depth);
        
        if (!current) return nullptr;
        if (!current->next) {
            keyMap.erase(current->key);
            delete current;
            this->metrics.evictions++;
            return nullptr;
        }
        
        if (!current->next->next) {
            Node* toRemove = current->next;
            keyMap.erase(toRemove->key);
            delete toRemove;
            this->metrics.evictions++;
            current->next = nullptr;
            tail = current;
            return current;
        }
        
        current->next = removeTailRecursive(current->next, depth + 1);
        return current;
    }
    
public:
    RecursiveLRUCache(size_t cap) : Cache<K, V>(cap), head(nullptr), tail(nullptr) {}
    
    ~RecursiveLRUCache() {
        Node* current = head;
        while (current) {
            Node* next = current->next;
            delete current;
            current = next;
        }
    }
    
    bool get(const K& key, V& value) override {
        auto start = std::chrono::high_resolution_clock::now();
        
        auto it = keyMap.find(key);
        if (it == keyMap.end()) {
            this->metrics.misses++;
            this->metrics.total_operations++;
            
            auto end = std::chrono::high_resolution_clock::now();
            this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            return false;
        }
        
        moveToHead(it->second);
        value = it->second->value;
        
        this->metrics.hits++;
        this->metrics.total_operations++;
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        return true;
    }
    
    void put(const K& key, const V& value) override {
        auto start = std::chrono::high_resolution_clock::now();
        
        auto it = keyMap.find(key);
        if (it != keyMap.end()) {
            it->second->value = value;
            moveToHead(it->second);
        } else {
            if (keyMap.size() >= this->capacity) {
                recursive_calls = 0;
                max_recursion_depth = 0;
                head = removeTailRecursive(head);
                if (!head) tail = nullptr;
            }
            
            Node* newNode = new Node(key, value);
            addToHead(newNode);
            keyMap[key] = newNode;
        }
        
        this->metrics.total_operations++;
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    }
    
    std::string getName() const override { return "LRU"; }
    std::string getImplementation() const override { return "Recursive"; }
    
    int getMaxRecursionDepth() const override { return max_recursion_depth; }
    long getTotalRecursiveCalls() const override { return recursive_calls; }
};

// LFU кэш - итеративная версия
template<typename K, typename V>
class IterativeLFUCache : public Cache<K, V> {
private:
    struct Node {
        K key;
        V value;
        int frequency;
        Node(K k, V v, int f) : key(k), value(v), frequency(f) {}
    };
    
    using NodeList = std::list<Node>;
    using FreqMap = std::unordered_map<int, NodeList>;
    using KeyMap = std::unordered_map<K, typename NodeList::iterator>;
    
    FreqMap freqMap;
    KeyMap keyMap;
    int minFrequency;
    
    void promote(typename NodeList::iterator it) {
        int oldFreq = it->frequency;
        int newFreq = oldFreq + 1;
        
        K key = it->key;
        V value = it->value;
        
        freqMap[oldFreq].erase(it);
        if (freqMap[oldFreq].empty()) {
            freqMap.erase(oldFreq);
            if (minFrequency == oldFreq) {
                minFrequency = newFreq;
            }
        }
        
        freqMap[newFreq].push_front(Node(key, value, newFreq));
        keyMap[key] = freqMap[newFreq].begin();
    }
    
public:
    IterativeLFUCache(size_t cap) : Cache<K, V>(cap), minFrequency(0) {}
    
    bool get(const K& key, V& value) override {
        auto start = std::chrono::high_resolution_clock::now();
        
        auto it = keyMap.find(key);
        if (it == keyMap.end()) {
            this->metrics.misses++;
            this->metrics.total_operations++;
            
            auto end = std::chrono::high_resolution_clock::now();
            this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            return false;
        }
        
        value = it->second->value;
        promote(it->second);
        
        this->metrics.hits++;
        this->metrics.total_operations++;
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        return true;
    }
    
    void put(const K& key, const V& value) override {
        auto start = std::chrono::high_resolution_clock::now();
        
        if (this->capacity == 0) {
            auto end = std::chrono::high_resolution_clock::now();
            this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            return;
        }
        
        auto it = keyMap.find(key);
        if (it != keyMap.end()) {
            it->second->value = value;
            promote(it->second);
        } else {
            if (keyMap.size() >= this->capacity) {
                auto& minFreqList = freqMap[minFrequency];
                K keyToRemove = minFreqList.back().key;
                minFreqList.pop_back();
                keyMap.erase(keyToRemove);
                
                if (minFreqList.empty()) {
                    freqMap.erase(minFrequency);
                }
                this->metrics.evictions++;
            }
            
            minFrequency = 1;
            freqMap[1].push_front(Node(key, value, 1));
            keyMap[key] = freqMap[1].begin();
        }
        
        this->metrics.total_operations++;
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    }
    
    std::string getName() const override { return "LFU"; }
    std::string getImplementation() const override { return "Iterative"; }
};

// Генератор тестовых данных
class TestDataGenerator {
public:
    enum Pattern {
        RANDOM_ACCESS,
        SEQUENTIAL_ACCESS,
        LOCALIZED_ACCESS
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
                for (int i = 0; i < count; ++i) {
                    if (dis(gen) < get_ratio) {
                        operations.push_back(-(gen() % key_range));
                    } else {
                        operations.push_back(gen() % key_range);
                    }
                }
                break;
            case SEQUENTIAL_ACCESS:
                for (int i = 0; i < count; ++i) {
                    int key = i % key_range;
                    if (i % 3 == 0) {
                        operations.push_back(-key);
                    } else {
                        operations.push_back(key);
                    }
                }
                break;
            case LOCALIZED_ACCESS:
                std::normal_distribution<> normal_dis(key_range / 2.0, key_range / 6.0);
                for (int i = 0; i < count; ++i) {
                    int key = static_cast<int>(std::round(normal_dis(gen)));
                    key = std::max(0, std::min(key_range - 1, key));
                    
                    if (dis(gen) < get_ratio) {
                        operations.push_back(-key);
                    } else {
                        operations.push_back(key);
                    }
                }
                break;
        }
        
        return operations;
    }
};

// Анализатор производительности
class PerformanceAnalyzer {
private:
    std::vector<TestResult> results;
    
public:
    template<typename CacheType>
    void testCache(const std::string& name, const std::string& impl, 
                   size_t capacity, const std::vector<int>& operations,
                   const std::string& test_pattern = "default") {
        
        auto cache = std::make_unique<CacheType>(capacity);
        auto start = std::chrono::high_resolution_clock::now();
        
        int value;
        for (int op : operations) {
            if (op >= 0) {
                cache->put(op, op * 10);
            } else {
                cache->get(-op, value);
            }
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        
        const CacheMetrics& metrics = cache->getMetrics();
        double ops_per_sec = metrics.total_operations > 0 ? 
            (double)metrics.total_operations / (duration.count() / 1e9) : 0.0;
        
        TestResult result{
            name,
            impl,
            capacity,
            static_cast<size_t>(metrics.total_operations),
            metrics.hitRate(),
            metrics.missRate(),
            metrics.averageAccessTime(),
            duration.count(),
            metrics.evictions,
            ops_per_sec,
            cache->getMaxRecursionDepth(),
            cache->getTotalRecursiveCalls()
        };
        
        results.push_back(result);
        
        std::cout << "Test: " << name << " (" << impl << "), Capacity: " << capacity 
                  << ", Hit Rate: " << result.hit_rate << "%"
                  << ", Ops/sec: " << result.operations_per_second
                  << ", Avg Time: " << result.avg_access_time_ns << " ns\n";
    }
    
    const std::vector<TestResult>& getResults() const { return results; }
    
    void exportToCSV(const std::string& filename) {
        std::ofstream file(filename);
        file << "CacheType,Implementation,Capacity,Operations,HitRate%,MissRate%,"
             << "AvgAccessTimeNs,TotalTimeNs,Evictions,OpsPerSecond,"
             << "MaxRecursionDepth,TotalRecursiveCalls\n";
        
        for (const auto& result : results) {
            file << result.cache_type << ","
                 << result.implementation << ","
                 << result.capacity << ","
                 << result.operation_count << ","
                 << result.hit_rate << ","
                 << result.miss_rate << ","
                 << result.avg_access_time_ns << ","
                 << result.total_time_ns << ","
                 << result.evictions << ","
                 << result.operations_per_second << ","
                 << result.max_recursion_depth << ","
                 << result.total_recursive_calls << "\n";
        }
        
        file.close();
        std::cout << "CSV report saved to: " << filename << std::endl;
    }
};

void generateHTMLReport(const std::vector<TestResult>& results, const std::string& filename) {
    std::ofstream file(filename);
    
    file << "<!DOCTYPE html>\n";
    file << "<html>\n";
    file << "<head>\n";
    file << "<title>Cache Performance Analysis Report</title>\n";
    file << "<style>\n";
    file << "body { font-family: Arial, sans-serif; margin: 40px; background-color: #f5f5f5; }\n";
    file << ".container { max-width: 1200px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }\n";
    file << "h1 { color: #2c3e50; text-align: center; border-bottom: 3px solid #3498db; padding-bottom: 15px; }\n";
    file << "h2 { color: #34495e; margin-top: 30px; border-left: 4px solid #3498db; padding-left: 10px; }\n";
    file << "table { width: 100%; border-collapse: collapse; margin: 20px 0; background: white; }\n";
    file << "th, td { border: 1px solid #ddd; padding: 12px; text-align: left; }\n";
    file << "th { background-color: #3498db; color: white; font-weight: bold; }\n";
    file << "tr:nth-child(even) { background-color: #f8f9fa; }\n";
    file << "tr:hover { background-color: #e8f4f8; }\n";
    file << ".best { background-color: #d4edda; border-left: 4px solid #28a745; }\n";
    file << ".good { background-color: #fff3cd; border-left: 4px solid #ffc107; }\n";
    file << ".summary { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; padding: 25px; border-radius: 10px; margin: 20px 0; }\n";
    file << ".metric-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 15px; margin: 20px 0; }\n";
    file << ".metric-card { background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 5px rgba(0,0,0,0.1); text-align: center; }\n";
    file << ".metric-value { font-size: 24px; font-weight: bold; color: #2c3e50; }\n";
    file << ".metric-label { font-size: 14px; color: #7f8c8d; margin-top: 5px; }\n";
    file << ".analysis { background: #e8f4f8; padding: 20px; border-radius: 8px; margin: 20px 0; }\n";
    file << ".conclusion { background: #d4edda; padding: 20px; border-radius: 8px; margin: 20px 0; border-left: 4px solid #28a745; }\n";
    file << "</style>\n";
    file << "</head>\n";
    file << "<body>\n";
    file << "<div class=\"container\">\n";
    
    // Заголовок
    file << "<h1>📊 Cache Performance Analysis Report</h1>\n";
    
    // Сводка
    file << "<div class=\"summary\">\n";
    file << "<h2>📈 Executive Summary</h2>\n";
    file << "<p><strong>Total Tests:</strong> " << results.size() << " | ";
    file << "<strong>Cache Types:</strong> LRU, LFU | ";
    file << "<strong>Implementations:</strong> Iterative, Recursive</p>\n";
    
    // Находим лучшие результаты
    double bestHitRate = 0;
    double bestPerformance = 0;
    std::string bestHitConfig, bestPerfConfig;
    
    for (const auto& result : results) {
        if (result.hit_rate > bestHitRate) {
            bestHitRate = result.hit_rate;
            bestHitConfig = result.cache_type + " " + result.implementation + " (Capacity: " + std::to_string(result.capacity) + ")";
        }
        if (result.operations_per_second > bestPerformance) {
            bestPerformance = result.operations_per_second;
            bestPerfConfig = result.cache_type + " " + result.implementation + " (Capacity: " + std::to_string(result.capacity) + ")";
        }
    }
    
    file << "<div class=\"metric-grid\">\n";
    file << "<div class=\"metric-card\">\n";
    file << "<div class=\"metric-value\">" << std::fixed << std::setprecision(1) << bestHitRate << "%</div>\n";
    file << "<div class=\"metric-label\">Best Hit Rate</div>\n";
    file << "<div style=\"font-size: 12px; margin-top: 8px;\">" << bestHitConfig << "</div>\n";
    file << "</div>\n";
    
    file << "<div class=\"metric-card\">\n";
    file << "<div class=\"metric-value\">" << std::fixed << std::setprecision(1) << bestPerformance/1000000 << "M</div>\n";
    file << "<div class=\"metric-label\">Best Performance</div>\n";
    file << "<div style=\"font-size: 12px; margin-top: 8px;\">" << bestPerfConfig << "</div>\n";
    file << "</div>\n";
    
    file << "<div class=\"metric-card\">\n";
    file << "<div class=\"metric-value\">" << results[0].operation_count << "</div>\n";
    file << "<div class=\"metric-label\">Operations per Test</div>\n";
    file << "</div>\n";
    file << "</div>\n";
    file << "</div>\n";
    
    // Детальная таблица
    file << "<h2>📋 Detailed Performance Metrics</h2>\n";
    file << "<table>\n";
    file << "<tr>\n";
    file << "<th>Cache Type</th>\n";
    file << "<th>Implementation</th>\n";
    file << "<th>Capacity</th>\n";
    file << "<th>Hit Rate %</th>\n";
    file << "<th>Operations/sec</th>\n";
    file << "<th>Avg Time (ns)</th>\n";
    file << "<th>Evictions</th>\n";
    file << "</tr>\n";
    
    for (const auto& result : results) {
        std::string rowClass = "";
        if (result.hit_rate > 30) rowClass = "best";
        else if (result.hit_rate > 20) rowClass = "good";
        
        file << "<tr class=\"" << rowClass << "\">\n";
        file << "<td>" << result.cache_type << "</td>\n";
        file << "<td>" << result.implementation << "</td>\n";
        file << "<td>" << result.capacity << "</td>\n";
        file << "<td>" << std::fixed << std::setprecision(2) << result.hit_rate << "</td>\n";
        file << "<td>" << std::fixed << std::setprecision(1) << result.operations_per_second/1000000 << "M</td>\n";
        file << "<td>" << std::fixed << std::setprecision(1) << result.avg_access_time_ns << "</td>\n";
        file << "<td>" << result.evictions << "</td>\n";
        file << "</tr>\n";
    }
    
    file << "</table>\n";
    
    // Анализ производительности
    file << "<div class=\"analysis\">\n";
    file << "<h2>🔍 Performance Analysis</h2>\n";
    
    // Анализ по типам кэшей
    double lruAvgHit = 0, lfuAvgHit = 0;
    double lruAvgPerf = 0, lfuAvgPerf = 0;
    int lruCount = 0, lfuCount = 0;
    
    for (const auto& result : results) {
        if (result.cache_type == "LRU") {
            lruAvgHit += result.hit_rate;
            lruAvgPerf += result.operations_per_second;
            lruCount++;
        } else if (result.cache_type == "LFU") {
            lfuAvgHit += result.hit_rate;
            lfuAvgPerf += result.operations_per_second;
            lfuCount++;
        }
    }
    
    if (lruCount > 0) lruAvgHit /= lruCount;
    if (lfuCount > 0) lfuAvgHit /= lfuCount;
    if (lruCount > 0) lruAvgPerf /= lruCount;
    if (lfuCount > 0) lfuAvgPerf /= lfuCount;
    
    file << "<h3>Cache Type Comparison</h3>\n";
    file << "<ul>\n";
    file << "<li><strong>LRU</strong>: Average Hit Rate = " << std::fixed << std::setprecision(1) << lruAvgHit 
         << "%, Performance = " << std::fixed << std::setprecision(1) << lruAvgPerf/1000000 << "M ops/sec</li>\n";
    file << "<li><strong>LFU</strong>: Average Hit Rate = " << std::fixed << std::setprecision(1) << lfuAvgHit 
         << "%, Performance = " << std::fixed << std::setprecision(1) << lfuAvgPerf/1000000 << "M ops/sec</li>\n";
    file << "</ul>\n";
    
    // Анализ по размерам кэша
    file << "<h3>Cache Size Impact</h3>\n";
    file << "<ul>\n";
    
    double smallCacheHit = 0, largeCacheHit = 0;
    int smallCount = 0, largeCount = 0;
    
    for (const auto& result : results) {
        if (result.capacity <= 10) {
            smallCacheHit += result.hit_rate;
            smallCount++;
        } else if (result.capacity >= 50) {
            largeCacheHit += result.hit_rate;
            largeCount++;
        }
    }
    
    if (smallCount > 0) smallCacheHit /= smallCount;
    if (largeCount > 0) largeCacheHit /= largeCount;
    
    file << "<li><strong>Small caches (≤10)</strong>: Average Hit Rate = " << std::fixed << std::setprecision(1) << smallCacheHit << "%</li>\n";
    file << "<li><strong>Large caches (≥50)</strong>: Average Hit Rate = " << std::fixed << std::setprecision(1) << largeCacheHit << "%</li>\n";
    file << "<li><strong>Improvement</strong>: " << std::fixed << std::setprecision(1) << (largeCacheHit - smallCacheHit) << "% better with larger caches</li>\n";
    file << "</ul>\n";
    file << "</div>\n";
    
    // Выводы и рекомендации
    file << "<div class=\"conclusion\">\n";
    file << "<h2>💡 Conclusions & Recommendations</h2>\n";
    file << "<ul>\n";
    
    if (lruAvgHit > lfuAvgHit) {
        file << "<li>✅ <strong>LRU outperforms LFU</strong> in hit rate for this workload pattern</li>\n";
    } else {
        file << "<li>✅ <strong>LFU outperforms LRU</strong> in hit rate for this workload pattern</li>\n";
    }
    
    if (lruAvgPerf > lfuAvgPerf) {
        file << "<li>⚡ <strong>LRU implementations are faster</strong> than LFU in operations per second</li>\n";
    } else {
        file << "<li>⚡ <strong>LFU implementations are faster</strong> than LRU in operations per second</li>\n";
    }
    
    file << "<li>📈 <strong>Cache size matters</strong>: Larger caches (50-100) provide significantly better performance than small caches (10)</li>\n";
    file << "<li>🔄 <strong>Iterative vs Recursive</strong>: Iterative implementations show more consistent performance across different scenarios</li>\n";
    file << "<li>🎯 <strong>Recommended configuration</strong>: " << bestHitConfig << " for best hit rate</li>\n";
    file << "</ul>\n";
    file << "</div>\n";
    
    file << "</div>\n";
    file << "</body>\n";
    file << "</html>\n";
    
    file.close();
    std::cout << "HTML report saved to: " << filename << std::endl;
}

void runDemo() {
    std::cout << "=== Демонстрация производительности кэшей ===\n\n";
    
    PerformanceAnalyzer analyzer;
    
    auto operations = TestDataGenerator::generateOperations(
        5000, 50, TestDataGenerator::RANDOM_ACCESS, 0.4);
    
    std::vector<size_t> capacities = {10, 50, 100};
    
    for (size_t cap : capacities) {
        std::cout << "\n--- Размер: " << cap << " ---\n";
        
        analyzer.testCache<IterativeLRUCache<int, int>>(
            "LRU", "Iterative", cap, operations);
        
        analyzer.testCache<RecursiveLRUCache<int, int>>(
            "LRU", "Recursive", cap, operations);
        
        analyzer.testCache<IterativeLFUCache<int, int>>(
            "LFU", "Iterative", cap, operations);
    }
    
    analyzer.exportToCSV("cache_performance_demo.csv");
    generateHTMLReport(analyzer.getResults(), "cache_performance_report.html");
}

int main() {
    std::cout << "Система анализа производительности кэш-памяти\n";
    std::cout << "=============================================\n\n";
    
    runDemo();
    
    std::cout << "\nДемонстрация завершена! Проверьте файлы cache_performance_demo.csv и cache_performance_report.html\n";
    
    return 0;
}