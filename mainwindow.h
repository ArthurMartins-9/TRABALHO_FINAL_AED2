#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <vector>
#include "backcode.h" // Inclui o seu Backend

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    // Ações dos botões da interface
    void on_BOTAO_OSM_clicked();
    void on_BOTAO_ORIGEM_clicked();
    void on_BOTAO_DESTINO_clicked();
    void on_BOTAO_CALCULAR_clicked();
    void on_BOTAO_COPIAR_clicked();
    void on_BOTAO_ARESTA_clicked();
    void on_BOTAO_VERTICE_clicked();
    void on_BOTAO_ADD_VERTICE_clicked();
    void on_BOTAO_REM_VERTICE_clicked();
    void on_BOTAO_ADD_ARESTA_clicked();
    void on_BOTAO_REM_ARESTA_clicked();
    void on_tabWidget_currentChanged(int index);

private:
    Ui::MainWindow *ui;
    QGraphicsScene *scene;
    BackEnd backend; // Instância do seu cérebro/lógica

    // Variáveis de estado do Frontend
    int idOrigem = -1;
    int idDestino = -1;
    int modoSelecao = 0; // 0=Nenhum, 1=Origem, 2=Destino
    int tempOrigemAresta = -1;
    bool mostrarAresta = false;
    bool mostrarVertice = false;

    // Elementos visuais
    QGraphicsEllipseItem *ptOrigem = nullptr;
    QGraphicsEllipseItem *ptDestino = nullptr;
    std::vector<QGraphicsLineItem*> itensRota;

    // Funções auxiliares visuais
    void desenharGrafo();
    void atualizarMarcadores();
    void limparRotaAnterior();
    void calcularEMostrarRota();

    // Filtro para capturar cliques no mapa e zoom do mouse
    bool eventFilter(QObject *obj, QEvent *event) override;
};

#endif // MAINWINDOW_H