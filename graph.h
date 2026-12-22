#pragma once

#include "structures.h"
#include <cmath>

struct Place {
    string name;
    double x;
    double y;
    bool alive;
};

// The graph stores places and the roads connected to each place.
class Graph {
    Road *head[MAXP] = {};

    void removeOne(int from, int to) {
        Road **current = &head[from];
        while (*current) {
            if ((*current)->to == to) {
                Road *oldRoad = *current;
                *current = oldRoad->next;
                delete oldRoad;
                return;
            }
            current = &(*current)->next;
        }
    }

public:
    Place p[MAXP];
    int n = 0;

    Graph() = default;
    Graph(const Graph &) = delete;
    Graph &operator=(const Graph &) = delete;

    ~Graph() {
        for (int i = 0; i < n; i++) {
            while (head[i]) removeOne(i, head[i]->to);
        }
    }

    Road *roads(int place) const {
        if (place < 0 || place >= n) return NULL;
        return head[place];
    }

    Road *find(int from, int to) const {
        if (from < 0 || to < 0 || from >= n || to >= n) return NULL;
        for (Road *road = head[from]; road; road = road->next) {
            if (road->to == to) return road;
        }
        return NULL;
    }

    int addPlace(const string &name, double x, double y) {
        if (n >= MAXP || name.empty()) return -1;
        p[n] = {name, x, y, true};
        return n++;
    }

    void addRoad(int from, int to, int safety, double km = -1, bool closed = false) {
        if (from < 0 || to < 0 || from >= n || to >= n || from == to) return;
        if (!p[from].alive || !p[to].alive || find(from, to)) return;
        if (safety < 1 || safety > 5) return;

        if (km <= 0) {
            km = hypot(p[from].x - p[to].x, p[from].y - p[to].y);
        }

        head[from] = new Road{to, safety, km, closed, head[from]};
        head[to] = new Road{from, safety, km, closed, head[to]};
    }

    void removeRoad(int from, int to) {
        if (from < 0 || to < 0 || from >= n || to >= n) return;
        removeOne(from, to);
        removeOne(to, from);
    }

    void removePlace(int place) {
        if (place < 0 || place >= n || !p[place].alive) return;
        while (head[place]) removeRoad(place, head[place]->to);
        p[place].alive = false;
    }
};
