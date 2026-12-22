#pragma once
#include "routing.h"
#include <sstream>
#include <fstream>
#include <cctype>
#include <cstdlib>
inline string low(string s) { for (char &c : s) c = (char)std::tolower((unsigned char)c); return s; }

// ---------- SEARCH, SORT, TRAVERSAL ----------
Graph g;
int sortedNames(int *ids) {                   // build BST, then in-order
    Tree *t = NULL; int n = 0;
    for (int i = 0; i < g.n; i++) if (g.p[i].alive) insert(t, low(g.p[i].name), i);
    inorder(t, ids, n); destroy(t); return n;
}
int searchPlace(string q) {
    q = low(q); if (q.empty()) return -1;
    int ids[MAXP], lo = 0, hi = sortedNames(ids) - 1;
    while (lo <= hi) {                        // binary search (exact name)
        int m = (lo + hi) / 2; string k = low(g.p[ids[m]].name);
        if (k == q) return ids[m];
        if (k < q) lo = m + 1; else hi = m - 1;
    }
    for (int i = 0; i < g.n; i++)             // linear search (part of name)
        if (g.p[i].alive && low(g.p[i].name).find(q) != string::npos) return i;
    return -1;
}
struct Link { int a, b, safety; double km; bool closed; };
void mergeSort(Link *v, Link *tmp, int l, int r) {
    if (r - l < 2) return;
    int m = (l + r) / 2; mergeSort(v, tmp, l, m); mergeSort(v, tmp, m, r);
    int i = l, j = m, k = l;
    while (k < r) tmp[k++] = (j >= r || (i < m && v[i].km <= v[j].km)) ? v[i++] : v[j++];
    for (k = l; k < r; k++) v[k] = tmp[k];
}
void dfs(int u, bool *seen, int *order, int &n) {
    seen[u] = true; order[n++] = u;
    for (Road *r = g.roads(u); r; r = r->next) if (!seen[r->to]) dfs(r->to, seen, order, n);
}
int bfs(int s, int *order) {
    bool seen[MAXP] = {}; Queue q; int n = 0; q.push(s); seen[s] = true;
    while (!q.empty()) {
        int u = q.pop(); order[n++] = u;
        for (Road *r = g.roads(u); r; r = r->next) if (!seen[r->to]) { seen[r->to] = true; q.push(r->to); }
    }
    return n;
}

