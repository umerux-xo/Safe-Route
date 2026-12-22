#pragma once

#include <string>
using std::string;

const int MAXP = 200;
const double INF = 1e9;

// One road in a linked list.
struct Road {
    int to;
    int safety;
    double km;
    bool closed;
    Road *next;
};

// Stack: used to reverse the route before displaying it.
class Stack {
    int values[MAXP];
    int top = 0;

public:
    bool empty() const { return top == 0; }
    bool full() const { return top == MAXP; }

    void push(int value) {
        if (!full()) values[top++] = value;
    }

    int pop() {
        if (empty()) return -1;
        return values[--top];
    }
};

// Queue: used by Breadth First Search.
class Queue {
    int values[MAXP];
    int front = 0;
    int rear = 0;

public:
    bool empty() const { return front == rear; }
    bool full() const { return rear == MAXP; }

    void push(int value) {
        if (!full()) values[rear++] = value;
    }

    int pop() {
        if (empty()) return -1;
        return values[front++];
    }
};

// Min Heap: always removes the item with the smallest distance.
class MinHeap {
    struct Item { double distance; int place; };
    Item values[20000];
    int count = 0;

    void swapItems(int first, int second) {
        Item temp = values[first];
        values[first] = values[second];
        values[second] = temp;
    }

public:
    bool empty() const { return count == 0; }

    void push(double distance, int place) {
        if (count == 20000) return;

        int index = count++;
        values[index] = {distance, place};

        while (index > 0) {
            int parent = (index - 1) / 2;
            if (values[parent].distance <= values[index].distance) break;
            swapItems(index, parent);
            index = parent;
        }
    }

    int pop() {
        if (empty()) return -1;

        int result = values[0].place;
        values[0] = values[--count];
        int index = 0;

        while (2 * index + 1 < count) {
            int child = 2 * index + 1;
            if (child + 1 < count && values[child + 1].distance < values[child].distance)
                child++;
            if (values[index].distance <= values[child].distance) break;
            swapItems(index, child);
            index = child;
        }
        return result;
    }
};

// Binary Search Tree: stores place names in alphabetical order.
struct Tree {
    string key;
    int id;
    Tree *left;
    Tree *right;
};

inline void insert(Tree *&root, const string &key, int id) {
    if (!root) {
        root = new Tree{key, id, NULL, NULL};
    } else if (key < root->key) {
        insert(root->left, key, id);
    } else {
        insert(root->right, key, id);
    }
}

inline void inorder(Tree *root, int *output, int &count) {
    if (!root) return;
    inorder(root->left, output, count);
    output[count++] = root->id;
    inorder(root->right, output, count);
}

inline void destroy(Tree *root) {
    if (!root) return;
    destroy(root->left);
    destroy(root->right);
    delete root;
}
