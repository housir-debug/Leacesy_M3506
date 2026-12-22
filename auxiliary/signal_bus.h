/**
 * @brief 应用信号总线
 * - 通用信号挂载、全局静态配置辅助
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
#include <QMutex>
#include <QObject>

#define CHANNEL_COUNT \
    CHANNEL(1)  CHANNEL(2)  CHANNEL(3)  CHANNEL(4)  CHANNEL(5)  CHANNEL(6)  \
    CHANNEL(7)  CHANNEL(8)  CHANNEL(9)  CHANNEL(10) CHANNEL(11) CHANNEL(12) \
    CHANNEL(13) CHANNEL(14) CHANNEL(15) CHANNEL(16) CHANNEL(17) CHANNEL(18) \
    CHANNEL(19) CHANNEL(20) CHANNEL(21) CHANNEL(22) CHANNEL(23) CHANNEL(24) \
    CHANNEL(25) CHANNEL(26) CHANNEL(27) CHANNEL(28) CHANNEL(29) CHANNEL(30) \
    CHANNEL(31) CHANNEL(32) CHANNEL(33) CHANNEL(34) CHANNEL(35) CHANNEL(36)

struct ChannelData
{
    quint8 Channel{0};
    bool IsOutput{false};
    float DigitVoltage{0.0f};
    float DigitCurrent{0.0f};
    char DigitUnit[8]{""};
    float DgstatusCv{0.0f};
    bool DgstateCv{false};
    float DgstatusCc{0.0f};
    bool DgstateCc{false};
    float DgstatusOvp{0.0f};
    bool DgstateOvp{false};
    float BatterySOC{0.0f};
    float DVMVoltage{0.0f};
    char Sversion[16]{""};
    char Hversion[16]{""};
    char ChStatus[17]{""};
};
struct UartChConfig
{
    QString port{""};
    int baudRate{0};
    quint8 channel{0};
};
class ChannelBus : public QObject
{
    Q_OBJECT

signals:
    /* control,UI -> channel (1 vs n) */
    #define CHANNEL(n) \
        void to_UartChannel##n(quint16 cmds, const QByteArray& param,bool isScpi); \
        void to_UartChannel##n##Reset();
    CHANNEL_COUNT
    #undef CHANNEL

    /* channel -> control (n vs 1) */
    void to_CanServer(quint8 ch,quint16 uart,const QByteArray &param);

    /* UI -> control (1 vs 1) */
    void set_canbaud();
    void set_RS232Baud();
    void set_network(int mode,const QString& str);
    /* control -> UI (1 vs 1) */
    void switchRemote(int reface);
    void interAcUpdate(int mode);
    void interModelUpdate();

public:
    static const std::array<quint32,8> m_RS232BaudRates;
    static const std::array<quint32,9> m_CanBaudRates;
    static const std::vector<UartChConfig> configs;

    template<typename Func>
    void modifyChannel(int ch, Func &&fn)
    {
        QMutexLocker lock(&m_mutexes[ch]);
        fn(m_data[ch]);
    }
    ChannelData channelData(int ch) const;

    static ChannelBus& instance();
    void to_ChannelReset(int channel);
    void to_Channel(int channel,quint16 cmds,const QByteArray& param, bool isScpi);

private:
    explicit ChannelBus(QObject *parent = nullptr);
    ~ChannelBus() = default;
    Q_DISABLE_COPY(ChannelBus)

    mutable std::array<QMutex, 37> m_mutexes;
    std::array<ChannelData, 37> m_data{};
};
