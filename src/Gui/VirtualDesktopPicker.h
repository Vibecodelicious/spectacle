/* SPDX-FileCopyrightText: 2025 Virtual Desktop Recording Authors
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#pragma once

#include "SpectacleMenu.h"
#include <QQmlEngine>

class QDBusPendingCallWatcher;

/**
 * A menu that lists available virtual desktops from KWin and allows the user
 * to select which one to record. This enables recording on a specific desktop
 * while working on a different desktop.
 */
class VirtualDesktopPicker : public SpectacleMenu {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON

public:
  static VirtualDesktopPicker *instance();

  static VirtualDesktopPicker *create(QQmlEngine *engine, QJSEngine *) {
    auto inst = instance();
    Q_ASSERT(inst);
    Q_ASSERT(inst->thread() == engine->thread());
    QJSEngine::setObjectOwnership(inst, QJSEngine::CppOwnership);
    return inst;
  }

  /**
   * Start recording the specified virtual desktop.
   * @param desktopId The KWin desktop ID
   */
  Q_INVOKABLE void startRecordingDesktop(const QString &desktopId);

  /**
   * Refresh the list of available virtual desktops from KWin.
   */
  Q_INVOKABLE void refreshDesktops();

Q_SIGNALS:

private:
  explicit VirtualDesktopPicker(QWidget *parent = nullptr);

  void onDesktopsReceived(QDBusPendingCallWatcher *watcher);
  void populateMenu(const QVariantList &desktops,
                    const QString &currentDesktopId);
};
