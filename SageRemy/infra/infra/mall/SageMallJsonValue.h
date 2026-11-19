#pragma once

#include "infra/mall/SageMallDefine.h"

#include <QJsonValue>
#include <QString>
#include <QVariant>

#include <cmath>

inline QString mallJsonTypeName(const QJsonValue& value)
{
    switch (value.type()) {
    case QJsonValue::Null:
        return SAGE_MALL_JSON_TYPE_NULL;
    case QJsonValue::Bool:
        return SAGE_MALL_JSON_TYPE_BOOLEAN;
    case QJsonValue::Double:
        return SAGE_MALL_JSON_TYPE_NUMBER;
    case QJsonValue::String:
        return SAGE_MALL_JSON_TYPE_STRING;
    case QJsonValue::Array:
        return SAGE_MALL_JSON_TYPE_ARRAY;
    case QJsonValue::Object:
        return SAGE_MALL_JSON_TYPE_OBJECT;
    case QJsonValue::Undefined:
        break;
    }
    return SAGE_MALL_JSON_TYPE_MISSING;
}

inline bool isMallJsonWholeNumber(const QJsonValue& value)
{
    const double number = value.toDouble();
    return value.isDouble() && std::isfinite(number) && std::trunc(number) == number;
}

inline QString mallJsonValueText(const QJsonValue& value)
{
    return SAGE_MALL_JSON_VALUE_FORMAT.arg(value.toVariant().toString(), mallJsonTypeName(value));
}
