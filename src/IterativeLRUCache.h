#ifndef ITERATIVE_LRU_CACHE_H
#define ITERATIVE_LRU_CACHE_H

#include "Cache.h"
#include <list>
#include <unordered_map>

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
            this->metrics.recordHitRate();
            
            auto end = std::chrono::high_resolution_clock::now();
            this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            return false;
        }
        
        // Перемещаем в начало (самый свежий)
        items.splice(items.begin(), items, it->second);
        value = it->second->second;
        
        this->metrics.hits++;
        this->metrics.total_operations++;
        this->metrics.recordHitRate();
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        return true;
    }
    
    void put(const K& key, const V& value) override {
        auto start = std::chrono::high_resolution_clock::now();
        
        auto it = keyMap.find(key);
        if (it != keyMap.end()) {
            // Обновляем существующий элемент
            it->second->second = value;
            items.splice(items.begin(), items, it->second);
        } else {
            // Добавляем новый элемент
            if (items.size() >= this->capacity) {
                // Удаляем самый старый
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
        this->metrics.recordHitRate();
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    }
    
    std::string getName() const override { return "LRU"; }
    std::string getImplementation() const override { return "Iterative"; }
};

#endif // ITERATIVE_LRU_CACHE_H