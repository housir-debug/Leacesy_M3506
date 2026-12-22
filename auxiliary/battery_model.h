/**
 * @brief 电池模型管理器
 * - 保存电池模型、删除电池模型、加载电池模型
 *
 * @par 修改记录
 * - 2026-12-24 初始记录，基本功能已实现
 *
 * @version    1.0.0
 * @date       2026-12-24
 * @author     Ryan <rykerinter@gmail.com>
 * @copyright  Copyright (c) 2026 Leacesy. All rights reserved.
 */

#pragma once
#include <QMap>
#include <QObject>

struct BatteryDataPoint
{
    float soc;
    float ocv;
    float imp;
};
class BatteryModelManager : public QObject
{
    Q_OBJECT
public:
    bool saveModel(QVector<BatteryDataPoint>& pts, const QString &modelName);
    bool removeModel(const QString &modelName);
    void loadAllModels(const QString &path);

    QMap<QString, QVector<BatteryDataPoint>> m_models;
    static BatteryModelManager& instance();
    QString m_modelDirectory;

    bool isOver(QString model,float soc) const;
    float getOCV(QString model,float soc) const;
    float getESR(QString model,float soc) const;

private:
    float interpolate(const QVector<BatteryDataPoint>& pts,float soc, bool isocv)  const;

    BatteryModelManager(QObject *parent = nullptr);
    ~BatteryModelManager() = default;
    Q_DISABLE_COPY(BatteryModelManager)
};
