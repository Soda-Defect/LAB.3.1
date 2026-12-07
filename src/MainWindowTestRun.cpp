#include "MainWindow.h"

#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QTableWidget>
#include <QXmlStreamReader>

namespace {
enum class TestStatus { Passed, Failed, Skipped };

struct TestRow {
    QString name;
    QString details;
    double milliseconds = 0;
    TestStatus status = TestStatus::Passed;
};

TestRow ReadTestCase(QXmlStreamReader &xml) {
    TestRow row;
    const auto attributes = xml.attributes();
    row.name = attributes.value("classname").toString() + "." +
               attributes.value("name").toString();
    row.milliseconds = attributes.value("time").toDouble() * 1000;
    if (attributes.value("status") != QLatin1String("run"))
        row.status = TestStatus::Skipped;

    while (xml.readNextStartElement()) {
        if (xml.name() == QLatin1String("properties")) {
            while (xml.readNextStartElement()) {
                if (xml.name() == QLatin1String("property") &&
                    xml.attributes().value("name") == QLatin1String("description")) {
                    row.name = xml.attributes().value("value").toString();
                }
                xml.skipCurrentElement();
            }
        } else if (xml.name() == QLatin1String("failure") ||
                   xml.name() == QLatin1String("skipped")) {
            if (xml.name() == QLatin1String("failure"))
                row.status = TestStatus::Failed;
            else if (row.status != TestStatus::Failed)
                row.status = TestStatus::Skipped;
            if (!row.details.isEmpty())
                row.details += '\n';
            row.details += xml.readElementText().trimmed();
        } else {
            xml.skipCurrentElement();
        }
    }

    if (row.status == TestStatus::Passed)
        row.details = "Успешно";
    return row;
}

DynamicArray<TestRow> ReadTestReport(const QString &path) {
    QFile report(path);
    if (!report.open(QIODevice::ReadOnly))
        throw OperationException("Не удалось открыть отчёт GoogleTest");
    QXmlStreamReader xml(&report);
    DynamicArray<TestRow> rows;
    while (!xml.atEnd()) {
        if (xml.readNext() == QXmlStreamReader::StartElement &&
            xml.name() == QLatin1String("testcase"))
            rows.push_back(ReadTestCase(xml));
    }
    if (xml.hasError() || rows.is_empty())
        throw OperationException("GoogleTest не сформировал корректный отчёт");
    return rows;
}
}

void MainWindow::ConnectTestProcess() {
    connect(&testProcess_, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &MainWindow::FinishTests);
    connect(&testProcess_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            testSummary_->setText("Не удалось запустить tree_tests. " + testProcess_.errorString());
            SetTaskRunning(false);
        }
    });
}

void MainWindow::StartTests() {
    if (IsBusy())
        return;
    cancelled_ = false;
    testTable_->setRowCount(0);
    if (!testReport_.open() || !testReport_.resize(0)) {
        testReport_.close();
        testSummary_->setText("Не удалось создать файл отчёта. " + testReport_.errorString());
        return;
    }
    testReport_.close();

    QString executable = "tree_tests";
#ifdef Q_OS_WIN
    executable += ".exe";
#endif
    const auto path = QDir(QCoreApplication::applicationDirPath()).filePath(executable);
    testSummary_->setText("Тестирование…");
    SetTaskRunning(true);
    testProcess_.start(path, {"--gtest_filter=*", "--gtest_repeat=1",
                              "--gtest_output=xml:" + testReport_.fileName()});
}

void MainWindow::FinishTests(int exitCode, QProcess::ExitStatus exitStatus) {
    SetTaskRunning(false);
    if (cancelled_) {
        testSummary_->setText("Тестирование остановлено.");
        return;
    }
    if (exitStatus == QProcess::CrashExit || exitCode > 1) {
        testSummary_->setText("Процесс тестирования завершился аварийно. " +
                              QString::fromUtf8(testProcess_.readAllStandardError()).trimmed());
        return;
    }
    try {
        const auto rows = ReadTestReport(testReport_.fileName());
        int passed = 0, failed = 0, skipped = 0;
        testTable_->setRowCount(rows.GetSize());
        for (int i = 0; i < rows.GetSize(); ++i) {
            const auto &row = rows.At(i);
            QString status;
            QColor color;
            switch (row.status) {
            case TestStatus::Passed:
                status = "Пройден";
                color = QColor("#dcfce7");
                ++passed;
                break;
            case TestStatus::Failed:
                status = "Ошибка";
                color = QColor("#fee2e2");
                ++failed;
                break;
            case TestStatus::Skipped:
                status = "Пропущен";
                color = QColor("#fef3c7");
                ++skipped;
                break;
            }
            const QString values[] = {
                row.name, status, QString::number(row.milliseconds, 'f', 3), row.details};
            for (int column = 0; column < 4; ++column) {
                auto *item = new QTableWidgetItem(values[column]);
                item->setBackground(color);
                testTable_->setItem(i, column, item);
            }
        }
        const QString state = exitCode == 1 && failed == 0 ? "Ошибка выполнения набора." : "Завершено.";
        testSummary_->setText(QString("%1 Пройдено: %2; ошибок: %3; пропущено: %4.")
                                  .arg(state).arg(passed).arg(failed).arg(skipped));
    } catch (const std::exception &error) {
        testSummary_->setText("Ошибка тестирования. " + QString::fromUtf8(error.what()));
    }
}
