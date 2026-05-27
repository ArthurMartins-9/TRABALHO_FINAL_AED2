#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QFileDialog>
#include <QGraphicsSceneMouseEvent>
#include <QWheelEvent>
#include <QMessageBox>
#include <QClipboard>
#include <QApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Configura a cena (onde o mapa será desenhado)
    scene = new QGraphicsScene(this);
    ui->graphicsView->setScene(scene);

    // Configura eventos de clique e zoom
    scene->installEventFilter(this);
    ui->graphicsView->viewport()->installEventFilter(this);

    // Permite arrastar o mapa clicando
    ui->graphicsView->setDragMode(QGraphicsView::ScrollHandDrag);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    ui->graphicsView->setGeometry(0, 0, this->width(), this->height());
    QMainWindow::resizeEvent(event);
}

// -------------------------------------------------------------
// EVENTOS DOS BOTÕES
// -------------------------------------------------------------

void MainWindow::on_BOTAO_OSM_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Abrir Mapa", "", "OSM (*.osm);;All (*)");

    if (!fileName.isEmpty()) {
        // Usa o Backend para ler o arquivo nativamente!
        bool sucesso = backend.parse_osm(fileName.toStdString());

        if (sucesso) {
            desenharGrafo();
        } else {
            QMessageBox::critical(this, "Erro", "Falha ao processar o arquivo OSM.");
        }
    }
}

void MainWindow::on_BOTAO_ORIGEM_clicked() {
    idOrigem = -1;
    idDestino = -1;
    limparRotaAnterior();
    atualizarMarcadores();

    modoSelecao = 1;
    QMessageBox::information(this, "Origem", "Clique num ponto do mapa para definir a ORIGEM.");
}

