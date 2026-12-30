// Bus Service System: route logic and user input
#include "bus_graphics.h"
#include <unordered_map>
#include <list>
#include <set>
#include <climits>

int weight(const Road& r, int mode) {
    return mode == CHEAPEST ? r.fare : mode == SHORTEST ? r.km : r.mins;
}

class Graph {
public:
    unordered_map<int, list<pair<int,int> > > adjList;

    void addEdge(int u, int v, int wt, bool direction) {
        // direction = 1 -> undirected, 0 -> directed
        adjList[u].push_back(make_pair(v, wt));
        if (direction == 1) adjList[v].push_back(make_pair(u, wt));
    }

    vector<int> DijkstraAlgo(int src, int dst, int n) {
        vector<int> dist(n, INT_MAX);
        vector<int> parent(n, -1);
        set<pair<int,int> > st;

        dist[src] = 0;
        st.insert(make_pair(0, src));

        while (!st.empty()) {
            pair<int,int> topElement = *(st.begin());
            int nodeDistance = topElement.first;
            int node = topElement.second;
            st.erase(st.begin());

            for (auto nbr : adjList[node]) {
                if (nodeDistance + nbr.second < dist[nbr.first]) {
                    auto result = st.find(make_pair(dist[nbr.first], nbr.first));
                    if (result != st.end()) st.erase(result);

                    dist[nbr.first] = nodeDistance + nbr.second;
                    parent[nbr.first] = node; // remember the route
                    st.insert(make_pair(dist[nbr.first], nbr.first));
                }
            }
        }

        vector<int> path;
        if (dist[dst] == INT_MAX) return path;
        for (int v = dst; v != -1; v = parent[v]) path.push_back(v);
        reverse(path.begin(), path.end());
        return path;
    }
};

// Builds the graph using the chosen weight, then runs Dijkstra
vector<int> findPath(int src, int dst, int mode) {
    Graph g;
    for (int i = 0; i < M; i++)
        g.addEdge(roads[i].a, roads[i].b, weight(roads[i], mode), 1);
    return g.DijkstraAlgo(src, dst, N);
}

int main() {
    char title[] = "Bus Service System";
    initwindow(1000, 650, title, 50, 30, true); // true = double buffering

    int src = -1, dst = -1, mode = NONE;
    vector<int> path;

    while (true) {
        drawScreen(src, dst, mode, path);
        if (!path.empty()) drawBus(stops[path.back()].x, stops[path.back()].y - 22);
        swapbuffers();

        while (!ismouseclick(WM_LBUTTONDOWN)) delay(20);
        int x, y;
        getmouseclick(WM_LBUTTONDOWN, x, y);

        if (x >= 750 && x <= 970) {
            int chosen = NONE;
            if (y >= 110 && y <= 150) chosen = CHEAPEST;
            else if (y >= 160 && y <= 200) chosen = SHORTEST;
            else if (y >= 210 && y <= 250) chosen = FASTEST;
            else if (y >= 260 && y <= 300) { src = dst = -1; mode = NONE; path.clear(); }
            else if (y >= 310 && y <= 350) break;

            if (chosen != NONE && src >= 0 && dst >= 0) {
                mode = chosen;
                path = findPath(src, dst, mode);
                animate(src, dst, mode, path);
            }
            continue;
        }

        for (int i = 0; i < N; i++) {
            int dx = x - stops[i].x, dy = y - stops[i].y;
            if (dx * dx + dy * dy > 18 * 18) continue;
            if (src < 0 || dst >= 0) { src = i; dst = -1; }
            else if (i != src) dst = i;
            mode = NONE;
            path.clear();
        }
    }
    closegraph();
    return 0;
}
