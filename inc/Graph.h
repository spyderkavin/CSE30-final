#ifndef GRAPH_H
#define GRAPH_H

#include "LinkedList.h"
#include <ArrayList.h>
#include <HashTable.h>
#include <Queue.h>
#include <Stack.h>
#include <cstddef>
#include <ostream>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

struct Edge;

struct Vertex {
    std::string data;
    ArrayList<Edge *> edgeList;

    Vertex() {}
    Vertex(std::string data) { this->data = data; }
};

inline std::ostream &operator<<(std::ostream &os, Vertex *v) {
    os << v->data;
    return os;
}

struct Edge {
    Vertex *from;
    Vertex *to;
    int time; // number of hours (or unit)
    int cost; // cost in dollars (or unit)

    Edge(Vertex *from, Vertex *to, int time, int cost) {
        this->from = from;
        this->to = to;
        this->time = time;
        this->cost = cost;
    }
};

inline std::ostream &operator<<(std::ostream &os, Edge *e) {
    os << "(" << e->from << ", " << e->to << ") - time:" << e->time << " cost:" << e->cost;
    return os;
}

struct Waypoint {
    Waypoint *parent;
    Vertex *vertex;
    ArrayList<Waypoint *> children;
    int partialCost; // accumulated metric (cost/time/steps depending)
    int lastTime;    // last edge time
    int lastCost;    // last edge cost

    Waypoint(Vertex *v) {
        parent = nullptr;
        vertex = v;
        partialCost = 0;
        lastTime = 0;
        lastCost = 0;
    }

    void expand() {
        for (int i = 0; i < vertex->edgeList.size(); i++) {
            Edge *e = vertex->edgeList[i];
            Waypoint *temp = new Waypoint(e->to);
            temp->parent = this;
            temp->lastTime = e->time;
            temp->lastCost = e->cost;
            // partialCost not set here; algorithm will set appropriately after expand usage
            children.append(temp);
        }
    }
};

inline std::ostream &operator<<(std::ostream &os, Waypoint *wp) {
    std::string p = "null";
    if (wp->parent != nullptr) {
        p = wp->parent->vertex->data;
    }
    os << p << " -> " << wp->vertex->data;
    return os;
}

struct Graph {
    ArrayList<Vertex *> vertices;

    Graph() {}

    void addVertex(Vertex *v) { vertices.append(v); }

    // undirected edge using time and cost
    void addEdge(Vertex *x, Vertex *y, int time, int cost) {
        x->edgeList.append(new Edge(x, y, time, cost));
        y->edgeList.append(new Edge(y, x, time, cost));
    }

    void addDirectedEdge(Vertex *x, Vertex *y, int time, int cost) {
        x->edgeList.append(new Edge(x, y, time, cost));
    }

    // Helper: get by name
    Vertex* getVertexByName(const std::string &name) {
        for (int i = 0; i < vertices.size(); i++) {
            if (vertices[i]->data == name) return vertices[i];
        }
        return nullptr;
    }

    // Helper: load vertices (one name per line)
    bool loadVerticesCSV(const std::string &filename) {
        std::fstream file(filename, std::ios::in);
        if (!file.is_open()) return false;
        std::string line;
        while (std::getline(file, line)) {
            if (line.size() == 0) continue;
            // trim whitespace (simple)
            while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
            vertices.append(new Vertex(line));
        }
        file.close();
        return true;
    }

    // Helper: load edges CSV with format: fromIndex,toIndex,time,cost
    bool loadEdgesCSV(const std::string &filename) {
        std::fstream file(filename, std::ios::in);
        if (!file.is_open()) return false;
        std::string line;
        while (std::getline(file, line)) {
            if (line.size() == 0) continue;
            std::stringstream ss(line);
            int a, b, t, c;
            char comma;
            if (!(ss >> a)) continue;
            if (!(ss >> comma)) continue;
            if (!(ss >> b)) continue;
            if (!(ss >> comma)) continue;
            if (!(ss >> t)) continue;
            if (!(ss >> comma)) continue;
            if (!(ss >> c)) continue;
            if (a < 0 || b < 0 || a >= vertices.size() || b >= vertices.size()) continue;
            addEdge(vertices[a], vertices[b], t, c);
        }
        file.close();
        return true;
    }

