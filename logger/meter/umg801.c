/* ------------------------------------------------------------
 * File Name : umg801.c
 * Description : UMG801 功率分析仪采集
 * ------------------------------------------------------------
 */

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1
#endif
#define _POSIX_C_SOURCE 200809L
#include "main.h"
#include "umg801.h"

/**
 * @brief 处理功率分析仪返回数据
 * @param[in] pbuf 接收到的缓冲区
 * @param[in] analyzer_num 设备序号，0代表第一台
 * @param[in] Meter_id 设备Modbus地址
 */
static void UMG801_DataProcess(const unsigned char *pbuf, int analyzer_num)
{
    u16_conv temp, RegVal;
    INT16U dataddr = 9;
    INT16U size;
    INT16U offset;

    if (pbuf[6] != UMG801_DEFAULT_SLAVE_ADDR ||
        pbuf[7] != MODBUS_READ_TYPE_03)
    {
        DebugModbusBuf("UMG801 Invalid SLAVE_ADDR or FUNCTION_CODE!\n", pbuf, 30);
        return;
    }

    //公共发送函数使用起始地址作为事务标识符
    temp.D8[1] = pbuf[0];
    temp.D8[0] = pbuf[1];
    switch (temp.D16)
    {
        case UMG801_block_addr0:
            size = UMG801_block_size0;
            offset = UMG801_block_offset0;
            break;
        case UMG801_block_addr1:
            size = UMG801_block_size1;
            offset = UMG801_block_offset1;
            break;
        case UMG801_block_addr2:
            size = UMG801_block_size2;
            offset = UMG801_block_offset2;
            break;
        case UMG801_block_addr3:
            size = UMG801_block_size3;
            offset = UMG801_block_offset3;
            break;
        case UMG801_block_addr4:
            size = UMG801_block_size4;
            offset = UMG801_block_offset4;
            break;
        case UMG801_block_addr5:
            size = UMG801_block_size5;
            offset = UMG801_block_offset5;
            break;
        case UMG801_block_addr6:
            size = UMG801_block_size6;
            offset = UMG801_block_offset6;
            break;
        default:
            DebugModbusBuf("UMG801 Invalid Start Address!\n", pbuf, 30);
            return;
    }

    if (pbuf[8] != size * 2)
    {
        DebugModbusBuf("UMG801 Invalid Data Length!\n", pbuf, 30);
        return;
    }

    if (GET_INPUT(P2P_mode) == 0)
    {
        INT16U address = UMG801_LC_ADDR(analyzer_num) + offset;
        for (int i = 0; (i < size)&& ((i*2) < UMG801_BUFF_LEN); i++)
        {
            RegVal.D8[1] = pbuf[dataddr++]; //高字节在前、低字节在后
            RegVal.D8[0] = pbuf[dataddr++];
            SET_INPUT(address + i, RegVal.D16);
        }
    }

    return;
}

