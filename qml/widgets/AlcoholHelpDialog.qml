import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

import org.kde.betterdrink

// A short, non-exhaustive list of well-known support resources for people
// who want to cut down or stop drinking. Mirrors alcohol_help_sheet.dart.
// Organization names, numbers and links stay the same in every language;
// only the descriptions are translated.
FormCard.FormCardDialog {
    id: root

    title: i18nc("@title:dialog", "Need support?")
    standardButtons: QQC2.Dialog.Close

    signal copied()

    readonly property var resources: [
        {
            name: "Alcoholics Anonymous",
            detail: i18nc("@info support resource", "Peer support meetings worldwide"),
            link: "aa.org"
        },
        {
            name: "SAMHSA National Helpline (US)",
            detail: i18nc("@info support resource", "Free, confidential, 24/7 — 1-800-662-4357"),
            link: "samhsa.gov/find-help/national-helpline"
        },
        {
            name: "Deutsche Hauptstelle für Suchtfragen (Germany)",
            detail: i18nc("@info support resource", "Addiction counselling and info"),
            link: "dhs.de"
        }
    ]

    FormCard.FormSectionText {
        text: i18nc("@info", "If drinking feels hard to control, you're not alone — these are a few starting points. If you're in immediate danger, contact local emergency services.")
    }

    Repeater {
        model: root.resources

        ColumnLayout {
            id: resourceRow
            required property var modelData
            required property int index

            Layout.fillWidth: true
            spacing: 0

            FormCard.FormDelegateSeparator {}

            FormCard.AbstractFormDelegate {
                Layout.fillWidth: true
                background: null

                contentItem: RowLayout {
                    spacing: Kirigami.Units.largeSpacing

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: resourceRow.modelData.name
                            wrapMode: Text.Wrap
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: resourceRow.modelData.detail + "\n" + resourceRow.modelData.link
                            wrapMode: Text.Wrap
                            font: Kirigami.Theme.smallFont
                            color: Kirigami.Theme.disabledTextColor
                        }
                    }

                    QQC2.ToolButton {
                        icon.name: "edit-copy"
                        display: QQC2.AbstractButton.IconOnly
                        text: i18nc("@action:button", "Copy link")
                        QQC2.ToolTip.text: text
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        onClicked: {
                            AppUtils.copyToClipboard(resourceRow.modelData.link);
                            root.copied();
                        }
                    }
                }
            }
        }
    }
}
