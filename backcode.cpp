#include "backcode.h"
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <cmath>
#include <queue>
#include <QElapsedTimer>
using namespace std;

#define MAX_NODES 10000
#define MAX_WAYS 5000
#define MAX_WAY_NODES 100
#define ll long long
#define MAX_VERTICES 10000
#define INF 1000000000
#define PI 3.14159265358979323846

// Par�metros da zona UTM 23S
constexpr double a = 6378137.0;           // Semi-eixo maior WGS84
constexpr double f = 1.0 / 298.257223563; // Achatamento
constexpr double k0 = 0.9996;
// const double e2 = f * (2 - f);
// const double lon0 = -45.0 * PI / 180.0; // Meridiano central da zona 23
const double lon0_deg = -45.0; // longitude central da zona 23S

ll Node::id_max = 0;
//Size_t valor sem sinal que usam para para ngc de memoria , ele é u long long para 64 bits e u int pra 32 bits
//string::npos sem posição usada para verifcar se a posição está no posiçao
//Essa funcao faz pegar o valor que chave indica
string BackEnd::extract_attr(const string &linha,const string &chave)
{
    size_t pos = linha.find(chave);

    if (pos == string::npos)
        return "";

    //Encontro a primeira aspas
    pos = linha.find('"', pos);

    if (pos == string::npos)
        return "";

    size_t end = linha.find('"', pos + 1);
    //e as aspas final
    if (end == string::npos)
        return "";

    //Vai passar tudo o que está dentro disso
    return linha.substr(pos + 1, end - pos - 1);
}

//Essa é para pegar o nome do arquivo
string BackEnd::left(const string &s,int n){
    return s.substr(0, n);
}

void BackEnd::converter_para_utm(Node& node)
{
    double e2 = f * (2 - f);    // excentricidade ao quadrado
    double ep2 = e2 / (1 - e2); // excentricidade secund�ria ao quadrado
    double lat = node.lat * PI / 180.0;
    double lon = node.lon * PI / 180.0;
    double lon0 = lon0_deg * PI / 180.0;

    double N = a / sqrt(1 - e2 * sin(lat) * sin(lat));
    double T = tan(lat) * tan(lat);
    double C = ep2 * cos(lat) * cos(lat);
    double A = (lon - lon0) * cos(lat);

    // C�lculo do arco meridional com mais termos
    double M = a * ((1 - e2 / 4 - 3 * e2 * e2 / 64 - 5 * e2 * e2 * e2 / 256) * lat - (3 * e2 / 8 + 3 * e2 * e2 / 32 + 45 * e2 * e2 * e2 / 1024) * sin(2 * lat) + (15 * e2 * e2 / 256 + 45 * e2 * e2 * e2 / 1024) * sin(4 * lat) - (35 * e2 * e2 * e2 / 3072) * sin(6 * lat));

    // Coordenada leste (X)
    node.x = k0 * N * (A + (1 - T + C) * pow(A, 3) / 6 + (5 - 18 * T + T * T + 72 * C - 58 * ep2) * pow(A, 5) / 120) + 500000.0;

    // Coordenada norte (Y)
    node.y = k0 * (M + N * tan(lat) * (A * A / 2 + (5 - T + 9 * C + 4 * C * C) * pow(A, 4) / 24 + (61 - 58 * T + T * T + 600 * C - 330 * ep2) * pow(A, 6) / 720));

    // Ajusta para hemisf�rio sul
    if (node.lat < 0)
        node.y += 10000000.0;
}

void BackEnd::scale_coordinates(vector<Node> &nodes,double scale)
{
    if (nodes.empty())
        return;

    double minX = nodes[0].x;
    double minY = nodes[0].y;

    // Descobre menores coordenadas
    for (const auto &node : nodes)
    {

        minX = min(minX, node.x);
        minY = min(minY, node.y);
    }

    // Normaliza
    for (auto &node : nodes)
    {
        node.x =(node.x - minX) / scale;
        node.y =(node.y - minY) / scale;
    }
}

