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
#include "policykitagentgui.h"

#include <QApplication>
#include <QComboBox>
#include <QEvent>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyleHints>
#include <QTextCursor>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QtMath>

namespace Clavis {
namespace {

bool darkTheme()
{
    const auto scheme = QGuiApplication::styleHints()->colorScheme();
    return scheme == Qt::ColorScheme::Dark
        || (scheme == Qt::ColorScheme::Unknown
            && QApplication::palette().color(QPalette::Window).lightness() < 128);
}

// The mark is local artwork, never a path or icon supplied by the requester.
class Seal final : public QWidget
{
public:
    explicit Seal(QWidget *parent) : QWidget(parent) { setFixedSize(64, 64); }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(32, 32);
        QPolygonF petals;
        for (int i = 0; i < 240; ++i) {
            const qreal angle = qDegreesToRadians(i * 1.5);
            const qreal radius = 29 + 2.4 * qCos(10 * angle);
            petals << QPointF(radius * qCos(angle), radius * qSin(angle));
        }
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(darkTheme() ? "#9de9d6" : "#a4f3df"));
        p.drawPolygon(petals);

        QPainterPath shield;
        shield.moveTo(0, -16);
        shield.lineTo(13, -11);
        shield.cubicTo(14, 4, 10, 11, 0, 16);
        shield.cubicTo(-10, 11, -14, 4, -13, -11);
        shield.closeSubpath();
        p.setBrush(QColor("#005241"));
        p.drawPath(shield);
        p.setBrush(QColor("#dcfff5"));
        p.drawEllipse(QPointF(0, -3), 3.6, 3.6);
        p.drawRoundedRect(QRectF(-1.6, -2, 3.2, 8), 1.6, 1.6);
    }
};

QLabel *label(const QString &text, const char *role)
{
    auto *item = new QLabel;
    item->setObjectName(QString::fromLatin1(role));
    item->setTextFormat(Qt::PlainText);
    item->setText(text);
    item->setWordWrap(true);
    return item;
}

// Bound long policy strings without truncating them or interpreting markup.
QTextEdit *readout(const QString &text, const QString &name, int lines)
{
    auto *item = new QTextEdit;
    item->setReadOnly(true);
    item->setFrameShape(QFrame::NoFrame);
    item->setAccessibleName(name);
    item->setPlainText(text);
    item->setTabChangesFocus(true);
    item->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    item->setFixedHeight(item->fontMetrics().lineSpacing() * lines + 12);
    return item;
}

} // namespace

PolicykitAgentGUI::PolicykitAgentGUI(const QString &actionId, const QString &message,
                                     const QStringList &identities, int preferred)
    : QDialog(nullptr, Qt::Dialog | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
{
    setWindowTitle(tr("Authentication required"));
    setAttribute(Qt::WA_TranslucentBackground);
    setMinimumWidth(420);
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSizeConstraint(QLayout::SetFixedSize);
    auto *card = new QFrame;
    card->setObjectName("card");
    card->setFixedWidth(464);
    outer->addWidget(card);
    auto *body = new QVBoxLayout(card);
    body->setContentsMargins(26, 24, 26, 24);
    body->setSpacing(10);

    auto *header = new QHBoxLayout;
    header->setSpacing(16);
    header->addWidget(new Seal(card));
    auto *titles = new QVBoxLayout;
    titles->setSpacing(2);
    titles->addWidget(label("CLAVIS   /   POLKIT", "brand"));
    titles->addWidget(label(windowTitle(), "headline"));
    header->addLayout(titles, 1);
    body->addLayout(header);
    body->addWidget(readout(message, tr("Reason"), 2));

    auto *action = new QFrame;
    action->setObjectName("action");
    auto *details = new QVBoxLayout(action);
    details->setContentsMargins(14, 10, 14, 6);
    details->setSpacing(0);
    details->addWidget(label(tr("Action ID"), "caption"));
    auto *identifier = readout(actionId, tr("Action ID"), 2);
    identifier->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    identifier->setObjectName("identifier");
    details->addWidget(identifier);
    body->addWidget(action);
    body->addSpacing(2);

    m_identity = new QComboBox;
    m_identity->addItems(identities);
    m_identity->setCurrentIndex(preferred);
    m_identity->setAccessibleName(tr("Authenticate as"));
    m_identity->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_identity->setEnabled(identities.size() > 1);
    body->addWidget(label(tr("Authenticate as"), "caption"));
    body->addWidget(m_identity);

    m_prompt = label(tr("Waiting for authentication…"), "caption");
    body->addWidget(m_prompt);
    m_input = new QLineEdit;
    m_input->setEchoMode(QLineEdit::Password);
    m_input->setInputMethodHints(Qt::ImhSensitiveData | Qt::ImhNoPredictiveText);
    m_input->setEnabled(false);
    body->addWidget(m_input);
    m_notice = readout({}, tr("Authentication message"), 2);
    m_notice->hide();
    body->addWidget(m_notice);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    m_cancel = new QPushButton(tr("Cancel"));
    // A focused Cancel must consume Return, never activate Authorize.
    m_cancel->setAutoDefault(true);
    buttons->addWidget(m_cancel);
    m_submit = new QPushButton(tr("Authorize"));
    m_submit->setObjectName("primary");
    m_submit->setDefault(true);
    m_submit->setEnabled(false);
    buttons->addWidget(m_submit);
    body->addSpacing(8);
    body->addLayout(buttons);

    connect(m_identity, &QComboBox::currentIndexChanged, this, [this](int index) {
        resetInput();
        m_notice->clear();
        m_notice->hide();
        setAccessibleDescription({});
        m_prompt->setText(tr("Waiting for authentication…"));
        emit identityChanged(index);
    });
    connect(m_input, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_submit->setEnabled(m_input->isEnabled() && !text.isEmpty());
    });
    connect(m_submit, &QPushButton::clicked, this, &PolicykitAgentGUI::submit);
    connect(m_cancel, &QPushButton::clicked, this, &PolicykitAgentGUI::reject);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, &PolicykitAgentGUI::updateTheme);
    updateTheme();
}

