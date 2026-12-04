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
#include <QTimer>
using namespace UiHelpers;

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    BuildUi();
    ResetType();
    QTimer::singleShot(0, this, [this] { FitGraph(); });
}
MainWindow::~MainWindow() {
    cancelled_ = true;
    if (worker_) {
        worker_->quit();
        worker_->wait();
    }
}
TraversalOrder MainWindow::Order() const {
    return static_cast<TraversalOrder>(order_->currentIndex());
}
void MainWindow::ReportError(const std::exception &e) {
    output_->setPlainText("Ошибка: " + Q(e.what()));
    statusBar()->showMessage("Ошибка: " + Q(e.what()), 15000);
}

void MainWindow::ResetType() {
    switch (type_->currentIndex()) {
    case 0:
        tree_.emplace<0>();
        secondary_.emplace<0>();
        break;
    case 1:
        tree_.emplace<1>();
        secondary_.emplace<1>();
        break;
    case 2:
        tree_.emplace<2>();
        secondary_.emplace<2>();
        break;
    case 3:
        tree_.emplace<3>();
        secondary_.emplace<3>();
        break;
    case 4:
        tree_.emplace<4>();
        secondary_.emplace<4>();
        break;
    case 5:
        tree_.emplace<5>();
        secondary_.emplace<5>();
        break;
    case 6:
        tree_.emplace<6>();
        secondary_.emplace<6>();
        break;
    }
    const char *hints[] = {"Целое число: 42 или -7",
                           "Вещественное: 3.14 (точка)",
                           "Комплексное: 3.5 -2 (real imag)",
                           "Строка: текст после разделителя |",
                           "Имена функций: square, negate, increment, sin",
                           "Студент: 1 \"Иван Иванов\" \"2005-01-01\" \"Б23\"",
                           "Преподаватель: 1 \"Олег Орлов\" \"1980-01-01\" \"Алгебра\""};
    typeHint_->setText("Ключ — целое число. Строка ввода: ключ | значение.\n" +
                       QString::fromUtf8(hints[type_->currentIndex()]));
    const bool isFunction = type_->currentIndex() == 4;
    const bool hasMapParameter = type_->currentIndex() == 3 || isFunction;
    mapParameter_->setVisible(hasMapParameter);
    mapParameterLabel_->setVisible(hasMapParameter);
    functionX_->setVisible(isFunction);
    functionXLabel_->setVisible(isFunction);
    std::visit(
        [&](auto &tree) {
            using T = std::decay_t<decltype(tree.Root()->value)>;
            DynamicArray<KeyValue<int, T>> values(7);
            const int example[] = {8, 4, 12, 2, 6, 10, 14};
            for (int i = 0; i < 7; ++i)
                values[i] = {example[i], ExampleValue<T>(example[i] * 10)};
            input_->setPlainText(EntriesText(values));
            key_->setText("8");
            value_->setText(Q(ValueCodec<T>::Encode(values.At(0).value)));
            parameter_->setText("8");
            mapParameter_->setText(type_->currentIndex() == 4 ? "square" : "!");
            secondaryInput_->setPlainText(EntryText(values.At(1)) + "\n" +
                                          EntryText(values.At(3)) + "\n" +
                                          EntryText(values.At(4)));
        },
        tree_);
    serialized_->clear();
    LoadValues();
    LoadValues(true);
    output_->setPlainText("Демонстрационное дерево готово. Выберите операцию слева.");
}
void MainWindow::ChangeMode() {
    std::visit(
        [&](auto &tree) {
            using T = std::decay_t<decltype(tree.Root()->value)>;
            auto values = tree.LevelEntries();
            tree = BinaryTree<int, T>::FromLevelOrder(values, mode_->currentIndex() == 1);
        },
        tree_);
    std::visit(
        [&](auto &tree) {
            using T = std::decay_t<decltype(tree.Root()->value)>;
            auto values = tree.LevelEntries();
            tree = BinaryTree<int, T>::FromLevelOrder(values, mode_->currentIndex() == 1);
        },
        secondary_);
    Refresh();
}
void MainWindow::LoadValues(bool secondary) {
    std::visit(
        [&](auto &tree) {
            using T = std::decay_t<decltype(tree.Root()->value)>;
            const auto values =
                ParseEntries<T>((secondary ? secondaryInput_ : input_)->toPlainText());
            auto built = BinaryTree<int, T>::FromLevelOrder(values, mode_->currentIndex() == 1);
            tree = std::move(built);
        },
        secondary ? secondary_ : tree_);
    Refresh();
    output_->setPlainText(secondary ? "Дерево B построено." : "Дерево A построено.");
}
void MainWindow::Generate() {
    const int minimum = minimum_->value();
    const int maximum = maximum_->value();
    const int count = generateCount_->value();
    if (minimum > maximum)
        throw InvalidArgumentException("Минимум превышает максимум");
    const int available = maximum - minimum + 1;
    if (count > available)
        throw InvalidArgumentException("Недостаточно уникальных ключей в диапазоне (максимум " +
                                       std::to_string(available) + ")");

    DynamicArray<int> keys(count == 0 ? 0 : available);
    for (int i = 0; i < keys.GetSize(); ++i)
        keys[i] = minimum + i;
    std::mt19937 rng(static_cast<unsigned>(seed_->value()));
    for (int i = 0; i < count; ++i) {
        std::uniform_int_distribution<int> dist(i, available - 1);
        std::swap(keys[i], keys[dist(rng)]);
    }
    std::visit(
        [&](auto &tree) {
            using T = std::decay_t<decltype(tree.Root()->value)>;
            DynamicArray<KeyValue<int, T>> values(count);
            for (int i = 0; i < count; ++i)
                values[i] = {keys.At(i), ExampleValue<T>(i + 1)};
            tree = BinaryTree<int, T>::FromLevelOrder(values, mode_->currentIndex() == 1);
            input_->setPlainText(EntriesText(values, 10000));
        },
        tree_);
    Refresh();
    output_->setPlainText("Сгенерировано узлов: " + QString::number(count));
}