bool BackEnd::parse_osm(const string &filename)
{
    listaVertices.clear();
    listaArestas.clear();
    vector<Node> nodes;
    vector<Way> ways;
    // Nome saída
    string output_name =
        filename.substr(0,filename.find_last_of('.')) +".poly";

    // Arquivos
    ifstream file(filename);

    if (!file.is_open())
    {

        cerr << "Erro ao abrir arquivo\n";
        return false;
    }



    unordered_map<long long, int>node_map;

    string line;

    bool inside_way = false;

    Way current_way;


    while (getline(file, line))
    {
        if (line.find("<node") != string::npos &&line.find("lat=") != string::npos &&line.find("lon=") != string::npos)
        {

            Node node;

            node.id_original =
                stoll(
                    extract_attr(line, "id="));

            node.lat =
                stod(
                    extract_attr(line, "lat="));

            node.lon =
                stod(
                    extract_attr(line, "lon="));

            node.id_interno =nodes.size();

            // Conversão UTM
            converter_para_utm(node);

            // Salva mapa
            node_map[node.id_original] =node.id_interno;

            nodes.push_back(node);
        }

        // ----------------------------------------------
        // WAY
        // ----------------------------------------------

        else if (
            line.find("<way") !=
            string::npos)
        {

            inside_way = true;
            current_way.node_ids.clear();
            current_way.is_oneway = false;
        }

        // ----------------------------------------------
        // ND dentro da WAY
        // ----------------------------------------------

        else if (
            inside_way &&
            line.find("<nd") !=
                string::npos)
        {

            long long ref_id =
                stoll(
                    extract_attr(line, "ref="));

            // Busca rápida O(1)
            auto it =
                node_map.find(ref_id);

            if (it != node_map.end())
            {

                current_way.node_ids
                    .push_back(it->second);
            }
        }

        // ----------------------------------------------
        // Fim da WAY
        // ----------------------------------------------

        else if (
            inside_way &&
            line.find("</way>") !=
                string::npos)
        {

            inside_way = false;

            if (current_way.node_ids.size() > 1)
                ways.push_back(current_way);
        }

        else if (inside_way && line.find("<tag") != string::npos)
        {
            if (line.find("k=\"oneway\"") != string::npos && line.find("v=\"yes\"") != string::npos) {
                current_way.is_oneway = true;
            }
        }
    }



    scale_coordinates(nodes, 2.0);


    double maxY = nodes[0].y;

    for (const auto &node : nodes)
        maxY =
            max(maxY, node.y);

    for (auto &node : nodes)
        node.y =
            maxY - node.y;


    // --------------------------------------------------
    // Conta arestas
    // --------------------------------------------------

    int total_edges = 0;

    for (const auto &node : nodes)
    {
        listaVertices.push_back({node.id_interno, node.x, node.y});
    }

    for (const auto &way : ways)
    {
        // Conecta os pontos da rua dois a dois
        for (size_t i = 0; i + 1 < way.node_ids.size(); i++)
        {
            int u = way.node_ids[i];
            int v = way.node_ids[i + 1];

            // Adiciona a aresta (assumindo mão dupla como padrão por enquanto)
            listaArestas.push_back({u, v, !way.is_oneway});
        }
    }

    return true;
}

double BackEnd::calcDist(double x0, double y0, double x1, double y1)
{
    return hypot(x0 - x1, y0 - y1);
}

