#ifndef CSV_EXPORTER_H
#define CSV_EXPORTER_H

#include "PerformanceAnalyzer.h"
#include <fstream>
#include <iostream>

class CSVExporter {
public:
    static void exportResults(const std::vector<TestResult>& results, const std::string& filename) {
        std::ofstream file(filename);
        file << "CacheType,Implementation,Capacity,Operations,HitRate%,MissRate%,"
             << "AvgAccessTimeNs,TotalTimeNs,Evictions,OpsPerSecond,"
             << "MaxRecursionDepth,TotalRecursiveCalls,MemoryUsageMB,WarmupTimeOps\n";
        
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
                 << result.total_recursive_calls << ","
                 << result.memory_usage_mb << ","
                 << result.warmup_time_ops << "\n";
        }
        
        file.close();
        std::cout << "CSV report saved to: " << filename << std::endl;
    }
};

#endif // CSV_EXPORTER_H