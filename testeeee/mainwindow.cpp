#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <fstream>
#include <QProcess>
#include <QFileInfo>
#include <QFileDialog>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    scene = new QGraphicsScene(this);
    ui->graphicsView->setScene(scene);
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
    // Limpa a cena antes de desenhar para não sobrepor
    scene->clear();

    QPen penRua(Qt::black, 2);
    QBrush brushEsquina(Qt::red);

    // Desenha as Arestas (Ruas)
    for(const auto& rua : listaArestas) {
        scene->addLine(listaVertices[rua.orig].x, listaVertices[rua.orig].y,
                       listaVertices[rua.dest].x, listaVertices[rua.dest].y, penRua);
    }

    // Desenha os Vértices (Esquinas)
    for(const auto& v : listaVertices) {
        scene->addEllipse(v.x, v.y, 2, 2, QPen(Qt::black), brushEsquina);
        //auto *texto = scene->addText(QString::number(v.id)); isso aq mostra os ids de cada vertice
        //texto->setPos(v.x + 10, v.y);
    }
    // Deixa o desenho mais bonito/suave
    ui->graphicsView->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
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

