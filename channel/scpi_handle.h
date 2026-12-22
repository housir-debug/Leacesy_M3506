/**
 * @brief SCPI 指令处理器
 * SCPI 解析器初始化、发送/等待-数据、命令/应答-转发
 *
 * @details 模块详情
 * - 内置 SCPI 命令支持以及附带配置
 * - 接收： 命令解析，参数解析，信号发送，暂停等待
 * - 发送： 参数写入，唤醒等待，匹配应答
 *
 * @note 注意提示
 *  1、信号转发，API 直调接收，模块自身阻塞等待，超时自动返回（无限制，任意多通道）;
 *  2、API 直接调用，加锁线程安全、确保事件分开，同时访问速度最快，保证 SCPI 一问一答机制;
 *  3、API 自带通道号并绑定对应数据，虽不确保响应顺序，但数据并不会混淆（收益大于弊端）;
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
#include <QWaitCondition>
#ifdef __cplusplus
extern "C" {
#endif
#include "scpi/scpi.h"
#ifdef __cplusplus
}
#endif
#include "uart_protocol.h"
#include "auxiliary/global_static.h"

class ScpiManager : public QObject
{
    Q_OBJECT

private:
    static scpi_result_t SCPI_SERBaud(scpi_t* context);
    static scpi_result_t SCPI_SERBaudQ(scpi_t* context);
    static scpi_result_t SCPI_CANBaud(scpi_t* context);
    static scpi_result_t SCPI_CANBaudQ(scpi_t* context);
    static scpi_result_t SCPI_CANId(scpi_t* context);
    static scpi_result_t SCPI_CANIdQ(scpi_t* context);

    static scpi_result_t SCPI_LANIP(scpi_t* context)                 {return SET_NETWork(context,NetMode::IP);};
    static scpi_result_t SCPI_LANSmask(scpi_t* context)              {return SET_NETWork(context,NetMode::MASK);};
    static scpi_result_t SCPI_LANGate(scpi_t* context)               {return SET_NETWork(context,NetMode::GATE);};
    static scpi_result_t SCPI_LANDHCP(scpi_t* context)               {return SET_NETWork(context,NetMode::DHCP);};
    static scpi_result_t SET_NETWork(scpi_t* context,int mode);
    static scpi_result_t SCPI_LANInfQ(scpi_t* context);
    // --- Output --------------------------------------------------------------------------------
    static scpi_result_t SCPI_OutputState(scpi_t* context);
    static scpi_result_t SCPI_OutputBand(scpi_t* context)            {return sendChoiceCmd(context,JV6xxx::OUTPBAND);};
    static scpi_result_t SCPI_OutputCompMode(scpi_t* context)        {return sendChoiceCmd(context,JV6xxx::OUTPCOMP);};
    // -
    static scpi_result_t SCPI_OutputStateQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::OUTP_OFF));};
    static scpi_result_t SCPI_OutputBandQ(scpi_t* context)           {return sendQueryCmd(context,QCmd(JV6xxx::OUTPBAND));};
    static scpi_result_t SCPI_OutputCompModeQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::OUTPCOMP));};
    // --- Setting -------------------------------------------------------------------------------
    static scpi_result_t SCPI_SettingVolt(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::VOLT);};
    static scpi_result_t SCPI_SettingCurr(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::CURR);};
    static scpi_result_t SCPI_SettingImpedance(scpi_t* context)      {return sendFloatCmd(context,JV6xxx::IMP);};
    static scpi_result_t SCPI_SettingProt(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::OVP);};
    static scpi_result_t SCPI_SettingTher(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::OTP);};
    static scpi_result_t SCPI_SettingLoad(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::SetLoadCurr);};
    // -
    static scpi_result_t SCPI_SettingVoltQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::VOLT));};
    static scpi_result_t SCPI_SettingCurrQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::CURR));};
    static scpi_result_t SCPI_SettingImpedanceQ(scpi_t* context)     {return sendQueryCmd(context,QCmd(JV6xxx::IMP));};
    static scpi_result_t SCPI_SettingProtQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::OVP));};
    static scpi_result_t SCPI_SettingTherQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::OTP));};
    static scpi_result_t SCPI_SettingLoadQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::SetLoadCurr));};
    // --- Control -------------------------------------------------------------------------------
    static scpi_result_t SCPI_ControlClamp(scpi_t* context)          {return sendBoolCmd(context,JV6xxx::EnOVP);};
    static scpi_result_t SCPI_ControlCurr(scpi_t* context)           {return sendChoiceCmd(context,JV6xxx::EnOCP);};
    static scpi_result_t SCPI_ControlSyst(scpi_t* context)           {return sendChoiceCmd(context,JV6xxx::SetPON);};
    static scpi_result_t SCPI_ControlSAV(scpi_t* context)            {return sendIntCmd(context,JV6xxx::SavPON,1);};
    static scpi_result_t SCPI_ControlRCL(scpi_t* context)            {return sendIntCmd(context,JV6xxx::RecallPON,1);};
    static scpi_result_t SCPI_ControlInde(scpi_t* context)           {return sendBoolCmd(context,JV6xxx::LoadINDE);};
    static scpi_result_t SCPI_ControlLoad(scpi_t* context)           {return sendChoiceCmd(context,JV6xxx::LoadOCP);};
    // -
    static scpi_result_t SCPI_ControlClampQ(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::EnOVP));};
    static scpi_result_t SCPI_ControlCurrQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::EnOCP));};
    static scpi_result_t SCPI_ControlSystQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::SetPON));};
    static scpi_result_t SCPI_ControlIndeQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::LoadINDE));};
    static scpi_result_t SCPI_ControlLoadQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::LoadOCP));};
    // --- Measurement ---------------------------------------------------------------------------
    static scpi_result_t SCPI_MeasureNplc(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::NPLC);};
    static scpi_result_t SCPI_MeasureRang(scpi_t* context)           {return sendIntCmd(context,JV6xxx::CurrRANG,1);};
    static scpi_result_t SCPI_MeasureAver(scpi_t* context)           {return sendIntCmd(context,JV6xxx::AverCount,1);};
    static scpi_result_t SCPI_MeasureFunc(scpi_t* context);
    static scpi_result_t SCPI_MeasurePoin(scpi_t* context)           {return sendIntCmd(context,JV6xxx::SwePOIN,2);};
    static scpi_result_t SCPI_MeasureTint(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::SweTINT);};
    static scpi_result_t SCPI_MeasureTime(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::CurrRangTIM);};
    static scpi_result_t SCPI_MeasureOffs(scpi_t* context)           {return sendIntCmd(context,JV6xxx::SweOffPin,4);};
    // -
    static scpi_result_t SCPI_MeasureVoltQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::RVoltage));};
    static scpi_result_t SCPI_MeasureCurrQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::RCurrent));};
    static scpi_result_t SCPI_MeasureScurQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::RSCurrent));};
    static scpi_result_t SCPI_MeasureBtmpQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::RBT));};
    static scpi_result_t SCPI_MeasureHtmpQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::RHT));};
    static scpi_result_t SCPI_MeasureAcdcQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::RDVMACDC));};
    static scpi_result_t SCPI_MeasureDvmQ(scpi_t* context)           {return sendQueryCmd(context,QCmd(JV6xxx::RDVMDC));};
    static scpi_result_t SCPI_MeasureFanQ(scpi_t* context)           {return sendQueryCmd(context,QCmd(JV6xxx::RFSpeed));};
    static scpi_result_t SCPI_MeasureDvmacQ(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::RDVMAC));};
    static scpi_result_t SCPI_MeasureTemp1Q(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::TMP1));};
    static scpi_result_t SCPI_MeasureTemp2Q(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::TMP2));};
    static scpi_result_t SCPI_MeasureNplcQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::NPLC));};
    static scpi_result_t SCPI_MeasureTemp3Q(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::TMP3));};
    static scpi_result_t SCPI_MeasureRangQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::CurrRANG));};
    static scpi_result_t SCPI_MeasureAverQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::AverCount));};
    static scpi_result_t SCPI_MeasureFuncQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::SetFUNC));};
    static scpi_result_t SCPI_MeasureCurrHighQ(scpi_t* context)      {return sendQueryCmd(context,QCmd(JV6xxx::PCurrHIGH));};
    static scpi_result_t SCPI_MeasureCurrLowQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::PCurrLOW));};
    static scpi_result_t SCPI_MeasureCurrMaxQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::PCurrMAX));};
    static scpi_result_t SCPI_MeasureCurrMinQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::PCurrMIN));};
    static scpi_result_t SCPI_MeasureDvmHighQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::PDvmHIGH));};
    static scpi_result_t SCPI_MeasureDvmLowQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::PDvmLOW));};
    static scpi_result_t SCPI_MeasureDvmMaxQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::PDvmMAX));};
    static scpi_result_t SCPI_MeasureDvmMinQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::PDvmMIN));};
    static scpi_result_t SCPI_MeasureVoltHighQ(scpi_t* context)      {return sendQueryCmd(context,QCmd(JV6xxx::PVoltHIGH));};
    static scpi_result_t SCPI_MeasureVoltLowQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::PVoltLOW));};
    static scpi_result_t SCPI_MeasureVoltMaxQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::PVoltMAX));};
    static scpi_result_t SCPI_MeasureVoltMinQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::PVoltMIN));};
    static scpi_result_t SCPI_MeasurePoinQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::SwePOIN));}; // repeat cmd -> 0x0427 = Duty
    static scpi_result_t SCPI_MeasureTintQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::SweTINT));};
    static scpi_result_t SCPI_MeasureTimeQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::CurrRangTIM));};
    static scpi_result_t SCPI_MeasureArrVoltQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::RArrVOLT));};
    static scpi_result_t SCPI_MeasureArrCurrQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::RArrCURR));};
    static scpi_result_t SCPI_MeasureArrDvmQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::RArrDVM));};
    static scpi_result_t SCPI_MeasureOffsQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::SweOffPin));};
    static scpi_result_t SCPI_MeasureDutyQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::RFanDuty));}; // -
    static scpi_result_t SCPI_MeasureAdofVoltQ(scpi_t* context)      {return sendQueryCmd(context,QCmd(JV6xxx::RVoltADC));};
    static scpi_result_t SCPI_MeasureAdofCurrQ(scpi_t* context)      {return sendQueryCmd(context,QCmd(JV6xxx::RCurrADC));};
    static scpi_result_t SCPI_MeasureAdofScurQ(scpi_t* context)      {return sendQueryCmd(context,QCmd(JV6xxx::RSCurrADC));};
    static scpi_result_t SCPI_MeasureAdofDvmQ(scpi_t* context)       {return sendQueryCmd(context,QCmd(JV6xxx::RDvmADC));};
    // --- Register ------------------------------------------------------------------------------
    static scpi_result_t SCPI_RegisterCle(scpi_t* context)           {return sendQueryCmd(context,JV6xxx::ERR);};
    // -
    static scpi_result_t SCPI_RegisterEvenQ(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::StaREG));};
    static scpi_result_t SCPI_RegisterEnabQ(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::EnREG));};
    static scpi_result_t SCPI_RegisterCondQ(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::CondREG));};
    static scpi_result_t SCPI_RegisterNextQ(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::ERR));};
    // --- Calibrate -----------------------------------------------------------------------------
    static scpi_result_t SCPI_CalibrateExit(scpi_t* context)         {return sendQueryCmd(context,JV6xxx::CalExit);};
    static scpi_result_t SCPI_CalibrateInit(scpi_t* context)         {return sendQueryCmd(context,JV6xxx::CalInit);};
    static scpi_result_t SCPI_CalibrateRest(scpi_t* context)         {return sendQueryCmd(context,JV6xxx::CalRestore);};
    static scpi_result_t SCPI_CalibrateSave(scpi_t* context)         {return sendQueryCmd(context,JV6xxx::CalSave);};
    static scpi_result_t SCPI_CalibrateAll(scpi_t* context)          {return sendQueryCmd(context,JV6xxx::CalStarALL);};
    static scpi_result_t SCPI_CalibrateAdc(scpi_t* context)          {return sendQueryCmd(context,JV6xxx::CalStarADC);};
    static scpi_result_t SCPI_CalibrateDac(scpi_t* context)          {return sendQueryCmd(context,JV6xxx::CalStarDAC);};
    static scpi_result_t SCPI_CalibrateEnab(scpi_t* context)         {return sendQueryCmd(context,JV6xxx::CalStarENAB);};
    static scpi_result_t SCPI_CalibrateImp(scpi_t* context)          {return sendQueryCmd(context,JV6xxx::CalStarIMP);};
    static scpi_result_t SCPI_CalibrateDcp(scpi_t* context)          {return sendQueryCmd(context,JV6xxx::CalStarDCP);};
    static scpi_result_t SCPI_CalibrateDcn(scpi_t* context)          {return sendQueryCmd(context,JV6xxx::CalStarDCN);};
    static scpi_result_t SCPI_CalibrateStep(scpi_t* context);
    // -
    static scpi_result_t SCPI_CalibrateAllQ(scpi_t* context)         {return sendQueryCmd(context,QCmd(JV6xxx::CalStarALL));};
    static scpi_result_t SCPI_CalibrateStepQ(scpi_t* context);
    // --- Trigger -------------------------------------------------------------------------------
    static scpi_result_t SCPI_TriggerAbort(scpi_t* context)          {return sendQueryCmd(context,JV6xxx::ABOR);};
    static scpi_result_t SCPI_TriggerSequene(scpi_t* context)        {return sendIntCmd(context,JV6xxx::INIT,1);};
    static scpi_result_t SCPI_TriggerCont(scpi_t* context)           {return sendBoolCmd(context,JV6xxx::CONT);};
    static scpi_result_t SCPI_TriggerContname(scpi_t* context)       {return sendChoiceCmd(context,JV6xxx::CONT);};
    static scpi_result_t SCPI_TriggerSeq1(scpi_t* context)           {return sendQueryCmd(context,JV6xxx::SEQ1TRIG);};
    static scpi_result_t SCPI_TriggerSeq2(scpi_t* context)           {return sendQueryCmd(context,JV6xxx::SEQ2TRIG);};
    static scpi_result_t SCPI_TriggerSeq2So(scpi_t* context)         {return sendChoiceCmd(context,JV6xxx::ACQTRIGSOUR);};
    static scpi_result_t SCPI_TriggerSeq2Co(scpi_t* context)         {return sendIntCmd(context,JV6xxx::COUN_COMM,2);};
    static scpi_result_t SCPI_TriggerSeq2Hy(scpi_t* context)         {return sendFloatCmd(context,JV6xxx::HYST_COMM);};
    static scpi_result_t SCPI_TriggerSeq2Le(scpi_t* context)         {return sendFloatCmd(context,JV6xxx::LEV_COMM);};
    static scpi_result_t SCPI_TriggerSeq2Sl(scpi_t* context)         {return sendChoiceCmd(context,JV6xxx::SLOP_COMM);};
    static scpi_result_t SCPI_TriggerAmpl(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::SOUR_VOLT_TRIG);};
    static scpi_result_t SCPI_TriggerCurr(scpi_t* context)           {return sendFloatCmd(context,JV6xxx::SOUR_CURR_TRIG);};
    static scpi_result_t SCPI_TriggerRes(scpi_t* context)            {return sendFloatCmd(context,JV6xxx::SOUR_RES_TRIG);};
    // -
    static scpi_result_t SCPI_TriggerSeq2SoQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::ACQTRIGSOUR));};
    static scpi_result_t SCPI_TriggerSeq2CoQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::COUN_COMM));};
    static scpi_result_t SCPI_TriggerSeq2HyQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::HYST_COMM));};
    static scpi_result_t SCPI_TriggerSeq2LeQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::LEV_COMM));};
    static scpi_result_t SCPI_TriggerSeq2SlQ(scpi_t* context)        {return sendQueryCmd(context,QCmd(JV6xxx::SLOP_COMM));};
    static scpi_result_t SCPI_TriggerAmplQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::SOUR_VOLT_TRIG));};
    static scpi_result_t SCPI_TriggerCurrQ(scpi_t* context)          {return sendQueryCmd(context,QCmd(JV6xxx::SOUR_CURR_TRIG));};
    static scpi_result_t SCPI_TriggerResQ(scpi_t* context)           {return sendQueryCmd(context,QCmd(JV6xxx::SOUR_RES_TRIG));};
    // --- Serial cmd query ----------------------------------------------------------------------
    int32_t m_querymode{0};
    static scpi_result_t SCPI_Query(scpi_t* context);

    /* Basic execution */
    static scpi_result_t sendBoolCmd(scpi_t* context, quint16 cmds);
    static scpi_result_t sendFloatCmd(scpi_t* context, quint16 cmds);
    static const scpi_choice_def_t m_CmdparaChoices[];
    static scpi_result_t sendChoiceCmd(scpi_t* context, quint16 cmds);
    static scpi_result_t sendIntCmd(scpi_t* context,quint16 cmds,quint8 bytes);

    /* Basic helper */
    static scpi_result_t sendQueryCmd(scpi_t* context,quint16 cmds, const QByteArray &data = "");
    struct ChannelAddress
    {
        int channel;
        int subAddr;
    };
    static std::vector<ChannelAddress> parseChannelList(scpi_t* context);
    static scpi_result_t sendMultiCHCmd(scpi_t* context,quint16 cmds, const QByteArray &data, const std::vector<ChannelAddress> &channels);
    static void SCPI_ReadQ(scpi_t* context);

    int m_ReType{0};
    quint8 m_ReCh{0};
    QMutex m_syncMutex;
    int m_CHIntReturn{0};
    bool m_CHStateReturn{false};
    float m_CHFloatReturn{0.0f};
    QString m_CHStringReturn{""};
    QWaitCondition m_syncCondition;

    QMutex m_callMutex;
    QByteArray m_responseBuffer;

    scpi_t m_scpiContext;
    char m_inputBuffer[256];
    scpi_error_t m_errorQueue[18];
    scpi_interface_t m_interface;

    static scpi_result_t staticFlush(scpi_t* context);
    static scpi_result_t staticReset(scpi_t* context);
    static int           staticError(scpi_t* context, int_fast16_t err);
    static size_t        staticWrite(scpi_t* context, const char* data, size_t len);
    static scpi_result_t staticControl(scpi_t* context, scpi_ctrl_name_t ctrl, scpi_reg_val_t val);

    explicit ScpiManager(QObject *parent = nullptr);
    ~ScpiManager() = default;
    Q_DISABLE_COPY(ScpiManager)

public:
    static const scpi_command_t m_scpiCommands[];
    static const scpi_unit_def_t m_scpi_units[];
    static ScpiManager& instance();

    // Channel -> this
    void processCHVoidResponse(quint8 ch);
    void processCHIntResponse(quint8 ch,int value);
    void processCHBoolResponse(quint8 ch,bool state);
    void processCHFloatResponse(quint8 ch,float value);
    void processCHStringResponse(quint8 ch,const QString& value);
    // Control -> this
    QByteArray processCommand(const QByteArray& command);
};