void MainWindow::Apply() {
    const int op = action_->currentIndex();
    QString message = "Операция выполнена.";
    std::visit(
        [&](auto &tree) {
            using T = std::decay_t<decltype(tree.Root()->value)>;
            const auto &other = std::get<BinaryTree<int, T>>(secondary_);
            auto decode = [&] { return ValueCodec<T>::Decode(S(value_->text())); };
            auto key = [&] { return ValueCodec<int>::Decode(S(key_->text())); };
            switch (op) {
            case 0:
                tree.Insert(key(), decode());
                break;
            case 1:
                if (mode_->currentIndex() != 0)
                    throw OperationException(
                        "Вставка по пути доступна только в обычном бинарном дереве");
                tree.InsertAt(S(path_->text()), key(), decode());
                break;
            case 2:
                message = tree.Erase(key()) ? "Узел удалён." : "Ключ не найден.";
                break;
            case 3:
                message = "Удалено узлов: " + QString::number(tree.RemoveSubtree(S(path_->text())));
                break;
            case 4:
                message = tree.Contains(key())
                              ? "Найдено. Путь: /" + Q(tree.FindPath(key())) +
                                    "\nЗначение: " + Q(ValueCodec<T>::Encode(tree.Get(key())))
                              : "Ключ не найден.";
                break;
            case 5: {
                const auto &node = tree.NodeAt(S(path_->text()));
                message = "Значение: " + Q(ValueCodec<T>::Encode(node.value));
                break;
            }
            case 6: {
                tree.NodeAt(S(base_->text()));
                const auto &node = tree.NodeAt(tree.ResolvePath(S(base_->text()), S(path_->text())));
                message = "Значение: " + Q(ValueCodec<T>::Encode(node.value));
                break;
            }
            case 7:
                tree = tree.Subtree(key());
                break;
            case 8:
                tree = tree.SubtreeAt(S(path_->text()));
                break;
            case 9:
                message = tree.ContainsSubtree(other) ? "Дерево B входит в A."
                                                      : "Дерево B не входит в A.";
                break;
            case 10:
                tree = tree.Merge(other);
                break;
            case 11:
                tree = tree.Map([&](const T &v) {
                    return TransformValue(v, map_->currentIndex(), S(mapParameter_->text()));
                });
                break;
            case 12: {
                const int p = ValueCodec<int>::Decode(S(parameter_->text()));
                tree = tree.Where([&](int k, const T &) {
                    return predicate_->currentIndex() == 0   ? k >= p
                           : predicate_->currentIndex() == 1 ? k <= p
                                                             : k == p;
                });
                break;
            }
            case 13:
                message = "reduce = " + Q(ReduceDescription(tree, Order(), functionX_->value()));
                break;
            case 14:
                tree.Balance();
                break;
            case 15: {
                auto threaded = tree.Thread(Order());
                message = "Прошивка " + order_->currentText() +
                          "\nИндекс | значение | left (нить?) | right (нить?) | prev | next\n";
                for (int i = 0; i < qMin(threaded.nodes.GetSize(), 200); ++i) {
                    const auto &link = threaded.nodes.At(i);
                    message += QString("%1 | %2 | %3 (%4) | %5 (%6) | %7 | %8\n")
                                   .arg(i)
                                   .arg(Q(ValueCodec<T>::Encode(link.value)))
                                   .arg(link.left)
                                   .arg(link.leftIsThread ? "да" : "нет")
                                   .arg(link.right)
                                   .arg(link.rightIsThread ? "да" : "нет")
                                   .arg(link.previous)
                                   .arg(link.next);
                }
                message += "Обход по нитям:\n" + ValuesText(threaded.Values());
                break;
            }
            case 16: {
                auto enumerator = tree.GetEnumerator(Order());
                message = "TreeEnumerator, обход " + order_->currentText() + ":\n";
                int i = 0;
                while (enumerator->MoveNext() && i++ < 200)
                    message += Q(ValueCodec<T>::Encode(enumerator->Current().value)) + "\n";
                break;
            }
            case 17:
                tree.Clear();
                break;
            case 18:
                tree.SetValue(key(), decode());
                message = "Значение изменено. Ключ сохранён.";
                break;
            }
            if (op == 7 || op == 8 || op == 10 || op == 11 || op == 12) {
                if (mode_->currentIndex() == 1 && !tree.IsSearchTree())
                    tree = BinaryTree<int, T>::FromLevelOrder(tree.LevelEntries(), true);
            }
        },
        tree_);
    Refresh();
    output_->setPlainText(message);
}

