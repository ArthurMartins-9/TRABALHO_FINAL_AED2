#ifndef MAPGRAPH_H
#define MAPGRAPH_H

#include <vector>
#include <QString>

#define ll long long

class Node
{
public :
    static ll id_max;
    Node(){
        id_max++;
    }
    ll id_original;
    double lat;
    double lon;
    double x;
    double y;
    int id_interno; // de 0 a n-1
};
class Way
{
public:
    std::vector<int> node_ids; // �ndices internos dos n�s
    bool is_oneway = false;
} ;

struct Vertice {
    int id;
    double x, y;
};

struct Aresta {
    int orig, dest;
    bool maoDupla; // Já preparando para o requisito RF06
};

class BackEnd {
public:
    BackEnd() = default;

    std::vector<Vertice> listaVertices;
    std::vector<Aresta> listaArestas;

    // As 3 funções que o backend vai processar
    int encontrarVerticeMaisProximo(double x, double y);
    double calcDist(double x0, double y0, double x1, double y1);
    bool calcularDijkstra(int idOrigem, int idDestino, std::vector<int>& pai, std::vector<long long>& dist, int& nosExplorados, qint64& tempoGasto);
    std::string extract_attr(const std::string &linha,const std::string &chave);
    std::string left(const std::string &s,int n);
    void converter_para_utm(Node& node);
    void scale_coordinates(std::vector<Node> &nodes,double scale);
    bool parse_osm(const std::string &filename);
    int adicionarVertice(double x, double y);
    void removerVertice(int id);
    void adicionarAresta(int u, int v, bool maoDupla);
    void removerAresta(int u, int v);
};

#endif // MAPGRAPH_H