bool BackEnd::calcularDijkstra(int idOrigem, int idDestino, std::vector<int>& pai, std::vector<long long>& dist, int& nosExplorados, qint64& tempoGasto)
{
    // Crie o relógio aqui dentro do backend (não se esqueça de dar include em <QElapsedTimer>)
    QElapsedTimer timer;
    timer.start();
    nosExplorados = 0;

    int n = listaVertices.size();
    dist.assign(n, 1e18);
    pai.assign(n, -1);

    std::priority_queue<std::pair<long long, int>,
                        std::vector<std::pair<long long, int>>,
                        std::greater<std::pair<long long, int>>> pq;

    dist[idOrigem] = 0;
    pq.push({0, idOrigem});

    // Construção do grafo local (ou você pode manter um atributo da classe)
    struct ArestaAux { int to; int peso; };
    std::vector<std::vector<ArestaAux>> adj(n);
    for (const auto& rua : listaArestas) {
        double dx = listaVertices[rua.dest].x - listaVertices[rua.orig].x;
        double dy = listaVertices[rua.dest].y - listaVertices[rua.orig].y;
        int pesoRua = std::sqrt(dx*dx + dy*dy);
        adj[rua.orig].push_back({rua.dest, pesoRua});
        if(rua.maoDupla) adj[rua.dest].push_back({rua.orig, pesoRua});
    }

    while(!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();
        nosExplorados++;

        if (d > dist[u]) continue;
        if (u == idDestino) break;

        for (const auto& aresta : adj[u]) {
            int v = aresta.to;
            int peso = aresta.peso;

            if (dist[u] + peso < dist[v]) {
                dist[v] = dist[u] + peso;
                pai[v] = u;
                pq.push({dist[v], v});
            }
        }
    }

    tempoGasto = timer.elapsed();
    return dist[idDestino] != 1e18; // Retorna true se achou caminho
}

int BackEnd::encontrarVerticeMaisProximo(double x, double y){
    int idMelhor = -1;
    double menorDistancia = 1e18;

    for(size_t i = 0; i < listaVertices.size(); i++){
        double dx = listaVertices[i].x - x;
        double dy = listaVertices[i].y - y;
        double dist = std::sqrt(dx*dx + dy*dy);

        if(dist < menorDistancia){
            menorDistancia = dist;
            idMelhor = i;
        }
    }
    return idMelhor;
}

// -------------------------------------------------------------
// EDIÇÃO MANUAL DO GRAFO
// -------------------------------------------------------------

int BackEnd::adicionarVertice(double x, double y) {
    int novoId = listaVertices.size();
    listaVertices.push_back({novoId, x, y});
    return novoId;
}

void BackEnd::removerVertice(int id) {
    if (id < 0 || id >= listaVertices.size()) return;

    // 1. Remover todas as arestas ligadas a este vértice
    vector<Aresta> novasArestas;
    for (auto& aresta : listaArestas) {
        if (aresta.orig != id && aresta.dest != id) {
            // Se o ID da aresta for maior que o que foi deletado, rebaixa em 1
            if (aresta.orig > id) aresta.orig--;
            if (aresta.dest > id) aresta.dest--;
            novasArestas.push_back(aresta);
        }
    }
    listaArestas = novasArestas;

    // 2. Remove o vértice da lista
    listaVertices.erase(listaVertices.begin() + id);

    // 3. Atualiza os IDs dos vértices que sobraram
    for (size_t i = id; i < listaVertices.size(); i++) {
        listaVertices[i].id = i;
    }
}

void BackEnd::adicionarAresta(int u, int v, bool maoDupla) {
    if (u == v) return; // Evita rua ligando o ponto a ele mesmo

    // Verifica se a aresta já existe para não duplicar
    for (const auto& a : listaArestas) {
        if ((a.orig == u && a.dest == v) || (a.orig == v && a.dest == u)) {
            return;
        }
    }
    listaArestas.push_back({u, v, maoDupla});
}

void BackEnd::removerAresta(int u, int v) {
    vector<Aresta> novasArestas;
    for (const auto& a : listaArestas) {
        // Guarda apenas as arestas que NÃO sejam a que queremos deletar
        if (!((a.orig == u && a.dest == v) || (a.orig == v && a.dest == u))) {
            novasArestas.push_back(a);
        }
    }
    listaArestas = novasArestas;
}