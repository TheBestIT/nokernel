#ifndef COMMON_VECTOR_H
#define COMMON_VECTOR_H

#include <stdint.h>
#include <stddef.h>

// Credit to https://www.geeksforgeeks.org/cpp/how-to-implement-our-own-vector-class-in-c

template <typename T>
class vector {
    T* array;
    size_t capacity;
    size_t current;

    // the array starts empty and grows to 4 slots, then doubles
    void grow() {
        size_t newCapacity = capacity ? capacity * 2 : 4;
        T* temp = new T[newCapacity];

        for (size_t i = 0; i < current; i++) {
            temp[i] = array[i];
        }

        delete[] array;
        array = temp;
        capacity = newCapacity;
    }

    public:
        // constexpr so that a global vector needs no constructor at runtime
        constexpr vector() : array(nullptr), capacity(0), current(0) {}

        ~vector() {
            delete[] array;
        }

        void push(T data) {
            if (current == capacity) grow();

            array[current] = data;
            current++;
        }

        void push(T data, size_t index) {
            if (index > current) return;

            if (current == capacity) grow();

            for (size_t i = current; i > index; i--) {
                array[i] = array[i - 1];
            }

            array[index] = data;
            current++;
        }

        void set(T data, size_t index) {
            if (index >= current) return;
            array[index] = data;
        }

        T get(size_t index) {
            if (index < current) return array[index];
            return T();
        }

        void pop() {
            if (current > 0) current--;
        }

        size_t size() {
            return current;
        }

        size_t getCapacity() {
            return capacity;
        }
};

#endif // COMMON_VECTOR_H