// ---------- FILE HANDLING ----------
const char *FILE_NAME = "map3.txt";
void saveMap() {
    std::ofstream f(FILE_NAME);
    int id[MAXP], n = 0;
    for (int i = 0; i < g.n; i++) if (g.p[i].alive) { id[i] = n++; f << "P|" << g.p[i].name << "|" << g.p[i].x << "|" << g.p[i].y << "\n"; }
    for (int i = 0; i < g.n; i++) for (Road *r = g.roads(i); r; r = r->next)
        if (i < r->to) f << "R|" << id[i] << "|" << id[r->to] << "|" << r->safety << "|" << r->km << "|" << r->closed << "\n";
}
bool loadMap() {
    std::ifstream f(FILE_NAME); string line;
    while (getline(f, line)) {
        std::istringstream in(line); string s[6];
        for (int i = 0; i < 6; i++) getline(in, s[i], '|');
        if (s[0] == "P") g.addPlace(s[1], atof(s[2].c_str()), atof(s[3].c_str()));
        if (s[0] == "R") g.addRoad(atoi(s[1].c_str()), atoi(s[2].c_str()), atoi(s[3].c_str()), atof(s[4].c_str()), s[5] == "1");
    }
    return g.n > 0;
}
void defaultMap() {   // schematic map: positions and safety values are sample data
    const char *names = "D-12,E-11,E-7,F-11,F-10,F-9 Park,F-8 Centaurus,F-7 Jinnah Super,F-6 Super Market,G-11,G-10,G-9,G-8 PIMS,G-7,G-6 Lal Masjid,Blue Area,Faisal Mosque,Daman-e-Koh,Monal,Secretariat,Bari Imam,Rawal Lake,Pak Monument,Zero Point,SZABIST H-8,H-9,NUST H-12,I-8,I-9,I-10,Faizabad,Pirwadhai,6th Road,Satellite Town,Chandni Chowk,Committee Chowk,Liaquat Bagh,Raja Bazaar Masjid,Railway Station,Saddar,Ayub Park,Westridge,Nur Khan Airbase,DHA Phase 2,Bahria Town,PWD,";
    const double xy[] = {1,1, 3,2.6, 13,3, 4,5, 6,5, 8,5, 10,5, 12,5, 14,5, 4,7, 6,7, 8,7, 10,7, 12,7, 14,7, 13,6, 10,2.5, 12.5,1.2, 10.5,.4, 16,5.5, 17,3, 18,8, 15,9, 12,9, 10,9, 8,9, 2,9.3, 11,11, 8,11, 6,11, 13,11.5, 7,13.5, 12,13, 14,14, 11.5,14.5, 11,16, 11,17.3, 8.5,17, 7.5,18.7, 10,19.3, 13,19, 5.5,16.5, 14,17, 17,19, 14.5,21.3, 18,15};
    std::istringstream in(names); string s; int i = 0;
    while (getline(in, s, ',')) { g.addPlace(s, xy[2 * i], xy[2 * i + 1]); i++; }
    std::istringstream r("0 1 3 1 3 4 0 26 2 3 4 4 4 5 5 5 6 5 6 7 4 7 8 5 3 9 4 4 10 4 5 11 3 6 12 4 7 13 4 8 14 3 9 10 4 10 11 3 11 12 4 12 13 3 13 14 3 7 15 5 13 15 4 15 8 5 6 16 5 2 16 5 2 7 4 2 17 3 17 18 2 16 18 1 8 19 5 19 20 3 19 21 4 14 19 4 21 22 3 22 23 4 14 22 3 13 23 4 12 24 4 24 23 5 24 25 4 25 11 3 25 26 2 9 26 3 24 27 4 27 28 3 28 29 3 29 10 2 29 31 1 27 30 3 23 30 5 21 30 2 30 32 4 32 33 4 32 34 5 33 34 3 34 35 4 35 36 3 36 37 2 37 38 2 38 39 4 36 39 4 39 40 5 37 41 3 31 41 2 31 37 1 31 34 2 40 42 4 33 42 3 40 44 3 40 43 4 43 44 4 43 45 3 33 45 3 30 45 2");
    int a, b, q; while (r >> a >> b >> q) g.addRoad(a, b, q);
    std::istringstream more("E-8,11,3,E-7,5;E-9,8,3,E-8,4;F-12,2,5,F-11,3;G-12,2,7,G-11,3;G-13,0,7,G-12,3;G-14,-2,7,G-13,3;H-10,6,9,G-10,3;H-11,4,9,H-10,3;H-13,0,9,NUST H-12,3;I-11,4,11,I-10,2;I-14,-1,11,I-11,3;D-17,-6,2,G-14,2;B-17,-8,3,D-17,3;Tarnol,-5,8,G-14,2;Golra Sharif,0,3,D-12,4;Airport Road,-5,13,Tarnol,3;Intl Airport,-8,15,Airport Road,5;Bara Kahu,21,2,Bari Imam,3;Banigala,22,6,Rawal Lake,3;COMSATS Park Road,21,10,Rawal Lake,4;Chak Shahzad,19,10,Pak Monument,4;Gulberg Greens,19,13,Chak Shahzad,4;PAEC Sihala,22,19,PWD,3;Rawat,21,24,PAEC Sihala,2;Bahria Phase 7,16,23,Bahria Town,5;DHA Phase 1,18,21,DHA Phase 2,5;Soan Gardens,19,17,PWD,3;Morgah,13,23,Bahria Town,3;Adiala Road,7,23,Saddar,2;Gulraiz,14,18.5,Nur Khan Airbase,4;Chaklala Scheme 3,12.5,18,Ayub Park,5;Dhamial,5,21,Adiala Road,2;Range Road,6,18.5,Westridge,3;Asghar Mall,10,15,Committee Chowk,3;Marrir Chowk,11.5,18,Liaquat Bagh,3;Golra Mor,3,13,I-11,3;Taxila,-9,7,Tarnol,3;Margalla Town,18,8,Rawal Lake,4;Shakarparian,14,10,Zero Point,4");
    string item;
    while (getline(more, item, ';')) {
        std::istringstream rec(item); string f[5];
        for (int i = 0; i < 5; i++) getline(rec, f[i], ',');
        int id = g.addPlace(f[0], atof(f[1].c_str()), atof(f[2].c_str()));
        g.addRoad(id, searchPlace(f[3]), atoi(f[4].c_str()));
    }
    std::istringstream stops("E-9 Bahria Uni,7,2;F-7 Trail 3,11.5,2.8;F-6 Kohsar,15,4;Aabpara,15.5,6.2;Diplomatic Enclave,18,5.3;Sports Complex,13,8;G-11 Markaz,3.2,7.8;F-11 Markaz,3,4;Sector H-12,3.5,10.5;Kashmir Highway,5,8;Metro I-8,12,10;Khanna Pul,15.5,12;Sohan,16,10.5;Koral Chowk,18,13.5;T Chowk,20,21;Kalma Chowk,15.5,18;Commercial Market,13,15.5;Murree Road,12,15;Pindi Cricket Stadium,12.5,13.8;Holy Family,10,14.5;Benazir Hospital,9.5,15.5;Kohinoor Mills,7,15;Chaklala Station,12,19.5;Lalkurti,8,20;CMH,9,18;Gulshan Abad,8,22;High Court,11,21.5;Sector G-15,-4,6;Sector I-16,-3,12;Fateh Jang Road,-7,12;Simly Road,23,4;Lehtrar Road,21,8;Media Town,17,16.5;Ghauri Town,19,11.5");
    while (getline(stops, item, ';')) {
        std::istringstream rec(item); string f[3];
        for (int i = 0; i < 3; i++) getline(rec, f[i], ',');
        g.addPlace(f[0], atof(f[1].c_str()), atof(f[2].c_str()));
    }
    for (int i = 0; i < g.n; i++) {          // no dead ends: every stop gets 2+ roads
        int degree = 0;
        for (Road *r = g.roads(i); r; r = r->next) degree++;
        for (; degree < 2 || (i >= 85 && degree < 3); degree++) {
            int near = -1; double bestD = INF;
            for (int j = 0; j < g.n; j++) {
                double d = hypot(g.p[i].x - g.p[j].x, g.p[i].y - g.p[j].y);
                if (j != i && !g.find(i, j) && d < bestD) { bestD = d; near = j; }
            }
            g.addRoad(i, near, (i * 7 + near * 3) % 5 + 1);
        }
    }
}

