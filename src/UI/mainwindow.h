#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>

using namespace std;

struct Vertice{
    int id;
    double x,y;
};
struct Aresta{
    int orig, dest;
};

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void desenharGrafo();
    void carregarMapaPoly(QString filename);
    void processarELerOSM(QString arquivoOsm);


private slots:
    void on_BOTAO_OSM_clicked();
    void on_BOTAO_ORIGEM_clicked();
    void on_BOTAO_DESTINO_clicked();
    void on_BOTAO_CALCULAR_clicked();
    void on_BOTAO_COPIAR_clicked();

private:
    Ui::MainWindow *ui;

    vector<Vertice> listaVertices;
    vector<Aresta> listaArestas;
    QGraphicsScene *scene;

    int idOrigem = -1;
    int idDestino = -1;
    int modoSelecao = 0;

    int encontrarVerticeMaisProximo(double x, double y);
    void calcularRota();
    bool eventFilter(QObject *obj, QEvent *event) override;
    void calcularEMostrarRota();
    QGraphicsEllipseItem *ptOrigem = nullptr;
    QGraphicsEllipseItem *ptDestino = nullptr;
    std::vector<QGraphicsLineItem*> itensRota;

    // Novas funções auxiliares
    void atualizarMarcadores();
    void limparRotaAnterior();
};
#endif // MAINWINDOW_H
