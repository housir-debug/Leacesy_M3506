/**
 * @brief 全局静态配置器
 * - 应用配置加载/写入、日志规则设定、网络信息获取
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
#include <QLoggingCategory>

/* widgets */
Q_DECLARE_LOGGING_CATEGORY(aMain)
Q_DECLARE_LOGGING_CATEGORY(aPMain)
/* interaction */
Q_DECLARE_LOGGING_CATEGORY(inReMoP)
Q_DECLARE_LOGGING_CATEGORY(inChSeP)
Q_DECLARE_LOGGING_CATEGORY(inDeSeP)
/* component */
Q_DECLARE_LOGGING_CATEGORY(coMinCd)
Q_DECLARE_LOGGING_CATEGORY(coNuKeP)
/* control */
Q_DECLARE_LOGGING_CATEGORY(canSer)
Q_DECLARE_LOGGING_CATEGORY(r32Ser)
Q_DECLARE_LOGGING_CATEGORY(vxiSer)
Q_DECLARE_LOGGING_CATEGORY(webSer)
/* channel */
Q_DECLARE_LOGGING_CATEGORY(canCh)
Q_DECLARE_LOGGING_CATEGORY(scpi)
Q_DECLARE_LOGGING_CATEGORY(uartCh)
/* auxiliary */
Q_DECLARE_LOGGING_CATEGORY(battMod)
Q_DECLARE_LOGGING_CATEGORY(signBus)
Q_DECLARE_LOGGING_CATEGORY(globalSt)

namespace Module {
    constexpr const bool enable_CanCh        = false;
    constexpr const bool enable_UartCh       = true;
    /* control */
    constexpr const bool enable_UartSer      = false;
    constexpr const bool enable_CanSer       = true;
    constexpr const bool enable_VxiSer       = true;
    constexpr const bool enable_WebSer       = true;
    constexpr const bool enable_DisPlay      = true;
}
namespace Device {
    constexpr const char* SoftVer           = "1.0.0";
    constexpr const char* HardVer           = "1.0.0";
    constexpr const char* Identifying       = "SN-12306";
    constexpr const char* ModelNumber       = "66004";
    constexpr const char* Manufacturer      = "Leacesy";
}

class QSettings;
class ConfigManager
{
public:
    static QStringList customList;
    static void setLogRules(int level);

    static std::atomic<int> control_Mode;
    static bool isInteRemote(int Inte);

    static std::atomic<quint32> s_CANid;
    static quint32 s_rs232BaudIndex;
    static quint32 s_canBaudIndex;

    static void loadConfig(const QString &configDir);
    static bool saveNewValue(const QString &key,const QVariant &val);
    static bool getNetworkConfig();

    static QString Gate;
    static QString MAC;
    static QString SM;
    static QString IP;
    static bool isDHCP;

private:
    ConfigManager() = delete;
    ~ConfigManager() = delete;
    Q_DISABLE_COPY(ConfigManager)
    static std::unique_ptr<QSettings> s_settings;
};

namespace ConfAddress {
    constexpr const char*  CanId      = "Device/CANID";
    constexpr const char*  CanBaud    = "Device/CANBaud";
    constexpr const char*  R23Baud    = "Device/RS232Baud";
}
namespace LogLevel {
    constexpr const int Custom    = 0x00;
    constexpr const int Release   = 0x01;
    constexpr const int Debug     = 0x02;
    constexpr const int Normal    = 0x03;
}
namespace InterSt {
    constexpr int LOCAL      = 0x00;
    constexpr int CAN        = 0x01;
    constexpr int RS232      = 0x02;
    constexpr int LAN_VXI    = 0x03;
    constexpr int LAN_WEB    = 0x04;
}
namespace NetMode {
    constexpr int DHCP      = 0x00;
    constexpr int IP        = 0x01;
    constexpr int MASK      = 0x02;
    constexpr int GATE      = 0x03;
}
