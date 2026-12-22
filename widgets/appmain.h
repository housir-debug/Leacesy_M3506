/**
 * @brief 主逻辑入口
 * 1、初始化app-UI，实现手势;
 * 2、初始化多串口模块（下位机）;
 * 3、初始化外部接口模块（上位机）;
 *
 * @details 手势详情
 * - 放大： 进入远程模式
 * - 缩小： 回归本地模式
 * - 左滑/右滑： 切换显示内容
 * - 下滑： 进入设备设置模式{上滑退出}
 * - 上滑： 进入通道设置模式{下滑退出}
 *
 * @note 线程规划
 * - UI[1]： 主线程
 * - Inter[1]： 外部接口线程（外部接口天然互斥，合并为同一线程最合适）
 * - Channel[n]： 串口通道线程
 *      单线程： 单核心满负荷，事件排队（速度慢，性能差，非最优）
 *      多线程： 1、每个串口单独线程; 2、合适值;
 *          1： 远大于可用核心数，线程切换浪费，性能大过极点而降低
 *          2： 3核心 => 2 {主线程与外部接口线程天然相对相斥，视为一个线程}
 *              4=2*2 {核心数乘以2,最合适}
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
#include <QWidget>
//#include <QGraphicsView>
//#include <QGraphicsProxyWidget>

class UartChannelManager;
class CanServerManager;
class WebServerManager;
// --- UI page ---
class mincard;
class duochsetpage;
class desetpage;
class remotepage;
namespace Ui {class Mainwindow;}
class Mainwindow : public QWidget
{
    Q_OBJECT

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    bool event(QEvent *event) override;

private:
    QPoint m_startPos;
    int m_cardmode{0};
    bool m_isSwipeEd{false};
    void swipeLeft();
    void swipeRight();
    void swipeUp();
    void swipeDown();

    bool m_isPinchEd{false};
    void pinchEnlarge();
    void pinchreduce();

    Ui::Mainwindow *ui{nullptr};
    /*QGraphicsScene* scene{nullptr};
    QGraphicsView* view{nullptr};*/ /* UI rotate */
    std::array<mincard*, 37> m_chcards{}; // 0 Not Used
    duochsetpage* m_duoChSetPg{nullptr};
    desetpage* m_deSetPage{nullptr};
    remotepage* m_remotePg{nullptr};

    struct ThreadSlot {
        QList<UartChannelManager*> channels;
        QThread *thread{nullptr};
    };
    QList<ThreadSlot> m_chThreads;
    WebServerManager* webServer{nullptr};
    QThread* m_serThread{nullptr};

public:
    explicit Mainwindow(QWidget *parent = nullptr);
    ~Mainwindow();
};