void *UMG801_Task(void *arg)
{
    //初始化
    sysPara *sys_cfg = SysConf_GetInfo();
    const int analyzer_num = *(const int *)arg;
    INT8U loop = 0;
    INT8U Meter_id = UMG801_DEFAULT_SLAVE_ADDR;
    INT8U timeout_cnt = 0;
    int read_recv_res = 0;
    int socket_analyzer = 0;
    unsigned char pbuf[UMG801_BUFF_LEN];

    if (analyzer_num < 0 || analyzer_num >= MAX_ANALYZER_NUM)
    {
        return NULL;
    }

    INT16U port = sys_cfg->analyzer_port[analyzer_num];
    if (port == 0)
    {
        port = UMG801_DEFAULT_PORT;
    }
    Meter_id = UMG801_DEFAULT_SLAVE_ADDR;
    //公共发送函数使用write，首帧发送前先忽略SIGPIPE
    signal(SIGPIPE, SIG_IGN);

    while (1)
    {
        //配置socket资料，默认使用IPV4方式
        struct sockaddr_in server_addr;
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(port);
        server_addr.sin_addr.s_addr = inet_addr((const char *)sys_cfg->analyzer_ip[analyzer_num]);
        struct timeval time_out = {0, (400 * 1000)};
        if (server_addr.sin_addr.s_addr == INADDR_NONE ||
            server_addr.sin_addr.s_addr == htonl(INADDR_ANY))
        {
            LOG_INFO("UMG801-%d: invalid IPv4 address", analyzer_num + 1);
            sleep(CONNECT_DELAY_TIME);
            continue;
        }

        //创建本地客户端socket
        if ((socket_analyzer = Create_Client_Socket(server_addr, time_out)) == -1)
        {
            LOG_INFO("UMG801-%d: Create read socket failure! ip:%s[port:%u]",
                     analyzer_num + 1, (const char *)sys_cfg->analyzer_ip[analyzer_num], (unsigned int)port);
            sleep(CONNECT_DELAY_TIME);
            continue;
        }
        LOG_INFO("UMG801-%d: Read Connect SUCCESS! ip:%s[port:%u]",analyzer_num + 1, (const char *)sys_cfg->analyzer_ip[analyzer_num], (unsigned int)port);
       
        Set_Analyzer_Comm(analyzer_num, IsNoFault, TRUE);
        loop = 0;
        timeout_cnt = 0;
        while (1)
        {
            if (GET_INPUT(P2P_mode) == 0)
            {
                switch (loop)
                {
                    case 0:
                        Modbus_TCP_Read(socket_analyzer, Meter_id, MODBUS_READ_TYPE_03,
                                        UMG801_block_addr0, UMG801_block_size0, CMD_DELAY_200);
                        loop++;
                        break;

                    case 1:
                        Modbus_TCP_Read(socket_analyzer, Meter_id, MODBUS_READ_TYPE_03,
                                        UMG801_block_addr1, UMG801_block_size1, CMD_DELAY_200);
                        loop++;
                        break;

                    case 2:
                        Modbus_TCP_Read(socket_analyzer, Meter_id, MODBUS_READ_TYPE_03,UMG801_block_addr2, UMG801_block_size2, CMD_DELAY_200);
                        loop++;
                        break;

                    case 3:
                        Modbus_TCP_Read(socket_analyzer, Meter_id, MODBUS_READ_TYPE_03,UMG801_block_addr3, UMG801_block_size3, CMD_DELAY_200);
                        loop++;
                        break;

                    case 4:
                        Modbus_TCP_Read(socket_analyzer, Meter_id, MODBUS_READ_TYPE_03,UMG801_block_addr4, UMG801_block_size4, CMD_DELAY_200);
                        loop++;
                        break;

                    case 5:
                        Modbus_TCP_Read(socket_analyzer, Meter_id, MODBUS_READ_TYPE_03,UMG801_block_addr5, UMG801_block_size5, CMD_DELAY_200);
                        loop++;
                        break;

                    case 6:
                        Modbus_TCP_Read(socket_analyzer, Meter_id, MODBUS_READ_TYPE_03,UMG801_block_addr6, UMG801_block_size6, CMD_DELAY_200);
                        loop++;
                        break;

                    default:
                        loop = 0;
                        continue;
                }
                read_recv_res = Recv_Modbus_Back(socket_analyzer, analyzer_num,UMG801_BUFF_LEN, UMG801_DataProcess);
                //通用回调只提供数据，实际字节数由Recv_Modbus_Back返回
               
                if (read_recv_res < 0)
                {
                    //通用接收函数已关闭异常连接
                    LOG_INFO("UMG801-%d: read socket disconnected", analyzer_num + 1);
                    break;
                }
                else if (read_recv_res > 0)
                {
                
                    timeout_cnt = 0;
                    Set_Analyzer_Comm(analyzer_num, IsNoFault, TRUE);
                }
                else
                {
                    timeout_cnt++;
                    if (timeout_cnt >= 75)
                    {
                        LOG_INFO("UMG801-%d: 连续超时次数过多(%d)，准备重连",analyzer_num + 1, timeout_cnt);
                        close(socket_analyzer);
                        break;
                    }
                }
                usleep(5 * 1000);
            }
            else
            {
                //对点模式保留当前连接，暂停收发
                Set_Analyzer_Comm(analyzer_num, IsNoFault, TRUE);
                usleep(50 * 1000);
            }
        }
    }
    close(socket_analyzer);
    return NULL;
}
