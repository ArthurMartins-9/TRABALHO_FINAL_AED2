#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>
#include <algorithm>
using namespace std;
#define MAX_NODES 10000
#define MAX_WAYS 5000
#define MAX_WAY_NODES 100

#define ll long long
#define MAX_VERTICES 10000
#define INFINITO 1000000000
#define PI 3.14159265358979323846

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
    /*
    ll get_id_original(ll id){
        for (int i = 0; i < nodes.size(); i++)
        {
            if (nodes[i].id_original == id)
                return nodes[i].id_interno;
                }
                return -1; // n�o encontrado
                }
                */
ll Node::id_max = 0;
class Way
{
    public:
        vector<int> node_ids; // �ndices internos dos n�s
   
} ;
vector<Node> nodes;
vector<Way>  ways;

// Par�metros da zona UTM 23S
constexpr double a = 6378137.0;           // Semi-eixo maior WGS84
constexpr double f = 1.0 / 298.257223563; // Achatamento
constexpr double k0 = 0.9996;
// const double e2 = f * (2 - f);
// const double lon0 = -45.0 * PI / 180.0; // Meridiano central da zona 23
const double lon0_deg = -45.0; // longitude central da zona 23S

//Size_t valor sem sinal que usam para para ngc de memoria , ele é u long long para 64 bits e u int pra 32 bits
//string::npos sem posição usada para verifcar se a posição está no posiçao
//Essa funcao faz pegar o valor que chave indica
string extract_attr(const string &linha,const string &chave)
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
string left(const string &s,int n){
    return s.substr(0, n);
}
/*
ESTAO COMENTADAS POIS E UMA FUNCAO AQUI NO C++ , EU SO COLOQUEI ESSA PARTE COMO FOMRA DE ESPLEHO AO CODIGO ORIGNAL
//Pegar a ultima ocorrencia do char c
size_t rat(const string &s,char c){
    return s.find_last_of(c);
}

size_t at(const string& s,const string& sub) {
    return s.find(sub);
}
*/

void converter_para_utm(Node& node)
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

void scale_coordinates(vector<Node> &nodes,double scale)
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
void parse_osm(const string &filename)
{

    // Nome saída
    string output_name =
        filename.substr(0,filename.find_last_of('.')) +".poly";

    // Arquivos
    ifstream file(filename);

    if (!file.is_open())
    {

        cerr << "Erro ao abrir arquivo\n";
        return;
    }

    ofstream out(output_name);

   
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
    }

   

    scale_coordinates(nodes, 2.0);

  
    double maxY = nodes[0].y;

    for (const auto &node : nodes)
        maxY =
            max(maxY, node.y);

    for (auto &node : nodes)
        node.y =
            maxY - node.y;

    out
        << nodes.size()
        << "\t2\t0\t1\n";

    for (const auto &node : nodes)
    {

        out
            << node.id_interno
            << '\t'
            << node.x
            << '\t'
            << node.y
            << '\n';
    }

    // --------------------------------------------------
    // Conta arestas
    // --------------------------------------------------

    int total_edges = 0;

    for (const auto &way : ways)
        total_edges +=
            way.node_ids.size() - 1;

    out
        << total_edges
        << "\t1\n";

    int edge_id = 0;

    for (const auto &way : ways)
    {

        for (size_t i = 0;
             i + 1 < way.node_ids.size();
             i++)
        {

            out
                << edge_id++
                << '\t'
                << way.node_ids[i]
                << '\t'
                << way.node_ids[i + 1]
                << "\t0\n";
        }
    }

    out << "0\n";

    cout<< "Arquivo " << output_name << " criado com sucesso.\n";
}
int main(int argc , char* argv[]){
    parse_osm(argv[1]);
    return 0;
}