void MainWindow::Refresh() {
    const bool showSecondary = displayedTree_->currentIndex() == 1;
    scene_->clear();
    std::visit(
        [&](const auto &tree) {
            using Tree = std::decay_t<decltype(tree)>;
            using T = std::decay_t<decltype(tree.Root()->value)>;
            const int height = tree.Height();
            stats_->setText(QString("A: %1 узлов    |    B: %2 узлов    |    Высота %3: %4    |    %5")
                                .arg(std::get<Tree>(tree_).Count())
                                .arg(std::get<Tree>(secondary_).Count())
                                .arg(showSecondary ? "B" : "A")
                                .arg(height)
                                .arg(mode_->currentText()));
            if (!tree.Root()) {
                scene_->addText("Пустое дерево");
                return;
            }
            struct Draw {
                const Node<int, T> *node = nullptr;
                QString path;
                double x = 0;
                double offset = 0;
                int depth = 0;
            };
            DynamicArray<Draw> queue;
            queue.push_back(
                {tree.Root(), "", 0, std::ldexp(70.0, std::max(0, std::min(6, height) - 2)), 0});
            for (int i = 0; i < queue.GetSize(); ++i) {
                const auto w = queue[i];
                const double y = w.depth * 100;
                for (int side = 0; side < 2; ++side) {
                    const auto *child = side ? w.node->right.Get() : w.node->left.Get();
                    if (child && w.depth < 5) {
                        double x = w.x + (side ? w.offset : -w.offset);
                        scene_->addLine(w.x, y + 20, x, y + 92, QPen(QColor("#94a3b8"), 2));
                        queue.push_back(
                            {child, w.path + (side ? "R" : "L"), x, w.offset / 2, w.depth + 1});
                    }
                }
                auto *circle = scene_->addEllipse(
                    w.x - 28, y - 8, 56, 56, QPen(QColor("#2563eb"), 2), QBrush(QColor("#eff6ff")));
                circle->setFlag(QGraphicsItem::ItemIsSelectable);
                circle->setData(0, "/" + w.path);
                const auto full = Q(ValueCodec<T>::Encode(w.node->value));
                circle->setToolTip("/" + w.path + "\n" + full);
                auto *text = scene_->addText(full.size() > 9 ? full.left(8) + "…" : full);
                text->setDefaultTextColor(QColor("#172554"));
                const auto bounds = text->boundingRect();
                text->setPos(w.x - bounds.width() / 2, y + 4);
                text->setAcceptedMouseButtons(Qt::NoButton);
            }
        },
        showSecondary ? secondary_ : tree_);
    scene_->setSceneRect(scene_->itemsBoundingRect().adjusted(-40, -40, 40, 40));
    FitGraph();
}
void MainWindow::Serialize() {
    std::visit(
        [&](const auto &tree) {
            serialized_->setPlainText(Q(storage_->currentIndex() == 2 ? tree.ToParentList()
                                        : storage_->currentIndex() == 1
                                            ? tree.ToString(Order())
                                            : tree.ToString(S(format_->text()))));
        },
        tree_);
}
void MainWindow::Deserialize(bool secondary) {
    std::visit(
        [&](auto &tree) {
            using T = std::decay_t<decltype(tree.Root()->value)>;
            const auto text = S(serialized_->toPlainText());
            auto parsed = storage_->currentIndex() == 2
                              ? BinaryTree<int, T>::FromParentList(text, mode_->currentIndex() == 1)
                          : storage_->currentIndex() == 1
                              ? BinaryTree<int, T>::FromString(text, Order(), mode_->currentIndex() == 1)
                              : BinaryTree<int, T>::FromString(text, S(format_->text()),
                                                          mode_->currentIndex() == 1);
            tree = std::move(parsed);
        },
        secondary ? secondary_ : tree_);
    Refresh();
    output_->setPlainText(secondary ? "Текст прочитан в B." : "Текст прочитан в A.");
}
void MainWindow::SaveText(QPlainTextEdit *source, const QString &filter) {
    const auto path = QFileDialog::getSaveFileName(this, "Сохранить", {}, filter);
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        throw OperationException(S(file.errorString()));
    const auto bytes = source->toPlainText().toUtf8();
    if (file.write(bytes) != bytes.size() || !file.flush())
        throw OperationException("Не удалось записать файл");
}
void MainWindow::LoadText() {
    const auto path =
        QFileDialog::getOpenFileName(this, "Открыть", {}, "Text (*.txt);;All files (*)");
    if (path.isEmpty())
        return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        throw OperationException(S(file.errorString()));
    serialized_->setPlainText(QString::fromUtf8(file.readAll()));
}

