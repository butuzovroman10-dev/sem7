#include <iostream>
#include <cassert>
#include "../src/Cache.h"
#include "../src/IterativeLRUCache.h"
#include "../src/RecursiveLRUCache.h"
#include "../src/IterativeLFUCache.h"
#include "../src/RecursiveLFUCache.h"

void testLRUBasic() {
    std::cout << "Testing LRU Basic Functionality...\n";
    
    IterativeLRUCache<int, int> cache(2);
    int value;
    
    // Basic put and get
    cache.put(1, 100);
    assert(cache.get(1, value));
    assert(value == 100);
    
    // Test eviction
    cache.put(2, 200);
    cache.put(3, 300); // This should evict key 1
    
    assert(!cache.get(1, value)); // Key 1 should be evicted
    assert(cache.get(2, value));
    assert(value == 200);
    assert(cache.get(3, value));
    assert(value == 300);
    
    std::cout << "LRU Basic Test Passed!\n";
}

void testLFUBasic() {
    std::cout << "Testing LFU Basic Functionality...\n";
    
    IterativeLFUCache<int, int> cache(2);
    int value;
    
    cache.put(1, 100);
    cache.put(2, 200);
    
    // Access key 1 multiple times to increase its frequency
    cache.get(1, value);
    cache.get(1, value);
    
    cache.put(3, 300); // This should evict key 2 (less frequently used)
    
    assert(cache.get(1, value)); // Key 1 should still be there
    assert(value == 100);
    assert(!cache.get(2, value)); // Key 2 should be evicted
    assert(cache.get(3, value)); // Key 3 should be there
    assert(value == 300);
    
    std::cout << "LFU Basic Test Passed!\n";
}

void testRecursiveLRU() {
    std::cout << "Testing Recursive LRU...\n";
    
    RecursiveLRUCache<int, int> cache(3);
    int value;
    
    cache.put(1, 100);
    cache.put(2, 200);
    cache.put(3, 300);
    
    assert(cache.get(1, value));
    assert(value == 100);
    
    cache.put(4, 400); // This should evict key 2
    
    assert(cache.get(1, value));
    assert(value == 100);
    assert(!cache.get(2, value)); // Key 2 should be evicted
    assert(cache.get(3, value));
    assert(value == 300);
    assert(cache.get(4, value));
    assert(value == 400);
    
    std::cout << "Recursive LRU Test Passed!\n";
}

void testRecursiveLFU() {
    std::cout << "Testing Recursive LFU...\n";
    
    RecursiveLFUCache<int, int> cache(2);
    int value;
    
    cache.put(1, 100);
    cache.put(2, 200);
    
    // Increase frequency of key 1
    cache.get(1, value);
    cache.get(1, value);
    
    cache.put(3, 300); // Should evict key 2
    
    assert(cache.get(1, value));
    assert(value == 100);
    assert(!cache.get(2, value));
    assert(cache.get(3, value));
    assert(value == 300);
    
    std::cout << "Recursive LFU Test Passed!\n";
}

int main() {
    std::cout << "Running Cache Tests...\n\n";
    
    testLRUBasic();
    testLFUBasic();
    testRecursiveLRU();
    testRecursiveLFU();
    
    std::cout << "\nAll tests passed successfully!\n";
    return 0;
}