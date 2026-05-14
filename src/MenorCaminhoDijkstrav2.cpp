/*
    Instituição: INF/UFG
    Cursos: BSI e BES
    Disciplina: Algoritmos e Estruturas de Dados 2 - 2025-1
    Professor: André Luiz Moura
    Finalidade: Implementar o algoritmo do menor caminho (Dijkstra)
*/

#include <bits/stdc++.h>
using namespace std;

const int MAX_VERTICES = 18;
const double INF = 1e18;

struct Vertice
{
    int id;
    double x, y;
};

struct Aresta
{
    int orig, dest;
};

vector<Vertice> vertices;
vector<vector<pair<int, double>>> grafo;
// pair = {vizinho, peso}

double calcDist(double x0, double y0, double x1, double y1)
{
    return hypot(x0 - x1, y0 - y1);
}

void construirGrafo(vector<Aresta> &arestas)
{

    grafo.resize(vertices.size());

    for (auto aresta : arestas)
    {

        int a = aresta.orig;
        int b = aresta.dest;

        double dist = calcDist(
            vertices[a].x, vertices[a].y,
            vertices[b].x, vertices[b].y);

        grafo[a].push_back({b, dist});
        grafo[b].push_back({a, dist});
    }
}

void dijkstra(int inicio, int fim)
{

    int n = vertices.size();

    vector<double> dist(n, INF);
    vector<int> prev(n, -1);

    // {distancia, vertice}
    priority_queue<pair<double, int>>pq;

    dist[inicio] = 0;
    pq.push({0, inicio});

    while (!pq.empty())
    {

        auto [distAtual, u] = pq.top();
        pq.pop();

        // ignora estados antigos
        if (distAtual > dist[u])
            continue;

        for (auto [v, peso] : grafo[u])
        {

            if (dist[u] + peso < dist[v])
            {

                dist[v] = dist[u] + peso;
                prev[v] = u;

                pq.push({dist[v], v});
            }
        }
    }

    if (dist[fim] == INF)
    {
        cout << "Sem caminho entre "
             << inicio << " e " << fim << '\n';
        return;
    }

    cout << fixed << setprecision(2);

    cout << "\nDistancia total: "
         << dist[fim] << " u. m.\n";

    // reconstrução do caminho
    vector<int> caminho;

    for (int v = fim; v != -1; v = prev[v])
        caminho.push_back(v);

    reverse(caminho.begin(), caminho.end());

    cout << "\nCaminho (do inicio ao fim):\n";

    for (int v : caminho)
    {

        cout << v
             << " (x=" << vertices[v].x
             << ", y=" << vertices[v].y
             << ")\n";
    }
}

int main()
{

    vector<Vertice> V = {
        {0, 149, 200},
        {1, 225, 200},
        {2, 156.175936136879, 193.978674634193},
        {3, 164.288445856511, 189.29491496376},
        {4, 173.091034656191, 186.09103465619},
        {5, 182.316240329567, 184.46438199339},
        {6, 191.683759670433, 184.46438199339},
        {7, 200.908965343809, 186.091034656191},
        {8, 209.711554143489, 189.29491496376},
        {9, 217.824063863121, 193.978674634193},
        {10, 217.824063863121, 206.021325365807},
        {11, 209.711554143489, 210.70508503624},
        {12, 200.908965343809, 213.908965343809},
        {13, 191.683759670433, 215.53561800661},
        {14, 182.316240329567, 215.53561800661},
        {15, 173.091034656191, 213.908965343809},
        {16, 164.288445856511, 210.70508503624},
        {17, 156.175936136879, 206.021325365807}};

    vertices = V;

    vector<Aresta> A = {
        {0, 2},
        {2, 3},
        {3, 4},
        {4, 5},
        {5, 6},
        {6, 7},
        {7, 8},
        {8, 9},
        {9, 0},
        {9, 10},
        {10, 11},
        {11, 12},
        {12, 13},
        {13, 14},
        {14, 15},
        {15, 16},
        {16, 17},
        {17, 0}};

    construirGrafo(A);

    int origem, destino;

    cout << "Menor caminho entre dois vertices - algoritmo de Dijkstra\n\n";

    cout << "Total de vertices: "
         << vertices.size() << '\n';

    cout << "Total de arestas : "
         << A.size() << '\n';

    cout << "Digite o vertice de origem (0 a "
         << vertices.size() - 1 << "): ";

    cin >> origem;

    cout << "Digite o vertice de destino (0 a "
         << vertices.size() - 1 << "): ";

    cin >> destino;

    if (origem >= 0 && origem < vertices.size() &&
        destino >= 0 && destino < vertices.size())
    {

        dijkstra(origem, destino);
    }
    else
    {
        cout << "Indices invalidos.\n";
    }

    return 0;
}