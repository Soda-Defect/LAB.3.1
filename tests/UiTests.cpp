#include "MainWindow.h"
#include "TestRunner.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QtTest>
#include <algorithm>

class UiTests : public QObject {
    Q_OBJECT
  private slots:
    void TypeSpecificParameters() {
        MainWindow w;
        w.show();
        auto *types = w.findChild<QComboBox *>("typeCombo");
        auto *parameter = w.findChild<QLineEdit *>("mapParameterInput");
        auto *parameterLabel = w.findChild<QLabel *>("mapParameterLabel");
        auto *x = w.findChild<QDoubleSpinBox *>("functionXInput");
        auto *xLabel = w.findChild<QLabel *>("functionXLabel");
        QVERIFY(types && parameter && parameterLabel && x && xLabel);
        for (int type : {0, 3, 4, 6, 4, 2, 5, 1, 3, 0}) {
            types->setCurrentIndex(type);
            const bool parameterVisible = type == 3 || type == 4;
            const bool xVisible = type == 4;
            QCOMPARE(parameter->isVisible(), parameterVisible);
            QCOMPARE(parameterLabel->isVisible(), parameterVisible);
            QCOMPARE(x->isVisible(), xVisible);
            QCOMPARE(xLabel->isVisible(), xVisible);
        }
    }
    void ValuesOnlyInViewsAndResults() {
        MainWindow w;
        w.show();
        auto *types = w.findChild<QComboBox *>("typeCombo");
        auto *mode = w.findChild<QComboBox *>("modeCombo");
        auto *input = w.findChild<QPlainTextEdit *>("valuesInput");
        auto *path = w.findChild<QLineEdit *>("pathInput");
        auto *actions = w.findChild<QComboBox *>("actionCombo");
        auto *apply = w.findChild<QPushButton *>("applyButton");
        auto *output = w.findChild<QPlainTextEdit *>("operationOutput");
        auto *scene = w.findChild<QGraphicsScene *>("treeScene");
        QVERIFY(types && mode && input && path && actions && apply && output && scene);
        types->setCurrentIndex(3);
        for (int m = 0; m < 2; ++m) {
            mode->setCurrentIndex(m);
            input->setPlainText("101 | альфа\n202 | бета\n303 | гамма");
            w.findChild<QPushButton *>("buildButton")->click();
            QStringList labels;
            for (auto *item : scene->items()) {
                if (auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(item))
                    labels.append(text->toPlainText());
                for (const auto &key : {"101", "202", "303"})
                    QVERIFY(!item->toolTip().contains(key));
            }
            labels.sort();
            QStringList expected{"альфа", "бета", "гамма"};
            expected.sort();
            QCOMPARE(labels, expected);
            path->clear();
            for (int action : {5, 6}) {
                actions->setCurrentIndex(action);
                apply->click();
                QCOMPARE(output->toPlainText(), QString("Значение: ") +
                                                   (m == 0 ? "альфа" : "бета"));
            }
            for (int action : {15, 16}) {
                actions->setCurrentIndex(action);
                apply->click();
                const auto text = output->toPlainText();
                for (const auto &key : {"101", "202", "303"})
                    QVERIFY(!text.contains(key));
                QVERIFY(!text.contains("| ключ |"));
                for (const auto &value : expected)
                    QVERIFY(text.contains(value));
            }
            w.findChild<QLineEdit *>("mapParameterInput")->setText("!");
            actions->setCurrentIndex(11);
            apply->click();
            w.findChild<QLineEdit *>("keyInput")->setText("202");
            actions->setCurrentIndex(4);
            apply->click();
            QVERIFY(output->toPlainText().contains("Значение: бета!"));
            QVERIFY(!output->toPlainText().contains("202"));
        }
    }
    void SwitchTreeDisplay() {
        MainWindow w;
        w.show();
        auto *displayed = w.findChild<QComboBox *>("displayedTreeCombo");
        auto *scene = w.findChild<QGraphicsScene *>("treeScene");
        auto *path = w.findChild<QLineEdit *>("pathInput");
        auto *secondary = w.findChild<QPlainTextEdit *>("secondaryInput");
        auto *build = w.findChild<QPushButton *>("buildSecondaryButton");
        QVERIFY(displayed && scene && path && secondary && build);
        auto labels = [scene] {
            QStringList result;
            for (auto *item : scene->items())
                if (auto *text = qgraphicsitem_cast<QGraphicsTextItem *>(item))
                    result.append(text->toPlainText());
            result.sort();
            return result;
        };
        auto selectRoot = [scene] {
            for (auto *item : scene->items()) {
                if (item->data(0).toString() == "/") {
                    item->setSelected(true);
                    return true;
                }
            }
            return false;
        };

        QCOMPARE(displayed->currentIndex(), 0);
        const auto primaryLabels = labels();
        secondary->setPlainText("23 | 310\n57 | 720");
        build->click();
        QCOMPARE(labels(), primaryLabels);

        displayed->setCurrentIndex(1);
        const QStringList secondaryLabels{"310", "720"};
        QCOMPARE(labels(), secondaryLabels);
        path->setText("/L");
        QVERIFY(selectRoot());
        QCOMPARE(path->text(), QString("/L"));

        secondary->clear();
        build->click();
        QCOMPARE(labels(), QStringList{"Пустое дерево"});
        displayed->setCurrentIndex(0);
        QCOMPARE(labels(), primaryLabels);
        QVERIFY(selectRoot());
        QCOMPARE(path->text(), QString("/"));
    }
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
                for (int storage = 0; storage < 3; ++storage) {
                    w.findChild<QComboBox *>("storageCombo")->setCurrentIndex(storage);
                    w.findChild<QPushButton *>("serializeButton")->click();
                    const auto serialized = text->toPlainText();
                    QVERIFY(!serialized.isEmpty());
                    QVERIFY(serialized.contains("KV1"));
                    if (storage == 2)
                        QVERIFY(serialized.startsWith("BT_PAIRS 2"));
                    w.findChild<QPushButton *>("deserializeButton")->click();
                    w.findChild<QPushButton *>("serializeButton")->click();
                    QCOMPARE(text->toPlainText(), serialized);
                }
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
        w.findChild<QLineEdit *>("keyInput")->setText("42");
        w.findChild<QLineEdit *>("valueInput")->setText("-100");
        actions->setCurrentIndex(0);
        apply->click();
        QVERIFY(stats->text().contains("8 узлов"));
        actions->setCurrentIndex(4);
        apply->click();
        QVERIFY(output->toPlainText().contains("Найдено"));
        QVERIFY(output->toPlainText().contains("Значение: -100"));
        actions->setCurrentIndex(18);
        w.findChild<QLineEdit *>("valueInput")->setText("777");
        apply->click();
        QVERIFY(output->toPlainText().contains("Значение изменено"));
        actions->setCurrentIndex(4);
        apply->click();
        QVERIFY(output->toPlainText().contains("Значение: 777"));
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
        QVERIFY(output->toPlainText().contains("Посещаем"));
        QVERIFY(output->toPlainText().contains("правая нить"));
        QVERIFY(output->toPlainText().contains("Обход завершён"));
        auto *serialized = w.findChild<QPlainTextEdit *>("serializedText");
        serialized->setPlainText("broken");
        w.findChild<QPushButton *>("deserializeButton")->click();
        QVERIFY(output->toPlainText().startsWith("Ошибка:"));
        QVERIFY(stats->text().contains("8 узлов"));
    }
    void KeyValueOperations() {
        MainWindow w;
        w.show();
        auto *types = w.findChild<QComboBox *>("typeCombo");
        auto *mode = w.findChild<QComboBox *>("modeCombo");
        auto *input = w.findChild<QPlainTextEdit *>("valuesInput");
        auto *key = w.findChild<QLineEdit *>("keyInput");
        auto *value = w.findChild<QLineEdit *>("valueInput");
        auto *action = w.findChild<QComboBox *>("actionCombo");
        auto *apply = w.findChild<QPushButton *>("applyButton");
        auto *output = w.findChild<QPlainTextEdit *>("operationOutput");
        auto *stats = w.findChild<QLabel *>("treeStats");
        types->setCurrentIndex(3);
        for (int m = 0; m < 2; ++m) {
            mode->setCurrentIndex(m);
            input->setPlainText("20 | а\n10 | я\n30 | б");
            w.findChild<QPushButton *>("buildButton")->click();
            QVERIFY(stats->text().contains("3 узлов"));
            key->setText("10");
            value->setText("не участвует в поиске");
            action->setCurrentIndex(4);
            apply->click();
            QVERIFY(output->toPlainText().contains("Значение: я"));
            w.findChild<QLineEdit *>("mapParameterInput")->setText("!");
            action->setCurrentIndex(11);
            apply->click();
            action->setCurrentIndex(4);
            apply->click();
            QVERIFY(output->toPlainText().contains("Значение: я!"));
            w.findChild<QLineEdit *>("filterKeyInput")->setText("20");
            action->setCurrentIndex(12);
            apply->click();
            QVERIFY(stats->text().contains("2 узлов"));
            action->setCurrentIndex(4);
            apply->click();
            QCOMPARE(output->toPlainText(), QString("Ключ не найден."));
            key->setText("30");
            value->setText("новые данные");
            action->setCurrentIndex(18);
            apply->click();
            key->setText("20");
            action->setCurrentIndex(2);
            apply->click();
            QVERIFY(stats->text().contains("1 узлов"));
            key->setText("30");
            action->setCurrentIndex(4);
            apply->click();
            QVERIFY(output->toPlainText().contains("Значение: новые данные"));
            key->setText("некорректный ключ");
            action->setCurrentIndex(0);
            apply->click();
            QVERIFY(output->toPlainText().startsWith("Ошибка:"));
            QVERIFY(stats->text().contains("1 узлов"));
        }
    }
    void UniqueKeysInInterface() {
        MainWindow w;
        auto *mode = w.findChild<QComboBox *>("modeCombo");
        auto *action = w.findChild<QComboBox *>("actionCombo");
        auto *key = w.findChild<QLineEdit *>("keyInput");
        auto *input = w.findChild<QPlainTextEdit *>("valuesInput");
        auto *output = w.findChild<QPlainTextEdit *>("operationOutput");
        auto *stats = w.findChild<QLabel *>("treeStats");
        auto *apply = w.findChild<QPushButton *>("applyButton");
        auto *build = w.findChild<QPushButton *>("buildButton");
        for (int m = 0; m < 2; ++m) {
            mode->setCurrentIndex(m);
            key->setText("8");
            for (int operation : {0, 10}) {
                action->setCurrentIndex(operation);
                apply->click();
                QCOMPARE(output->toPlainText(), QString("Ошибка: Ключ уже существует"));
            }
            input->setPlainText("1 | 10\n2 | 20\n1 | 30");
            build->click();
            QCOMPARE(output->toPlainText(), QString("Ошибка: Ключ уже существует"));
            QVERIFY(stats->text().contains("A: 7 узлов"));
            action->setCurrentIndex(4);
            apply->click();
            QVERIFY(output->toPlainText().contains("Значение: 80"));
        }
    }
    void GenerationProducesUniqueKeys() {
        MainWindow w;
        auto *count = w.findChild<QSpinBox *>("generateCountInput");
        auto *minimum = w.findChild<QSpinBox *>("minimumKeyInput");
        auto *maximum = w.findChild<QSpinBox *>("maximumKeyInput");
        auto *generate = w.findChild<QPushButton *>("generateButton");
        auto *input = w.findChild<QPlainTextEdit *>("valuesInput");
        auto *output = w.findChild<QPlainTextEdit *>("operationOutput");
        auto *stats = w.findChild<QLabel *>("treeStats");
        minimum->setValue(-1);
        maximum->setValue(1);
        count->setValue(3);
        generate->click();
        QVERIFY(stats->text().contains("A: 3 узлов"));
        const auto entries = input->toPlainText();
        QSet<int> keys;
        const auto lines = entries.split('\n');
        QCOMPARE(lines.size(), 3);
        for (const auto &line : lines)
            keys.insert(line.section('|', 0, 0).toInt());
        const QSet<int> expected{-1, 0, 1};
        QCOMPARE(keys, expected);

        generate->click();
        QCOMPARE(input->toPlainText(), entries);
        count->setValue(4);
        generate->click();
        QVERIFY(output->toPlainText().contains("Недостаточно уникальных ключей в диапазоне (максимум 3)"));
        QCOMPARE(input->toPlainText(), entries);
        QVERIFY(stats->text().contains("A: 3 узлов"));

        count->setValue(0);
        generate->click();
        QVERIFY(input->toPlainText().isEmpty());
        QVERIFY(stats->text().contains("A: 0 узлов"));
    }
    void TestsStartThroughButton() {
        const int expectedTests = RunAllTests().GetSize();
        QVERIFY(expectedTests > 0);
        MainWindow w;
        w.show();
        w.findChild<QTabWidget *>("tabs")->setCurrentIndex(2);
        QTest::mouseClick(w.findChild<QPushButton *>("runTestsButton"), Qt::LeftButton);
        QVERIFY(w.IsBusy());
        QTRY_VERIFY_WITH_TIMEOUT(!w.IsBusy(), 120000);
        QCOMPARE(w.FailedTests(), 0);
        QCOMPARE(w.PassedTests(), expectedTests);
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
