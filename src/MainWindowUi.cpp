#include "MainWindow.h"
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsTextItem>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStatusBar>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QThread>
#include <QVBoxLayout>
#include <QWheelEvent>

#include "BenchmarkChart.h"
#include "UiHelpers.h"
using namespace UiHelpers;
namespace {
class ZoomView : public QGraphicsView {
  public:
    using QGraphicsView::QGraphicsView;
    void wheelEvent(QWheelEvent *e) override {
        scale(e->angleDelta().y() > 0 ? 1.15 : 1 / 1.15, e->angleDelta().y() > 0 ? 1.15 : 1 / 1.15);
        e->accept();
    }
};
}

void MainWindow::BuildUi() {
    setWindowTitle("ЛР-1 • Бинарные деревья");
    resize(1360, 900);
    auto *tabs = new QTabWidget(this);
    tabs->setObjectName("tabs");
    setCentralWidget(tabs);
    auto *treePage = new QWidget;
    auto *rootLayout = new QHBoxLayout(treePage);
    auto *controls = new QWidget;
    auto *controlsLayout = new QVBoxLayout(controls);
    auto *dataGroup = new QGroupBox("Данные дерева A");
    auto *dataForm = new QFormLayout(dataGroup);
    type_ = new QComboBox;
    type_->setObjectName("typeCombo");
    type_->addItems({"Целые числа", "Вещественные числа", "Комплексные числа", "Строки", "Функции",
                     "Студенты", "Преподаватели"});
    dataForm->addRow("Тип значения", type_);
    mode_ = new QComboBox;
    mode_->setObjectName("modeCombo");
    mode_->addItems({"Обычное бинарное дерево", "Бинарное дерево поиска"});
    dataForm->addRow("Структура", mode_);
    typeHint_ = new QLabel;
    typeHint_->setWordWrap(true);
    dataForm->addRow(typeHint_);
    input_ = new QPlainTextEdit;
    input_->setObjectName("valuesInput");
    input_->setMaximumHeight(110);
    dataForm->addRow("Ключ | значение\nпо паре в строке", input_);
    auto *build = new QPushButton("Построить A из пар");
    build->setObjectName("buildButton");
    dataForm->addRow(build);
    controlsLayout->addWidget(dataGroup);
    auto *autoGroup = new QGroupBox("Автоматический ввод");
    auto *autoForm = new QFormLayout(autoGroup);
    generateCount_ = new QSpinBox;
    generateCount_->setObjectName("generateCountInput");
    generateCount_->setRange(0, 10000);
    generateCount_->setValue(15);
    autoForm->addRow("Количество", generateCount_);
    minimum_ = new QSpinBox;
    minimum_->setObjectName("minimumKeyInput");
    minimum_->setRange(-1000000, 1000000);
    minimum_->setValue(1);
    maximum_ = new QSpinBox;
    maximum_->setObjectName("maximumKeyInput");
    maximum_->setRange(-1000000, 1000000);
    maximum_->setValue(100);
    autoForm->addRow("Минимум ключа", minimum_);
    autoForm->addRow("Максимум ключа", maximum_);
    seed_ = new QSpinBox;
    seed_->setRange(0, 1000000);
    seed_->setValue(42);
    autoForm->addRow("Seed", seed_);
    auto *generate = new QPushButton("Сгенерировать A");
    generate->setObjectName("generateButton");
    autoForm->addRow(generate);
    controlsLayout->addWidget(autoGroup);
    auto *opGroup = new QGroupBox("Операции с деревом A");
    auto *opForm = new QFormLayout(opGroup);
    key_ = new QLineEdit;
    key_->setObjectName("keyInput");
    key_->setPlaceholderText("Целое число для поиска и сравнения");
    opForm->addRow("Ключ", key_);
    value_ = new QLineEdit;
    value_->setObjectName("valueInput");
    opForm->addRow("Значение", value_);
    path_ = new QLineEdit;
    path_->setObjectName("pathInput");
    path_->setPlaceholderText("/LR или ../R; пусто = корень");
    opForm->addRow("Путь", path_);
    base_ = new QLineEdit;
    base_->setPlaceholderText("L — начало относительного пути");
    opForm->addRow("Базовый путь", base_);
    order_ = new QComboBox;
    order_->addItems({"КЛП", "КПЛ", "ЛПК", "ЛКП", "ПЛК", "ПКЛ"});
    opForm->addRow("Обход", order_);
    action_ = new QComboBox;
    action_->setObjectName("actionCombo");
    action_->addItems({"Вставить пару", "Вставить по пути", "Удалить по ключу",
                       "Удалить поддерево", "Найти по ключу", "Найти по пути", "Относительный путь",
                       "Извлечь по ключу", "Извлечь по пути", "Вхождение поддерева B",
                       "Слияние A + B", "map — преобразовать A", "where — отфильтровать A",
                       "reduce — свернуть A", "Балансировка", "Прошивка", "Обход", "Очистить A",
                       "Изменить значение по ключу"});
    opForm->addRow(action_);
    map_ = new QComboBox;
    map_->addItems({"Числа: x + 1", "Числа: x × 2", "Числа: −x"});
    opForm->addRow("map", map_);
    mapParameter_ = new QLineEdit;
    mapParameter_->setObjectName("mapParameterInput");
    mapParameter_->setPlaceholderText("Суффикс строки / имя функции");
    mapParameterLabel_ = new QLabel("Параметр map");
    mapParameterLabel_->setObjectName("mapParameterLabel");
    opForm->addRow(mapParameterLabel_, mapParameter_);
    parameter_ = new QLineEdit;
    parameter_->setObjectName("filterKeyInput");
    parameter_->setPlaceholderText("Целый ключ для фильтра where");
    opForm->addRow("Ключ для where", parameter_);
    predicate_ = new QComboBox;
    predicate_->addItems({"Не меньше параметра", "Не больше параметра", "Равно параметру"});
    opForm->addRow("where", predicate_);
    functionX_ = new QDoubleSpinBox;
    functionX_->setObjectName("functionXInput");
    functionX_->setRange(-10000, 10000);
    functionX_->setValue(2);
    functionXLabel_ = new QLabel("x для функций");
    functionXLabel_->setObjectName("functionXLabel");
    opForm->addRow(functionXLabel_, functionX_);
    auto *apply = new QPushButton("Выполнить");
    apply->setObjectName("applyButton");
    opForm->addRow(apply);
    auto *semantics =
        new QLabel("map: строки + суффикс; функции → выбранное имя; персоны: id + 1.\nwhere "
                   "сравнивает ключи. map меняет только значения. reduce суммирует значения, "
                   "id или f(x); строки соединяет. Ключи внутри дерева уникальны.");
    semantics->setWordWrap(true);
    opForm->addRow(semantics);
    controlsLayout->addWidget(opGroup);
    controlsLayout->addStretch();
    auto *scroll = new QScrollArea;
    scroll->setWidget(controls);
    scroll->setWidgetResizable(true);
    scroll->setMinimumWidth(355);
    scroll->setMaximumWidth(440);
    rootLayout->addWidget(scroll);
    auto *right = new QWidget;
    auto *rightLayout = new QVBoxLayout(right);
    auto *displayOptions = new QFormLayout;
    displayedTree_ = new QComboBox;
    displayedTree_->setObjectName("displayedTreeCombo");
    displayedTree_->addItems({"Дерево A", "Дерево B"});
    displayOptions->addRow("На схеме", displayedTree_);
    rightLayout->addLayout(displayOptions);
    stats_ = new QLabel;
    stats_->setObjectName("treeStats");
    rightLayout->addWidget(stats_);
    scene_ = new QGraphicsScene(this);
    scene_->setObjectName("treeScene");
    view_ = new ZoomView(scene_);
    view_->setRenderHint(QPainter::Antialiasing);
    view_->setMinimumHeight(260);
    view_->setDragMode(QGraphicsView::ScrollHandDrag);
    rightLayout->addWidget(view_, 4);
    auto *fit = new QPushButton("Уместить дерево в окне");
    rightLayout->addWidget(fit);
    rightLayout->addWidget(new QLabel(
        "Колесо мыши меняет масштаб. Щелчок по узлу A заполняет путь. Показаны первые 6 уровней."));
    secondaryInput_ = new QPlainTextEdit;
    secondaryInput_->setObjectName("secondaryInput");
    secondaryInput_->setMaximumHeight(70);
    secondaryInput_->setPlaceholderText("Пары дерева B: ключ | значение, по паре в строке");
    rightLayout->addWidget(secondaryInput_);
    auto *buildB = new QPushButton("Построить дерево B из этих пар");
    buildB->setObjectName("buildSecondaryButton");
    rightLayout->addWidget(buildB);
    output_ = new QPlainTextEdit;
    output_->setObjectName("operationOutput");
    output_->setReadOnly(true);
    rightLayout->addWidget(output_, 2);
    rootLayout->addWidget(right, 1);
    tabs->addTab(treePage, "Дерево");

    auto *ioPage = new QWidget;
    auto *ioLayout = new QVBoxLayout(ioPage);
    auto *ioForm = new QFormLayout;
    format_ = new QLineEdit("{К}(Л)[П]");
    format_->setObjectName("formatInput");
    storage_ = new QComboBox;
    storage_->setObjectName("storageCombo");
    storage_->addItems({"Строка форматирования", "Фиксированный обход (выбран на вкладке Дерево)",
                        "Список «узел–родитель»"});
    ioForm->addRow("Формат", storage_);
    ioForm->addRow("Строка форматирования", format_);
    ioLayout->addLayout(ioForm);
    auto *ioHint =
        new QLabel("К/Л/П (K/L/R) должны встретиться по одному разу, каждый внутри двух скобок. "
                   "Примеры: {К}(Л)[П], [П]{К}(Л). Пустое поддерево: #. К обозначает узел "
                   "с парой «ключ–значение» KV1; длины полей указаны в байтах UTF-8. "
                   "Список родителей: BT_PAIRS 2. Формат и тип значения должны совпадать при чтении.");
    ioHint->setWordWrap(true);
    ioLayout->addWidget(ioHint);
    serialized_ = new QPlainTextEdit;
    serialized_->setObjectName("serializedText");
    ioLayout->addWidget(serialized_, 1);
    auto *ioButtons = new QHBoxLayout;
    auto *encode = new QPushButton("Сохранить A в текст");
    encode->setObjectName("serializeButton");
    auto *decode = new QPushButton("Прочитать текст в A");
    decode->setObjectName("deserializeButton");
    auto *decodeB = new QPushButton("Прочитать текст в B");
    auto *open = new QPushButton("Открыть файл…");
    auto *save = new QPushButton("Записать файл…");
    for (auto *b : {encode, decode, decodeB, open, save})
        ioButtons->addWidget(b);
    ioLayout->addLayout(ioButtons);
    tabs->addTab(ioPage, "Сохранение и чтение");

    auto *testPage = new QWidget;
    auto *testLayout = new QVBoxLayout(testPage);
    runTests_ = new QPushButton("Запустить все модульные тесты");
    runTests_->setObjectName("runTestsButton");
    testLayout->addWidget(runTests_);
    testSummary_ = new QLabel("Тесты ещё не запускались");
    testSummary_->setObjectName("testSummary");
    testLayout->addWidget(testSummary_);
    testTable_ = new QTableWidget(0, 4);
    testTable_->setObjectName("testTable");
    testTable_->setHorizontalHeaderLabels({"Тест", "Результат", "мс", "Подробности"});
    testTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    testTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    testTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    testLayout->addWidget(testTable_, 1);
    auto *saveTests = new QPushButton("Сохранить отчёт тестов…");
    testLayout->addWidget(saveTests);
    tabs->addTab(testPage, "Тесты");

    auto *benchPage = new QWidget;
    auto *benchLayout = new QVBoxLayout(benchPage);
    sizes_ = new QLineEdit("10000, 100000, 1000000");
    sizes_->setObjectName("benchmarkSizes");
    benchLayout->addWidget(
        new QLabel("Размеры через запятую, от 1 до 100 000 000. Ключи: 0…n−1; значения: n−1…0. "
                   "Полное дерево. Время в мс; один замер на размер."));
    benchLayout->addWidget(sizes_);
    auto *benchNote =
        new QLabel("Для 10⁷–10⁸ узлов требуется много памяти (пиково несколько гигабайт). Время "
                   "map/where включает освобождение результата. Отмена проверяется между "
                   "алгоритмами. Замеры выполняются в отдельном потоке.");
    benchNote->setWordWrap(true);
    benchLayout->addWidget(benchNote);
    runBenchmark_ = new QPushButton("Запустить замеры");
    runBenchmark_->setObjectName("runBenchmarkButton");
    benchLayout->addWidget(runBenchmark_);
    benchSummary_ = new QLabel;
    benchLayout->addWidget(benchSummary_);
    chart_ = new BenchmarkChart;
    benchLayout->addWidget(chart_, 2);
    benchTable_ = new QTableWidget(0, 7);
    benchTable_->setObjectName("benchmarkTable");
    benchTable_->setHorizontalHeaderLabels(
        {"Узлов", "build", "find (нет)", "reduce", "map", "where", "balance"});
    benchTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    benchTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    benchLayout->addWidget(benchTable_, 1);
    auto *saveBench = new QPushButton("Экспортировать CSV…");
    benchLayout->addWidget(saveBench);
    tabs->addTab(benchPage, "Производительность");
    cancelButton_ = new QPushButton("Остановить тесты / замеры");
    cancelButton_->setEnabled(false);
    statusBar()->addPermanentWidget(cancelButton_);
    auto guarded = [this](auto action) {
        try {
            action();
        } catch (const std::exception &e) {
            ReportError(e);
        }
    };
    connect(type_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this, guarded] { guarded([this] { ResetType(); }); });
    connect(mode_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this, guarded] { guarded([this] { ChangeMode(); }); });
    connect(build, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { LoadValues(); }); });
    connect(buildB, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { LoadValues(true); }); });
    connect(generate, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { Generate(); }); });
    connect(apply, &QPushButton::clicked, this, [this, guarded] { guarded([this] { Apply(); }); });
    connect(fit, &QPushButton::clicked, this, [this] { FitGraph(); });
    connect(displayedTree_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this, guarded] { guarded([this] { Refresh(); }); });
    connect(scene_, &QGraphicsScene::selectionChanged, this, [this] {
        const auto selected = scene_->selectedItems();
        if (!selected.empty() && displayedTree_->currentIndex() == 0)
            path_->setText(selected.front()->data(0).toString());
    });
    connect(encode, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { Serialize(); }); });
    connect(decode, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { Deserialize(); }); });
    connect(decodeB, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { Deserialize(true); }); });
    connect(open, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { LoadText(); }); });
    connect(save, &QPushButton::clicked, this, [this, guarded] {
        guarded([this] { SaveText(serialized_, "Text (*.txt);;All files (*)"); });
    });
    connect(runTests_, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { StartTests(); }); });
    connect(runBenchmark_, &QPushButton::clicked, this,
            [this, guarded] { guarded([this] { StartBenchmark(); }); });
    connect(cancelButton_, &QPushButton::clicked, this, &MainWindow::StopTask);
    connect(saveTests, &QPushButton::clicked, this, [this, guarded] {
        guarded([this] {
            QString text = "Тест\tРезультат\tмс\tПодробности\n";
            for (int i = 0; i < testTable_->rowCount(); ++i) {
                for (int j = 0; j < 4; ++j) {
                    if (j)
                        text += '\t';
                    QString field = testTable_->item(i, j)->text();
                    text += field.replace('\t', ' ').replace('\r', ' ').replace('\n', ' ');
                }
                text += '\n';
            }
            QPlainTextEdit source;
            source.setPlainText(text);
            SaveText(&source, "TSV (*.tsv)");
        });
    });
    connect(saveBench, &QPushButton::clicked, this, [this, guarded] {
        guarded([this] {
            QPlainTextEdit source;
            source.setPlainText(Q(BenchmarkCsv(benchmarks_)));
            SaveText(&source, "CSV (*.csv)");
        });
    });
    setStyleSheet("QMainWindow{background:#f3f6fb;} QGroupBox{font-weight:600;border:1px solid "
                  "#cbd5e1;border-radius:6px;margin-top:10px;padding-top:10px;} "
                  "QGroupBox::title{subcontrol-origin:margin;left:10px;} QPushButton{padding:6px "
                  "10px;} QPlainTextEdit,QLineEdit,QTableWidget,QGraphicsView{background:white;} "
                  "QTabBar::tab{padding:10px 18px;}");
}
