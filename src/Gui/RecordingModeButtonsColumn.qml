/* SPDX-FileCopyrightText: 2023 Aleix Pol Gonzalez <aleixpol@kde.org>
 * SPDX-FileCopyrightText: 2022 Noah Davis <noahadvs@gmail.com>
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC
import org.kde.kirigami as Kirigami
import org.kde.spectacle.private

ColumnLayout {
    spacing: Kirigami.Units.mediumSpacing
    Repeater {
        model: RecordingModeModel
        delegate: QQC.Button {
            id: button
            Layout.fillWidth: true
            leftPadding: Kirigami.Units.mediumSpacing + QmlUtils.fontMetrics.descent
            rightPadding: Kirigami.Units.mediumSpacing + QmlUtils.fontMetrics.descent
            topPadding: Kirigami.Units.mediumSpacing
            bottomPadding: Kirigami.Units.mediumSpacing
            text: model.display
            // For VirtualDesktop mode, show a submenu indicator
            icon.name: model.recordingMode === 8 ? "go-next-symbolic" : "" // 8 = VirtualDesktop (0b1000)
            LayoutMirroring.enabled: model.recordingMode === 8
            onClicked: {
                if (model.recordingMode === 8) { // VirtualDesktop mode
                    VirtualDesktopPicker.popup(button)
                } else {
                    SpectacleCore.startRecording(model.recordingMode, Settings.videoIncludePointer)
                }
            }
        }
    }
}
