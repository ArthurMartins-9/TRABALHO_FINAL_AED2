#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <fstream>
#include <QProcess>
#include <QFileInfo>
#include <QFileDialog>
#include <QMouseEvent>
#include <QGraphicsSceneMouseEvent>
#include <cmath>
#include <queue>
#include <vector>
#include <QMessageBox>
#include <QElapsedTimer>
#include <QWheelEvent>
#include <QClipboard>
#include <QApplication>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    scene = new QGraphicsScene(this);
    ui->graphicsView->setScene(scene);
    scene->installEventFilter(this);
    ui->graphicsView->setDragMode(QGraphicsView::ScrollHandDrag); // Permite arrastar o mapa clicando
    ui->graphicsView->viewport()->installEventFilter(this);       // Captura o zoom do mouse
}

void MainWindow::carregarMapaPoly(QString filename) {
    std::ifstream file(filename.toStdString());
    if (!file.is_open()) return;

    listaVertices.clear();
    listaArestas.clear();

    int numVertices, dummy;
    // Lendo o cabeçalho dos vértices
    file >> numVertices >> dummy >> dummy >> dummy;

    // Lendo os Vértices
    for (int i = 0; i < numVertices; ++i) {
        int id;
        double x, y;
        file >> id >> x >> y;
        listaVertices.push_back({id, x, y});
    }

    // Lendo o cabeçalho das arestas
    int numArestas;
    file >> numArestas >> dummy;

    // Lendo as Arestas
    for (int i = 0; i < numArestas; ++i) {
        int idAresta, orig, dest, peso;
        file >> idAresta >> orig >> dest >> peso;
        listaArestas.push_back({orig, dest});
    }

    file.close();
    desenharGrafo();
}

void MainWindow::desenharGrafo() {
    scene->clear();

    // Como limpamos a tela, resetamos os ponteiros para não dar crash
    ptOrigem = nullptr;
    ptDestino = nullptr;
    itensRota.clear();

    QPen penRua(Qt::black, 2);
    QBrush brushEsquina(Qt::red);

    // Desenha o mapa base UMA ÚNICA VEZ
    for(const auto& rua : listaArestas) {
        scene->addLine(listaVertices[rua.orig].x, listaVertices[rua.orig].y,
                       listaVertices[rua.dest].x, listaVertices[rua.dest].y, penRua);
    }
    for(const auto& v : listaVertices) {
        scene->addEllipse(v.x - 1, v.y - 1, 2, 2, QPen(Qt::black), brushEsquina);
    }

    ui->graphicsView->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    ui->graphicsView->fitInView(scene->itemsBoundingRect(), Qt::KeepAspectRatio);
}

void MainWindow::atualizarMarcadores() {
    // Atualiza/Cria a bolinha de Origem
    if (idOrigem != -1) {
        if (!ptOrigem) { // Se não existe, cria
            ptOrigem = scene->addEllipse(0, 0, 4, 4, QPen(Qt::blue), QBrush(Qt::blue));
            ptOrigem->setZValue(10); // Mantém a bolinha acima das ruas
        }
        ptOrigem->setRect(listaVertices[idOrigem].x - 2, listaVertices[idOrigem].y - 2, 4, 4);
        ptOrigem->show();
    } else if (ptOrigem) {
        ptOrigem->hide(); // Esconde instantaneamente
    }

    // Atualiza/Cria a bolinha de Destino
    if (idDestino != -1) {
        if (!ptDestino) {
            ptDestino = scene->addEllipse(0, 0, 4, 4, QPen(Qt::green), QBrush(Qt::green));
            ptDestino->setZValue(10);
        }
        ptDestino->setRect(listaVertices[idDestino].x - 2, listaVertices[idDestino].y - 2, 4, 4);
        ptDestino->show();
    } else if (ptDestino) {
        ptDestino->hide();
    }
}

void MainWindow::limparRotaAnterior() {
    for (auto* linha : itensRota) {
        scene->removeItem(linha);
        delete linha; // Libera a memória da linha amarela
    }
    itensRota.clear();
}

void MainWindow::processarELerOSM(QString arquivoOsm) {
    // 1. Define o nome do arquivo .poly que será gerado
    QString arquivoPoly = arquivoOsm;
    arquivoPoly.replace(".osm", ".poly");

    QString caminhoDoParser = QCoreApplication::applicationDirPath() + "/le.exe";
    // 2. Configura o processo para rodar o seu parser_osm.exe
    QProcess process;
    QStringList argumentos;
    argumentos << arquivoOsm;

    // Roda o seu parser passando o arquivo .osm como argumento (argv[1])
    process.start(caminhoDoParser, argumentos);

    // Espera o processamento terminar (pode demorar uns segundos se o mapa for grande)
    if (process.waitForFinished()) {
        // 3. Se terminou com sucesso, lê o .poly gerado
        carregarMapaPoly(arquivoPoly);
    } else {
        qDebug() << "Erro ao rodar o parser:" << process.errorString();
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_BOTAO_OSM_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "Abrir Mapa", "",
                                                    "OSM (*.osm);;All (*)");

    if (!fileName.isEmpty()) {
        processarELerOSM(fileName);
    }
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
    // --------------------------------------------------------
    // 1. EVENTO DE CLIQUE DO MOUSE (Seu código original de origem/destino)
    // --------------------------------------------------------
    if (obj == scene && event->type() == QEvent::GraphicsSceneMousePress) {
        auto *mouseEvent = static_cast<QGraphicsSceneMouseEvent*>(event);
        QPointF pontoClicado = mouseEvent->scenePos();

        if (modoSelecao == 1) {
            idOrigem = encontrarVerticeMaisProximo(pontoClicado.x(), pontoClicado.y());
            modoSelecao = 0;
            atualizarMarcadores();

        } else if (modoSelecao == 2) {
            idDestino = encontrarVerticeMaisProximo(pontoClicado.x(), pontoClicado.y());
            modoSelecao = 0;
            atualizarMarcadores();
        }
    }

    // --------------------------------------------------------
    // 2. EVENTO DA RODA DO MOUSE (Zoom In / Zoom Out)
    // --------------------------------------------------------
    if (obj == ui->graphicsView->viewport() && event->type() == QEvent::Wheel) {
        QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);

        double scaleFactor = 1.15; // Fator de zoom (15% por "clique" da roda)

        if (wheelEvent->angleDelta().y() > 0) {
            // Roda para cima: Aproxima o mapa
            ui->graphicsView->scale(scaleFactor, scaleFactor);
        } else {
            // Roda para baixo: Afasta o mapa
            ui->graphicsView->scale(1.0 / scaleFactor, 1.0 / scaleFactor);
        }
        return true; // Confirma que consumimos o evento da roda
    }

    return QMainWindow::eventFilter(obj, event);
}

