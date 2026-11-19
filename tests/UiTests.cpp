#include "MainWindow.h"
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTabWidget>
#include <QtTest>
#include <algorithm>

class UiTests : public QObject {
    Q_OBJECT
  private slots:
    void TypesModesAndRoundtrips() {
        MainWindow w;
        w.show();
        auto *type = w.findChild<QComboBox *>("typeCombo");
        auto *mode = w.findChild<QComboBox *>("modeCombo");
        auto *stats = w.findChild<QLabel *>("treeStats");
        auto *text = w.findChild<QPlainTextEdit *>("serializedText");
        QVERIFY(type && mode && stats && text);
        QCOMPARE(mode->count(), 2);
        auto *tabs = w.findChild<QTabWidget *>("tabs");
        QVERIFY(tabs);
        QCOMPARE(tabs->count(), 4);
        QCOMPARE(tabs->tabText(0), QString("Дерево"));
        QCOMPARE(tabs->tabText(1), QString("Сохранение и чтение"));
        QCOMPARE(tabs->tabText(2), QString("Тесты"));
        QCOMPARE(tabs->tabText(3), QString("Производительность"));
        for (int t = 0; t < 7; ++t) {
            type->setCurrentIndex(t);
            for (int m = 0; m < 2; ++m) {
                mode->setCurrentIndex(m);
                QVERIFY(stats->text().contains("7 узлов"));
                w.findChild<QPushButton *>("serializeButton")->click();
                const auto serialized = text->toPlainText();
                QVERIFY(!serialized.isEmpty());
                w.findChild<QPushButton *>("deserializeButton")->click();
                w.findChild<QPushButton *>("serializeButton")->click();
                QCOMPARE(text->toPlainText(), serialized);
            }
        }
    }
    void OperationsAndInvalidInput() {
        MainWindow w;
        w.show();
        auto *actions = w.findChild<QComboBox *>("actionCombo");
        auto *apply = w.findChild<QPushButton *>("applyButton");
        auto *output = w.findChild<QPlainTextEdit *>("operationOutput");
        auto *stats = w.findChild<QLabel *>("treeStats");
        w.findChild<QLineEdit *>("valueInput")->setText("42");
        actions->setCurrentIndex(0);
        apply->click();
        QVERIFY(stats->text().contains("8 узлов"));
        actions->setCurrentIndex(4);
        apply->click();
        QVERIFY(output->toPlainText().contains("Найдено"));
        w.findChild<QLineEdit *>("pathInput")->setText("invalid");
        actions->setCurrentIndex(5);
        apply->click();
        QVERIFY(output->toPlainText().startsWith("Ошибка:"));
        QVERIFY(stats->text().contains("8 узлов"));
        auto *input = w.findChild<QPlainTextEdit *>("valuesInput");
        input->setPlainText("1\nnot-a-number\n3");
        w.findChild<QPushButton *>("buildButton")->click();
        QVERIFY(output->toPlainText().startsWith("Ошибка:"));
        QVERIFY(stats->text().contains("8 узлов"));
        actions->setCurrentIndex(11);
        apply->click();
        QVERIFY(stats->text().contains("8 узлов"));
        actions->setCurrentIndex(15);
        apply->click();
        QVERIFY(output->toPlainText().contains("Обход по нитям"));
        auto *serialized = w.findChild<QPlainTextEdit *>("serializedText");
        serialized->setPlainText("broken");
        w.findChild<QPushButton *>("deserializeButton")->click();
        QVERIFY(output->toPlainText().startsWith("Ошибка:"));
        QVERIFY(stats->text().contains("8 узлов"));
    }
    void TestsStartThroughButton() {
        MainWindow w;
        w.show();
        w.findChild<QTabWidget *>("tabs")->setCurrentIndex(2);
        QTest::mouseClick(w.findChild<QPushButton *>("runTestsButton"), Qt::LeftButton);
        QVERIFY(w.IsBusy());
        QTRY_VERIFY_WITH_TIMEOUT(!w.IsBusy(), 120000);
        QCOMPARE(w.FailedTests(), 0);
        QCOMPARE(w.PassedTests(), 59);
        QCOMPARE(w.findChild<QTableWidget *>("testTable")->rowCount(), w.PassedTests());
        QVERIFY(w.findChild<QLabel *>("testSummary")->text().contains("Завершено"));
        auto *table = w.findChild<QTableWidget *>("testTable");
        for (int row = 0; row < table->rowCount(); ++row) {
            QCOMPARE(table->item(row, 1)->text(), QString("Пройден"));
            QCOMPARE(table->item(row, 3)->text(), QString("Успешно"));
            const auto name = table->item(row, 0)->text();
            QVERIFY(std::any_of(name.cbegin(), name.cend(), [](QChar ch) {
                return ch.unicode() >= 0x0400 && ch.unicode() <= 0x04ff;
            }));
        }
    }
    void TransformationsForEveryType() {
        MainWindow w;
        w.show();
        auto *types = w.findChild<QComboBox *>("typeCombo");
        auto *actions = w.findChild<QComboBox *>("actionCombo");
        auto *output = w.findChild<QPlainTextEdit *>("operationOutput");
        auto *apply = w.findChild<QPushButton *>("applyButton");
        for (int type = 0; type < 7; ++type) {
            types->setCurrentIndex(type);
            for (int op : {4, 5, 9, 13, 15, 16, 11, 12, 10, 14}) {
                actions->setCurrentIndex(op);
                apply->click();
                QVERIFY2(!output->toPlainText().startsWith("Ошибка:"),
                         qPrintable(output->toPlainText()));
            }
        }
    }
    void BenchmarkThroughButton() {
        MainWindow w;
        w.show();
        w.findChild<QLineEdit *>("benchmarkSizes")->setText("1000,10000");
        w.findChild<QTabWidget *>("tabs")->setCurrentIndex(3);
        QTest::mouseClick(w.findChild<QPushButton *>("runBenchmarkButton"), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(!w.IsBusy(), 120000);
        QCOMPARE(w.findChild<QTableWidget *>("benchmarkTable")->rowCount(), 2);
    }
};
QTEST_MAIN(UiTests)
#include "UiTests.moc"
