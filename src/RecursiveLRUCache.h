#ifndef RECURSIVE_LRU_CACHE_H
#define RECURSIVE_LRU_CACHE_H

#include "Cache.h"
#include <unordered_map>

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
    
    // Рекурсивные счетчики для анализа
    mutable long recursive_calls = 0;
    mutable int max_recursion_depth = 0;
    
    void moveToHead(Node* node) {
        if (node == head) return;
        
        // Удаляем из текущей позиции
        removeNode(node);
        
        // Добавляем в голову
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
            // Это хвост
            keyMap.erase(current->key);
            delete current;
            this->metrics.evictions++;
            return nullptr;
        }
        
        if (!current->next->next) {
            // Следующий элемент - хвост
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
            this->metrics.recordHitRate();
            
            auto end = std::chrono::high_resolution_clock::now();
            this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            return false;
        }
        
        moveToHead(it->second);
        value = it->second->value;
        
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
            // Обновляем существующий
            it->second->value = value;
            moveToHead(it->second);
        } else {
            // Добавляем новый
            if (keyMap.size() >= this->capacity) {
                // Рекурсивно удаляем хвост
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
        this->metrics.recordHitRate();
        
        auto end = std::chrono::high_resolution_clock::now();
        this->metrics.total_time_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    }
    
    std::string getName() const override { return "LRU"; }
    std::string getImplementation() const override { return "Recursive"; }
    
    int getMaxRecursionDepth() const override { return max_recursion_depth; }
    long getTotalRecursiveCalls() const override { return recursive_calls; }
};

#endif // RECURSIVE_LRU_CACHE_H