void MainWindow::on_BOTAO_DESTINO_clicked() {
    idDestino = -1;
    limparRotaAnterior();
    atualizarMarcadores();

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

void MainWindow::on_BOTAO_COPIAR_clicked() {
    QPixmap pixmap = ui->graphicsView->grab();
    QApplication::clipboard()->setPixmap(pixmap);
    QMessageBox::information(this, "Copiado", "Imagem copiada para a área de transferência!");
}

void MainWindow::on_BOTAO_ARESTA_clicked() {
    mostrarAresta = !mostrarAresta; // Inverte entre ligado e desligado

    if (!backend.listaVertices.empty()) {
        desenharGrafo(); // Redesenha a tela aplicando a configuração
    }
}
void MainWindow::on_BOTAO_VERTICE_clicked() {
    mostrarVertice = !mostrarVertice; // Inverte entre ligado e desligado

    if (!backend.listaVertices.empty()) {
        desenharGrafo(); // Redesenha a tela aplicando a configuração
    }
}

void MainWindow::on_BOTAO_ADD_VERTICE_clicked() {
    modoSelecao = 3;
    QMessageBox::information(this, "Adicionar", "Clique em um espaço vazio para criar um vértice.");
}

void MainWindow::on_BOTAO_REM_VERTICE_clicked() {
    modoSelecao = 4;
    QMessageBox::information(this, "Remover", "Clique em um vértice para apagá-lo.");
}

void MainWindow::on_BOTAO_ADD_ARESTA_clicked() {
    modoSelecao = 5;
    tempOrigemAresta = -1; // Reseta a memória
    QMessageBox::information(this, "Conectar", "Clique em 2 vértices em sequência para criar uma rua.");
}

void MainWindow::on_BOTAO_REM_ARESTA_clicked() {
    modoSelecao = 6;
    tempOrigemAresta = -1;
    QMessageBox::information(this, "Desconectar", "Clique nos 2 vértices da extremidade da rua para apagá-la.");
}

void MainWindow::on_tabWidget_currentChanged(int index) {
    // Reseta qualquer modo de clique que estava ativo
    modoSelecao = 0;

    // Esquece aquele "primeiro clique" de criar rua
    tempOrigemAresta = -1;

    // (Opcional) Podemos limpar o texto da barra de status se você tiver uma
    // ui->statusbar->showMessage("Modo de seleção cancelado.", 3000);
}

// -------------------------------------------------------------
// LÓGICA VISUAL E EVENTOS DO MOUSE
// -------------------------------------------------------------

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {

    // 1. EVENTO DE CLIQUE DO MOUSE (Selecionar origem/destino)
    if (obj == scene && event->type() == QEvent::GraphicsSceneMousePress) {
        auto *mouseEvent = static_cast<QGraphicsSceneMouseEvent*>(event);
        QPointF pt = mouseEvent->scenePos();

        if (modoSelecao == 1) {
            idOrigem = backend.encontrarVerticeMaisProximo(pt.x(), pt.y());
            modoSelecao = 0;
            atualizarMarcadores();
        }
        else if (modoSelecao == 2) {
            idDestino = backend.encontrarVerticeMaisProximo(pt.x(), pt.y());
            modoSelecao = 0;
            atualizarMarcadores();
        }
        else if (modoSelecao == 3) {
            // ADICIONAR VÉRTICE
            backend.adicionarVertice(pt.x(), pt.y());
            desenharGrafo();
            modoSelecao = 0; // Volta ao normal
        }
        else if (modoSelecao == 4) {
            // REMOVER VÉRTICE
            int id = backend.encontrarVerticeMaisProximo(pt.x(), pt.y());
            if (id != -1) {
                backend.removerVertice(id);
                // Prevenção de crash: Reseta origem/destino se eles foram apagados
                idOrigem = -1; idDestino = -1;
                desenharGrafo();
            }
            modoSelecao = 0;
        }
        else if (modoSelecao == 5 || modoSelecao == 6) {
            // ADICIONAR OU REMOVER ARESTA (Exige 2 cliques)
            int id = backend.encontrarVerticeMaisProximo(pt.x(), pt.y());
            if (id != -1) {
                if (tempOrigemAresta == -1) {
                    tempOrigemAresta = id; // Primeiro clique guardado
                } else {
                    // Segundo clique efetuado!
                    if (modoSelecao == 5) {
                        backend.adicionarAresta(tempOrigemAresta, id, true); // true = mão dupla padrão
                    } else {
                        backend.removerAresta(tempOrigemAresta, id);
                    }
                    tempOrigemAresta = -1;
                    modoSelecao = 0;
                    desenharGrafo();
                }
            }
        }
    }

    // 2. EVENTO DA RODA DO MOUSE (Zoom In / Zoom Out)
    if (obj == ui->graphicsView->viewport() && event->type() == QEvent::Wheel) {
        QWheelEvent *wheelEvent = static_cast<QWheelEvent*>(event);
        double scaleFactor = 1.15;

        if (wheelEvent->angleDelta().y() > 0) {
            ui->graphicsView->scale(scaleFactor, scaleFactor);
        } else {
            ui->graphicsView->scale(1.0 / scaleFactor, 1.0 / scaleFactor);
        }
        return true;
    }

    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::desenharGrafo() {
    scene->clear();
    ptOrigem = nullptr;
    ptDestino = nullptr;
    itensRota.clear();

    QFont font("Arial", 5);
    QBrush brushEsquina(Qt::red);

    // Desenha o mapa base puxando as informações do backend
    for(const auto& rua : backend.listaArestas) {
        if (rua.orig < 0 || rua.orig >= backend.listaVertices.size() ||
            rua.dest < 0 || rua.dest >= backend.listaVertices.size()) {
            continue;
        }
        // Se for mão dupla, a caneta é Azul. Se for mão única, é Verde.
        QPen penRua = rua.maoDupla ? QPen(Qt::blue, 2) : QPen(Qt::darkGreen, 2);

        double x1 = backend.listaVertices[rua.orig].x;
        double y1 = backend.listaVertices[rua.orig].y;
        double x2 = backend.listaVertices[rua.dest].x;
        double y2 = backend.listaVertices[rua.dest].y;

        scene->addLine(x1, y1, x2, y2, penRua);

        // Se o botão de rótulos estiver ativado, desenha o tamanho da rua
        if (mostrarAresta) {
            double midX = (x1 + x2) / 2.0;
            double midY = (y1 + y2) / 2.0;
            double dist = backend.calcDist(x1, y1, x2, y2);

            QGraphicsTextItem *textoAresta = scene->addText(QString::number(dist, 'f', 1), font);
            textoAresta->setPos(midX, midY);
            textoAresta->setDefaultTextColor(Qt::darkGray);
        }
    }

    for(const auto& v : backend.listaVertices) {
        scene->addEllipse(v.x - 1, v.y - 1, 2, 2, QPen(Qt::black), brushEsquina);

        // Rótulo dos vértices
        if (mostrarVertice) {
            QGraphicsTextItem *textoVertice = scene->addText(QString::number(v.id), font);
            textoVertice->setPos(v.x, v.y);
            textoVertice->setDefaultTextColor(Qt::black);
        }
    }

    ui->graphicsView->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    ui->graphicsView->fitInView(scene->itemsBoundingRect(), Qt::KeepAspectRatio);
}

void MainWindow::atualizarMarcadores() {
    if (idOrigem != -1) {
        if (!ptOrigem) {
            ptOrigem = scene->addEllipse(0, 0, 4, 4, QPen(Qt::blue), QBrush(Qt::blue));
            ptOrigem->setZValue(10);
        }
        ptOrigem->setRect(backend.listaVertices[idOrigem].x - 2, backend.listaVertices[idOrigem].y - 2, 4, 4);
        ptOrigem->show();
    } else if (ptOrigem) {
        ptOrigem->hide();
    }

    if (idDestino != -1) {
        if (!ptDestino) {
            ptDestino = scene->addEllipse(0, 0, 4, 4, QPen(Qt::green), QBrush(Qt::green));
            ptDestino->setZValue(10);
        }
        ptDestino->setRect(backend.listaVertices[idDestino].x - 2, backend.listaVertices[idDestino].y - 2, 4, 4);
        ptDestino->show();
    } else if (ptDestino) {
        ptDestino->hide();
    }
}

void MainWindow::limparRotaAnterior() {
    for (auto* linha : itensRota) {
        scene->removeItem(linha);
        delete linha;
    }
    itensRota.clear();
}

void MainWindow::calcularEMostrarRota() {
    std::vector<int> pai;
    std::vector<long long> dist;
    int nosExplorados = 0;
    qint64 tempoGasto = 0;

    // Chama o Dijkstra do Backend
    bool sucesso = backend.calcularDijkstra(idOrigem, idDestino, pai, dist, nosExplorados, tempoGasto);

    if (!sucesso) {
        QMessageBox::warning(this, "Erro", "Não existe caminho entre esses dois pontos!");
        ui->LABEL_ESTATISTICAS->setText("Erro: Caminho não encontrado.");
        return;
    }

    QPen penRota(Qt::yellow, 2);
    int atual = idDestino;
    limparRotaAnterior();

    // Percorre o caminho de volta (do destino para a origem)
    while (pai[atual] != -1) {
        int proximo = pai[atual];

        QGraphicsLineItem* linha = scene->addLine(
            backend.listaVertices[atual].x, backend.listaVertices[atual].y,
            backend.listaVertices[proximo].x, backend.listaVertices[proximo].y, penRota);
        linha->setZValue(5);
        itensRota.push_back(linha);

        atual = proximo;
    }

    QString textoEstatisticas = QString("Tempo: %1 ms   |   Nós Explorados: %2   |   Custo: %3")
                                    .arg(tempoGasto).arg(nosExplorados).arg(dist[idDestino]);
    ui->LABEL_ESTATISTICAS->setText(textoEstatisticas);
}