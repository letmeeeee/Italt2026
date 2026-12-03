/* ------------------------------------------------------------
 * File Name : umg801.h
 * Description : UMG801 功率分析仪操作
 * ------------------------------------------------------------
 */

#ifndef UMG801_H
#define UMG801_H

/**
 * @brief UMG801 功率分析仪读取线程
 * @param[in] arg 线程入参，指向设备序号，0代表第一台
 */
void *UMG801_Task(void *arg);

/***************************************UMG801通信定义************************************/

/* Meter Measure */
#define UMG801_block_addr0     (44000)  //相电压～相电流
#define UMG801_block_size0     (18)
#define UMG801_block_offset0   (0)

#define UMG801_block_addr1     (44024)  //分相有功功率～三相总有功功率
#define UMG801_block_size1     (8)
#define UMG801_block_offset1   (18)

#define UMG801_block_addr2     (44048)  //分相基波功率因数～电网频率
#define UMG801_block_size2     (8)
#define UMG801_block_offset2   (26)

#define UMG801_block_addr3     (44058)  //分相有功电能～三相总有功电能
#define UMG801_block_size3     (8)
#define UMG801_block_offset3   (34)

#define UMG801_block_addr4     (44114)  //电压THD～电流THD
#define UMG801_block_size4     (12)
#define UMG801_block_offset4   (42)

#define UMG801_block_addr5     (44544)  //电压不平衡度
#define UMG801_block_size5     (2)
#define UMG801_block_offset5   (54)

#define UMG801_block_addr6     (44558)  //电流不平衡度
#define UMG801_block_size6     (2)
#define UMG801_block_offset6   (56)

//读写定义
#define UMG801_BUFF_LEN           (300) //UMG801收发缓存长度
#define UMG801_DEFAULT_PORT       (502)
#define UMG801_DEFAULT_SLAVE_ADDR (1)

/* TRINA MV-EMS V0.30 (2026-11-24) */
#define UMG801_LC_BASE      (25400)
#define UMG801_LC_STRIDE    (200)
#define UMG801_LC_SIZE      (58)
#define UMG801_LC_ADDR(num) (UMG801_LC_BASE + UMG801_LC_STRIDE * (num))

#endif // UMG801_H
