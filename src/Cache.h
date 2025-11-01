#ifndef CACHE_H
#define CACHE_H

#include <unordered_map>
#include <list>
#include <chrono>
#include <string>
#include <vector>

struct CacheMetrics {
    long long hits = 0;
    long long misses = 0;
    long long total_operations = 0;
    long long total_time_ns = 0;
    long long evictions = 0;
    size_t memory_usage = 0;
    size_t peak_memory = 0;
    std::vector<double> hit_rates_over_time;
    
    double hitRate() const {
        return total_operations > 0 ? (double)hits / total_operations * 100.0 : 0.0;
    }
    
    double missRate() const {
        return total_operations > 0 ? (double)misses / total_operations * 100.0 : 0.0;
    }
    
    double averageAccessTime() const {
        return total_operations > 0 ? (double)total_time_ns / total_operations : 0.0;
    }
    
    void recordHitRate() {
        hit_rates_over_time.push_back(hitRate());
    }
};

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
    
    // Виртуальные методы для рекурсивной глубины (для анализа)
    virtual int getMaxRecursionDepth() const { return 0; }
    virtual long getTotalRecursiveCalls() const { return 0; }
};

#endif // CACHE_H