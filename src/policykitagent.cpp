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
#include "policykitagent.h"
#include "policykitagentgui.h"

#include <unistd.h>
#include <utility>

namespace Clavis {
using PolkitQt1::Agent::AsyncResult;
using PolkitQt1::Agent::Session;

PolicykitAgent::~PolicykitAgent()
{
    cancelAuthentication();
}

void PolicykitAgent::initiateAuthentication(const QString &actionId, const QString &message,
                                            const QString &, const PolkitQt1::Details &,
                                            const QString &cookie,
                                            const PolkitQt1::Identity::List &identities,
                                            AsyncResult *result)
{
    std::unique_ptr<AsyncResult> incoming(result);
    if (m_result) {
        incoming->setError(tr("Another authentication is in progress."));
        incoming->setCompleted();
        return;
    }

    // polkit-agent-helper authenticates Unix users, not arbitrary subjects.
    QStringList names;
    for (const auto &identity : identities) {
        if (!identity.isValid())
            continue;
        const QString name = identity.toString();
        if (name.startsWith(QLatin1String("unix-user:")) && !names.contains(name)) {
            names.append(name);
            m_identities.append(identity);
        }
    }
    if (names.isEmpty()) {
        incoming->setError(tr("No eligible user account was supplied."));
        incoming->setCompleted();
        return;
    }

    const int preferred = qMax(0, int(names.indexOf(PolkitQt1::UnixUserIdentity(getuid()).toString())));
    m_result = std::move(incoming);
    m_cookie = cookie;
    m_dialog = new PolicykitAgentGUI(actionId, message, names, preferred);
    connect(m_dialog, &QDialog::rejected, this, &PolicykitAgent::cancelAuthentication);
    connect(m_dialog, &PolicykitAgentGUI::identityChanged, this, &PolicykitAgent::selectIdentity);
    connect(m_dialog, &PolicykitAgentGUI::responseReady, this, [this](const QString &response) {
        if (m_session)
            m_session->setResponse(response);
    });
    m_dialog->show();
    m_dialog->activateWindow();
    selectIdentity(preferred);
}

void PolicykitAgent::selectIdentity(int index)
{
    stopSession();
    m_session = new Session(m_identities.at(index), m_cookie, m_result.get(), this);
    connect(m_session, &Session::request, m_dialog, &PolicykitAgentGUI::setPrompt);
    connect(m_session, &Session::showError, m_dialog,
            [this](const QString &text) { m_dialog->showMessage(text, true); });
    connect(m_session, &Session::showInfo, m_dialog,
            [this](const QString &text) { m_dialog->showMessage(text, false); });
    connect(m_session, &Session::completed, this, [this](bool authorized) {
        // PolkitQt still uses the Session until this signal returns.
        m_session->deleteLater();
        m_session = nullptr;
        if (authorized)
            finish();
        else
            m_dialog->authenticationFailed(); // Keep the PAM error visible until dismissed.
    });
    m_session->initiate();
}

void PolicykitAgent::stopSession()
{
    if (auto *session = std::exchange(m_session, nullptr)) {
        // cancel() can synchronously emit completed(false). A replaced session
        // must never complete the shared request or update the next prompt.
        session->disconnect();
        session->cancel();
        session->deleteLater();
    }
}

void PolicykitAgent::cancelAuthentication()
{
    if (!m_result)
        return;
    stopSession();
    finish();
}

void PolicykitAgent::finish()
{
    auto *dialog = std::exchange(m_dialog, nullptr);
    dialog->disconnect(this);
    if (dialog->isVisible())
        dialog->reject();
    dialog->deleteLater();
    m_identities.clear();
    m_cookie.clear();
    // Detach before notifying polkit: a new request may arrive immediately.
    auto result = std::move(m_result);
    result->setCompleted();
}

} // namespace Clavis
