#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QHash>

class QGraphicsScene;
class QGraphicsView;
class QSqlTableModel;
class QTableView;
class QComboBox;
class QSpinBox;
class ShapeItem;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addFigure();       // создать фигуру (сцена + БД)
    void linkSelected();    // связать две выделенные фигуры
    void deleteSelected();  // удалить выбранные фигуры (сцена + БД + модель)
    void applyFilter();     // собрать условие WHERE и применить к модели
    void resetFilter();

private:
    void buildUi();

    QGraphicsScene *m_scene = nullptr;
    QGraphicsView  *m_view  = nullptr;
    QSqlTableModel *m_model = nullptr;
    QTableView     *m_table = nullptr;

    // элементы создания
    QComboBox *m_typeBox = nullptr;
    QSpinBox  *m_wSpin = nullptr;
    QSpinBox  *m_hSpin = nullptr;

    // элементы фильтра
    QSpinBox  *m_idFrom = nullptr;
    QSpinBox  *m_idTo = nullptr;
    QComboBox *m_filterType = nullptr;
    QSpinBox  *m_cntFrom = nullptr;
    QSpinBox  *m_cntTo = nullptr;

    QHash<int, ShapeItem *> m_items;   // id фигуры -> объект на сцене
};

#endif // MAINWINDOW_H
