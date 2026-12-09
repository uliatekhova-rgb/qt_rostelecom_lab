#include "mainwindow.h"
#include "database.h"
#include "figuredelegate.h"
#include "shapeitem.h"

#include <QGraphicsScene>
#include <QGraphicsView>
#include <QSqlTableModel>
#include <QSqlQuery>
#include <QSqlDatabase>
#include <QSqlError>
#include <QTableView>
#include <QHeaderView>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QGroupBox>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QStatusBar>
#include <QRandomGenerator>
#include <QSet>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    buildUi();
}

void MainWindow::buildUi()
{
    setWindowTitle("Редактор фигур (Qt + SQLite)");
    resize(1200, 680);

    // ---------- сцена ----------
    m_scene = new QGraphicsScene(0, 0, 800, 600, this);
    m_view = new QGraphicsView(m_scene);
    m_view->setRenderHint(QPainter::Antialiasing);
    m_view->setDragMode(QGraphicsView::RubberBandDrag);   // рамка выделения

    // ---------- модель ----------
    m_model = new QSqlTableModel(this);
    m_model->setTable("figures_view");
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->setSort(Col::Id, Qt::AscendingOrder);
    m_model->setHeaderData(Col::Id,    Qt::Horizontal, "№");
    m_model->setHeaderData(Col::Type,  Qt::Horizontal, "Тип");
    m_model->setHeaderData(Col::Links, Qt::Horizontal, "Связи (№)");
    m_model->setHeaderData(Col::Count, Qt::Horizontal, "Количество");
    m_model->select();

    // ---------- таблица ----------
    m_table = new QTableView;
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(32);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(Col::Links, QHeaderView::Stretch);
    m_table->setColumnWidth(Col::Id, 40);
    m_table->setColumnWidth(Col::Type, 110);
    m_table->setColumnWidth(Col::Count, 110);
    // делегат только для столбца "Количество"
    m_table->setItemDelegateForColumn(Col::Count, new FigureDelegate(this));

    // ---------- группа "Создание" ----------
    m_typeBox = new QComboBox;
    m_typeBox->addItems(ShapeType::all());
    m_wSpin = new QSpinBox; m_wSpin->setRange(20, 300); m_wSpin->setValue(90);
    m_hSpin = new QSpinBox; m_hSpin->setRange(20, 300); m_hSpin->setValue(60);
    auto *addBtn  = new QPushButton("Добавить фигуру");
    auto *linkBtn = new QPushButton("Связать две выделенные");
    auto *delBtn  = new QPushButton("Удалить выбранные");

    auto *createBox = new QGroupBox("Создание");
    auto *createLay = new QFormLayout(createBox);
    createLay->addRow("Тип:", m_typeBox);
    createLay->addRow("Ширина:", m_wSpin);
    createLay->addRow("Высота:", m_hSpin);
    createLay->addRow(addBtn);
    createLay->addRow(linkBtn);
    createLay->addRow(delBtn);

    // ---------- группа "Фильтр" ----------
    auto makeSpin = [] {
        auto *s = new QSpinBox;
        s->setRange(0, 9999);
        s->setSpecialValueText("—");   // 0 = критерий выключен
        return s;
    };
    m_idFrom = makeSpin(); m_idTo = makeSpin();
    m_cntFrom = makeSpin(); m_cntTo = makeSpin();
    m_filterType = new QComboBox;
    m_filterType->addItem("Все");
    m_filterType->addItems(ShapeType::all());
    auto *resetBtn = new QPushButton("Сбросить фильтр");

    auto *filterBox = new QGroupBox("Фильтр отображения");
    auto *filterLay = new QFormLayout(filterBox);
    filterLay->addRow("№ от:", m_idFrom);
    filterLay->addRow("№ до:", m_idTo);
    filterLay->addRow("Тип:", m_filterType);
    filterLay->addRow("Количество от:", m_cntFrom);
    filterLay->addRow("Количество до:", m_cntTo);
    filterLay->addRow(resetBtn);

    // ---------- компоновка ----------
    auto *right = new QWidget;
    auto *rightLay = new QVBoxLayout(right);
    rightLay->addWidget(createBox);
    rightLay->addWidget(filterBox);
    rightLay->addWidget(m_table, 1);

    auto *splitter = new QSplitter;
    splitter->addWidget(m_view);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    setCentralWidget(splitter);

    // ---------- сигналы ----------
    connect(addBtn,   &QPushButton::clicked, this, &MainWindow::addFigure);
    connect(linkBtn,  &QPushButton::clicked, this, &MainWindow::linkSelected);
    connect(delBtn,   &QPushButton::clicked, this, &MainWindow::deleteSelected);
    connect(resetBtn, &QPushButton::clicked, this, &MainWindow::resetFilter);

    for (QSpinBox *s : {m_idFrom, m_idTo, m_cntFrom, m_cntTo})
        connect(s, QOverload<int>::of(&QSpinBox::valueChanged),
                this, &MainWindow::applyFilter);
    connect(m_filterType, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::applyFilter);
}

