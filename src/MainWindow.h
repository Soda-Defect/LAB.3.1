#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <atomic>
#include "UiDomain.h"
#include "benchmark/Benchmark.h"
#include "TestRunner.h"
class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;
class QDoubleSpinBox;
class QGraphicsView;
class QGraphicsScene;
class QLabel;
class QPushButton;
class QTableWidget;
class QThread;
class BenchmarkChart;
class MainWindow : public QMainWindow {
    Q_OBJECT
    TreeVariant tree_, secondary_;
    QComboBox *type_, *mode_, *order_, *action_, *map_, *predicate_, *storage_;
    QLineEdit *key_, *value_, *path_, *base_, *parameter_, *mapParameter_, *format_, *sizes_;
    QPlainTextEdit *input_, *secondaryInput_, *output_, *serialized_;
    QSpinBox *generateCount_, *minimum_, *maximum_, *seed_;
    QDoubleSpinBox *functionX_;
    QComboBox *displayedTree_;
    QGraphicsView *view_;
    QGraphicsScene *scene_;
    QLabel *stats_, *typeHint_, *testSummary_, *benchSummary_;
    QLabel *mapParameterLabel_, *functionXLabel_;
    QPushButton *runTests_, *runBenchmark_, *cancelButton_;
    QTableWidget *testTable_, *benchTable_;
    BenchmarkChart *chart_;
    QThread *worker_ = nullptr;
    std::atomic_bool cancelled_{false};
    DynamicArray<BenchmarkRow> benchmarks_;
    int passed_ = 0, failed_ = 0;
    void BuildUi();
    void ResetType();
    void ChangeMode();
    void LoadValues(bool secondary = false);
    void Generate();
    void Apply();
    void Serialize();
    void Deserialize(bool secondary = false);
    void Refresh();
    void FitGraph();
    void ReportError(const std::exception &e);
    void StartTests();
    void StartBenchmark();
    void WorkerFinished();
    void SaveText(QPlainTextEdit *source, const QString &filter);
    void LoadText();
    TraversalOrder Order() const;

  public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    bool IsBusy() const {
        return worker_ != nullptr;
    }
    int PassedTests() const {
        return passed_;
    }
    int FailedTests() const {
        return failed_;
    }
};

#endif