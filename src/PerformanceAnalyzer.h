#ifndef PERFORMANCE_ANALYZER_H
#define PERFORMANCE_ANALYZER_H

#include "Cache.h"
#include <vector>
#include <memory>
#include <string>
#include <fstream>
#include <iostream>
#include <chrono>

struct TestResult {
    std::string cache_type;
    std::string implementation;
    size_t capacity;
    size_t operation_count;
    double hit_rate;
    double miss_rate;
    double avg_access_time_ns;
    long long total_time_ns;
    long long evictions;
    double operations_per_second;
    int max_recursion_depth;
    long total_recursive_calls;
    double memory_usage_mb;
    double warmup_time_ops;
};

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
        size_t warmup_ops = 0;
        bool warmed_up = false;
        
        for (size_t i = 0; i < operations.size(); ++i) {
            int op = operations[i];
            if (op >= 0) {
                cache->put(op, op * 10);
            } else {
                cache->get(-op, value);
            }
            
            // Определяем момент прогрева кэша
            if (!warmed_up && cache->getMetrics().hitRate() > 50.0) {
                warmup_ops = i + 1;
                warmed_up = true;
            }
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        
        const CacheMetrics& metrics = cache->getMetrics();
        double ops_per_sec = metrics.total_operations > 0 ? 
            (double)metrics.total_operations / (duration.count() / 1e9) : 0.0;
        
        // Расчет использования памяти (приблизительный)
        double memory_usage_mb = calculateMemoryUsage(*cache);
        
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
            cache->getTotalRecursiveCalls(),
            memory_usage_mb,
            static_cast<double>(warmed_up ? warmup_ops : operations.size())
        };
        
        results.push_back(result);
        
        std::cout << "Test: " << name << " (" << impl << "), Capacity: " << capacity 
                  << ", Pattern: " << test_pattern
                  << "\n  Hit Rate: " << result.hit_rate << "%"
                  << ", Ops/sec: " << result.operations_per_second
                  << ", Avg Time: " << result.avg_access_time_ns << " ns"
                  << ", Memory: " << result.memory_usage_mb << " MB"
                  << ", Recursive Depth: " << result.max_recursion_depth
                  << "\n";
    }
    
    const std::vector<TestResult>& getResults() const { return results; }
    void clearResults() { results.clear(); }
    
private:
    template<typename CacheType>
    double calculateMemoryUsage(const CacheType& cache) {
        // Приблизительный расчет использования памяти
        size_t estimated_size = sizeof(cache) + 
                               cache.getCapacity() * (sizeof(int) * 2 + sizeof(void*) * 2);
        return estimated_size / (1024.0 * 1024.0); // Convert to MB
    }
};

#endif // PERFORMANCE_ANALYZER_H