void MainWindow::WorkerFinished() {
    worker_->deleteLater();
    worker_ = nullptr;
    runTests_->setEnabled(true);
    runBenchmark_->setEnabled(true);
    cancelButton_->setEnabled(false);
}
void MainWindow::StartTests() {
    if (worker_)
        return;
    cancelled_ = false;
    passed_ = failed_ = 0;
    testTable_->setRowCount(0);
    testSummary_->setText("Тестирование…");
    runTests_->setEnabled(false);
    runBenchmark_->setEnabled(false);
    cancelButton_->setEnabled(true);
    worker_ = QThread::create([this] {
        try {
            RunAllTests(
                [this](const TestResult &result) {
                    QMetaObject::invokeMethod(
                        this,
                        [this, result] {
                            int row = testTable_->rowCount();
                            testTable_->insertRow(row);
                            const QString values[] = {
                                Q(result.name), result.passed ? "Пройден" : "Ошибка",
                                QString::number(result.milliseconds, 'f', 3), Q(result.details)};
                            for (int i = 0; i < 4; ++i) {
                                auto *item = new QTableWidgetItem(values[i]);
                                item->setBackground(result.passed ? QColor("#dcfce7")
                                                                  : QColor("#fee2e2"));
                                testTable_->setItem(row, i, item);
                            }
                            if (result.passed)
                                ++passed_;
                            else
                                ++failed_;
                            testSummary_->setText(
                                QString("Пройдено: %1; ошибок: %2").arg(passed_).arg(failed_));
                        },
                        Qt::QueuedConnection);
                },
                &cancelled_);
        } catch (const std::exception &e) {
            const QString message = Q(e.what());
            QMetaObject::invokeMethod(
                this,
                [this, message] {
                    ++failed_;
                    testSummary_->setText("Ошибка тестирования: " + message);
                },
                Qt::QueuedConnection);
        }
        QMetaObject::invokeMethod(
            this,
            [this] {
                testSummary_->setText(QString("%1 Пройдено: %2; ошибок: %3.")
                                          .arg(cancelled_.load() ? "Остановлено." : "Завершено.")
                                          .arg(passed_)
                                          .arg(failed_));
            },
            Qt::QueuedConnection);
    });
    worker_->setParent(this);
    connect(worker_, &QThread::finished, this, &MainWindow::WorkerFinished);
    worker_->start();
}
void MainWindow::StartBenchmark() {
    if (worker_)
        return;
    DynamicArray<int> parsed;
    for (const auto &token : sizes_->text().split(',')) {
        int n = ValueCodec<int>::Decode(S(token.trimmed()));
        if (n < 1 || n > 100000000)
            throw SizeException("Размер должен быть от 1 до 100 000 000");
        parsed.push_back(n);
    }
    if (parsed.is_empty())
        throw SizeException("Укажите хотя бы один размер");
    cancelled_ = false;
    benchmarks_.clear();
    chart_->SetRows(benchmarks_);
    benchTable_->setRowCount(0);
    runTests_->setEnabled(false);
    runBenchmark_->setEnabled(false);
    cancelButton_->setEnabled(true);
    benchSummary_->setText("Выполняются замеры…");
    const auto sizes = std::move(parsed);
    worker_ = QThread::create([this, sizes] {
        try {
            RunBenchmark(
                sizes,
                [this](const BenchmarkRow &r) {
                    QMetaObject::invokeMethod(
                        this,
                        [this, r] {
                            benchmarks_.push_back(r);
                            chart_->SetRows(benchmarks_);
                            int i = benchTable_->rowCount();
                            benchTable_->insertRow(i);
                            benchTable_->setItem(i, 0,
                                                 new QTableWidgetItem(QString::number(r.count)));
                            const double v[] = {r.build, r.find,  r.reduce,
                                                r.map,   r.where, r.balance};
                            for (int j = 0; j < 6; ++j)
                                benchTable_->setItem(
                                    i, j + 1, new QTableWidgetItem(QString::number(v[j], 'f', 3)));
                            benchSummary_->setText(QString("Завершён размер %1").arg(r.count));
                        },
                        Qt::QueuedConnection);
                },
                &cancelled_);
            QMetaObject::invokeMethod(
                this,
                [this] {
                    benchSummary_->setText(cancelled_.load() ? "Замеры остановлены."
                                                             : "Замеры завершены.");
                },
                Qt::QueuedConnection);
        } catch (const std::exception &e) {
            const QString message = Q(e.what());
            QMetaObject::invokeMethod(
                this, [this, message] { benchSummary_->setText("Ошибка: " + message); },
                Qt::QueuedConnection);
        }
    });
    worker_->setParent(this);
    connect(worker_, &QThread::finished, this, &MainWindow::WorkerFinished);
    worker_->start();
}

void MainWindow::FitGraph() {
    view_->fitInView(scene_->itemsBoundingRect().adjusted(-30, -30, 30, 30), Qt::KeepAspectRatio);
    const double zoom = view_->transform().m11();
    if (zoom > 1.2)
        view_->scale(1.2 / zoom, 1.2 / zoom);
}
