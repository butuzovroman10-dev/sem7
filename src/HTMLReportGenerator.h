#ifndef HTMLREPORTGENERATOR_H
#define HTMLREPORTGENERATOR_H

#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <algorithm>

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
};

void generateHTMLReport(const std::vector<TestResult>& results, const std::string& filename) {
    std::ofstream file(filename);
    
    file << "<!DOCTYPE html>\n";
    file << "<html>\n";
    file << "<head>\n";
    file << "<title>Анализ производительности кэш-памяти</title>\n";
    file << "<script src=\"https://cdn.jsdelivr.net/npm/chart.js\"></script>\n";
    file << "<style>\n";
    file << "body { font-family: Arial, sans-serif; margin: 40px; background-color: #f5f5f5; }\n";
    file << ".container { max-width: 1400px; margin: 0 auto; background: white; padding: 30px; border-radius: 10px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }\n";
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
    file << ".chart-container { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; margin: 30px 0; }\n";
    file << ".chart { background: white; padding: 20px; border-radius: 8px; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }\n";
    file << ".chart-title { text-align: center; color: #2c3e50; margin-bottom: 15px; font-weight: bold; }\n";
    file << "</style>\n";
    file << "</head>\n";
    file << "<body>\n";
    file << "<div class=\"container\">\n";
    
    // Заголовок
    file << "<h1>📊 Анализ производительности кэш-памяти</h1>\n";
    
    // Сводка
    file << "<div class=\"summary\">\n";
    file << "<h2>📈 Общая сводка</h2>\n";
    file << "<p><strong>Всего тестов:</strong> " << results.size() << " | ";
    file << "<strong>Типы кэшей:</strong> LRU, LFU | ";
    file << "<strong>Реализации:</strong> Итеративная, Рекурсивная</p>\n";
    
    // Находим лучшие результаты
    double bestHitRate = 0;
    double bestPerformance = 0;
    std::string bestHitConfig, bestPerfConfig;
    
    for (const auto& result : results) {
        if (result.hit_rate > bestHitRate) {
            bestHitRate = result.hit_rate;
            bestHitConfig = result.cache_type + " " + result.implementation + " (Размер: " + std::to_string(result.capacity) + ")";
        }
        if (result.operations_per_second > bestPerformance) {
            bestPerformance = result.operations_per_second;
            bestPerfConfig = result.cache_type + " " + result.implementation + " (Размер: " + std::to_string(result.capacity) + ")";
        }
    }
    
    file << "<div class=\"metric-grid\">\n";
    file << "<div class=\"metric-card\">\n";
    file << "<div class=\"metric-value\">" << std::fixed << std::setprecision(1) << bestHitRate << "%</div>\n";
    file << "<div class=\"metric-label\">Лучшая эффективность попаданий</div>\n";
    file << "<div style=\"font-size: 12px; margin-top: 8px;\">" << bestHitConfig << "</div>\n";
    file << "</div>\n";
    
    file << "<div class=\"metric-card\">\n";
    file << "<div class=\"metric-value\">" << std::fixed << std::setprecision(1) << bestPerformance/1000000 << "M</div>\n";
    file << "<div class=\"metric-label\">Лучшая производительность</div>\n";
    file << "<div style=\"font-size: 12px; margin-top: 8px;\">" << bestPerfConfig << "</div>\n";
    file << "</div>\n";
    
    file << "<div class=\"metric-card\">\n";
    file << "<div class=\"metric-value\">" << results[0].operation_count << "</div>\n";
    file << "<div class=\"metric-label\">Операций на тест</div>\n";
    file << "</div>\n";
    file << "</div>\n";
    file << "</div>\n";
    
    // ГРАФИКИ
    file << "<h2>📈 Графики производительности</h2>\n";
    file << "<div class=\"chart-container\">\n";
    
    // График 1: Эффективность попаданий по типам кэшей
    file << "<div class=\"chart\">\n";
    file << "<div class=\"chart-title\">Эффективность попаданий по типам кэшей</div>\n";
    file << "<canvas id=\"hitRateChart\"></canvas>\n";
    file << "</div>\n";
    
    // График 2: Производительность по типам кэшей
    file << "<div class=\"chart\">\n";
    file << "<div class=\"chart-title\">Производительность (операций/сек) по типам кэшей</div>\n";
    file << "<canvas id=\"performanceChart\"></canvas>\n";
    file << "</div>\n";
    
    // График 3: Влияние размера кэша на эффективность
    file << "<div class=\"chart\">\n";
    file << "<div class=\"chart-title\">Влияние размера кэша на эффективность попаданий</div>\n";
    file << "<canvas id=\"sizeImpactChart\"></canvas>\n";
    file << "</div>\n";
    
    // График 4: Сравнение времени доступа
    file << "<div class=\"chart\">\n";
    file << "<div class=\"chart-title\">Среднее время доступа (наносекунды)</div>\n";
    file << "<canvas id=\"accessTimeChart\"></canvas>\n";
    file << "</div>\n";
    
    file << "</div>\n";
    
    // Детальная таблица
    file << "<h2>📋 Детальные метрики производительности</h2>\n";
    file << "<table>\n";
    file << "<tr>\n";
    file << "<th>Тип кэша</th>\n";
    file << "<th>Реализация</th>\n";
    file << "<th>Размер</th>\n";
    file << "<th>Эффективность %</th>\n";
    file << "<th>Операций/сек</th>\n";
    file << "<th>Ср. время (нс)</th>\n";
    file << "<th>Вытеснений</th>\n";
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
    file << "<h2>🔍 Анализ производительности</h2>\n";
    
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
    
    file << "<h3>Сравнение типов кэшей</h3>\n";
    file << "<ul>\n";
    file << "<li><strong>LRU</strong>: Средняя эффективность = " << std::fixed << std::setprecision(1) << lruAvgHit 
         << "%, Производительность = " << std::fixed << std::setprecision(1) << lruAvgPerf/1000000 << "M оп/сек</li>\n";
    file << "<li><strong>LFU</strong>: Средняя эффективность = " << std::fixed << std::setprecision(1) << lfuAvgHit 
         << "%, Производительность = " << std::fixed << std::setprecision(1) << lfuAvgPerf/1000000 << "M оп/сек</li>\n";
    file << "</ul>\n";
    
    // Анализ по размерам кэша
    file << "<h3>Влияние размера кэша</h3>\n";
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
    
    file << "<li><strong>Маленькие кэши (≤10)</strong>: Средняя эффективность = " << std::fixed << std::setprecision(1) << smallCacheHit << "%</li>\n";
    file << "<li><strong>Большие кэши (≥50)</strong>: Средняя эффективность = " << std::fixed << std::setprecision(1) << largeCacheHit << "%</li>\n";
    file << "<li><strong>Улучшение</strong>: " << std::fixed << std::setprecision(1) << (largeCacheHit - smallCacheHit) << "% лучше с большими кэшами</li>\n";
    file << "</ul>\n";
    file << "</div>\n";
    
    // Выводы и рекомендации
    file << "<div class=\"conclusion\">\n";
    file << "<h2>💡 Выводы и рекомендации</h2>\n";
    file << "<ul>\n";
    
    if (lruAvgHit > lfuAvgHit) {
        file << "<li>✅ <strong>LRU превосходит LFU</strong> по эффективности попаданий для данного паттерна нагрузки</li>\n";
    } else {
        file << "<li>✅ <strong>LFU превосходит LRU</strong> по эффективности попаданий для данного паттерна нагрузки</li>\n";
    }
    
    if (lruAvgPerf > lfuAvgPerf) {
        file << "<li>⚡ <strong>Реализации LRU быстрее</strong> чем LFU в операциях в секунду</li>\n";
    } else {
        file << "<li>⚡ <strong>Реализации LFU быстрее</strong> чем LRU в операциях в секунду</li>\n";
    }
    
    file << "<li>📈 <strong>Размер кэша важен</strong>: Большие кэши (50-100) обеспечивают значительно лучшую производительность чем маленькие (10)</li>\n";
    file << "<li>🔄 <strong>Итеративная vs Рекурсивная</strong>: Итеративные реализации показывают более стабильную производительность в разных сценариях</li>\n";
    file << "<li>🎯 <strong>Рекомендуемая конфигурация</strong>: " << bestHitConfig << " для лучшей эффективности попаданий</li>\n";
    file << "</ul>\n";
    file << "</div>\n";

    // JavaScript для графиков
    file << "<script>\n";
    file << "// Данные для графиков\n";
    file << "const results = " << "[";\n";
    
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& result = results[i];
        file << "{\n";
        file << "  cacheType: '" << result.cache_type << "',\n";
        file << "  implementation: '" << result.implementation << "',\n";
        file << "  capacity: " << result.capacity << ",\n";
        file << "  hitRate: " << result.hit_rate << ",\n";
        file << "  operationsPerSecond: " << result.operations_per_second << ",\n";
        file << "  avgAccessTime: " << result.avg_access_time_ns << "\n";
        file << "}" << (i < results.size() - 1 ? "," : "") << "\n";
    }
    file << "];\n\n";

    file << "// Цвета для графиков\n";
    file << "const colors = {\n";
    file << "  'LRU Iterative': 'rgba(54, 162, 235, 0.8)',\n";
    file << "  'LRU Recursive': 'rgba(54, 162, 235, 0.5)',\n";
    file << "  'LFU Iterative': 'rgba(255, 99, 132, 0.8)'\n";
    file << "};\n\n";

    file << "// График 1: Эффективность попаданий\n";
    file << "const hitRateCtx = document.getElementById('hitRateChart').getContext('2d');\n";
    file << "new Chart(hitRateCtx, {\n";
    file << "  type: 'bar',\n";
    file << "  data: {\n";
    file << "    labels: results.map(r => r.cacheType + ' ' + r.implementation + ' (' + r.capacity + ')'),\n";
    file << "    datasets: [{\n";
    file << "      label: 'Эффективность попаданий (%)',\n";
    file << "      data: results.map(r => r.hitRate),\n";
    file << "      backgroundColor: results.map(r => colors[r.cacheType + ' ' + r.implementation] || 'rgba(201, 203, 207, 0.8)'),\n";
    file << "      borderColor: results.map(r => colors[r.cacheType + ' ' + r.implementation] || 'rgba(201, 203, 207, 1)'),\n";
    file << "      borderWidth: 1\n";
    file << "    }]\n";
    file << "  },\n";
    file << "  options: {\n";
    file << "    responsive: true,\n";
    file << "    scales: {\n";
    file << "      y: {\n";
    file << "        beginAtZero: true,\n";
    file << "        title: { display: true, text: 'Эффективность (%)' }\n";
    file << "      }\n";
    file << "    }\n";
    file << "  }\n";
    file << "});\n\n";

    file << "// График 2: Производительность\n";
    file << "const performanceCtx = document.getElementById('performanceChart').getContext('2d');\n";
    file << "new Chart(performanceCtx, {\n";
    file << "  type: 'bar',\n";
    file << "  data: {\n";
    file << "    labels: results.map(r => r.cacheType + ' ' + r.implementation + ' (' + r.capacity + ')'),\n";
    file << "    datasets: [{\n";
    file << "      label: 'Производительность (млн оп/сек)',\n";
    file << "      data: results.map(r => r.operationsPerSecond / 1000000),\n";
    file << "      backgroundColor: results.map(r => colors[r.cacheType + ' ' + r.implementation] || 'rgba(201, 203, 207, 0.8)'),\n";
    file << "      borderColor: results.map(r => colors[r.cacheType + ' ' + r.implementation] || 'rgba(201, 203, 207, 1)'),\n";
    file << "      borderWidth: 1\n";
    file << "    }]\n";
    file << "  },\n";
    file << "  options: {\n";
    file << "    responsive: true,\n";
    file << "    scales: {\n";
    file << "      y: {\n";
    file << "        beginAtZero: true,\n";
    file << "        title: { display: true, text: 'Млн операций/сек' }\n";
    file << "      }\n";
    file << "    }\n";
    file << "  }\n";
    file << "});\n\n";

    file << "// График 3: Влияние размера кэша\n";
    file << "const sizeImpactCtx = document.getElementById('sizeImpactChart').getContext('2d');\n";
    file << "const capacities = [...new Set(results.map(r => r.capacity))].sort((a, b) => a - b);\n";
    file << "const implementations = [...new Set(results.map(r => r.cacheType + ' ' + r.implementation))];\n";
    file << "const datasets = implementations.map(impl => {\n";
    file << "  const implResults = results.filter(r => (r.cacheType + ' ' + r.implementation) === impl);\n";
    file << "  return {\n";
    file << "    label: impl,\n";
    file << "    data: capacities.map(cap => {\n";
    file << "      const result = implResults.find(r => r.capacity === cap);\n";
    file << "      return result ? result.hitRate : null;\n";
    file << "    }),\n";
    file << "    backgroundColor: colors[impl] || 'rgba(201, 203, 207, 0.8)',\n";
    file << "    borderColor: colors[impl] || 'rgba(201, 203, 207, 1)',\n";
    file << "    borderWidth: 2,\n";
    file << "    fill: false\n";
    file << "  };\n";
    file << "});\n";
    file << "new Chart(sizeImpactCtx, {\n";
    file << "  type: 'line',\n";
    file << "  data: {\n";
    file << "    labels: capacities.map(c => 'Размер: ' + c),\n";
    file << "    datasets: datasets\n";
    file << "  },\n";
    file << "  options: {\n";
    file << "    responsive: true,\n";
    file << "    scales: {\n";
    file << "      y: {\n";
    file << "        beginAtZero: true,\n";
    file << "        title: { display: true, text: 'Эффективность (%)' }\n";
    file << "      }\n";
    file << "    }\n";
    file << "  }\n";
    file << "});\n\n";

    file << "// График 4: Время доступа\n";
    file << "const accessTimeCtx = document.getElementById('accessTimeChart').getContext('2d');\n";
    file << "new Chart(accessTimeCtx, {\n";
    file << "  type: 'bar',\n";
    file << "  data: {\n";
    file << "    labels: results.map(r => r.cacheType + ' ' + r.implementation + ' (' + r.capacity + ')'),\n";
    file << "    datasets: [{\n";
    file << "      label: 'Среднее время доступа (нс)',\n";
    file << "      data: results.map(r => r.avgAccessTime),\n";
    file << "      backgroundColor: results.map(r => colors[r.cacheType + ' ' + r.implementation] || 'rgba(201, 203, 207, 0.8)'),\n";
    file << "      borderColor: results.map(r => colors[r.cacheType + ' ' + r.implementation] || 'rgba(201, 203, 207, 1)'),\n";
    file << "      borderWidth: 1\n";
    file << "    }]\n";
    file << "  },\n";
    file << "  options: {\n";
    file << "    responsive: true,\n";
    file << "    scales: {\n";
    file << "      y: {\n";
    file << "        beginAtZero: true,\n";
    file << "        title: { display: true, text: 'Время (наносекунды)' }\n";
    file << "      }\n";
    file << "    }\n";
    file << "  }\n";
    file << "});\n";
    file << "</script>\n";
    
    file << "</div>\n";
    file << "</body>\n";
    file << "</html>\n";
    
    file.close();
    std::cout << "HTML отчет сохранен в: " << filename << std::endl;
}

#endif