int MainWindow::encontrarVerticeMaisProximo(double x, double y){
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

void MainWindow::on_BOTAO_ORIGEM_clicked() {
    idOrigem = -1;
    idDestino = -1;
    limparRotaAnterior();
    atualizarMarcadores(); // Atualiza a tela em 1 milissegundo

    modoSelecao = 1;
    QMessageBox::information(this, "Origem", "Clique num ponto do mapa para definir a ORIGEM.");
}

void MainWindow::on_BOTAO_DESTINO_clicked() {
    idDestino = -1;
    limparRotaAnterior();
    atualizarMarcadores(); // Atualiza a tela em 1 milissegundo

    modoSelecao = 2;
    QMessageBox::information(this, "Destino", "Clique num ponto do mapa para definir o DESTINO.");
}

void MainWindow::on_BOTAO_CALCULAR_clicked() {
    if (idOrigem == -1 || idDestino == -1) {
        QMessageBox::warning(this, "Aviso", "Selecione a origem e o destino antes de calcular!");
        return;
    }
    calcularEMostrarRota();
}

void MainWindow::calcularEMostrarRota() {
    int n = listaVertices.size();
    std::vector<long long> dist(n, 1e18);
    std::vector<int> pai(n, -1);

    std::priority_queue<std::pair<long long, int>,
                        std::vector<std::pair<long long, int>>,
                        std::greater<std::pair<long long, int>>> pq;

    dist[idOrigem] = 0;
    pq.push({0, idOrigem});

    // Construção da Lista de Adjacência (mantém o seu código)
    struct ArestaAux { int to; int peso; };
    std::vector<std::vector<ArestaAux>> adj(n);
    for (const auto& rua : listaArestas) {
        double dx = listaVertices[rua.dest].x - listaVertices[rua.orig].x;
        double dy = listaVertices[rua.dest].y - listaVertices[rua.orig].y;
        int pesoRua = std::sqrt(dx*dx + dy*dy);
        adj[rua.orig].push_back({rua.dest, pesoRua});
        // adj[rua.dest].push_back({rua.orig, pesoRua}); // Descomente se for mão dupla
    }

    // ==========================================
    // 1. INICIA AS ESTATÍSTICAS AQUI
    // ==========================================
    QElapsedTimer timer;
    timer.start(); // Dispara o cronômetro!
    int nosExplorados = 0; // Contador de nós analisados

    // Execução do Dijkstra
    while(!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();

        nosExplorados++; // Incrementa toda vez que tiramos um nó da fila

        if (d > dist[u]) continue;
        if (u == idDestino) break; // Chegou no destino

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

    // ==========================================
    // 2. FINALIZA O CRONÔMETRO AQUI
    // ==========================================
    qint64 tempoGasto = timer.elapsed(); // Tempo em milissegundos

    if (dist[idDestino] == 1e18) {
        QMessageBox::warning(this, "Erro", "Não existe caminho entre esses dois pontos!");
        ui->LABEL_ESTATISTICAS->setText("Erro: Caminho não encontrado.");
        return;
    }

    // PINTAR A ROTA NA TELA (mantém o seu código)
    QPen penRota(Qt::yellow, 2);
    int atual = idDestino;

    limparRotaAnterior(); // Garante que não tem lixo antes de desenhar a nova

    while (pai[atual] != -1) {
        int proximo = pai[atual];

        // Guarda o ponteiro da linha recém desenhada
        QGraphicsLineItem* linha = scene->addLine(listaVertices[atual].x, listaVertices[atual].y,
                                                  listaVertices[proximo].x, listaVertices[proximo].y, penRota);
        linha->setZValue(5); // Mantém a rota acima do mapa, mas abaixo das bolinhas
        itensRota.push_back(linha);

        atual = proximo;
    }

    // ==========================================
    // 3. ATUALIZA A TELA COM OS RESULTADOS
    // ==========================================
    QString textoEstatisticas = QString("Tempo de Processamento: %1 ms   |   Nós Explorados: %2   |   Custo Total: %3")
                                    .arg(tempoGasto)
                                    .arg(nosExplorados)
                                    .arg(dist[idDestino]);

    ui->LABEL_ESTATISTICAS->setText(textoEstatisticas);
}

void MainWindow::on_BOTAO_COPIAR_clicked() {
    QPixmap pixmap = ui->graphicsView->grab();
    QApplication::clipboard()->setPixmap(pixmap);
    QMessageBox::information(this, "Copiado", "Imagem copiada para a área de transferência!");
}
