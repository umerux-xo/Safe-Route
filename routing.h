#pragma once

#include "graph.h"

// A rule decides whether a road can be used.
class SafetyRule {
public:
    virtual bool allows(const Road &road) const = 0;
    virtual ~SafetyRule() {}
};

class MinSafetyRule : public SafetyRule {
public:
    int level = 3;
    bool allows(const Road &road) const override {
        return road.safety >= level;
    }
};

class RestrictedRoadRule : public SafetyRule {
public:
    bool allows(const Road &road) const override {
        return !road.closed;
    }
};

struct Route {
    int path[MAXP];
    int len = 0;
    double km = 0;
    int lowest = 5;
};

// Parent class for the different route-finding methods.
class RouteFinder {
protected:
    Route dijkstra(const Graph &graph, int start, int destination,
                   const SafetyRule *firstRule, const SafetyRule *secondRule) const {
        Route result;
        if (start < 0 || destination < 0 || start >= graph.n || destination >= graph.n)
            return result;
        if (!graph.p[start].alive || !graph.p[destination].alive) return result;

        double distance[MAXP];
        int previous[MAXP];
        bool visited[MAXP] = {};

        for (int i = 0; i < graph.n; i++) {
            distance[i] = INF;
            previous[i] = -1;
        }

        MinHeap heap;
        distance[start] = 0;
        heap.push(0, start);

        while (!heap.empty()) {
            int current = heap.pop();
            if (current < 0 || visited[current]) continue;
            visited[current] = true;
            if (current == destination) break;

            for (Road *road = graph.roads(current); road; road = road->next) {
                if (visited[road->to]) continue;
                if (firstRule && !firstRule->allows(*road)) continue;
                if (secondRule && !secondRule->allows(*road)) continue;

                double newDistance = distance[current] + road->km;
                if (newDistance < distance[road->to]) {
                    distance[road->to] = newDistance;
                    previous[road->to] = current;
                    heap.push(newDistance, road->to);
                }
            }
        }

        if (distance[destination] >= INF) return result;

        Stack pathStack;
        for (int place = destination; place != -1; place = previous[place])
            pathStack.push(place);

        while (!pathStack.empty() && result.len < MAXP) {
            result.path[result.len++] = pathStack.pop();
        }

        for (int i = 1; i < result.len; i++) {
            Road *road = graph.find(result.path[i - 1], result.path[i]);
            if (road && road->safety < result.lowest) result.lowest = road->safety;
        }

        result.km = distance[destination];
        return result;
    }

public:
    virtual Route find(const Graph &graph, int start, int destination, int minLevel) const = 0;
    virtual ~RouteFinder() {}
};

// Shortest route that meets the selected safety level and avoids blocked roads.
class ShortestSafeRoute : public RouteFinder {
public:
    Route find(const Graph &graph, int start, int destination, int minLevel) const override {
        MinSafetyRule safety;
        safety.level = minLevel;
        RestrictedRoadRule openRoad;
        return dijkstra(graph, start, destination, &safety, &openRoad);
    }
};

// Tries safety levels from 5 down to the minimum selected by the user.
class SafestRoute : public RouteFinder {
public:
    Route find(const Graph &graph, int start, int destination, int minLevel) const override {
        for (int level = 5; level >= minLevel; level--) {
            Route route = ShortestSafeRoute().find(graph, start, destination, level);
            if (route.len > 0) return route;
        }
        return Route();
    }
};

// Shortest route without the safety-level filter, but blocked roads stay blocked.
class NormalRoute : public RouteFinder {
public:
    Route find(const Graph &graph, int start, int destination, int) const override {
        RestrictedRoadRule openRoad;
        return dijkstra(graph, start, destination, NULL, &openRoad);
    }
};
