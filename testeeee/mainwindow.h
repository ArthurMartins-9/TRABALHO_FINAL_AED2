#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>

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

private:
    Ui::MainWindow *ui;
    vector<Vertice> listaVertices;
    vector<Aresta> listaArestas;
    QGraphicsScene *scene;
};
#endif // MAINWINDOW_H
