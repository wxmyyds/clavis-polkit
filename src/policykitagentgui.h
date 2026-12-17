/* BEGIN_COMMON_COPYRIGHT_HEADER
 * (c)LGPL2+
 *
 * LXQt - a lightweight, Qt based, desktop toolset
 * https://lxqt.org
 *
 * Copyright: 2011-2012 Razor team
 * Authors:
 *   Petr Vanek <petr@scribus.info>
 *
 * This program or library is free software; you can redistribute it
 * and/or modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.

 * You should have received a copy of the GNU Lesser General
 * Public License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA
 *
 * END_COMMON_COPYRIGHT_HEADER */

// Modified 2026-12-17 for clavis-polkit (Qt 6 session agent and dialog).
#pragma once

#include <QDialog>
#include <QStringList>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTextEdit;

namespace Clavis {

// Deliberately independent of the listener, cookies and PolkitQt.
class PolicykitAgentGUI final : public QDialog
{
    Q_OBJECT

public:
    PolicykitAgentGUI(const QString &actionId, const QString &message,
                      const QStringList &identities, int preferred);
    void setPrompt(const QString &text, bool echo);
    void showMessage(const QString &text, bool error);
    void authenticationFailed();
    void reject() override;

signals:
    void identityChanged(int index);
    void responseReady(const QString &response);

protected:
    void changeEvent(QEvent *event) override;

private:
    void updateTheme();
    void submit();
    void resetInput();

    QComboBox *m_identity;
    QLabel *m_prompt;
    QLineEdit *m_input;
    QTextEdit *m_notice;
    QPushButton *m_cancel;
    QPushButton *m_submit;
};

} // namespace Clavis