void PolicykitAgentGUI::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::ApplicationPaletteChange)
        updateTheme();
}

void PolicykitAgentGUI::updateTheme()
{
    const bool dark = darkTheme();
    setStyleSheet(QStringLiteral(R"(
        QWidget { color: %1; font-size: 15px; }
        QFrame#card { background: %2; border: 1px solid %3; border-radius: 32px; }
        QFrame#action { background: %4; border-radius: 18px; }
        QLabel, QTextEdit { background: transparent; border: none; }
        QLabel#brand { color: %5; font-size: 11px; font-weight: 700; }
        QLabel#headline { font-size: 24px; font-weight: 600; }
        QLabel#caption { font-size: 13px; font-weight: 600; color: %6; }
        QTextEdit#identifier { font-size: 13px; }
        QTextEdit#error { color: %7; font-weight: 600; }
        QTextEdit#info { color: %5; }
        QTextEdit:focus { border-bottom: 2px solid %5; }
        QComboBox, QLineEdit { background: %4; border: 2px solid transparent;
            padding: 0 14px; min-height: 44px; border-radius: 15px; }
        QComboBox::drop-down { border: none; width: 34px; }
        QComboBox QAbstractItemView { background: %2; selection-background-color: %5;
            selection-color: %8; padding: 6px; }
        QComboBox:hover, QLineEdit:hover { border-color: %3; }
        QComboBox:focus, QLineEdit:focus { border-color: %5; }
        QPushButton { border: 2px solid transparent; padding: 0 22px; min-height: 42px;
            border-radius: 23px; font-weight: 600; color: %5; background: %4; }
        QPushButton#primary { color: %8; background: %5; }
        QPushButton#primary:disabled { color: %6; background: %3; }
        QPushButton:hover, QPushButton:focus { border-color: %5; }
        QPushButton#primary:enabled:hover, QPushButton#primary:focus { border-color: %1; }
        QPushButton:pressed, QPushButton#primary:pressed { border-radius: 14px; }
    )").arg(dark ? "#e4e6f4" : "#1a1b29", dark ? "#1a1b29" : "#f6f5ff",
             dark ? "#45465b" : "#dad9eb", dark ? "#292a3c" : "#eae9f8",
             dark ? "#c2c1ff" : "#5145aa", dark ? "#c5c6db" : "#4a495f",
             dark ? "#ffb4ab" : "#a32120", dark ? "#28205f" : "#ffffff"));
}

void PolicykitAgentGUI::resetInput()
{
    m_input->setText({}); // Also drop the undo history before changing echo mode.
    m_input->setEnabled(false);
    m_input->setEchoMode(QLineEdit::Password);
    m_submit->setEnabled(false);
}

void PolicykitAgentGUI::setPrompt(const QString &text, bool echo)
{
    resetInput();
    const bool password = !echo && text.trimmed().compare("Password:", Qt::CaseInsensitive) == 0;
    const QString prompt = password ? tr("Password") : text;
    m_prompt->setText(prompt);
    m_input->setAccessibleName(prompt);
    m_input->setEchoMode(echo ? QLineEdit::Normal : QLineEdit::Password);
    m_input->setEnabled(true);
    m_input->setFocus();
    m_submit->setDefault(true);
}

void PolicykitAgentGUI::submit()
{
    if (!m_submit->isEnabled())
        return;
    const QString response = m_input->text();
    // Do not move focus to Cancel on submit: a repeated Return must be inert.
    setFocus(Qt::OtherFocusReason);
    resetInput();
    m_identity->setEnabled(false);
    m_prompt->setText(tr("Verifying…"));
    emit responseReady(response);
}

void PolicykitAgentGUI::showMessage(const QString &text, bool error)
{
    m_notice->setObjectName(error ? "error" : "info");
    m_notice->moveCursor(QTextCursor::End);
    if (!m_notice->toPlainText().isEmpty())
        m_notice->insertPlainText(QStringLiteral("\n"));
    m_notice->insertPlainText(text);
    setAccessibleDescription(m_notice->toPlainText());
    m_notice->show();
    updateTheme();
}

void PolicykitAgentGUI::authenticationFailed()
{
    resetInput();
    m_identity->setEnabled(false);
    m_prompt->setText(tr("Authentication failed"));
    m_input->hide();
    m_submit->hide();
    m_cancel->setText(tr("Close"));
    m_cancel->setDefault(true);
    m_cancel->setFocus();
}

void PolicykitAgentGUI::reject()
{
    resetInput();
    QDialog::reject();
}

} // namespace Clavis
