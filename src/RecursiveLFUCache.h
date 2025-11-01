#ifndef RECURSIVE_LFU_CACHE_H
#define RECURSIVE_LFU_CACHE_H

#include "Cache.h"
#include <unordered_map>
#include <list>

template<typename K, typename V>
class RecursiveLFUCache : public Cache<K, V> {
private:
    struct LFUNode {
        K key;
        V value;
        int frequency;
        LFUNode* prev;
        LFUNode* next;
        LFUNode(K k, V v, int f) : key(k), value(v), frequency(f), prev(nullptr), next(nullptr) {}
    };
    
    struct FreqList {
        int frequency;
        LFUNode* head;
        LFUNode* tail;
        FreqList* prev;
        FreqList* next;
        
        FreqList(int f) : frequency(f), head(nullptr), tail(nullptr), prev(nullptr), next(nullptr) {}
    };
    
    FreqList* freqHead;
    std::unordered_map<K, LFUNode*> keyMap;
    std::unordered_map<int, FreqList*> freqMap;
    
    // Рекурсивные счетчики
    mutable long recursive_calls = 0;
    mutable int max_recursion_depth = 0;
    
    void promoteNode(LFUNode* node) {
        int oldFreq = node->frequency;
        int newFreq = oldFreq + 1;
        
        // Удаляем из старого списка частот
        removeNodeFromFreqList(node);
        
        // Добавляем в новый список частот
        addNodeToFreqList(node, newFreq);
    }
    
    void removeNodeFromFreqList(LFUNode* node) {
        if (node->prev) node->prev->next = node->next;
        if (node->next) node->next->prev = node->prev;
        
        FreqList* freqList = freqMap[node->frequency];
        if (node == freqList->head) freqList->head = node->next;
        if (node == freqList->tail) freqList->tail = node->prev;
        
        // Если список частот пуст, удаляем его
        if (!freqList->head) {
            removeFreqList(freqList);
        }
    }
    
    void addNodeToFreqList(LFUNode* node, int frequency) {
        node->frequency = frequency;
        
        // Находим или создаем список для этой частоты
        FreqList* freqList;
        if (freqMap.find(frequency) == freqMap.end()) {
            freqList = new FreqList(frequency);
            insertFreqList(freqList);
            freqMap[frequency] = freqList;
        } else {
            freqList = freqMap[frequency];
        }
        
        // Добавляем в голову списка частот
        node->next = freqList->head;
        node->prev = nullptr;
        if (freqList->head) freqList->head->prev = node;
        freqList->head = node;
        if (!freqList->tail) freqList->tail = node;
    }
    
    void insertFreqList(FreqList* newList) {
        if (!freqHead) {
            freqHead = newList;
            return;
        }
        
        FreqList* current = freqHead;
        FreqList* prev = nullptr;
        
        while (current && current->frequency < newList->frequency) {
            prev = current;
            current = current->next;
        }
        
        if (!prev) {
            // Вставляем в начало
            newList->next = freqHead;
            freqHead->prev = newList;
            freqHead = newList;
        } else {
            // Вставляем после prev
            newList->next = current;
            newList->prev = prev;
            prev->next = newList;
            if (current) current->prev = newList;
        }
    }
    
    void removeFreqList(FreqList* freqList) {
        if (freqList->prev) freqList->prev->next = freqList->next;
        if (freqList->next) freqList->next->prev = freqList->prev;
        
        if (freqList == freqHead) freqHead = freqList->next;
        
        freqMap.erase(freqList->frequency);
        delete freqList;
    }
    
    LFUNode* removeLFUNodeRecursive(FreqList* currentFreq, int depth = 0) {
        recursive_calls++;
        max_recursion_depth = std::max(max_recursion_depth, depth);
        
        if (!currentFreq) return nullptr;
        
        if (currentFreq->head) {
            // Удаляем хвост из этого списка частот
            LFUNode* toRemove = currentFreq->tail;
            if (toRemove->prev) toRemove->prev->next = nullptr;
            currentFreq->tail = toRemove->prev;
            if (toRemove == currentFreq->head) currentFreq->head = nullptr;
            
            keyMap.erase(toRemove->key);
            this->metrics.evictions++;
            
            // Если список частот пуст, удаляем его
            if (!currentFreq->head) {
                removeFreqList(currentFreq);
            }
            
            return toRemove;
        }
        
        return removeLFUNodeRecursive(currentFreq->next, depth + 1);
    }
    
public:
    RecursiveLFUCache(size_t cap) : Cache<K, V>(cap), freqHead(nullptr) {}
    
    ~RecursiveLFUCache() {
        // Очистка памяти (упрощенная)
        FreqList* current = freqHead;
        while (current) {
            FreqList* next = current->next;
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
            this->metrics.recordHitRate();
            
            auto end = std::chrono::high_resolution_clock::now();
            this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            return false;
        }
        
        LFUNode* node = it->second;
        value = node->value;
        promoteNode(node);
        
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
            LFUNode* node = it->second;
            node->value = value;
            promoteNode(node);
        } else {
            // Добавляем новый
            if (keyMap.size() >= this->capacity) {
                // Рекурсивно удаляем наименее частый
                recursive_calls = 0;
                max_recursion_depth = 0;
                LFUNode* removed = removeLFUNodeRecursive(freqHead);
                if (removed) delete removed;
            }
            
            // Создаем новый узел с частотой 1
            LFUNode* newNode = new LFUNode(key, value, 1);
            keyMap[key] = newNode;
            addNodeToFreqList(newNode, 1);
        }
        
        this->metrics.total_operations++;
        this->metrics.recordHitRate();
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    }
    
    std::string getName() const override { return "LFU"; }
    std::string getImplementation() const override { return "Recursive"; }
    
    int getMaxRecursionDepth() const override { return max_recursion_depth; }
    long getTotalRecursiveCalls() const override { return recursive_calls; }
};

#endif // RECURSIVE_LFU_CACHE_H