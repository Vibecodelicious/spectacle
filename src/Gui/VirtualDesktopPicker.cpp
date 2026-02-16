/* SPDX-FileCopyrightText: 2025 Virtual Desktop Recording Authors
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "VirtualDesktopPicker.h"
#include "SpectacleCore.h"
#include "settings.h"

#include <KLocalizedString>

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>

using namespace Qt::StringLiterals;

static QPointer<VirtualDesktopPicker> s_instance = nullptr;

// Key used in VideoPlatformWayland options
// Also defined in VideoPlatformWayland.cpp — keep in sync
static const auto virtualDesktopIdKey = QStringLiteral("virtualDesktopId");

VirtualDesktopPicker::VirtualDesktopPicker(QWidget *parent)
    : SpectacleMenu(i18nc("@title:menu", "Select Virtual Desktop"), parent) {
  // Populate the menu when it's about to be shown
  connect(this, &QMenu::aboutToShow, this,
          &VirtualDesktopPicker::refreshDesktops);
}

VirtualDesktopPicker *VirtualDesktopPicker::instance() {
  if (!s_instance) {
    s_instance = new VirtualDesktopPicker;
  }
  return s_instance;
}

void VirtualDesktopPicker::startRecordingDesktop(const QString &desktopId,
                                                 const QString &desktopName) {
  Q_UNUSED(desktopName)

  QVariantMap options;
  options[virtualDesktopIdKey] = desktopId;

  // Start recording with the specific desktop ID
  auto videoPlatform = SpectacleCore::instance()->videoPlatform();
  videoPlatform->startRecording(
      QUrl{}, // Let the platform generate the filename
      VideoPlatform::VirtualDesktop, options, Settings::videoIncludePointer());
}

void VirtualDesktopPicker::refreshDesktops() {
  // Clear existing items
  clear();

  // Add a loading indicator
  auto loadingAction =
      addAction(i18nc("@action:inmenu", "Loading desktops..."));
  loadingAction->setEnabled(false);

  // Query KWin for available virtual desktops via DBus
  // First, get all desktops
  QDBusMessage desktopsMessage = QDBusMessage::createMethodCall(
      u"org.kde.KWin"_s, u"/VirtualDesktopManager"_s,
      u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
  desktopsMessage.setArguments(
      {u"org.kde.KWin.VirtualDesktopManager"_s, u"desktops"_s});

  auto desktopsPendingCall =
      QDBusConnection::sessionBus().asyncCall(desktopsMessage);
  auto *watcher = new QDBusPendingCallWatcher(desktopsPendingCall, this);
  connect(watcher, &QDBusPendingCallWatcher::finished, this,
          &VirtualDesktopPicker::onDesktopsReceived);
}

void VirtualDesktopPicker::onDesktopsReceived(
    QDBusPendingCallWatcher *watcher) {
  watcher->deleteLater();

  QDBusPendingReply<QVariant> reply = *watcher;
  if (!reply.isValid()) {
    clear();
    auto errorAction =
        addAction(i18nc("@action:inmenu", "Failed to load desktops"));
    errorAction->setEnabled(false);
    Q_EMIT errorOccurred(reply.error().message());
    return;
  }

  // Get the current desktop ID
  QDBusMessage currentMessage = QDBusMessage::createMethodCall(
      u"org.kde.KWin"_s, u"/VirtualDesktopManager"_s,
      u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
  currentMessage.setArguments(
      {u"org.kde.KWin.VirtualDesktopManager"_s, u"current"_s});
  QDBusReply<QVariant> currentReply =
      QDBusConnection::sessionBus().call(currentMessage);

  QString currentDesktopId;
  if (currentReply.isValid()) {
    currentDesktopId = currentReply.value().toString();
  }

  // Parse the desktops data
  // The desktops property is a list of structs with (position, id, name)
  // Type signature: a(iss) - array of (uint32, string, string)
  QVariant desktopsVariant = reply.value();
  QDBusArgument arg = desktopsVariant.value<QDBusArgument>();

  QVariantList desktops;
  arg.beginArray();
  while (!arg.atEnd()) {
    arg.beginStructure();
    uint position;
    QString id;
    QString name;
    arg >> position >> id >> name;
    arg.endStructure();

    QVariantMap desktop;
    desktop[u"position"_s] = position;
    desktop[u"id"_s] = id;
    desktop[u"name"_s] = name;
    desktops.append(desktop);
  }
  arg.endArray();

  populateMenu(desktops, currentDesktopId);
}

void VirtualDesktopPicker::populateMenu(const QVariantList &desktops,
                                        const QString &currentDesktopId) {
  clear();

  if (desktops.isEmpty()) {
    auto noDesktopsAction =
        addAction(i18nc("@action:inmenu", "No virtual desktops available"));
    noDesktopsAction->setEnabled(false);
    return;
  }

  // Add each desktop as a menu item
  for (const auto &desktopVariant : desktops) {
    const auto desktop = desktopVariant.toMap();
    const uint position = desktop[u"position"_s].toUInt();
    const QString id = desktop[u"id"_s].toString();
    const QString name = desktop[u"name"_s].toString();

    QString label;
    if (id == currentDesktopId) {
      // Mark current desktop
      label = i18nc("@action:inmenu %1 is desktop number, %2 is desktop name",
                    "Desktop %1: %2 (current)", position + 1, name);
    } else {
      label = i18nc("@action:inmenu %1 is desktop number, %2 is desktop name",
                    "Desktop %1: %2", position + 1, name);
    }

    auto action = addAction(label);

    // Connect the action to start recording this desktop
    connect(action, &QAction::triggered, this,
            [this, id, name] { startRecordingDesktop(id, name); });
  }

  Q_EMIT desktopsRefreshed();
}

#include "moc_VirtualDesktopPicker.cpp"