void MainWindow::addFigure()
{
    const QString type = m_typeBox->currentText();

    // 1. запись в БД - id выдаёт сама БД (AUTOINCREMENT)
    QSqlQuery q;
    q.prepare("INSERT INTO figures(type, w, h) VALUES(?, ?, ?)");
    q.addBindValue(type);
    q.addBindValue(m_wSpin->value());
    q.addBindValue(m_hSpin->value());
    if (!q.exec()) {
        statusBar()->showMessage("Ошибка БД: " + q.lastError().text(), 5000);
        return;
    }
    const int id = q.lastInsertId().toInt();

    // 2. объект на сцене в случайном месте
    auto *item = new ShapeItem(id, type, QSizeF(m_wSpin->value(), m_hSpin->value()));
    item->setPos(QRandomGenerator::global()->bounded(100, 700),
                 QRandomGenerator::global()->bounded(80, 520));
    m_scene->addItem(item);
    m_items.insert(id, item);

    // 3. обновить таблицу (количество у фигур этого типа изменилось)
    m_model->select();
}

void MainWindow::linkSelected()
{
    QList<ShapeItem *> sel;
    for (QGraphicsItem *it : m_scene->selectedItems())
        if (auto *s = dynamic_cast<ShapeItem *>(it))
            sel << s;

    if (sel.size() != 2) {
        statusBar()->showMessage("Выделите ровно две фигуры (Ctrl + щелчок)", 4000);
        return;
    }
    ShapeItem *a = sel[0], *b = sel[1];
    if (a->isLinkedWith(b)) {
        statusBar()->showMessage("Эти фигуры уже связаны", 4000);
        return;
    }

    QSqlQuery q;
    q.prepare("INSERT OR IGNORE INTO links(a, b) VALUES(?, ?)");
    q.addBindValue(qMin(a->id(), b->id()));
    q.addBindValue(qMax(a->id(), b->id()));
    if (!q.exec()) {
        statusBar()->showMessage("Ошибка БД: " + q.lastError().text(), 5000);
        return;
    }

    m_scene->addItem(new LinkItem(a, b));
    m_model->select();
}

void MainWindow::deleteSelected()
{
    // собираем номера: выделенные строки таблицы + выделенные фигуры на сцене
    QSet<int> ids;
    const QModelIndexList rows = m_table->selectionModel()->selectedRows(Col::Id);
    for (const QModelIndex &idx : rows)
        ids.insert(idx.data().toInt());
    for (QGraphicsItem *it : m_scene->selectedItems())
        if (auto *s = dynamic_cast<ShapeItem *>(it))
            ids.insert(s->id());

    if (ids.isEmpty()) {
        statusBar()->showMessage("Ничего не выбрано", 4000);
        return;
    }

    // 1. удаляем из БД. Связи удалятся каскадом (ON DELETE CASCADE)
    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();
    QSqlQuery q;
    q.prepare("DELETE FROM figures WHERE id = ?");
    for (int id : qAsConst(ids)) {
        q.addBindValue(id);
        q.exec();
    }
    db.commit();

    // 2. удаляем со сцены. Деструктор ShapeItem удаляет и его линии
    for (int id : qAsConst(ids))
        delete m_items.take(id);

    // 3. перечитываем модель
    m_model->select();
}

void MainWindow::applyFilter()
{
    QStringList cond;
    if (m_idFrom->value() > 0)  cond << QString("id >= %1").arg(m_idFrom->value());
    if (m_idTo->value() > 0)    cond << QString("id <= %1").arg(m_idTo->value());
    if (m_filterType->currentIndex() > 0)
        cond << QString("type = '%1'").arg(m_filterType->currentText());
    if (m_cntFrom->value() > 0) cond << QString("cnt >= %1").arg(m_cntFrom->value());
    if (m_cntTo->value() > 0)   cond << QString("cnt <= %1").arg(m_cntTo->value());

    // setFilter меняет только запрос SELECT ... WHERE ..., данные в БД не трогает
    m_model->setFilter(cond.join(" AND "));   // внутри вызывает select()
}

void MainWindow::resetFilter()
{
    // блокируем сигналы, чтобы фильтр не пересчитывался 5 раз подряд
    for (QSpinBox *s : {m_idFrom, m_idTo, m_cntFrom, m_cntTo}) {
        s->blockSignals(true);
        s->setValue(0);
        s->blockSignals(false);
    }
    m_filterType->blockSignals(true);
    m_filterType->setCurrentIndex(0);
    m_filterType->blockSignals(false);
    applyFilter();
}
