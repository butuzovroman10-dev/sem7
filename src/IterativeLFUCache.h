#ifndef ITERATIVE_LFU_CACHE_H
#define ITERATIVE_LFU_CACHE_H

#include "Cache.h"
#include <list>
#include <unordered_map>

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
        
        // Сохраняем данные
        K key = it->key;
        V value = it->value;
        
        // Удаляем из старого списка
        freqMap[oldFreq].erase(it);
        if (freqMap[oldFreq].empty()) {
            freqMap.erase(oldFreq);
            if (minFrequency == oldFreq) {
                minFrequency = newFreq;
            }
        }
        
        // Добавляем в новый список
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
            this->metrics.recordHitRate();
            
            auto end = std::chrono::high_resolution_clock::now();
            this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            return false;
        }
        
        value = it->second->value;
        promote(it->second);
        
        this->metrics.hits++;
        this->metrics.total_operations++;
        this->metrics.recordHitRate();
        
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
            // Обновляем существующий
            it->second->value = value;
            promote(it->second);
        } else {
            // Добавляем новый
            if (keyMap.size() >= this->capacity) {
                // Удаляем наименее частый
                auto& minFreqList = freqMap[minFrequency];
                K keyToRemove = minFreqList.back().key;
                minFreqList.pop_back();
                keyMap.erase(keyToRemove);
                
                if (minFreqList.empty()) {
                    freqMap.erase(minFrequency);
                }
                this->metrics.evictions++;
            }
            
            // Добавляем новый элемент с частотой 1
            minFrequency = 1;
            freqMap[1].push_front(Node(key, value, 1));
            keyMap[key] = freqMap[1].begin();
        }
        
        this->metrics.total_operations++;
        this->metrics.recordHitRate();
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    }
    
    std::string getName() const override { return "LFU"; }
    std::string getImplementation() const override { return "Iterative"; }
};

#endif // ITERATIVE_LFU_CACHE_H