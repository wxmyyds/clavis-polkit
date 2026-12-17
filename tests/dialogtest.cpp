// SPDX-License-Identifier: LGPL-2.1-or-later
#include "policykitagentgui.h"

#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTranslator>
#include <QSignalSpy>
#include <QTest>

using Clavis::PolicykitAgentGUI;

class DialogTest : public QObject
{
    Q_OBJECT

private slots:
    void simplifiedChinese()
    {
        QTranslator translator;
        QVERIFY(translator.load(QLocale("zh_CN"), "clavis-polkit", "_", ":/i18n"));
        QVERIFY(qApp->installTranslator(&translator));
        PolicykitAgentGUI dialog("org.example.change", "Change a setting", {"alice"}, 0);
        QCOMPARE(dialog.windowTitle(), QStringLiteral("需要身份验证"));
        dialog.show();
        dialog.setPrompt("Password:", false);
        QVERIFY(dialog.focusWidget());
        QCOMPARE(dialog.focusWidget()->accessibleName(), QStringLiteral("密码"));
        qApp->removeTranslator(&translator);
    }

    void promptAndSubmit()
    {
        PolicykitAgentGUI dialog("org.example.change", "Change a setting", {"alice"}, 0);
        QStringList replies;
        connect(&dialog, &PolicykitAgentGUI::responseReady, &dialog,
                [&](const QString &answer) { replies.append(answer); });
        dialog.show();
        QTRY_VERIFY(dialog.isActiveWindow());
        QTest::keyClick(&dialog, Qt::Key_Return);
        QVERIFY(replies.isEmpty());

        dialog.setPrompt("Password:", false);
        auto *field = qobject_cast<QLineEdit *>(dialog.focusWidget());
        QVERIFY(field);
        QCOMPARE(field->echoMode(), QLineEdit::Password);
        QTest::keyClick(field, Qt::Key_Return);
        QVERIFY(replies.isEmpty());
        QTest::keyClicks(field, "sample");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(replies, QStringList{"sample"});
        QVERIFY(field->text().isEmpty());
        QVERIFY(!field->isEnabled());
        QTest::keyClick(&dialog, Qt::Key_Return);
        QCOMPARE(replies.size(), 1);
        QVERIFY(dialog.isVisible());

        dialog.setPrompt("Code:", true);
        QVERIFY(field->isEnabled());
        QCOMPARE(field->echoMode(), QLineEdit::Normal);
        QTest::keyClicks(field, "123");
        QTest::keyClick(field, Qt::Key_Return);
        QCOMPARE(replies, QStringList({"sample", "123"}));
    }

    void switchIdentity()
    {
        PolicykitAgentGUI dialog("org.example.change", "Change a setting", {"alice", "bob"}, 1);
        QSignalSpy switches(&dialog, &PolicykitAgentGUI::identityChanged);
        QSignalSpy replies(&dialog, &PolicykitAgentGUI::responseReady);
        dialog.show();
        QTRY_VERIFY(dialog.isActiveWindow());
        dialog.setPrompt("Password:", false);
        auto *field = qobject_cast<QLineEdit *>(dialog.focusWidget());
        QVERIFY(field);
        QTest::keyClicks(field, "discard");
        QTest::keyClick(field, Qt::Key_Backtab, Qt::ShiftModifier);
        auto *users = qobject_cast<QComboBox *>(dialog.focusWidget());
        QVERIFY(users);
        QCOMPARE(users->currentText(), QString("bob"));
        QTest::keyClick(users, Qt::Key_Up);
        QCOMPARE(switches.size(), 1);
        QCOMPARE(switches.first().first().toInt(), 0);
        QVERIFY(field->text().isEmpty());
        QVERIFY(!field->isEnabled());
        QTest::keyClick(&dialog, Qt::Key_Return);
        QVERIFY(replies.isEmpty());
        dialog.setPrompt("Password:", false);
        QVERIFY(field->text().isEmpty());
        QCOMPARE(dialog.focusWidget(), field);
    }

    void cancel()
    {
        PolicykitAgentGUI dialog("org.example.change", "Change a setting", {"alice"}, 0);
        QSignalSpy cancelled(&dialog, &QDialog::rejected);
        QSignalSpy replies(&dialog, &PolicykitAgentGUI::responseReady);
        dialog.show();
        dialog.setPrompt("Password:", false);
        auto *field = qobject_cast<QLineEdit *>(dialog.focusWidget());
        QVERIFY(field);
        QTest::keyClicks(field, "discard");
        QTest::keyClick(field, Qt::Key_Escape);
        QCOMPARE(cancelled.size(), 1);
        QVERIFY(!dialog.isVisible());
        QVERIFY(field->text().isEmpty());
        QVERIFY(replies.isEmpty());
    }

    void enterOnCancelNeverSubmits()
    {
        PolicykitAgentGUI dialog("org.example.change", "Change a setting", {"alice"}, 0);
        QSignalSpy cancelled(&dialog, &QDialog::rejected);
        QSignalSpy replies(&dialog, &PolicykitAgentGUI::responseReady);
        dialog.show();
        QTRY_VERIFY(dialog.isActiveWindow());
        dialog.setPrompt("Password:", false);
        auto *field = qobject_cast<QLineEdit *>(dialog.focusWidget());
        QVERIFY(field);
        QTest::keyClicks(field, "discard");
        QTest::keyClick(field, Qt::Key_Tab);
        auto *cancel = qobject_cast<QPushButton *>(dialog.focusWidget());
        QVERIFY(cancel);
        QCOMPARE(cancel->text(), QString("Cancel"));
        QTest::keyClick(cancel, Qt::Key_Return);
        QCOMPARE(cancelled.size(), 1);
        QVERIFY(replies.isEmpty());
    }

    void failed()
    {
        PolicykitAgentGUI dialog("org.example.change", "Change a setting", {"alice"}, 0);
        QSignalSpy replies(&dialog, &PolicykitAgentGUI::responseReady);
        dialog.show();
        dialog.setPrompt("Password:", false);
        auto *field = qobject_cast<QLineEdit *>(dialog.focusWidget());
        QVERIFY(field);
        QTest::keyClicks(field, "discard");
        dialog.showMessage("Account locked", true);
        dialog.authenticationFailed();
        QVERIFY(dialog.isVisible());
        QVERIFY(field->text().isEmpty());
        QVERIFY(!field->isEnabled());
        QCOMPARE(dialog.accessibleDescription(), QString("Account locked"));
        QTest::keyClick(&dialog, Qt::Key_Return);
        QVERIFY(!dialog.isVisible());
        QVERIFY(replies.isEmpty());
    }
};

QTEST_MAIN(DialogTest)
#include "dialogtest.moc"
