#pragma once

#include "SerialSession.h"

#include <QString>

namespace L10n {
QString t(const QString &key);
QString f(const QString &key, const QString &argument);
QString receiverState(ReceiverState state);
QString audioStatus(const QString &status);
}
