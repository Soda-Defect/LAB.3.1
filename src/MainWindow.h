#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QProcess>
#include <QTemporaryFile>
#include <atomic>
#include "UiDomain.h"
#include "benchmark/Benchmark.h"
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
    QTemporaryFile testReport_;
    QProcess testProcess_;
    std::atomic_bool cancelled_{false};
    DynamicArray<BenchmarkRow> benchmarks_;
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
    void ConnectTestProcess();
    void StartTests();
    void FinishTests(int exitCode, QProcess::ExitStatus exitStatus);
    void StartBenchmark();
    void WorkerFinished();
    void SetTaskRunning(bool running);
    void StopTask();
    bool IsBusy() const;
    void SaveText(QPlainTextEdit *source, const QString &filter);
    void LoadText();
    TraversalOrder Order() const;

  public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
};

#endif
