// Bus Service System: route logic and user input
#include "bus_graphics.h"

int weight(const Road& r, int mode) {
    return mode == CHEAPEST ? r.fare : mode == SHORTEST ? r.km : r.mins;
}

// Dijkstra's shortest path algorithm
vector<int> findPath(int src, int dst, int mode) {
    int dist[N], parent[N];
    bool done[N] = {false};
    for (int i = 0; i < N; i++) { dist[i] = INF; parent[i] = -1; }
    dist[src] = 0;

    for (int k = 0; k < N; k++) {
        int u = -1;
        for (int i = 0; i < N; i++)
            if (!done[i] && (u == -1 || dist[i] < dist[u])) u = i;
        if (dist[u] == INF) break;
        done[u] = true;

        for (int v = 0; v < N; v++) {
            int r = findRoad(u, v);
            if (r != -1 && dist[u] + weight(roads[r], mode) < dist[v]) {
                dist[v] = dist[u] + weight(roads[r], mode);
                parent[v] = u;
            }
        }
    }

    vector<int> path;
    if (dist[dst] == INF) return path;
    for (int v = dst; v != -1; v = parent[v]) path.push_back(v);
    reverse(path.begin(), path.end());
    return path;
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
