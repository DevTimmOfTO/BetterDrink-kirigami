#include "androidpermissions.h"

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QCoreApplication>
#include <QtCore/qcoreapplication_platform.h>
#endif

AndroidPermissions::AndroidPermissions(QObject *parent)
    : QObject(parent)
{
}

void AndroidPermissions::requestExactAlarmPermission()
{
#ifdef Q_OS_ANDROID
    QJniObject activity = QNativeInterface::QAndroidApplication::context();
    if (!activity.isValid()) {
        return;
    }

    const QJniObject packageName = activity.callObjectMethod("getPackageName", "()Ljava/lang/String;");

    const QJniObject uri = QJniObject::callStaticObjectMethod(
        "android/net/Uri",
        "fromParts",
        "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Landroid/net/Uri;",
        QJniObject::fromString(QStringLiteral("package")).object<jstring>(),
        packageName.object<jstring>(),
        nullptr);

    QJniObject intent("android/content/Intent", "(Ljava/lang/String;)V",
                       QJniObject::fromString(QStringLiteral("android.settings.REQUEST_SCHEDULE_EXACT_ALARM")).object<jstring>());
    intent.callObjectMethod("setData", "(Landroid/net/Uri;)Landroid/content/Intent;", uri.object<jobject>());

    activity.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", intent.object<jobject>());
#endif
}