    // Reconstruct Waypoint chain to vector-like ArrayList<Vertex*>
    ArrayList<Vertex*> reconstructPath(Waypoint *end) {
        ArrayList<Vertex*> path;
        if (!end) return path;
        Waypoint *cur = end;
        // path builds from destination back to source; we'll prepend to get correct order
        ArrayList<Vertex*> reversed;
        while (cur != nullptr) {
            reversed.append(cur->vertex);
            cur = cur->parent;
        }
        // reversed currently destination->...->start, so add in reverse
        for (int i = reversed.size() - 1; i >= 0; i--) {
            path.append(reversed[i]);
        }
        return path;
    }

    // Dijkstra: metricSelector = 0 => cost, 1 => time
    Waypoint* dijkstra(Vertex *start, Vertex *destination, int metricSelector) {
        if (!start || !destination) return nullptr;
        ArrayList<Waypoint*> frontier;
        HashTable<std::string> seen;

        Waypoint *first = new Waypoint(start);
        first->partialCost = 0;
        frontier.append(first);

        while (frontier.size() > 0) {
            // find index of minimum partialCost
            int minIdx = 0;
            for (int i = 1; i < frontier.size(); i++) {
                if (frontier[i]->partialCost < frontier[minIdx]->partialCost) minIdx = i;
            }

            Waypoint *node = frontier[minIdx];

            // remove minIdx safely by swapping with last and removing last
            if (minIdx != frontier.size() - 1) {
                Waypoint *tmp = frontier[minIdx];
                frontier[minIdx] = frontier[frontier.size() - 1];
                frontier[frontier.size() - 1] = tmp;
            }
            // now drop last
            frontier.removeLast();

            if (node->vertex == destination) return node;

            seen.insert(node->vertex->data);

            // expand neighbors
            for (int i = 0; i < node->vertex->edgeList.size(); i++) {
                Edge *e = node->vertex->edgeList[i];
                Vertex *nbr = e->to;
                int metric = (metricSelector == 0) ? e->cost : e->time;
                int newPartial = node->partialCost + metric;

                // Check if neighbor is in frontier with a higher cost => replace
                bool inFrontier = false;
                for (int j = 0; j < frontier.size(); j++) {
                    if (frontier[j]->vertex->data == nbr->data) {
                        inFrontier = true;
                        if (newPartial < frontier[j]->partialCost) {
                            Waypoint *better = new Waypoint(nbr);
                            better->parent = node;
                            better->partialCost = newPartial;
                            better->lastTime = e->time;
                            better->lastCost = e->cost;
                            delete frontier[j];
                            frontier[j] = better;
                        }
                        break;
                    }
                }

                if (!inFrontier && !seen.search(nbr->data)) {
                    Waypoint *child = new Waypoint(nbr);
                    child->parent = node;
                    child->partialCost = newPartial;
                    child->lastTime = e->time;
                    child->lastCost = e->cost;
                    frontier.append(child);
                }
            }
        }

        return nullptr;
    }

    // convenience wrappers
    Waypoint* dijkstraCost(Vertex *start, Vertex *destination) {
        return dijkstra(start, destination, 0);
    }

    Waypoint* dijkstraTime(Vertex *start, Vertex *destination) {
        return dijkstra(start, destination, 1);
    }

    // BFS to minimize stops (levels)
    Waypoint* bfsStops(Vertex *start, Vertex *destination) {
        Queue<Waypoint*> frontier;
        HashTable<std::string> seen;

        Waypoint *first = new Waypoint(start);
        first->partialCost = 0;
        frontier.enqueue(first);
        seen.insert(start->data);

        while (!frontier.isEmpty()) {
            Waypoint *node = frontier.dequeue();
            if (node->vertex == destination) return node;

            for (int i = 0; i < node->vertex->edgeList.size(); i++) {
                Edge *e = node->vertex->edgeList[i];
                Vertex *nbr = e->to;
                if (!seen.search(nbr->data)) {
                    Waypoint *child = new Waypoint(nbr);
                    child->parent = node;
                    child->partialCost = node->partialCost + 1; // one more stop
                    child->lastTime = e->time;
                    child->lastCost = e->cost;
                    frontier.enqueue(child);
                    seen.insert(nbr->data);
                }
            }
        }
        return nullptr;
    }
};

inline std::ostream &operator<<(std::ostream &os, const Graph &g) {
    for (int i = 0; i < g.vertices.size(); i++) {
        os << g.vertices[i]->edgeList << std::endl;
    }
    return os;
}

#endif
