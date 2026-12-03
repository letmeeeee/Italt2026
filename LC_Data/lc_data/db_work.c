/*
 * Copyright (C) 2023
 * File Name: db_work.c
 * Project:
 * Description: my_sql 数据库操作模块
 * File Created:
 * Author:
 * Modified By: lj
 * -----
 * HISTORY:
 */
#include "main.h"
#include "assist_func.h"
#include "trina_log.h"
#include "timed_check.h"
#include "db_work.h"
#include "other_work.h"
#include "db_work_ex.h"
#include "timed_work.h"
#include <linux/netlink.h> 
#include <math.h>
// 4: Remote&Local control mode
// const TableAddressStruct emuTableHoldAddr0 []
// {
// 	{4, 4},
// };
// 1000-1002: Mode configuration - Active power dispatch mode, Reactive power dispatch mode, Dispatch Priority
// 功率目标与电力因子
// 1010-1012: AC active power target, AC reactive power target, Power factor
// 电网连接操作参数
// 1030-1046: Grid-connected operating parameters, LVRT & HVRT settings, Anti-islanding, Transformer settings
// 电网标准保护参数
// 1050-1108: Grid Standard Protection Parameters (overvoltage, undervoltage, overfrequency, underfrequency protections and their timings)
// 电网连接的电压与频率
// 1120-1126: Allowable voltage and frequency offsets for grid connection, Power-on delay, Soft start time
// 频率适应
// 1140-1192: Frequency Adaptation parameters, including limits, compensation curves, and dead zones
// 电网成型参数
// 1200-1211: Grid-forming parameters, VSG-related settings
// 反应调度曲线
// 1250-1300: Reactive dispatch curve parameters, including curve points and reference voltage settings
// 功率-频率曲线 (P-Freq Curve)
// 1310-1334: P-Freq curve parameters, including curve points and response times
// 功率-功率曲线 (Q-P Curve)
// 1340-1364: Q-P curve parameters
// 功率-电压曲线 (P-U Curve)
// 1370-1396: P-U curve parameters
// 系统参数
// 1450-1459: System Parameters, including rated voltage, frequency, grid-connected/off-grid mode, carrier settings
// 电池参数
// 1470-1479: Battery Parameters, including charge/discharge protection and insulation resistance
// 保留地址区域
// 5-19: Reserved addresses
// 电网连接操作参数（LVRT/HVRT详细设置）
// 1490-1500: Grid-connected operation parameters - LVRT enable setting, start voltage point, reactive current compensation, active coefficient, HVRT enable setting, and other related settings
const TableAddressStruct emuTableHoldAddr[] =
	{
		//20261002 lj 添加远程使能和黑启动模式 
		{3, 7},
		// {1000, 1002},
		{1010, 1012},
		{1399, 1399},
		{1500, 1505},

};
// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st emuHoldIsNotU16Regs[] =
	{
		{1010, TpyeLcShort},
		{1011, TpyeLcShort},
		{1012, TpyeLcShort},
		{1065, TpyeLcShort},
		{1066, TpyeLcShort},
		{1067, TpyeLcShort},
		{1068, TpyeLcShort},
		{1069, TpyeLcShort},
};
const TableAddressStruct emuTableInputAddr[] =
	{
		//20261002 lj 添加黑启动两个点位
		{100, 171},
		//20261002 lj 添加2*PCS状态
		{200, 228},
};

// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st emuInputIsNotU16Regs[] =
	{
		{100, TpyeLcUnInt_H},
		{101, TpyeLcUnInt_L},
		{102, TpyeLcUnInt_H},
		{103, TpyeLcUnInt_L},
		{109, TpyeLcUnInt_H},
		{110, TpyeLcUnInt_L},
		{111, TpyeLcUnInt_H},
		{112, TpyeLcUnInt_L},
		{113, TpyeLcUnInt_H},
		{114, TpyeLcUnInt_L},
		{115, TpyeLcUnInt_H},
		{116, TpyeLcUnInt_L},
		// {117, TpyeLcUnInt_H},
		// {118, TpyeLcUnInt_L},
		// {119, TpyeLcUnInt_H},
		// {120, TpyeLcUnInt_L},
		{122, TpyeLcShort},
		{123, TpyeLcInt_H},
		{124, TpyeLcInt_L},
		{125, TpyeLcInt_H},
		{126, TpyeLcInt_L},
		{127, TpyeLcInt_H},
		{128, TpyeLcInt_L},
		{129, TpyeLcUnInt_H},//PE的PCS先传递的是低位再传高位
		{130, TpyeLcUnInt_L},

		{131, TpyeLcInt_H},
		{132, TpyeLcInt_L},
		{133, TpyeLcInt_H},
		{134, TpyeLcInt_L},

		{135, TpyeLcUnInt_H},
		{136, TpyeLcUnInt_L},
		{137, TpyeLcUnInt_H},
		{138, TpyeLcUnInt_L},

		{139, TpyeLcUnInt_H},
		{140, TpyeLcUnInt_L},
		{141, TpyeLcUnInt_H},
		{142, TpyeLcUnInt_L},
		{143, TpyeLcUnInt_H},
		{144, TpyeLcUnInt_L},
		{145, TpyeLcUnInt_H},
		{146, TpyeLcUnInt_L},
		{147, TpyeLcUnInt_H},
		{148, TpyeLcUnInt_L},
		{149, TpyeLcUnInt_H},
		{150, TpyeLcUnInt_L},
		{151, TpyeLcUnInt_H},
		{152, TpyeLcUnInt_L},


		{161, TpyeLcUnInt_H},
		{162, TpyeLcUnInt_L},
		{163, TpyeLcUnInt_H},
		{164, TpyeLcUnInt_L},
		{165, TpyeLcUnInt_H},
		{166, TpyeLcUnInt_L},
		{167, TpyeLcUnInt_H},
		{168, TpyeLcUnInt_L},
};

// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st pcsModelHoldIsNotU16Regs[] =
	{
		{12004, TpyeLcShort},
		{12005, TpyeLcShort},
		{12010, TpyeLcShort},
		{12011, TpyeLcShort},
		{12012, TpyeLcShort},
		{12014, TpyeLcShort},
		{12016, TpyeLcShort},
		{12023, TpyeLcShort},
};
const TableAddressStruct pcsModelTableHoldAddr[] =
	{
		{12000, 12032},
};
// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st pcsModelInputIsNotU16Regs[] =
	{
		{2600, TpyeLcShort},
		{2601, TpyeLcShort},
		{2602, TpyeLcShort},

		// {2603, TpyeLcUnShort},
		// {2604, TpyeLcUnShort},
		// {2605, TpyeLcUnShort},

		{2606, TpyeLcShort},
		{2607, TpyeLcShort},
		{2608, TpyeLcShort},

		// {2609, TpyeLcUnShort},
		// {2610, TpyeLcUnShort},
		// {2611, TpyeLcUnShort},
		// {2612, TpyeLcUnShort},
		// {2613, TpyeLcUnShort},
		// {2614, TpyeLcUnShort},

		{2615, TpyeLcShort},
		{2616, TpyeLcShort},
		{2617, TpyeLcShort},
		{2618, TpyeLcShort},
		{2619, TpyeLcShort},

		// {2620, TpyeLcUnShort},
		// {2621, TpyeLcUnShort},
		// {2622, TpyeLcUnShort},

		{2623, TpyeLcShort},

		// {2624, TpyeLcUnShort},
		// {2625, TpyeLcUnShort},

		{2626, TpyeLcUnInt_H},
		{2627, TpyeLcUnInt_L},
		{2628, TpyeLcUnInt_H},
		{2629, TpyeLcUnInt_L},

		{2630, TpyeLcUnInt_H},
		{2631, TpyeLcUnInt_L},
		{2632, TpyeLcUnInt_H},
		{2633, TpyeLcUnInt_L},
		{2634, TpyeLcUnInt_H},
		{2635, TpyeLcUnInt_L},
		{2636, TpyeLcUnInt_H},//37
		

		{2637, TpyeLcUnInt_L},
		{2638, TpyeLcUnInt_H},
		{2639, TpyeLcUnInt_L},
		{2640, TpyeLcUnInt_H},
		{2641, TpyeLcUnInt_L},

		{2642, TpyeLcUnInt_H},
		{2643, TpyeLcUnInt_L},

		{2644, TpyeLcUnInt_H},
		{2645, TpyeLcUnInt_L},
		{2646, TpyeLcUnInt_H},
		{2647, TpyeLcUnInt_L},
		{2648, TpyeLcUnInt_H},
		{2649, TpyeLcUnInt_L},
		{2650, TpyeLcUnInt_H},
		{2651, TpyeLcUnInt_L},
		{2652, TpyeLcUnInt_H},
		{2653, TpyeLcUnInt_L},
		// {2654, TpyeLcUnShort},
		// {2655, TpyeLcUnShort},
		// {2656, TpyeLcUnShort},
		// {2657, TpyeLcUnShort},
		{2658, TpyeLcUnInt_H},//15
		{2659, TpyeLcUnInt_L},

		{2660, TpyeLcUnInt_H},
		{2661, TpyeLcUnInt_L},
		{2662, TpyeLcUnInt_H},
		{2663, TpyeLcUnInt_L},
		{2664, TpyeLcUnInt_H},
		{2665, TpyeLcUnInt_L},
		{2666, TpyeLcUnInt_H},
		{2667, TpyeLcUnInt_L},
		{2668, TpyeLcUnInt_H},
		{2669, TpyeLcUnInt_L},
		{2670, TpyeLcUnInt_H},
		{2671, TpyeLcUnInt_L},
		{2672, TpyeLcUnInt_H},
		{2673, TpyeLcUnInt_L},
		{2674, TpyeLcUnInt_H},
		{2675, TpyeLcUnInt_L},
		{2676, TpyeLcUnInt_H},
		{2677, TpyeLcUnInt_L},
		{2678, TpyeLcUnInt_H},
		{2679, TpyeLcUnInt_L},
		{2680, TpyeLcUnInt_H},
		{2681, TpyeLcUnInt_L},
		{2682, TpyeLcUnInt_H},
		{2683, TpyeLcUnInt_L},
		{2684, TpyeLcUnInt_H},
		{2685, TpyeLcUnInt_L},
		// {2686, TpyeLcUnShort},
		// {2687, TpyeLcUnShort},
		// {2688, TpyeLcUnShort},
		// {2689, TpyeLcUnShort},
		{2690, TpyeLcUnInt_H},
		{2691, TpyeLcUnInt_L},

		{2692, TpyeLcUnInt_H},
		{2693, TpyeLcUnInt_L},
		{2694, TpyeLcUnInt_H},
		{2695, TpyeLcUnInt_L},
		{2696, TpyeLcUnInt_H},
		{2697, TpyeLcUnInt_L},
		{2698, TpyeLcUnInt_H},
		{2699, TpyeLcUnInt_L},
		{2700, TpyeLcUnInt_H},
		{2701, TpyeLcUnInt_L},
		{2702, TpyeLcUnInt_H},
		{2703, TpyeLcUnInt_L},
		{2704, TpyeLcUnInt_H},
		{2705, TpyeLcUnInt_L},
		{2706, TpyeLcUnInt_H},
		{2707, TpyeLcUnInt_L},

		{2708, TpyeLcUnInt_H},
		{2709, TpyeLcUnInt_L},
		{2710, TpyeLcUnInt_H},
		{2711, TpyeLcUnInt_L},
		{2712, TpyeLcUnInt_H},
		{2713, TpyeLcUnInt_L},
		{2714, TpyeLcUnInt_H},
		{2715, TpyeLcUnInt_L},

		{2716, TpyeLcUnInt_H},
		{2717, TpyeLcUnInt_L},
		{2718, TpyeLcUnInt_H},
		{2719, TpyeLcUnInt_L},
		{2720, TpyeLcUnInt_H},
		{2721, TpyeLcUnInt_L},



		{2722, TpyeLcUnInt_H},
		{2723, TpyeLcUnInt_L},
		{2724, TpyeLcUnInt_H},
		{2725, TpyeLcUnInt_L},
		{2726, TpyeLcUnInt_H},
		{2727, TpyeLcUnInt_L},
		{2728, TpyeLcUnInt_H},
		{2729, TpyeLcUnInt_L},

		{2730, TpyeLcUnInt_H},
		{2731, TpyeLcUnInt_L},
		{2732, TpyeLcUnInt_H},
		{2733, TpyeLcUnInt_L},
		{2734, TpyeLcUnInt_H},
		{2735, TpyeLcUnInt_L},
		{2736, TpyeLcUnInt_H},
		{2737, TpyeLcUnInt_L},

		{2738, TpyeLcUnInt_H},
		{2739, TpyeLcUnInt_L},
		{2740, TpyeLcUnInt_H},
		{2741, TpyeLcUnInt_L},
		// {2742, TpyeLcUnShort},
		// {2743, TpyeLcUnShort},

		// {2744, TpyeLcUnShort},
		// {2745, TpyeLcUnShort},
		// {2746, TpyeLcUnShort},

		// {2800, TpyeLcUnShort},
		// {2801, TpyeLcUnShort},
		// {2802, TpyeLcUnShort},
		// {2803, TpyeLcUnShort},
		// {2804, TpyeLcUnShort},
		// {2805, TpyeLcUnShort},
		// {2806, TpyeLcUnShort},
		// {2807, TpyeLcUnShort},
		// {2808, TpyeLcUnShort},
		// {2809, TpyeLcUnShort},
		// {2810, TpyeLcUnShort},
		// {2811, TpyeLcUnShort},
		// {2812, TpyeLcUnShort},
		// {2813, TpyeLcUnShort},
		// {2814, TpyeLcUnShort},//15
		
		// {2815, TpyeLcUnShort},
		// {2816, TpyeLcUnShort},
		// {2817, TpyeLcUnShort},
		// {2818, TpyeLcUnShort},
		// {2819, TpyeLcUnShort},

		// {2820, TpyeLcUnShort},
		// {2821, TpyeLcUnShort},
		// {2822, TpyeLcUnShort},
		// {2823, TpyeLcUnShort},
		// {2824, TpyeLcUnShort},
		// {2825, TpyeLcUnShort},
		
		// {2826, TpyeLcUnShort},
		// {2827, TpyeLcUnShort},
		// {2828, TpyeLcUnShort},
		// {2829, TpyeLcUnShort},
		// {2830, TpyeLcUnShort},



		// {2831, TpyeLcUnShort},
		// {2832, TpyeLcUnShort},
		// {2833, TpyeLcUnShort},
		// {2834, TpyeLcUnShort},
		// {2835, TpyeLcUnShort},

		// {2836, TpyeLcUnShort},
		// {2837, TpyeLcUnShort},
		// {2838, TpyeLcUnShort},
		// {2839, TpyeLcUnShort},
		// {2840, TpyeLcUnShort},
		// {2841, TpyeLcUnShort},
		
		// {2842, TpyeLcUnShort},
		// {2843, TpyeLcUnShort},
		// {2844, TpyeLcUnShort},
		// {2845, TpyeLcUnShort},
		// {2846, TpyeLcUnShort},
		// {2847, TpyeLcUnShort},//33

};
const TableAddressStruct pcsModelTableInputAddr[] =
	{
		{2600, 2786},

		{2800, 2846},
};

// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st pcsGroupHoldIsNotU16Regs[] =
	{
		{27052, TpyeLcShort},
		{27053, TpyeLcShort},
		{27110, TpyeLcShort},
		{27204, TpyeLcShort},
		{27205, TpyeLcShort},
		{27206, TpyeLcShort},
		{27207, TpyeLcShort},
		{27208, TpyeLcShort},
		{27209, TpyeLcShort},
		{27210, TpyeLcShort},
		{27211, TpyeLcShort},
		{27212, TpyeLcShort},
		{27213, TpyeLcShort},
		{27214, TpyeLcShort},
		{27215, TpyeLcShort},
		{27216, TpyeLcShort},
		{27217, TpyeLcShort},
		{27218, TpyeLcShort},
		{27219, TpyeLcShort},
};
const TableAddressStruct pcsGroupTableHoldAddr[] =
	{
		{27000, 27053},
		{27103, 27103},
		{27110, 27115},
		// {27200, 27219},
};
// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st pcsGroupInputIsNotU16Regs[] =
	{
		// {17000, TpyeLcUnShort},
		// {17001, TpyeLcUnShort},
		// {17002, TpyeLcUnShort},
		// {17003, TpyeLcUnShort},
		// {17004, TpyeLcUnShort},
		// {17005, TpyeLcUnShort},
		// {17006, TpyeLcUnShort},
		// {17007, TpyeLcUnShort},
		// {17008, TpyeLcUnShort},
		// {17009, TpyeLcUnShort},
		// {17010, TpyeLcUnShort},
		// {17011, TpyeLcUnShort},
		// {17012, TpyeLcUnShort},
		// {17013, TpyeLcUnShort},
		// {17014, TpyeLcUnShort},
		// {17015, TpyeLcUnShort},
		// {17016, TpyeLcUnShort},
		// {17017, TpyeLcUnShort},
		// {17018, TpyeLcUnShort},
		// {17019, TpyeLcUnShort},
		// {17020, TpyeLcUnShort},
		// {17021, TpyeLcUnShort},
		// {17022, TpyeLcUnShort},
		// {17023, TpyeLcUnShort},
		// {17024, TpyeLcUnShort},
		// {17025, TpyeLcUnShort},
		// {17026, TpyeLcUnShort},
		// {17027, TpyeLcUnShort},
		// {17028, TpyeLcUnShort},
		// {17029, TpyeLcUnShort},
		// {17030, TpyeLcUnShort},
		// {17031, TpyeLcUnShort},
		// {17032, TpyeLcUnShort},
		// {17033, TpyeLcUnShort},
		// {17034, TpyeLcUnShort},
		// {17035, TpyeLcUnShort},
		// {17036, TpyeLcUnShort},
		// {17037, TpyeLcUnShort},
		// {17038, TpyeLcUnShort},
		// {17039, TpyeLcUnShort},
		{17040, TpyeLcShort},
		{17041, TpyeLcShort},
	    {17042, TpyeLcShort},
		// {17043, TpyeLcUnShort},
		// {17044, TpyeLcUnShort},
		// {17045, TpyeLcUnShort},
		// {17046, TpyeLcUnShort},
		// {17047, TpyeLcUnShort},
		// {17048, TpyeLcUnShort},
		// {17049, TpyeLcUnShort},
		{17050, TpyeLcShort},
		{17051, TpyeLcShort},
		{17052, TpyeLcShort},
		// {17053, TpyeLcUnShort},
		{17054, TpyeLcShort},
		{17055, TpyeLcShort},
		{17056, TpyeLcShort},
		// {17057, TpyeLcUnShort},
		// {17058, TpyeLcUnShort},
		// {17059, TpyeLcUnShort},
		// {17060, TpyeLcUnShort},
		// {17061, TpyeLcUnShort},
		// {17062, TpyeLcUnShort},
		// {17063, TpyeLcUnShort},
		// {17064, TpyeLcUnShort},
		// {17065, TpyeLcUnShort},
		// {17066, TpyeLcUnShort},
		// {17067, TpyeLcUnShort},
		// {17068, TpyeLcUnShort},
		// {17069, TpyeLcUnShort},
		// {17070, TpyeLcUnShort},
		// {17071, TpyeLcUnShort},
		// {17072, TpyeLcUnShort},
		// {17073, TpyeLcUnShort},
		// {17074, TpyeLcUnShort},
		// {17075, TpyeLcUnShort},
		// {17076, TpyeLcUnShort},
		// {17077, TpyeLcUnShort},
		// {17078, TpyeLcUnShort},
		{17079, TpyeLcShort},
		// {17080, TpyeLcUnShort},
		// {17081, TpyeLcUnShort},
		// {17082, TpyeLcUnShort},
		// {17083, TpyeLcUnShort},
		// {17084, TpyeLcUnShort},
		{17228, TpyeLcShort},
		{17229, TpyeLcShort},
		{17330, TpyeLcShort},
		{17331, TpyeLcShort},
		{17332, TpyeLcShort},
		{17333, TpyeLcShort},
		{17334, TpyeLcShort},
		{17335, TpyeLcShort},
};
const TableAddressStruct pcsGroupTableInputAddr[] =
	{
		//20261002 lj 添加PCS组最大可用无功功率
		{17000, 17091},
		// {17200, 17235},
};

// const TableAddressStruct cell_tempTableInputAddr[] =
// 	{
// 		{640, 1151},
// };

// const TableAddressStruct cell_volTableInputAddr[] =
// 	{
// 		{128, 639},
// };

// const TableAddressStruct cell_poleTableInputAddr[] =
// 	{
// 		{0, 63},
// 		{64, 127},
// };



// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st bmsInputIsNotU16Regs[] =
	{
		{38000, TpyeXieShort},
		{38001, TpyeXieInt_H},
		{38002, TpyeXieInt_L},
		{38015, TpyeXieShort},
		{38019, TpyeXieShort},
		{38020, TpyeXieShort},
		{38024, TpyeXieShort},
		{38028, TpyeXieShort},
		{38029, TpyeXieShort},
		{38030, TpyeXieInt_H},
		{38031, TpyeXieInt_L},
		{38032, TpyeXieInt_H},
		{38033, TpyeXieInt_L},
};

const TableAddressStruct bmsTableHoldAddr[] =
	{
		// {35001, 35039},
		
};

const TableAddressStruct bmsTableInputAddr[] =
	{
		{38000, 38039},
		{38060, 38062},
		{38071, 38074},
};

// const TableAddressStruct rackTableInputAddr[] =
// 	{
// 		// {31000, 31153},
// };

// // 点表中非16位无符号整型的点位作特殊处理
// const reg_type_st rackInputIsNotU16Regs[] =
// 	{
// 		{31010, TpyeXieShort},
// 		{31013, TpyeXieShort},
// 		{31031, TpyeXieShort},
// 		{31032, TpyeXieShort},
// 		{31033, TpyeXieShort},
// 		{31034, TpyeXieShort},
// 		{31035, TpyeXieShort},
// 		{31036, TpyeXieShort},
// 		{31037, TpyeXieShort},

// 		{31042, TpyeXieShort},
// 		{31043, TpyeXieShort},
// 		{31044, TpyeXieShort},
// 		{31045, TpyeXieShort},	
// 		{31046, TpyeXieShort},
// 		{31047, TpyeXieShort},	

// 		{31065, TpyeXieShort},
// 		{31067, TpyeXieShort},	

// 		{31071, TpyeXieShort},
// 		{31072, TpyeXieShort},	
// 		{31073, TpyeXieShort},
// 		{31074, TpyeXieShort},	
// 		{31075, TpyeXieShort},
// 		{31081, TpyeXieShort},
// 		{31083, TpyeXieShort},
// 		{31085, TpyeXieShort},
// 		{31087, TpyeXieShort},
// 		{31088, TpyeXieShort},
// 		{31089, TpyeXieShort},

// 		{31107, TpyeXieShort},
// 		{31109, TpyeXieShort},
// 		{31111, TpyeXieShort},
// 		{31113, TpyeXieShort},


// };

// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st meterInputIsNotU16Regs[] =
	{
		{25300, TpyeLcFloat_H},
		{25301, TpyeLcFloat_L},
		{25302, TpyeLcFloat_H},
		{25303, TpyeLcFloat_L},
		{25304, TpyeLcFloat_H},
		{25305, TpyeLcFloat_L},
		{25306, TpyeLcFloat_H},
		{25307, TpyeLcFloat_L},
		{25308, TpyeLcFloat_H},
		{25309, TpyeLcFloat_L},
		{25310, TpyeLcFloat_H},
		{25311, TpyeLcFloat_L},
		{25312, TpyeLcFloat_H},
		{25313, TpyeLcFloat_L},
		{25314, TpyeLcFloat_H},
		{25315, TpyeLcFloat_L},
		{25316, TpyeLcFloat_H},
		{25317, TpyeLcFloat_L},

		{25318, TpyeLcFloat_H},
		{25319, TpyeLcFloat_L},
		{25320, TpyeLcFloat_H},
		{25321, TpyeLcFloat_L},
		{25322, TpyeLcFloat_H},
		{25323, TpyeLcFloat_L},
		{25324, TpyeLcFloat_H},
		{25325, TpyeLcFloat_L},
		{25326, TpyeLcFloat_H},
		{25327, TpyeLcFloat_L},

		{25328, TpyeLcFloat_H},
		{25329, TpyeLcFloat_L},
		{25330, TpyeLcFloat_H},
		{25331, TpyeLcFloat_L},
		{25332, TpyeLcFloat_H},
		{25333, TpyeLcFloat_L},
		{25334, TpyeLcFloat_H},
		{25335, TpyeLcFloat_L},
		{25336, TpyeLcFloat_H},
		{25337, TpyeLcFloat_L},

		{25338, TpyeLcFloat_H},
		{25339, TpyeLcFloat_L},
		{25340, TpyeLcFloat_H},
		{25341, TpyeLcFloat_L},
		{25342, TpyeLcFloat_H},
		{25343, TpyeLcFloat_L},
		{25344, TpyeLcFloat_H},
		{25345, TpyeLcFloat_L},
		{25346, TpyeLcFloat_H},
		{25347, TpyeLcFloat_L},

		{25348, TpyeLcFloat_H},
		{25349, TpyeLcFloat_L},
		{25350, TpyeLcFloat_H},
		{25351, TpyeLcFloat_L},
		{25352, TpyeLcFloat_H},
		{25353, TpyeLcFloat_L},
		{25354, TpyeLcFloat_H},
		{25355, TpyeLcFloat_L},
		{25356, TpyeLcFloat_H},
		{25357, TpyeLcFloat_L},

		{25358, TpyeLcFloat_H},
		{25359, TpyeLcFloat_L},
		{25360, TpyeLcFloat_H},
		{25361, TpyeLcFloat_L},
		{25362, TpyeLcFloat_H},
		{25363, TpyeLcFloat_L},
		{25364, TpyeLcFloat_H},
		{25365, TpyeLcFloat_L},
		{25366, TpyeLcFloat_H},
		{25367, TpyeLcFloat_L},

		{25368, TpyeLcFloat_H},
		{25369, TpyeLcFloat_L},
		{25370, TpyeLcFloat_H},
		{25371, TpyeLcFloat_L},
		{25372, TpyeLcFloat_H},
		{25373, TpyeLcFloat_L},
		{25374, TpyeLcFloat_H},
		{25375, TpyeLcFloat_L},

		{25376, TpyeLcFloat_H},
		{25377, TpyeLcFloat_L},
		{25378, TpyeLcFloat_H},
		{25379, TpyeLcFloat_L},
		{25380, TpyeLcFloat_H},
		{25381, TpyeLcFloat_L},
		{25382, TpyeLcFloat_H},
		{25383, TpyeLcFloat_L},
};
const TableAddressStruct meterTableInputAddr[] =
	{
		{25306, 25371},
};

const TableAddressStruct sydyTableHoldAddr[] =
	{
		{33000, 33007},
};

// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st sydyInputIsNotU16Regs[] =
	{
		{26000, TpyeLcFloat_H},
		{26001, TpyeLcFloat_L},
		{26002, TpyeLcFloat_H},
		{26003, TpyeLcFloat_L},
		{26004, TpyeLcFloat_H},
		{26005, TpyeLcFloat_L},
		{26006, TpyeLcFloat_H},
		{26007, TpyeLcFloat_L},
		{26008, TpyeLcFloat_H},
		{26009, TpyeLcFloat_L},
		{26010, TpyeLcFloat_H},
		{26011, TpyeLcFloat_L},
		{26012, TpyeLcFloat_H},
		{26013, TpyeLcFloat_L},
		{26014, TpyeLcFloat_H},
		{26015, TpyeLcFloat_L},
		{26016, TpyeLcFloat_H},
		{26017, TpyeLcFloat_L},

		{26018, TpyeLcFloat_H},
		{26019, TpyeLcFloat_L},
		{26020, TpyeLcFloat_H},
		{26021, TpyeLcFloat_L},
		{26022, TpyeLcFloat_H},
		{26023, TpyeLcFloat_L},
		{26024, TpyeLcFloat_H},
		{26025, TpyeLcFloat_L},
		{26026, TpyeLcFloat_H},
		{26027, TpyeLcFloat_L},

		{26028, TpyeLcFloat_H},
		{26029, TpyeLcFloat_L},
		{26030, TpyeLcFloat_H},
		{26031, TpyeLcFloat_L},
		{26032, TpyeLcFloat_H},
		{26033, TpyeLcFloat_L},
		{26034, TpyeLcFloat_H},
		{26035, TpyeLcFloat_L},

};
const TableAddressStruct sydyTableInputAddr[] =
	{
		{26000, 26034},
		{26100, 26107},
};

// 点表中非16位无符号整型的点位作特殊处理
const reg_type_st auxInputIsNotU16Regs[] =
	{
		{25030, TpyeLcFloat_H},
		{25031, TpyeLcFloat_L},
		{25032, TpyeLcFloat_H},
		{25033, TpyeLcFloat_L},
		{25034, TpyeLcFloat_H},
		{25035, TpyeLcFloat_L},
		{25036, TpyeLcFloat_H},
		{25037, TpyeLcFloat_L},
		{25038, TpyeLcFloat_H},
		{25039, TpyeLcFloat_L},
		{25040, TpyeLcFloat_H},
		{25041, TpyeLcFloat_L},
		{25042, TpyeLcFloat_H},
		{25043, TpyeLcFloat_L},
		{25044, TpyeLcFloat_H},
		{25045, TpyeLcFloat_L},
		{25046, TpyeLcFloat_H},
		{25047, TpyeLcFloat_L},
		{25048, TpyeLcFloat_H},
		{25049, TpyeLcFloat_L},

		{25300, TpyeLcFloat_H},
		{25301, TpyeLcFloat_L},
		{25302, TpyeLcFloat_H},
		{25303, TpyeLcFloat_L},
		{25304, TpyeLcFloat_H},
		{25305, TpyeLcFloat_L},
		{25306, TpyeLcFloat_H},
		{25307, TpyeLcFloat_L},
		{25308, TpyeLcFloat_H},
		{25309, TpyeLcFloat_L},
		{25310, TpyeLcFloat_H},
		{25311, TpyeLcFloat_L},
		{25312, TpyeLcFloat_H},
		{25313, TpyeLcFloat_L},
		{25314, TpyeLcFloat_H},
		{25315, TpyeLcFloat_L},
		{25316, TpyeLcFloat_H},
		{25317, TpyeLcFloat_L},
		{25318, TpyeLcFloat_H},
		{25319, TpyeLcFloat_L},
		{25320, TpyeLcFloat_H},
		{25321, TpyeLcFloat_L},
		{25322, TpyeLcFloat_H},
		{25323, TpyeLcFloat_L},
		{25324, TpyeLcFloat_H},
		{25325, TpyeLcFloat_L},
		{25326, TpyeLcFloat_H},
		{25327, TpyeLcFloat_L},
		{25328, TpyeLcFloat_H},
		{25329, TpyeLcFloat_L},
		{25330, TpyeLcFloat_H},
		{25331, TpyeLcFloat_L},
		{25332, TpyeLcFloat_H},
		{25333, TpyeLcFloat_L},
		{25334, TpyeLcFloat_H},
		{25335, TpyeLcFloat_L},
		{25336, TpyeLcFloat_H},
		{25337, TpyeLcFloat_L},
		{25338, TpyeLcFloat_H},
		{25339, TpyeLcFloat_L},
		{25340, TpyeLcFloat_H},
		{25341, TpyeLcFloat_L},
		{25342, TpyeLcFloat_H},
		{25343, TpyeLcFloat_L},
		{25344, TpyeLcFloat_H},
		{25345, TpyeLcFloat_L},
		{25346, TpyeLcFloat_H},
		{25347, TpyeLcFloat_L},
		{25348, TpyeLcFloat_H},
		{25349, TpyeLcFloat_L},
		{25350, TpyeLcFloat_H},
		{25351, TpyeLcFloat_L},
		{25352, TpyeLcFloat_H},
		{25353, TpyeLcFloat_L},
		{25354, TpyeLcFloat_H},
		{25355, TpyeLcFloat_L},
		{25356, TpyeLcFloat_H},
		{25357, TpyeLcFloat_L},
		{25358, TpyeLcFloat_H},
		{25359, TpyeLcFloat_L},
		{25360, TpyeLcFloat_H},
		{25361, TpyeLcFloat_L},
		{25362, TpyeLcFloat_H},
		{25363, TpyeLcFloat_L},
		{25364, TpyeLcFloat_H},
		{25365, TpyeLcFloat_L},
		{25366, TpyeLcFloat_H},
		{25367, TpyeLcFloat_L},
		{25368, TpyeLcFloat_H},
		{25369, TpyeLcFloat_L},
		{25370, TpyeLcFloat_H},
		{25371, TpyeLcFloat_L},
		{25372, TpyeLcFloat_H},
		{25373, TpyeLcFloat_L},

		{25850, TpyeLcFloat_H},
		{25851, TpyeLcFloat_L},
		{25852, TpyeLcFloat_H},
		{25853, TpyeLcFloat_L},
		{25854, TpyeLcFloat_H},
		{25855, TpyeLcFloat_L},
		{25856, TpyeLcFloat_H},
		{25857, TpyeLcFloat_L},
		{25858, TpyeLcFloat_H},
		{25859, TpyeLcFloat_L},
		{25860, TpyeLcFloat_H},
		{25861, TpyeLcFloat_L},
		{25862, TpyeLcFloat_H},
		{25863, TpyeLcFloat_L},
		{25864, TpyeLcFloat_H},
		{25865, TpyeLcFloat_L},
		{25866, TpyeLcFloat_H},
		{25867, TpyeLcFloat_L},
		{25868, TpyeLcFloat_H},
		{25869, TpyeLcFloat_L},
		{25870, TpyeLcFloat_H},
		{25871, TpyeLcFloat_L},

		{27109, TpyeLcUnInt_H},
		{27110, TpyeLcUnInt_L},
		{27121, TpyeLcUnInt_H},
		{27122, TpyeLcUnInt_L},


		{27750, TpyeLcFloat_H},
		{27751, TpyeLcFloat_L},
		{27752, TpyeLcFloat_H},
		{27753, TpyeLcFloat_L},
		{27754, TpyeLcFloat_H},
		{27755, TpyeLcFloat_L},
		{27756, TpyeLcFloat_H},
		{27757, TpyeLcFloat_L},

		{27758, TpyeLcFloat_H},
		{27759, TpyeLcFloat_L},
		{27760, TpyeLcFloat_H},
		{27761, TpyeLcFloat_L},
		{27762, TpyeLcFloat_H},
		{27763, TpyeLcFloat_L},
		{27764, TpyeLcFloat_H},
		{27765, TpyeLcFloat_L},
		{27766, TpyeLcFloat_H},
		{27767, TpyeLcFloat_L},

		{27768, TpyeLcFloat_H},
		{27769, TpyeLcFloat_L},
		{27770, TpyeLcFloat_H},
		{27771, TpyeLcFloat_L},
		{27772, TpyeLcFloat_H},
		{27773, TpyeLcFloat_L},
		{27774, TpyeLcFloat_H},
		{27775, TpyeLcFloat_L},
		{27776, TpyeLcFloat_H},
		{27777, TpyeLcFloat_L},
		{27778, TpyeLcFloat_H},
		{27779, TpyeLcFloat_L},
		{27780, TpyeLcFloat_H},
		{27781, TpyeLcFloat_L},
		{27782, TpyeLcFloat_H},
		{27783, TpyeLcFloat_L},
		{27784, TpyeLcFloat_H},
		{27785, TpyeLcFloat_L},
		{27786, TpyeLcFloat_H},
		{27787, TpyeLcFloat_L},
		{27788, TpyeLcFloat_H},
		{27789, TpyeLcFloat_L},
		{27790, TpyeLcFloat_H},
		{27791, TpyeLcFloat_L},
		{27792, TpyeLcFloat_H},
		{27793, TpyeLcFloat_L},
		{27794, TpyeLcFloat_H},
		{27795, TpyeLcFloat_L},
		{27796, TpyeLcFloat_H},
		{27797, TpyeLcFloat_L},
		{27798, TpyeLcFloat_H},
		{27799, TpyeLcFloat_L},
		{27800, TpyeLcFloat_H},
		{27801, TpyeLcFloat_L},
		{27802, TpyeLcFloat_H},
		{27803, TpyeLcFloat_L},
		{27804, TpyeLcFloat_H},
		{27805, TpyeLcFloat_L},
		{27806, TpyeLcFloat_H},
		{27807, TpyeLcFloat_L},
		{27808, TpyeLcFloat_H},
		{27809, TpyeLcFloat_L},
		{27810, TpyeLcFloat_H},
		{27811, TpyeLcFloat_L},
		{27812, TpyeLcFloat_H},
		{27813, TpyeLcFloat_L},
		{27814, TpyeLcFloat_H},
		{27815, TpyeLcFloat_L},
		{27816, TpyeLcFloat_H},
		{27817, TpyeLcFloat_L},
		{27818, TpyeLcFloat_H},
		{27819, TpyeLcFloat_L},
};
const TableAddressStruct auxTableInputAddr[] =
	{
		{25030, 25049},//变压器
		{25850, 25863},//高压综合保护单元

		{27100, 27133},//UPS
		{27600, 27717},//测控遥信

		{27750, 27819},//测控遥测

};


//4个pcs机型
const TableAddressStruct faultTableInputAddr[] =
	{
		{107, 107},//系统 1
		{218, 220},//通信状态，与其他故障寄存器不一样，1是通信正常，0是通信异常
	    {2817, 2846}, //主1PCS 单机故障
		{3100, 3146}, //从1PCS 单机故障
		{3417, 3446}, //主2PCS 单机故障
		{3700, 3746},//从2PCS 单机故障

		{17066, 17072},//pcsGroup 1 组故障
		{17366, 17372},//pcsGroup 2 组故障
		{25969, 25969},//MV 综保保护总信号
		{27115, 27115},//MV UPS  故障类型
		{27600, 27604},//事故总,告警总,实时事故总,实时告警总,设备故障总


		{38039, 38039},//BMS 1 对外故障汇总
		{38039+1*200, 38039+1*200},//BMS 2 对外故障汇总
		{38039+2*200, 38039+2*200},//BMS 3 对外故障汇总
		{38039+3*200, 38039+3*200},//BMS 4 对外故障汇总
		{38039+4*200, 38039+4*200},//BMS 5 对外故障汇总
		{38039+5*200, 38039+5*200},//BMS 6 对外故障汇总
		{38039+6*200, 38039+6*200},//BMS 7 对外故障汇总
		{38039+7*200, 38039+7*200},//BMS 8 对外故障汇总
};

//2个pcs机型
// const TableAddressStruct faultTableInputAddr[] =
// 	{
// 		{107, 107},//系统 1
// 		{218, 220},//通信状态，与其他故障寄存器不一样，1是通信正常，0是通信异常
// 	    {2817, 2846}, //主1PCS 单机故障
// 		{3417, 3446}, //主2PCS 单机故障

// 		{17066, 17072},//pcsGroup 1 组故障
// 		{17366, 17372},//pcsGroup 2 组故障
// 		{25969, 25969},//MV 综保保护总信号
// 		{27115, 27115},//MV UPS  故障类型
// 		{27600, 27604},//事故总,告警总,实时事故总,实时告警总,设备故障总


// 		{38039, 38039},//BMS 1 对外故障汇总
// 		{38039+1*200, 38039+1*200},//BMS 2 对外故障汇总
// 		{38039+2*200, 38039+2*200},//BMS 3 对外故障汇总
// 		{38039+3*200, 38039+3*200},//BMS 4 对外故障汇总
// 		{38039+4*200, 38039+4*200},//BMS 5 对外故障汇总
// 		{38039+5*200, 38039+5*200},//BMS 6 对外故障汇总
// 		{38039+6*200, 38039+6*200},//BMS 7 对外故障汇总
// 		{38039+7*200, 38039+7*200},//BMS 8 对外故障汇总
// };
/* UK MV-EMS V0.24 register ranges for the MV history table. */
static const TableAddressStruct ukAuxTableInputAddr[] =
{
    {25030, 25057},//变压器
    {25850, 25903},//高压综合保护单元
    {25920, 25970},//高压综合保护单元
    {27100, 27133},//UPS
    {27600, 27611},//测控遥信
    {27619, 27626},//测控遥信
    {27631, 27650},//测控遥信
    {27655, 27655},//测控遥信
    {27661, 27663},//测控遥信
    {27668, 27713},//测控遥信
    {27718, 27729},//测控遥信
    {27750, 27811},//测控遥测
    {27816, 27831},//测控遥测
};

static const reg_type_st ukAuxInputIsNotU16Regs[] =
{
    {25030, TpyeLcFloat_H},
    {25031, TpyeLcFloat_L},
    {25032, TpyeLcFloat_H},
    {25033, TpyeLcFloat_L},
    {25034, TpyeLcFloat_H},
    {25035, TpyeLcFloat_L},
    {25050, TpyeLcFloat_H},
    {25051, TpyeLcFloat_L},
    {25052, TpyeLcFloat_H},
    {25053, TpyeLcFloat_L},
    {25054, TpyeLcFloat_H},
    {25055, TpyeLcFloat_L},
    {25056, TpyeLcFloat_H},
    {25057, TpyeLcFloat_L},
    {25850, TpyeLcFloat_H},
    {25851, TpyeLcFloat_L},
    {25852, TpyeLcFloat_H},
    {25853, TpyeLcFloat_L},
    {25854, TpyeLcFloat_H},
    {25855, TpyeLcFloat_L},
    {25856, TpyeLcFloat_H},
    {25857, TpyeLcFloat_L},
    {25858, TpyeLcFloat_H},
    {25859, TpyeLcFloat_L},
    {25860, TpyeLcFloat_H},
    {25861, TpyeLcFloat_L},
    {25862, TpyeLcFloat_H},
    {25863, TpyeLcFloat_L},
    {25864, TpyeLcFloat_H},
    {25865, TpyeLcFloat_L},
    {25866, TpyeLcFloat_H},
    {25867, TpyeLcFloat_L},
    {25868, TpyeLcFloat_H},
    {25869, TpyeLcFloat_L},
    {25870, TpyeLcFloat_H},
    {25871, TpyeLcFloat_L},
    {25872, TpyeLcFloat_H},
    {25873, TpyeLcFloat_L},
    {25874, TpyeLcFloat_H},
    {25875, TpyeLcFloat_L},
    {25876, TpyeLcFloat_H},
    {25877, TpyeLcFloat_L},
    {25878, TpyeLcFloat_H},
    {25879, TpyeLcFloat_L},
    {25880, TpyeLcFloat_H},
    {25881, TpyeLcFloat_L},
    {25882, TpyeLcFloat_H},
    {25883, TpyeLcFloat_L},
    {25884, TpyeLcFloat_H},
    {25885, TpyeLcFloat_L},
    {25886, TpyeLcFloat_H},
    {25887, TpyeLcFloat_L},
    {25888, TpyeLcFloat_H},
    {25889, TpyeLcFloat_L},
    {25890, TpyeLcFloat_H},
    {25891, TpyeLcFloat_L},
    {25892, TpyeLcFloat_H},
    {25893, TpyeLcFloat_L},
    {25894, TpyeLcFloat_H},
    {25895, TpyeLcFloat_L},
    {25896, TpyeLcFloat_H},
    {25897, TpyeLcFloat_L},
    {25898, TpyeLcFloat_H},
    {25899, TpyeLcFloat_L},
    {25900, TpyeLcFloat_H},
    {25901, TpyeLcFloat_L},
    {25902, TpyeLcFloat_H},
    {25903, TpyeLcFloat_L},
    {27750, TpyeLcFloat_H},
    {27751, TpyeLcFloat_L},
    {27752, TpyeLcFloat_H},
    {27753, TpyeLcFloat_L},
    {27754, TpyeLcFloat_H},
    {27755, TpyeLcFloat_L},
    {27756, TpyeLcFloat_H},
    {27757, TpyeLcFloat_L},
    {27758, TpyeLcFloat_H},
    {27759, TpyeLcFloat_L},
    {27760, TpyeLcFloat_H},
    {27761, TpyeLcFloat_L},
    {27762, TpyeLcFloat_H},
    {27763, TpyeLcFloat_L},
    {27764, TpyeLcFloat_H},
    {27765, TpyeLcFloat_L},
    {27766, TpyeLcFloat_H},
    {27767, TpyeLcFloat_L},
    {27768, TpyeLcFloat_H},
    {27769, TpyeLcFloat_L},
    {27770, TpyeLcFloat_H},
    {27771, TpyeLcFloat_L},
    {27772, TpyeLcFloat_H},
    {27773, TpyeLcFloat_L},
    {27774, TpyeLcFloat_H},
    {27775, TpyeLcFloat_L},
    {27776, TpyeLcFloat_H},
    {27777, TpyeLcFloat_L},
    {27778, TpyeLcFloat_H},
    {27779, TpyeLcFloat_L},
    {27780, TpyeLcFloat_H},
    {27781, TpyeLcFloat_L},
    {27782, TpyeLcFloat_H},
    {27783, TpyeLcFloat_L},
    {27784, TpyeLcFloat_H},
    {27785, TpyeLcFloat_L},
    {27786, TpyeLcFloat_H},
    {27787, TpyeLcFloat_L},
    {27788, TpyeLcFloat_H},
    {27789, TpyeLcFloat_L},
    {27790, TpyeLcFloat_H},
    {27791, TpyeLcFloat_L},
    {27792, TpyeLcFloat_H},
    {27793, TpyeLcFloat_L},
    {27794, TpyeLcFloat_H},
    {27795, TpyeLcFloat_L},
    {27796, TpyeLcFloat_H},
    {27797, TpyeLcFloat_L},
    {27798, TpyeLcFloat_H},
    {27799, TpyeLcFloat_L},
    {27800, TpyeLcFloat_H},
    {27801, TpyeLcFloat_L},
    {27802, TpyeLcFloat_H},
    {27803, TpyeLcFloat_L},
    {27804, TpyeLcFloat_H},
    {27805, TpyeLcFloat_L},
    {27806, TpyeLcFloat_H},
    {27807, TpyeLcFloat_L},
    {27808, TpyeLcFloat_H},
    {27809, TpyeLcFloat_L},
    {27810, TpyeLcFloat_H},
    {27811, TpyeLcFloat_L},
    {27816, TpyeLcFloat_H},
    {27817, TpyeLcFloat_L},
    {27818, TpyeLcFloat_H},
    {27819, TpyeLcFloat_L},
    {27820, TpyeLcFloat_H},
    {27821, TpyeLcFloat_L},
    {27822, TpyeLcFloat_H},
    {27823, TpyeLcFloat_L},
    {27824, TpyeLcFloat_H},
    {27825, TpyeLcFloat_L},
    {27826, TpyeLcFloat_H},
    {27827, TpyeLcFloat_L},
    {27828, TpyeLcFloat_H},
    {27829, TpyeLcFloat_L},
    {27830, TpyeLcFloat_H},
    {27831, TpyeLcFloat_L},
    {27109, TpyeLcUnInt_H},
    {27110, TpyeLcUnInt_L},
    {27121, TpyeLcUnInt_H},
    {27122, TpyeLcUnInt_L},
};


static const TableAddressStruct finlandMeterTableInputAddr[] =
{
    {25306, 25383},
};

static const TableAddressStruct netherlandsMeterTableInputAddr[] =
{
    {25306, 25371},
	{25400, 25457},
	{25600, 25657},
};
static const TableAddressStruct finlandAuxTableInputAddr[] =
{
    {25030, 25035},
    {25050, 25057},
    {25850, 25863},
    {25969, 25994},
    {27100, 27125},
    {27129, 27133},
    {27600, 27659},
    {27668, 27679},
    {27688, 27689},
    {27703, 27704},
    {27710, 27713},
    {27750, 27765},
    {27782, 27795},
    {27816, 27837},
};

static const reg_type_st finlandAuxInputIsNotU16Regs[] =
{
    {25030, TpyeLcFloat_H},
    {25031, TpyeLcFloat_L},
    {25032, TpyeLcFloat_H},
    {25033, TpyeLcFloat_L},
    {25034, TpyeLcFloat_H},
    {25035, TpyeLcFloat_L},
    {25050, TpyeLcFloat_H},
    {25051, TpyeLcFloat_L},
    {25052, TpyeLcFloat_H},
    {25053, TpyeLcFloat_L},
    {25054, TpyeLcFloat_H},
    {25055, TpyeLcFloat_L},
    {25056, TpyeLcFloat_H},
    {25057, TpyeLcFloat_L},
    {25850, TpyeLcFloat_H},
    {25851, TpyeLcFloat_L},
    {25852, TpyeLcFloat_H},
    {25853, TpyeLcFloat_L},
    {25854, TpyeLcFloat_H},
    {25855, TpyeLcFloat_L},
    {25856, TpyeLcFloat_H},
    {25857, TpyeLcFloat_L},
    {25858, TpyeLcFloat_H},
    {25859, TpyeLcFloat_L},
    {25860, TpyeLcFloat_H},
    {25861, TpyeLcFloat_L},
    {25862, TpyeLcFloat_H},
    {25863, TpyeLcFloat_L},
    {27109, TpyeLcUnInt_H},
    {27110, TpyeLcUnInt_L},
    {27121, TpyeLcUnInt_H},
    {27122, TpyeLcUnInt_L},
    {27750, TpyeLcFloat_H},
    {27751, TpyeLcFloat_L},
    {27752, TpyeLcFloat_H},
    {27753, TpyeLcFloat_L},
    {27754, TpyeLcFloat_H},
    {27755, TpyeLcFloat_L},
    {27756, TpyeLcFloat_H},
    {27757, TpyeLcFloat_L},
    {27758, TpyeLcFloat_H},
    {27759, TpyeLcFloat_L},
    {27760, TpyeLcFloat_H},
    {27761, TpyeLcFloat_L},
    {27762, TpyeLcFloat_H},
    {27763, TpyeLcFloat_L},
    {27764, TpyeLcFloat_H},
    {27765, TpyeLcFloat_L},
    {27782, TpyeLcFloat_H},
    {27783, TpyeLcFloat_L},
    {27784, TpyeLcFloat_H},
    {27785, TpyeLcFloat_L},
    {27786, TpyeLcFloat_H},
    {27787, TpyeLcFloat_L},
    {27788, TpyeLcFloat_H},
    {27789, TpyeLcFloat_L},
    {27790, TpyeLcFloat_H},
    {27791, TpyeLcFloat_L},
    {27792, TpyeLcFloat_H},
    {27793, TpyeLcFloat_L},
    {27794, TpyeLcFloat_H},
    {27795, TpyeLcFloat_L},
    {27816, TpyeLcFloat_H},
    {27817, TpyeLcFloat_L},
    {27818, TpyeLcFloat_H},
    {27819, TpyeLcFloat_L},
    {27820, TpyeLcFloat_H},
    {27821, TpyeLcFloat_L},
    {27822, TpyeLcFloat_H},
    {27823, TpyeLcFloat_L},
    {27824, TpyeLcFloat_H},
    {27825, TpyeLcFloat_L},
    {27826, TpyeLcFloat_H},
    {27827, TpyeLcFloat_L},
    {27828, TpyeLcFloat_H},
    {27829, TpyeLcFloat_L},
    {27830, TpyeLcFloat_H},
    {27831, TpyeLcFloat_L},
    {27832, TpyeLcFloat_H},
    {27833, TpyeLcFloat_L},
    {27834, TpyeLcFloat_H},
    {27835, TpyeLcFloat_L},
    {27836, TpyeLcFloat_H},
    {27837, TpyeLcFloat_L},
};
/* Netherlands MV-EMS V0.30, input register blocks stored in MV history. */
static const TableAddressStruct netherlandsAuxTableInputAddr[] =
{
    {25030, 25053},
    {25850, 25885},
    {27100, 27133},
    {27600, 27731},
    {27738, 27827},
};

static const reg_type_st netherlandsAuxInputIsNotU16Regs[] =
{
    {25030, TpyeLcFloat_H},
    {25031, TpyeLcFloat_L},
    {25032, TpyeLcFloat_H},
    {25033, TpyeLcFloat_L},
    {25034, TpyeLcFloat_H},
    {25035, TpyeLcFloat_L},
    {25050, TpyeLcFloat_H},
    {25051, TpyeLcFloat_L},
    {25052, TpyeLcFloat_H},
    {25053, TpyeLcFloat_L},
    {25850, TpyeLcFloat_H},
    {25851, TpyeLcFloat_L},
    {25852, TpyeLcFloat_H},
    {25853, TpyeLcFloat_L},
    {25854, TpyeLcFloat_H},
    {25855, TpyeLcFloat_L},
    {25856, TpyeLcFloat_H},
    {25857, TpyeLcFloat_L},
    {25858, TpyeLcFloat_H},
    {25859, TpyeLcFloat_L},
    {25860, TpyeLcFloat_H},
    {25861, TpyeLcFloat_L},
    {25862, TpyeLcFloat_H},
    {25863, TpyeLcFloat_L},
    {25864, TpyeLcFloat_H},
    {25865, TpyeLcFloat_L},
    {25866, TpyeLcFloat_H},
    {25867, TpyeLcFloat_L},
    {25868, TpyeLcFloat_H},
    {25869, TpyeLcFloat_L},
    {25870, TpyeLcFloat_H},
    {25871, TpyeLcFloat_L},
    {25874, TpyeLcFloat_H},
    {25875, TpyeLcFloat_L},
    {25876, TpyeLcFloat_H},
    {25877, TpyeLcFloat_L},
    {25878, TpyeLcFloat_H},
    {25879, TpyeLcFloat_L},
    {25880, TpyeLcFloat_H},
    {25881, TpyeLcFloat_L},
    {25882, TpyeLcFloat_H},
    {25883, TpyeLcFloat_L},
    {25884, TpyeLcFloat_H},
    {25885, TpyeLcFloat_L},
    {27109, TpyeLcUnInt_H},
    {27110, TpyeLcUnInt_L},
    {27121, TpyeLcUnInt_H},
    {27122, TpyeLcUnInt_L},
    {27738, TpyeLcFloat_H},
    {27739, TpyeLcFloat_L},
    {27740, TpyeLcFloat_H},
    {27741, TpyeLcFloat_L},
    {27742, TpyeLcFloat_H},
    {27743, TpyeLcFloat_L},
    {27744, TpyeLcFloat_H},
    {27745, TpyeLcFloat_L},
    {27746, TpyeLcFloat_H},
    {27747, TpyeLcFloat_L},
    {27748, TpyeLcFloat_H},
    {27749, TpyeLcFloat_L},
    {27750, TpyeLcFloat_H},
    {27751, TpyeLcFloat_L},
    {27752, TpyeLcFloat_H},
    {27753, TpyeLcFloat_L},
    {27754, TpyeLcFloat_H},
    {27755, TpyeLcFloat_L},
    {27756, TpyeLcFloat_H},
    {27757, TpyeLcFloat_L},
    {27758, TpyeLcFloat_H},
    {27759, TpyeLcFloat_L},
    {27760, TpyeLcFloat_H},
    {27761, TpyeLcFloat_L},
    {27762, TpyeLcFloat_H},
    {27763, TpyeLcFloat_L},
    {27764, TpyeLcFloat_H},
    {27765, TpyeLcFloat_L},
    {27766, TpyeLcFloat_H},
    {27767, TpyeLcFloat_L},
    {27768, TpyeLcFloat_H},
    {27769, TpyeLcFloat_L},
    {27770, TpyeLcFloat_H},
    {27771, TpyeLcFloat_L},
    {27772, TpyeLcFloat_H},
    {27773, TpyeLcFloat_L},
    {27774, TpyeLcFloat_H},
    {27775, TpyeLcFloat_L},
    {27776, TpyeLcFloat_H},
    {27777, TpyeLcFloat_L},
    {27778, TpyeLcFloat_H},
    {27779, TpyeLcFloat_L},
    {27780, TpyeLcFloat_H},
    {27781, TpyeLcFloat_L},
    {27782, TpyeLcFloat_H},
    {27783, TpyeLcFloat_L},
    {27784, TpyeLcFloat_H},
    {27785, TpyeLcFloat_L},
    {27786, TpyeLcFloat_H},
    {27787, TpyeLcFloat_L},
    {27788, TpyeLcFloat_H},
    {27789, TpyeLcFloat_L},
    {27790, TpyeLcFloat_H},
    {27791, TpyeLcFloat_L},
    {27792, TpyeLcFloat_H},
    {27793, TpyeLcFloat_L},
    {27794, TpyeLcFloat_H},
    {27795, TpyeLcFloat_L},
    {27796, TpyeLcFloat_H},
    {27797, TpyeLcFloat_L},
    {27798, TpyeLcFloat_H},
    {27799, TpyeLcFloat_L},
    {27800, TpyeLcFloat_H},
    {27801, TpyeLcFloat_L},
    {27802, TpyeLcFloat_H},
    {27803, TpyeLcFloat_L},
    {27804, TpyeLcFloat_H},
    {27805, TpyeLcFloat_L},
    {27806, TpyeLcFloat_H},
    {27807, TpyeLcFloat_L},
    {27808, TpyeLcFloat_H},
    {27809, TpyeLcFloat_L},
    {27810, TpyeLcFloat_H},
    {27811, TpyeLcFloat_L},
    {27824, TpyeLcFloat_H},
    {27825, TpyeLcFloat_L},
    {27826, TpyeLcFloat_H},
    {27827, TpyeLcFloat_L},
};

// 数据库指令字符串
char sqlstr[32768] = {0};
uint8_t power_flag=0;
#ifdef USE_DB

#include "history_columns.h"
#include "uk_history_columns.h"
#include "finland_history_columns.h"
#include "sweden_history_columns.h"
#include "italy_history_columns.h"
#include "netherlands_history_columns.h"

#define HISTORY_COLUMNS(entries) (entries), (sizeof(entries) / sizeof((entries)[0]))
#define HISTORY_COLUMN_SQL_SIZE 100

static int is_uk_history_project(int project_type)
{
	return project_type == MEASURE_UK_10MW || project_type == MEASURE_UK_5_5MW;
}

static int is_finland_history_project(int project_type)
{
	return project_type == MEASURE_FINLAND_KAN || project_type == MEASURE_FINLAND_KORK;
}

static int is_sweden_history_project(int project_type)
{
	return project_type == MEASURE_SWEDEN_13_8MW || project_type == MEASURE_SWEDEN_6_25MW;
}

static int is_italy_history_project(int project_type)
{
	return project_type == MEASURE_ITALY_10MW || project_type == MEASURE_ITALY_5_5MW;
}

static int is_netherlands_history_project(int project_type)
{
	return project_type == MEASURE_NETHERLANDS;
}

static const char *history_column_name(const HistoryColumn *columns, size_t count,
								  unsigned short address)
{
	for (size_t i = 0; i < count; i++)
	{
		if (columns[i].address == address)
			return columns[i].name;
	}
	return NULL;
}

static const char *pcs_model_history_name(unsigned short address, int single_pcs_master)
{
	if (single_pcs_master == 1)
	{
		const char *name = history_column_name(HISTORY_COLUMNS(singlePcsReservedColumns), address);
		if (name != NULL)
			return name;
	}
	return history_column_name(HISTORY_COLUMNS(pcsModelColumns), address);
}

static const char *uk_mv_history_name(unsigned short address, int project_type)
{
	if (project_type == MEASURE_UK_5_5MW)
	{
		const char *name = history_column_name(HISTORY_COLUMNS(ukMv5_5MwReservedColumns), address);
		if (name != NULL)
			return name;
	}
	return history_column_name(HISTORY_COLUMNS(ukMvColumns), address);
}

static const char *meter_history_name(unsigned short address, int project_type)
{
	if (is_finland_history_project(project_type))
		return history_column_name(HISTORY_COLUMNS(finlandMeterColumns), address);
	if(is_netherlands_history_project(project_type))
		return history_column_name(HISTORY_COLUMNS(netherlandsMeterColumns), address);
	if (is_italy_history_project(project_type)||is_uk_history_project(project_type) || is_sweden_history_project(project_type))
		return history_column_name(HISTORY_COLUMNS(commonMeterColumns), address);
	return NULL;
}

static const char *mv_history_name(unsigned short address, int project_type)
{
	if (is_finland_history_project(project_type))
	{
		if (project_type == MEASURE_FINLAND_KORK)
		{
			const char *name = history_column_name(HISTORY_COLUMNS(korkeamaaMvColumns), address);
			if (name != NULL)
				return name;
		}
		return history_column_name(HISTORY_COLUMNS(finlandMvColumns), address);
	}
	if (is_sweden_history_project(project_type))
	{
		if (project_type == MEASURE_SWEDEN_6_25MW)
		{
			const char *name = history_column_name(HISTORY_COLUMNS(sweden2PcsMvColumns), address);
			if (name != NULL)
				return name;
		}
		return history_column_name(HISTORY_COLUMNS(swedenMvColumns), address);
	}
	if (is_italy_history_project(project_type))
	{
		if (project_type == MEASURE_ITALY_5_5MW)
		{
			const char *name = history_column_name(HISTORY_COLUMNS(italy5_5MwMvColumns), address);
			if (name != NULL)
				return name;
		}
		return history_column_name(HISTORY_COLUMNS(italyMvColumns), address);
	}
	if (is_netherlands_history_project(project_type))
		return history_column_name(HISTORY_COLUMNS(netherlandsMvColumns), address);
	if (is_uk_history_project(project_type))
		return uk_mv_history_name(address, project_type);
	return NULL;
}

static void history_column_sql(char definition[HISTORY_COLUMN_SQL_SIZE],
							   const char *column_name, const char *legacy_prefix,
							   unsigned int legacy_address, const char *sql_type)
{
	if (column_name != NULL)
		snprintf(definition, HISTORY_COLUMN_SQL_SIZE, ",`%s` %s", column_name, sql_type);
	else
		snprintf(definition, HISTORY_COLUMN_SQL_SIZE, ",%s%u %s", legacy_prefix, legacy_address, sql_type);
}

/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
static void bms_CreateSqlstr(void)
{
	char sqlstrtemp[HISTORY_COLUMN_SQL_SIZE] = {0};
	int zone, type;
	// {
	zone = sizeof(bmsTableInputAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (uint16_t add = bmsTableInputAddr[z].start; add <= bmsTableInputAddr[z].end; add++)
		{
			type = TpyeXieUnShort;
			for (uint16_t i = 0; i < sizeof(bmsInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (bmsInputIsNotU16Regs[i].RegAdd == add)
				{
					type = bmsInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			const char *column_name = history_column_name(HISTORY_COLUMNS(bmsColumns), add);
			switch (type)
			{
			case TpyeXieShort:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "SMALLINT");
				break;
			case TpyeXieFloat_H:break;
			case TpyeXieFloat_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "FLOAT");
				break;
			case TpyeXieInt_H:break;
			case TpyeXieInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "INT");
				break;
			default:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "SMALLINT UNSIGNED");
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	// zone = sizeof(bmsTableHoldAddr) / sizeof(TableAddressStruct);
	// for (int z = 0; z < zone; z++)
	// {
	// 	for (uint16_t add = bmsTableHoldAddr[z].start; add < bmsTableHoldAddr[z].end; add++)
	// 	{
	// 		sprintf(sqlstrtemp, ",Hold%d SMALLINT UNSIGNED\0", add);
	// 		strcat(sqlstr, sqlstrtemp);
	// 	}
	// }

	// }
}
/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static void bms_InsertSqlstr(int num)
{
	char sqlstrtemp[200] = {0};
	int zone, type;
	u16_conv RegVal;
	u32_conv fRegVal;
	uint16_t offset = 200 * (num);//uint16_t offset = 100 * (num);
	zone = sizeof(bmsTableInputAddr) / sizeof(TableAddressStruct);
	if( power_flag==1)
	{
			return;
	}
	for (int z = 0; z < zone; z++)
	{
		for (uint16_t add = bmsTableInputAddr[z].start; add <= bmsTableInputAddr[z].end; add++)
		{
			type = TpyeXieUnShort;
			for (uint16_t i = 0; i < sizeof(bmsInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (bmsInputIsNotU16Regs[i].RegAdd == add)
				{
					type = bmsInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeXieShort:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeXieUnInt_H:
				break;
			case TpyeXieUnInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;
			case TpyeXieInt_H:
				break;
			case TpyeXieInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;				
			case TpyeXieFloat_H:
				break;
			case TpyeXieFloat_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	offset = 300 * (num);//offset = 300 * (num);
	// zone = sizeof(bmsTableHoldAddr) / sizeof(TableAddressStruct);
	// for (int z = 0; z < zone; z++)
	// {
	// 	for (uint16_t add = bmsTableHoldAddr[z].start; add < bmsTableHoldAddr[z].end; add++)
	// 	{
	// 		RegVal.D16 = GET_HOLD(add + offset);
	// 		sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
	// 		strcat(sqlstr, sqlstrtemp);
	// 	}
	// }
}

/**
 * @brief bms_Table(插入数据库)
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Insert_bms_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;
	uint16_t Index;
	int res1 = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	// 数据库更新操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "create table if not exists bms%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED\0");
	bms_CreateSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("Bank mysql_query creat failure!\n");
		return 1;
	}

	// bzero_all(sqlstr);
	// strcat(sqlstr, "START TRANSACTION;\0");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("START TRANSACTION failed!\n");

	// }
	int bmsNumIni = sys_cfg->bmsNum;
	for (int num = 0; num < bmsNumIni; num++)//修改了这个，bmsNumIni
	{
		int numtemp = num;
		if ((sys_cfg->singlePcsMaster) == 1)
		{
			/* 双bus时，单主机模式仅记录 BMS1、2、5、6 */
			if (bmsNumIni==8)
			{
				if(num == 2 || num == 3 || num == 6 || num == 7)
				{
					continue;
				}
				else if(num == 4 || num == 5)
				{
					numtemp = num - 2;
				}
			}
			else if(bmsNumIni==4)/* 单bus时，单主机模式仅记录 BMS1、3 */
			{
				if(num == 1 || num == 3)
				{
					continue;
				}
				else if(num == 2)
				{
					numtemp = 1;
				}
			}
		}
		bzero_all(sqlstr);
		sprintf(sqlstr, "insert into bms%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
				tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, numtemp);
		bms_InsertSqlstr(num);
		strcat(sqlstr, ");\0");
		if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
		{
		printf("sqlstr = %s\n", sqlstr);
		printf("mysql_query failure!\n");

		LOG_INFO("mysql_query failure!");
		LOG_INFO("mysql errno = %u", mysql_errno(pmysql));
		LOG_INFO("mysql error = %s", mysql_error(pmysql));

		res1 = 2;
		}
		else
		{
#ifdef ISDEBUG_
			printf("sqlstr = %s\n", sqlstr);
			LOG_INFO("LC_DATA:Insert_bms_Table = %s\n", sqlstr);
#endif // DEBUG ISDEBUG_

			// printf("mysql_query!\n");
		}
	}
	// bzero_all(sqlstr);
	// strcat(sqlstr, "COMMIT;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("COMMIT failed!\n");
	// }
	// usleep(100 * 1000);
	return res1;
}

/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
// static void rack_CreateSqlstr(void)
// {
// 	int  num;
// 	char sqlstrtemp[100] = {0};
// 	int zone, type;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	zone = sizeof(rackTableInputAddr) / sizeof(TableAddressStruct);
// 	for (int z = 0; z < zone; z++)
// 	{

// 		for (unsigned short add = rackTableInputAddr[z].start; add <= rackTableInputAddr[z].end; add++)
// 		{
// 			type = TpyeXieUnShort;
// 			for (uint16_t i = 0; i < sizeof(rackInputIsNotU16Regs) / sizeof(reg_type_st); i++)
// 			{
// 				if (rackInputIsNotU16Regs[i].RegAdd == add)
// 				{
// 					type = rackInputIsNotU16Regs[i].Type;
// 					break;
// 				}
// 			}

// 			bzero_all(sqlstrtemp);
// 			switch (type)
// 			{
// 			case TpyeXieShort:
// 				sprintf(sqlstrtemp, ",Input%d SMALLINT\0", add);
// 				break;
// 			default:
// 				sprintf(sqlstrtemp, ",Input%d SMALLINT UNSIGNED\0", add);
// 				break;
// 			}
// 			strcat(sqlstr, sqlstrtemp);
// 		}
// 	}
// }
// /**
//  * @brief 数据库插入指令
//  * @param[in] 无
//  * @return 无
//  */
// static void rack_InsertSqlstr(uint8_t bms_num, uint8_t Rack_id)
// {
// 	char sqlstrtemp[100] = {0};
// 	int zone, type;
// 	u16_conv RegVal;
// 	u32_conv fRegVal;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	zone = sizeof(rackTableInputAddr) / sizeof(TableAddressStruct);
// 	uint16_t offset = 3000 * (bms_num)+Rack_id*200;//修改了这个
// 	if( power_flag==1)
// 	{
// 		return;
// 	}
// 	for (int z = 0; z < zone; z++)
// 	{
// 		for (unsigned short add = rackTableInputAddr[z].start; add <= rackTableInputAddr[z].end; add++)
// 		{
// 			type = TpyeXieUnShort;
// 			for (unsigned short i = 0; i < sizeof(rackInputIsNotU16Regs) / sizeof(reg_type_st); i++)
// 			{
// 				if (rackInputIsNotU16Regs[i].RegAdd == add)
// 				{
// 					type = rackInputIsNotU16Regs[i].Type;
// 					break;
// 				}
// 			}
// 			bzero_all(sqlstrtemp);
// 			switch (type)
// 			{
// 			case TpyeXieShort:
// 				RegVal.D16 = GET_INPUT(add + offset);
// 				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
// 				break;
// 			case TpyeXieUnInt_H:

// 				break;
// 			case TpyeXieUnInt_L:
// 				fRegVal.D16[0] = GET_INPUT(add + offset);
// 				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
// 				sprintf(sqlstrtemp, ",%f\0", fRegVal.D32);
// 				break;
// 			case TpyeXieFloat_H:

// 				break;
// 			case TpyeXieFloat_L:
// 				fRegVal.D16[0] = GET_INPUT(add + offset);
// 				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
// 				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
// 				break;
// 			default:
// 				RegVal.D16 = GET_INPUT(add + offset);
// 				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
// 				break;
// 			}
// 			strcat(sqlstr, sqlstrtemp);
// 		}
// 	}
// }

// /**
//  * @brief rack_Table(插入数据库)
//  * @param[in] 无
//  * @return 返回结果 0 为 正常
//  */
// static int Insert_rack_Table(MYSQL *pmysql)
// {
// 	MYSQL_RES *my_res;
// 	MYSQL_ROW my_row;
// 	MYSQL_FIELD *my_field;
// 	char sqlstrtemp[100] = {0};
// 	int res, i;
// 	uint8_t bms_num;
// 	uint16_t Index;
// 	static int faildnum = 0;
// 	int res1 = 0;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	// 数据库更新操作
// 	bzero_all(sqlstr);
// 	sprintf(sqlstr, "create table if not exists rack%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
// 	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED,Rack SMALLINT UNSIGNED\0");
// 	rack_CreateSqlstr();
// 	strcat(sqlstr, ");\0");
// 	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
// 	{
// 		printf("sqlstr = %s\n", sqlstr);
// 		printf("rack mysql_query creat failure!\n");
// 		if (faildnum++ > 10)
// 		{
// 			faildnum = 0;
// 			bzero_all(sqlstr);
// 			sprintf(sqlstr, "drop table if exists rack%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
// 			mysql_query(pmysql, sqlstr);
// 		}
// 		return 1;
// 	}
// 	bzero_all(sqlstr);
// 	strcat(sqlstr, "START TRANSACTION;\0");
// 	if (mysql_query(pmysql, sqlstr))
// 	{
// 		printf("START TRANSACTION failed!\n");
// 	}
// 	for (bms_num = 0; (bms_num < sys_cfg->bmsNum) && (bms_num < MAX_BMS_NUM); bms_num++)//(bms_num = 0; (bms_num < sys_cfg->bmsNum) && (bms_num < MAX_BMS_NUM); bms_num++)
// 	{
// 		int NumIni = sys_cfg->bms_cluster[bms_num];
// 		for (int Rack_id = 0; Rack_id < NumIni; Rack_id++)
// 		{

// 			bzero_all(sqlstr);
// 			sprintf(sqlstr, "insert into rack%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d,%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
// 					tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, bms_num, Rack_id);
// 			rack_InsertSqlstr(bms_num, Rack_id);
// 			strcat(sqlstr, ");\0");
// 			if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
// 			{
// 				printf("sqlstr = %s\n", sqlstr);
// 				printf("mysql_query failure!\n");
// 				res1 = 2;
// 			}
// 			else
// 			{
// #ifdef ISDEBUG_
// 				printf("sqlstr = %s\n", sqlstr);
// 				LOG_INFO("LC_DATA:Insert_rack_Table = %s\n", sqlstr);
// #endif
// 				// printf("mysql_query!\n");
// 			}
// 		}
// 	}
// 	bzero_all(sqlstr);
// 	strcat(sqlstr, "COMMIT;");
// 	if (mysql_query(pmysql, sqlstr))
// 	{
// 		printf("COMMIT failed!\n");
// 	}
// 	// usleep(100 * 1000);
// 	return res1;
// }

// /**
//  * @brief 数据库创建指令
//  * @param[in] 无
//  * @return 无
//  */
// static void cell_temp_CreateSqlstr(void)
// {
// 	int  z;
// 	char sqlstrtemp[100] = {0};
// 	int zone, type;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	unsigned int len_ini = sys_cfg->bms_temp_num[0];
// 	zone = sizeof(cell_tempTableInputAddr) / sizeof(TableAddressStruct);
// 	for (int z = 0; z < zone; z++)
// 	{
// 		for (unsigned short add = cell_tempTableInputAddr[z].start; (add <= cell_tempTableInputAddr[z].end) && (add < cell_tempTableInputAddr[z].start + len_ini); add++)
// 		{
// 			bzero_all(sqlstrtemp);
// 			sprintf(sqlstrtemp, ",Input%d SMALLINT\0", add);
// 			strcat(sqlstr, sqlstrtemp);
// 		}
// 	}
// }
// /**
//  * @brief 数据库插入指令
//  * @param[in] 无
//  * @return 无
//  */
// static void cell_temp_InsertSqlstr(uint8_t bms_num, uint8_t Rack_id)
// {
// 	int z;
// 	char sqlstrtemp[100] = {0};
// 	int zone, type;
// 	u16_conv RegVal;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	unsigned int len_ini = sys_cfg->bms_temp_num[bms_num];
// 	zone = sizeof(cell_tempTableInputAddr) / sizeof(TableAddressStruct);
// 	if( power_flag==1)
// 	{
// 		return;
// 	}
// 	for (int z = 0; z < zone; z++)
// 	{
// 		for (unsigned short add = cell_tempTableInputAddr[z].start; (add <= cell_tempTableInputAddr[z].end) && (add < cell_tempTableInputAddr[z].start + len_ini); add++)
// 		{
// 			bzero_all(sqlstrtemp);
// 			RegVal.D16 = GET_R_INPUT(1, Rack_id * R_INPUT_SIZE + add);//修改了这里
// 			sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
// 			strcat(sqlstr, sqlstrtemp);
// 		}
// 	}
// }

// /**
//  * @brief cell_temp_Table(插入数据库)
//  * @param[in] 无
//  * @return 返回结果 0 为 正常
//  */
// static int Insert_cell_temp_Table(MYSQL *pmysql)
// {
// 	MYSQL_RES *my_res;
// 	MYSQL_ROW my_row;
// 	MYSQL_FIELD *my_field;
// 	char sqlstrtemp[100] = {0};
// 	int res, i;
// 	uint8_t bms_num;
// 	uint16_t Index;
// 	static int faildnum = 0;
// 	int res1 = 0;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	// 数据库更新操作
// 	bzero_all(sqlstr);
// 	sprintf(sqlstr, "create table if not exists cell_temp%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
// 	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED,Rack SMALLINT UNSIGNED\0");
// 	cell_temp_CreateSqlstr();
// 	strcat(sqlstr, ");\0");
// 	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
// 	{
// 		printf("sqlstr = %s\n", sqlstr);
// 		printf("cell_temp mysql_query creat failure!\n");
// 		if (faildnum++ > 10)
// 		{
// 			faildnum = 0;
// 			bzero_all(sqlstr);
// 			sprintf(sqlstr, "drop table if exists cell_temp%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
// 			mysql_query(pmysql, sqlstr);
// 		}
// 		return 1;
// 	}
// 	bzero_all(sqlstr);
// 	strcat(sqlstr, "START TRANSACTION;\0");
// 	if (mysql_query(pmysql, sqlstr))
// 	{
// 		printf("START TRANSACTION failed!\n");
// 	}
// 	for (bms_num = 0; (bms_num < sys_cfg->bmsNum) && (bms_num < MAX_BMS_NUM); bms_num++)
// 	{
// 		int NumIni = sys_cfg->bms_cluster[bms_num];
// 		for (int Rack_id = 0; Rack_id < NumIni; Rack_id++)
// 		{

// 			bzero_all(sqlstr);
// 			sprintf(sqlstr, "insert into cell_temp%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d,%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
// 					tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, bms_num, Rack_id);
// 			cell_temp_InsertSqlstr(bms_num, Rack_id);
// 			strcat(sqlstr, ");\0");
// 			if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
// 			{
// 				printf("sqlstr = %s\n", sqlstr);
// 				printf("mysql_query failure!\n");
// 				res1 = 2;
// 			}
// 			else
// 			{

// #ifdef ISDEBUG_
// 				printf("sqlstr = %s\n", sqlstr);
// 				LOG_INFO("LC_DATA:Insert_cell_temp_Table = %s\n", sqlstr);
// #endif
// 				// printf("mysql_query!\n");
// 			}
// 		}
// 	}
// 	bzero_all(sqlstr);
// 	strcat(sqlstr, "COMMIT;");
// 	if (mysql_query(pmysql, sqlstr))
// 	{
// 		printf("COMMIT failed!\n");
// 	}
// 	// usleep(100 * 1000);
// 	return res1;
// }

// /**
//  * @brief 数据库创建指令
//  * @param[in] 无
//  * @return 无
//  */
// static void cell_pole_CreateSqlstr(void)
// {
// 	int z;
// 	char sqlstrtemp[100] = {0};
// 	int zone, type;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	unsigned int len_ini = sys_cfg->bms_pole_num[0];
// 	zone = sizeof(cell_poleTableInputAddr) / sizeof(TableAddressStruct);
// 	for (int z = 0; z < zone; z++)
// 	{
// 		for (unsigned short add = cell_poleTableInputAddr[z].start; (add <= cell_poleTableInputAddr[z].end) && (add < cell_poleTableInputAddr[z].start + len_ini); add++)
// 		{
// 			bzero_all(sqlstrtemp);
// 			sprintf(sqlstrtemp, ",Input%d SMALLINT\0", add);
// 			strcat(sqlstr, sqlstrtemp);
// 		}
// 	}
// }
// /**
//  * @brief 数据库插入指令
//  * @param[in] 无
//  * @return 无
//  */
// static void cell_pole_InsertSqlstr(uint8_t bms_num, uint8_t Rack_id)
// {
// 	char sqlstrtemp[100] = {0};
// 	int zone, type;
// 	u16_conv RegVal;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	unsigned int len_ini = sys_cfg->bms_pole_num[bms_num];
// 	zone = sizeof(cell_poleTableInputAddr) / sizeof(TableAddressStruct);
// 	if( power_flag==1)
// 	{
// 		return;
// 	}
// 	for (int z = 0; z < zone; z++)
// 	{
// 		for (unsigned short add = cell_poleTableInputAddr[z].start; (add <= cell_poleTableInputAddr[z].end) && (add < cell_poleTableInputAddr[z].start + len_ini); add++)
// 		{
// 			bzero_all(sqlstrtemp);
// 			RegVal.D16 = GET_R_INPUT(1, Rack_id * R_INPUT_SIZE + add);//修改了这个
		
// 			sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
// 			strcat(sqlstr, sqlstrtemp);
// 		}
// 	}
// }

// /**
//  * @brief cell_pole_Table(插入数据库)
//  * @param[in] 无
//  * @return 返回结果 0 为 正常
//  */
// static int Insert_cell_pole_Table(MYSQL *pmysql)
// {
// 	MYSQL_RES *my_res;
// 	MYSQL_ROW my_row;
// 	MYSQL_FIELD *my_field;
// 	char sqlstrtemp[100] = {0};
// 	int res, i;
// 	uint8_t bms_num;
// 	uint16_t Index;
// 	static int faildnum = 0;
// 	int res1 = 0;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	// 数据库更新操作
// 	bzero_all(sqlstr);
// 	sprintf(sqlstr, "create table if not exists cell_pole%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
// 	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED,Rack SMALLINT UNSIGNED\0");
// 	cell_pole_CreateSqlstr();
// 	strcat(sqlstr, ");\0");
// 	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
// 	{
// 		printf("sqlstr = %s\n", sqlstr);
// 		printf("cell_pole mysql_query creat failure!\n");
// 		if (faildnum++ > 10)
// 		{
// 			faildnum = 0;
// 			bzero_all(sqlstr);
// 			sprintf(sqlstr, "drop table if exists cell_pole%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
// 			mysql_query(pmysql, sqlstr);
// 		}
// 		return 1;
// 	}
// 	bzero_all(sqlstr);
// 	strcat(sqlstr, "START TRANSACTION;\0");
// 	if (mysql_query(pmysql, sqlstr))
// 	{
// 		printf("START TRANSACTION failed!\n");
// 	}
// 	for (bms_num = 0; (bms_num < sys_cfg->bmsNum) && (bms_num < MAX_BMS_NUM); bms_num++)
// 	{
// 		int NumIni = sys_cfg->bms_cluster[bms_num];
// 		for (int Rack_id = 0; Rack_id < NumIni; Rack_id++)
// 		{

// 			bzero_all(sqlstr);
// 			sprintf(sqlstr, "insert into cell_pole%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d,%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
// 					tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, bms_num, Rack_id);
// 			cell_pole_InsertSqlstr(bms_num, Rack_id);
// 			strcat(sqlstr, ");\0");
// 			if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
// 			{
// 				printf("sqlstr = %s\n", sqlstr);
// 				printf("mysql_query failure!\n");
// 				res1 = 2;
// 			}
// 			else
// 			{
// #ifdef ISDEBUG_
// 				printf("sqlstr = %s\n", sqlstr);
// 				LOG_INFO("LC_DATA:Insert_cell_pole_Table = %s\n", sqlstr);
// #endif
// 				// printf("mysql_query!\n");
// 			}
// 		}
// 	}
// 	bzero_all(sqlstr);
// 	strcat(sqlstr, "COMMIT;");
// 	if (mysql_query(pmysql, sqlstr))
// 	{
// 		printf("COMMIT failed!\n");
// 	}
// 	// usleep(100 * 1000);
// 	return res1;
// }

/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
static void pcsModel_CreateSqlstr(void)
{
	int z;
	char sqlstrtemp[HISTORY_COLUMN_SQL_SIZE] = {0};
	int zone, type;
	sysPara *sys_cfg = SysConf_GetInfo();
	// unsigned char pcsModelNumIni = sys_cfg->pcsModelNum;
    uint16_t offset;
	uint16_t addtmp;
	//20261002 lj 添加2*PCS情况
	if(sys_cfg->singlePcsMaster == 1)
	{
		offset = 2400;
	}
	else
	{
		offset = 0;
	}
	zone = sizeof(pcsModelTableInputAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = pcsModelTableInputAddr[z].start; add <= pcsModelTableInputAddr[z].end; add++)
		{

			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(pcsModelInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (pcsModelInputIsNotU16Regs[i].RegAdd == add)
				{
					type = pcsModelInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			addtmp=offset+add;
			const char *column_name = pcs_model_history_name(add, sys_cfg->singlePcsMaster);
			switch (type)
			{
			case TpyeLcShort:
				history_column_sql(sqlstrtemp, column_name, "Input", addtmp, "SMALLINT");
				break;
			case TpyeLcUnInt_H:break;
			case TpyeLcUnInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", addtmp, "INT UNSIGNED");
				break;
			case TpyeLcInt_H:break;
			case TpyeLcInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", addtmp, "INT");
				break;	
			case TpyeLcFloat_H:break;
			case TpyeLcFloat_L:
				history_column_sql(sqlstrtemp, column_name, "Input", addtmp, "FLOAT");
				break;
			default:
				history_column_sql(sqlstrtemp, column_name, "Input", addtmp, "SMALLINT UNSIGNED");
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	zone = sizeof(pcsModelTableHoldAddr) / sizeof(TableAddressStruct);
	if(sys_cfg->singlePcsMaster == 1)
	{
		offset = 3000;
	}
	else
	{
		offset = 0;
	}
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = pcsModelTableHoldAddr[z].start; add <= pcsModelTableHoldAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(pcsModelHoldIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (pcsModelHoldIsNotU16Regs[i].RegAdd == add)
				{
					type = pcsModelHoldIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			addtmp=offset+add;
			const char *column_name = history_column_name(HISTORY_COLUMNS(pcsModelColumns), add);
			switch (type)
			{
			case TpyeLcShort:
				history_column_sql(sqlstrtemp, column_name, "Hold", addtmp, "SMALLINT");
				break;
			case TpyeLcUnInt_H:break;
			case TpyeLcUnInt_L:
				history_column_sql(sqlstrtemp, column_name, "Hold", addtmp, "INT UNSIGNED");
				break;
			case TpyeLcInt_H:break;
			case TpyeLcInt_L:
				history_column_sql(sqlstrtemp, column_name, "Hold", addtmp, "INT");
				break;	
			case TpyeLcFloat_H:break;
			case TpyeLcFloat_L:
				history_column_sql(sqlstrtemp, column_name, "Hold", addtmp, "FLOAT");
				break;
			default:
				history_column_sql(sqlstrtemp, column_name, "Hold", addtmp, "SMALLINT UNSIGNED");
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
}

/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
// static void cell_vol_CreateSqlstr(void)
// {
// 	int z;
// 	char sqlstrtemp[100] = {0};
// 	int zone, type;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	zone = sizeof(cell_volTableInputAddr) / sizeof(TableAddressStruct);
// 	unsigned int len_ini = sys_cfg->bms_vol_num[0];
// 	for (unsigned int z = 0; z < zone; z++)
// 	{
// 		for (unsigned short add = cell_volTableInputAddr[z].start; (add <= cell_volTableInputAddr[z].end) && (add < cell_volTableInputAddr[z].start + len_ini); add++)
// 		{
// 			bzero_all(sqlstrtemp);
// 			sprintf(sqlstrtemp, ",Input%d SMALLINT UNSIGNED\0", add);
// 			strcat(sqlstr, sqlstrtemp);
// 		}
// 	}
// }
// /**
//  * @brief 数据库插入指令
//  * @param[in] 无
//  * @return 无
//  */
// static void cell_vol_InsertSqlstr(uint8_t bms_num, uint8_t Rack_id)
// {

// 	char sqlstrtemp[100] = {0};
// 	int zone, type;
// 	u16_conv RegVal;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	zone = sizeof(cell_volTableInputAddr) / sizeof(TableAddressStruct);
// 	unsigned int len_ini = sys_cfg->bms_vol_num[bms_num];
// 	if( power_flag==1)
// 	{
// 		return;
// 	}
// 	for (unsigned int z = 0; z < zone; z++)
// 	{
// 		for (unsigned short add = cell_volTableInputAddr[z].start; (add <= cell_volTableInputAddr[z].end) && (add < cell_volTableInputAddr[z].start + len_ini); add++)
// 		{
// 			bzero_all(sqlstrtemp);
// 			RegVal.D16 = GET_R_INPUT(1, Rack_id * R_INPUT_SIZE + add);//修改了这里
// 			sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
// 			strcat(sqlstr, sqlstrtemp);
// 		}
// 	}
// }

// /**
//  * @brief cell_vol_Table(插入数据库)
//  * @param[in] 无
//  * @return 返回结果 0 为 正常
//  */
// static int Insert_cell_vol_Table(MYSQL *pmysql)
// {
// 	MYSQL_RES *my_res;
// 	MYSQL_ROW my_row;
// 	MYSQL_FIELD *my_field;
// 	char sqlstrtemp[100] = {0};
// 	int res, i;
// 	uint8_t bms_num;
// 	uint16_t Index;
// 	static int faildnum = 0;
// 	int res1 = 0;
// 	sysPara *sys_cfg = SysConf_GetInfo();
// 	// 数据库更新操作
// 	bzero_all(sqlstr);
// 	sprintf(sqlstr, "create table if not exists cell_vol%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
// 	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED UNSIGNED,Rack SMALLINT UNSIGNED UNSIGNED\0");
// 	cell_vol_CreateSqlstr();
// 	strcat(sqlstr, ");\0");
// 	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
// 	{
// 		printf("sqlstr = %s\n", sqlstr);
// 		printf("cell_vol mysql_query creat failure!\n");
// 		if (faildnum++ > 10)
// 		{
// 			faildnum = 0;
// 			bzero_all(sqlstr);
// 			sprintf(sqlstr, "drop table if exists cell_vol%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
// 			mysql_query(pmysql, sqlstr);
// 		}
// 		return 1;
// 	}
// 	bzero_all(sqlstr);
// 	strcat(sqlstr, "START TRANSACTION;\0");
// 	if (mysql_query(pmysql, sqlstr))
// 	{
// 		printf("START TRANSACTION failed!\n");
// 	}
// 	for (bms_num = 0; (bms_num < sys_cfg->bmsNum) && (bms_num < MAX_BMS_NUM); bms_num++)
// 	{
// 		int NumIni = sys_cfg->bms_cluster[bms_num];
// 		for (int Rack_id = 0; Rack_id < NumIni; Rack_id++)
// 		{

// 			bzero_all(sqlstr);
// 			sprintf(sqlstr, "insert into cell_vol%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d,%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
// 					tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, bms_num, Rack_id);
// 			cell_vol_InsertSqlstr(bms_num, Rack_id);
// 			strcat(sqlstr, ");\0");
// 			if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
// 			{
// 				printf("sqlstr = %s\n", sqlstr);
// 				printf("mysql_query failure!\n");
// 				res1 = 2;
// 			}
// 			else
// 			{
// #ifdef ISDEBUG_
// 				printf("sqlstr = %s\n", sqlstr);
// 				LOG_INFO("LC_DATA:Insert_cell_vol_Table = %s\n", sqlstr);
// #endif
// 				// printf("mysql_query!\n");
// 			}
// 		}
// 	}
// 	bzero_all(sqlstr);
// 	strcat(sqlstr, "COMMIT;");
// 	if (mysql_query(pmysql, sqlstr))
// 	{
// 		printf("COMMIT failed!\n");
// 	}
// 	// usleep(100 * 1000);
// 	return res1;
// }

/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static void pcsModel_InsertSqlstr(int num)
{
	char sqlstrtemp[100] = {0};
	int zone, type;
	u16_conv RegVal;
	u32_conv fRegVal;
	uint16_t offset ;
	sysPara *sys_cfg = SysConf_GetInfo();
	//20261002 lj 添加2*PCS情况
	if(sys_cfg->singlePcsMaster == 1)
	{
		offset = 600 * (num)+2400;
	}
	else
	{
		offset = 300 * (num);
	}
	zone = sizeof(pcsModelTableInputAddr) / sizeof(TableAddressStruct);
	if( power_flag==1)
	{
		return;
	}
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = pcsModelTableInputAddr[z].start; add <= pcsModelTableInputAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (int i = 0; i < sizeof(pcsModelInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (pcsModelInputIsNotU16Regs[i].RegAdd == add)
				{
					type = pcsModelInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeLcUnInt_H:

				break;
			case TpyeLcUnInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;

			case TpyeLcInt_H:

				break;
			case TpyeLcInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcFloat_H:

				break;
			case TpyeLcFloat_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	zone = sizeof(pcsModelTableHoldAddr) / sizeof(TableAddressStruct);
	if(sys_cfg->singlePcsMaster == 1)
	{
		offset = 600 * (num)+3000;
	}
	else
	{
		offset = 300 * (num);
	}
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = pcsModelTableHoldAddr[z].start; add <= pcsModelTableHoldAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(pcsModelHoldIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (pcsModelHoldIsNotU16Regs[i].RegAdd == add)
				{
					type = pcsModelHoldIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_HOLD(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeLcUnInt_H:

				break;
			case TpyeLcUnInt_L:
				fRegVal.D16[0] = GET_HOLD(add + offset);
				fRegVal.D16[1] = GET_HOLD(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;

			case TpyeLcInt_H:

				break;
			case TpyeLcInt_L:
				fRegVal.D16[0] = GET_HOLD(add + offset);
				fRegVal.D16[1] = GET_HOLD(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcFloat_H:

				break;
			case TpyeLcFloat_L:
				fRegVal.D16[0] = GET_HOLD(add + offset);
				fRegVal.D16[1] = GET_HOLD(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_HOLD(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
}

/**
 * @brief pcsModel_Table(插入数据库)
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Insert_pcsModel_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;
	uint16_t Index;
	int res1 = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	// 数据库更新操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "create table if not exists pcsmodel%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED\0");
	pcsModel_CreateSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("pcsmodel mysql_query creat failure!\n");
		return 1;
	}

	// bzero_all(sqlstr);
	// strcat(sqlstr, "START TRANSACTION;\0");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("START TRANSACTION failed!\n");

	// }
	int pcsModelNumIni = ((sys_cfg->singlePcsMaster) == 1) ? sys_cfg->pcsNum / 2 : sys_cfg->pcsNum;
	for (int num = 0; num < pcsModelNumIni; num++)
	{

		bzero_all(sqlstr);
		sprintf(sqlstr, "insert into pcsmodel%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
				tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, num);
		pcsModel_InsertSqlstr(num);
		strcat(sqlstr, ");\0");
		if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
		{
			printf("sqlstr = %s\n", sqlstr);
			printf("mysql_query failure!\n");
			res1 = 2;
		}
		else
		{
#ifdef ISDEBUG_
			printf("sqlstr = %s\n", sqlstr);
			LOG_INFO("LC_DATA:Insert_pcsModel_Table = %s\n", sqlstr);
#endif
			// printf("mysql_query!\n");
		}
	}
	// bzero_all(sqlstr);
	// strcat(sqlstr, "COMMIT;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("COMMIT failed!\n");
	// }
	// usleep(100 * 1000);
	return res1;
}

/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
static void pcsGroup_CreateSqlstr(void)
{
	char sqlstrtemp[HISTORY_COLUMN_SQL_SIZE] = {0};
	int zone, type;
	

	zone = sizeof(pcsGroupTableInputAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = pcsGroupTableInputAddr[z].start; add <= pcsGroupTableInputAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(pcsGroupInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (pcsGroupInputIsNotU16Regs[i].RegAdd == add)
				{
					type = pcsGroupInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			const char *column_name = history_column_name(HISTORY_COLUMNS(pcsGroupColumns), add);
			switch (type)
			{
			case TpyeLcShort:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "SMALLINT");
				break;
			case TpyeLcUnInt_H:break;
			case TpyeLcUnInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "INT UNSIGNED");
				break;
			case TpyeLcInt_H:break;
			case TpyeLcInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "INT");
				break;
			case TpyeLcFloat_H:break;
			case TpyeLcFloat_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "FLOAT");
				break;
			default:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "SMALLINT UNSIGNED");
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	zone = sizeof(pcsGroupTableHoldAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = pcsGroupTableHoldAddr[z].start; add <= pcsGroupTableHoldAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(pcsGroupHoldIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (pcsGroupHoldIsNotU16Regs[i].RegAdd == add)
				{
					type = pcsGroupHoldIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			const char *column_name = history_column_name(HISTORY_COLUMNS(pcsGroupColumns), add);
			switch (type)
			{
			case TpyeLcShort:
				history_column_sql(sqlstrtemp, column_name, "Hold", add, "SMALLINT");
				break;
			case TpyeLcUnInt_H:break;
			case TpyeLcUnInt_L:
				history_column_sql(sqlstrtemp, column_name, "Hold", add, "INT UNSIGNED");
				break;
			case TpyeLcInt_H:break;
			case TpyeLcInt_L:
				history_column_sql(sqlstrtemp, column_name, "Hold", add, "INT");
				break;
			case TpyeLcFloat_H:break;
			case TpyeLcFloat_L:
				history_column_sql(sqlstrtemp, column_name, "Hold", add, "FLOAT");
				break;
			default:
				history_column_sql(sqlstrtemp, column_name, "Hold", add, "SMALLINT UNSIGNED");
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
}
/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static void pcsGroup_InsertSqlstr(int num)
{
	char sqlstrtemp[100] = {0};
	int zone, type;
	u16_conv RegVal;
	u32_conv fRegVal;
	uint16_t offset = 300 * (num);
	zone = sizeof(pcsGroupTableInputAddr) / sizeof(TableAddressStruct);
	if( power_flag==1)
	{
		return;
	}
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = pcsGroupTableInputAddr[z].start; add <= pcsGroupTableInputAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(pcsGroupInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (pcsGroupInputIsNotU16Regs[i].RegAdd == add)
				{
					type = pcsGroupInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeLcUnInt_H:

				break;
			case TpyeLcUnInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;
			case TpyeLcInt_H:

				break;
			case TpyeLcInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcFloat_H:

				break;
			case TpyeLcFloat_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	zone = sizeof(pcsGroupTableHoldAddr) / sizeof(TableAddressStruct);
	for (unsigned short z = 0; z < zone; z++)
	{
		for (unsigned short add = pcsGroupTableHoldAddr[z].start; add <= pcsGroupTableHoldAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(pcsGroupHoldIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (pcsGroupHoldIsNotU16Regs[i].RegAdd == add)
				{
					type = pcsGroupHoldIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_HOLD(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeLcUnInt_H:

				break;
			case TpyeLcUnInt_L:
				fRegVal.D16[0] = GET_HOLD(add + offset);
				fRegVal.D16[1] = GET_HOLD(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;
			case TpyeLcInt_H:

				break;
			case TpyeLcInt_L:
				fRegVal.D16[0] = GET_HOLD(add + offset);
				fRegVal.D16[1] = GET_HOLD(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcFloat_H:

				break;
			case TpyeLcFloat_L:
				fRegVal.D16[0] = GET_HOLD(add + offset);
				fRegVal.D16[1] = GET_HOLD(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_HOLD(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
}

/**
 * @brief pcsGroup_Table(插入数据库)
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Insert_pcsGroup_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;
	uint16_t Index;
	int res1 = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	// 数据库更新操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "create table if not exists pcsgroup%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED\0");
	pcsGroup_CreateSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("pcsgroup mysql_query creat failure!\n");
		return 1;
	}
	// bzero_all(sqlstr);
	// strcat(sqlstr, "START TRANSACTION;\0");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("START TRANSACTION failed!\n");

	// }
	int pcsGroupNumIni = sys_cfg->sysNum;
	for (int num = 0; num < pcsGroupNumIni; num++)
	{

		bzero_all(sqlstr);
		sprintf(sqlstr, "insert into pcsgroup%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
				tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, num);
		pcsGroup_InsertSqlstr(num);
		strcat(sqlstr, ");\0");
		if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
		{
			printf("sqlstr = %s\n", sqlstr);
			printf("mysql_query failure!\n");
			res1 = 2;
		}
		else
		{
#ifdef ISDEBUG_
			printf("sqlstr = %s\n", sqlstr);
			LOG_INFO("LC_DATA:Insert_pcsGroup_Table = %s\n", sqlstr);
#endif
			// printf("mysql_query!\n");
		}
	}
	// bzero_all(sqlstr);
	// strcat(sqlstr, "COMMIT;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("COMMIT failed!\n");
	// }
	// usleep(100 * 1000);
	return res1;
}

/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
static void meter_CreateSqlstr(void)
{
	int z;
	char sqlstrtemp[HISTORY_COLUMN_SQL_SIZE] = {0};
	int zone, type;
	sysPara *sys_cfg = SysConf_GetInfo();
	unsigned char meterNumIni = 1;

	const TableAddressStruct *input_addr = NULL;
	if (is_finland_history_project(sys_cfg->projectType))
	{
		input_addr = finlandMeterTableInputAddr;
		zone = sizeof(finlandMeterTableInputAddr) / sizeof(TableAddressStruct);
	}
	else if (sys_cfg->projectType == MEASURE_NETHERLANDS)
	{
		input_addr = netherlandsMeterTableInputAddr;
		zone = sizeof(netherlandsMeterTableInputAddr) / sizeof(TableAddressStruct);
	}
	else
	{
		input_addr = meterTableInputAddr;
		zone = sizeof(meterTableInputAddr) / sizeof(TableAddressStruct);
	}
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = input_addr[z].start; add <= input_addr[z].end; add++)
		{

			// type = TpyeLcUnShort;
			// for (unsigned short i = 0; i < sizeof(meterInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			// {
			// 	if (meterInputIsNotU16Regs[i].RegAdd == add)
			// 	{
			// 		type = meterInputIsNotU16Regs[i].Type;
			// 		break;
			// 	}
			// }
			if ((add & 1) == 0)
				type = TpyeLcFloat_H;
			else
				type = TpyeLcFloat_L;
			bzero_all(sqlstrtemp);
			const char *column_name = meter_history_name(add, sys_cfg->projectType);
			switch (type)
			{
			case TpyeLcShort:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "SMALLINT");
				break;
			case TpyeLcUnInt_H:break;
			case TpyeLcUnInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "INT UNSIGNED");
				break;
			case TpyeLcInt_H:break;
			case TpyeLcInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "INT");
				break;
			case TpyeLcFloat_H:break;
			case TpyeLcFloat_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "FLOAT");
				break;
			default:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "SMALLINT UNSIGNED");
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
}
/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static void meter_InsertSqlstr(int num)
{
	char sqlstrtemp[100] = {0};
	int zone, type;
	u16_conv RegVal;
	u32_conv fRegVal;
	uint16_t offset = 50 * (num);
	sysPara *sys_cfg = SysConf_GetInfo();
	const TableAddressStruct *input_addr = NULL;
	if ((sys_cfg->projectType == MEASURE_FINLAND_KORK) || (sys_cfg->projectType == MEASURE_FINLAND_KAN))
	{
		input_addr = finlandMeterTableInputAddr;
		zone = sizeof(finlandMeterTableInputAddr) / sizeof(TableAddressStruct);
	}
	else if (sys_cfg->projectType == MEASURE_NETHERLANDS)
	{
		input_addr = netherlandsMeterTableInputAddr;
		zone = sizeof(netherlandsMeterTableInputAddr) / sizeof(TableAddressStruct);
	}
	else
	{
		input_addr = meterTableInputAddr;
		zone = sizeof(meterTableInputAddr) / sizeof(TableAddressStruct);
	}
	if( power_flag==1)
	{
		return;
	}
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = input_addr[z].start; add <= input_addr[z].end; add++)
		{
			// type = TpyeLcUnShort;
			// for (unsigned short i = 0; i < sizeof(meterInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			// {
			// 	if (meterInputIsNotU16Regs[i].RegAdd == add)
			// 	{
			// 		type = meterInputIsNotU16Regs[i].Type;
			// 		break;
			// 	}
			// }
			if ((add & 1) == 0)
				type = TpyeLcFloat_H;
			else
				type = TpyeLcFloat_L;

			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeLcUnInt_H:

				break;
			case TpyeLcUnInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;
			case TpyeLcInt_H:

				break;
			case TpyeLcInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcFloat_H:

				break;
			case TpyeLcFloat_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
}

/**
 * @brief meter_Table(插入数据库)
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Insert_meter_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;
	uint16_t Index;
	static int faildnum = 0;
	int res1 = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	// 数据库更新操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "create table if not exists meter%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED\0");
	meter_CreateSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("meter mysql_query creat failure!\n");
		if (!is_uk_history_project(sys_cfg->projectType) &&
			!is_finland_history_project(sys_cfg->projectType) &&
			!is_sweden_history_project(sys_cfg->projectType) &&
			!is_italy_history_project(sys_cfg->projectType) &&
			!is_netherlands_history_project(sys_cfg->projectType) && faildnum++ > 10)
		{
			faildnum = 0;
			bzero_all(sqlstr);
			sprintf(sqlstr, "drop table if exists meter%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
			mysql_query(pmysql, sqlstr);
		}
		return 1;
	}
	// bzero_all(sqlstr);
	// strcat(sqlstr, "START TRANSACTION;\0");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("START TRANSACTION failed!\n");

	// }
	int meterNumIni = 1;
	for (int num = 0; num < meterNumIni; num++)
	{

		bzero_all(sqlstr);
		sprintf(sqlstr, "insert into meter%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
				tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, num);
		meter_InsertSqlstr(num);
		strcat(sqlstr, ");\0");
		if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
		{
			printf("sqlstr = %s\n", sqlstr);
			printf("mysql_query failure!\n");
			res1 = 2;
		}
		else
		{
#ifdef ISDEBUG_
			printf("sqlstr = %s\n", sqlstr);
			LOG_INFO("LC_DATA:Insert_meter_Table = %s\n", sqlstr);
#endif
			// printf("mysql_query!\n");
		}
	}
	// bzero_all(sqlstr);
	// strcat(sqlstr, "COMMIT;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("COMMIT failed!\n");
	// }
	// usleep(100 * 1000);
	return res1;
}

/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
static void sydy_CreateSqlstr(void)
{
	int z;
	char sqlstrtemp[100] = {0};
	int zone, type;
	sysPara *sys_cfg = SysConf_GetInfo();
	unsigned char sydyNumIni = sys_cfg->sydyNum;

	zone = sizeof(sydyTableInputAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = sydyTableInputAddr[z].start; add <= sydyTableInputAddr[z].end; add++)
		{

			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(sydyInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (sydyInputIsNotU16Regs[i].RegAdd == add)
				{
					type = sydyInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				sprintf(sqlstrtemp, ",Input%d SMALLINT\0", add);
				break;
			case TpyeLcUnInt_H:
			case TpyeLcUnInt_L:
				sprintf(sqlstrtemp, ",Input%d INT UNSIGNED\0", add);
				break;
			case TpyeLcInt_H:
			case TpyeLcInt_L:
				sprintf(sqlstrtemp, ",Input%d INT\0", add);
				break;
			case TpyeLcFloat_H:
			case TpyeLcFloat_L:
				sprintf(sqlstrtemp, ",Input%d FLOAT\0", add);
				break;
			default:
				sprintf(sqlstrtemp, ",Input%d SMALLINT UNSIGNED\0", add);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	zone = sizeof(sydyTableHoldAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = sydyTableHoldAddr[z].start; add < sydyTableHoldAddr[z].end; add++)
		{
			sprintf(sqlstrtemp, ",Hold%d SMALLINT UNSIGNED\0", add);
			strcat(sqlstr, sqlstrtemp);
		}
	}
}
/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static void sydy_InsertSqlstr(int num)
{
	char sqlstrtemp[100] = {0};
	int zone, type;
	u16_conv RegVal;
	u32_conv fRegVal;
	sysPara *sys_cfg = SysConf_GetInfo();
	unsigned short offset = 200 * (num);
	zone = sizeof(sydyTableInputAddr) / sizeof(TableAddressStruct);
	if( power_flag==1)
	{
		return;
	}
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = sydyTableInputAddr[z].start; add <= sydyTableInputAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(sydyInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (sydyInputIsNotU16Regs[i].RegAdd == add)
				{
					type = sydyInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeLcUnInt_H:
				fRegVal.D32 = 0;
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;
			case TpyeLcUnInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;
			case TpyeLcInt_H:
				fRegVal.DS32 = 0;
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcFloat_H:
				fRegVal.D32 = 0;
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;
			case TpyeLcFloat_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	offset = 100 * (num);
	zone = sizeof(sydyTableHoldAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = sydyTableHoldAddr[z].start; add < sydyTableHoldAddr[z].end; add++)
		{
			RegVal.D16 = GET_HOLD(add + offset);
			sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
			strcat(sqlstr, sqlstrtemp);
		}
	}
}

/**
 * @brief sydy_Table(插入数据库)
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Insert_sydy_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;
	uint16_t Index;
	static int faildnum = 0;
	int res1 = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	// 数据库更新操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "create table if not exists sydy%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED\0");
	sydy_CreateSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("sydy mysql_query creat failure!\n");
		if (faildnum++ > 10)
		{
			faildnum = 0;
			bzero_all(sqlstr);
			sprintf(sqlstr, "drop table if exists sydy%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
			mysql_query(pmysql, sqlstr);
		}
		return 1;
	}
	// bzero_all(sqlstr);
	// strcat(sqlstr, "START TRANSACTION;\0");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("START TRANSACTION failed!\n");

	// }

	int sydyNumIni = sys_cfg->sydyNum;
	for (int num = 0; num < sydyNumIni; num++)
	{

		bzero_all(sqlstr);
		sprintf(sqlstr, "insert into sydy%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
				tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec, num);
		sydy_InsertSqlstr(num);
		strcat(sqlstr, ");\0");
		if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
		{
			printf("sqlstr = %s\n", sqlstr);
			printf("mysql_query failure!\n");
			res1 = 2;
		}
		else
		{
#ifdef ISDEBUG_
			printf("sqlstr = %s\n", sqlstr);
			LOG_INFO("LC_DATA:Insert_sydy_Table = %s\n", sqlstr);
#endif
			// printf("mysql_query!\n");
		}
	}
	// bzero_all(sqlstr);
	// strcat(sqlstr, "COMMIT;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("COMMIT failed!\n");
	// }
	// usleep(100 * 1000);
	return res1;
}

/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
static void mv_CreateSqlstr(void)
{
	char sqlstrtemp[HISTORY_COLUMN_SQL_SIZE] = {0};
	int zone, type;
	sysPara *sys_cfg = SysConf_GetInfo();
	
	
	const TableAddressStruct *input_addr = NULL;
	const reg_type_st *input_type = NULL;
	int type_count;

	if (is_finland_history_project(sys_cfg->projectType))
	{
		input_addr = finlandAuxTableInputAddr;
		input_type = finlandAuxInputIsNotU16Regs;
		type_count = sizeof(finlandAuxInputIsNotU16Regs) / sizeof(reg_type_st);
		zone = sizeof(finlandAuxTableInputAddr) / sizeof(TableAddressStruct);
	}
	else if ((sys_cfg->projectType == MEASURE_UK_10MW)||(sys_cfg->projectType == MEASURE_UK_5_5MW))
	{
		input_addr = ukAuxTableInputAddr;
		input_type = ukAuxInputIsNotU16Regs;
		type_count = sizeof(ukAuxInputIsNotU16Regs) / sizeof(reg_type_st);
		zone = sizeof(ukAuxTableInputAddr) / sizeof(TableAddressStruct);
	}
	else if (is_netherlands_history_project(sys_cfg->projectType))
	{
		input_addr = netherlandsAuxTableInputAddr;
		input_type = netherlandsAuxInputIsNotU16Regs;
		type_count = sizeof(netherlandsAuxInputIsNotU16Regs) / sizeof(reg_type_st);
		zone = sizeof(netherlandsAuxTableInputAddr) / sizeof(TableAddressStruct);
	}
	else
	{
		input_addr = auxTableInputAddr;
		input_type = auxInputIsNotU16Regs;
		type_count = sizeof(auxInputIsNotU16Regs) / sizeof(reg_type_st);
		zone = sizeof(auxTableInputAddr) / sizeof(TableAddressStruct);
	}
	
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = input_addr[z].start; add <= input_addr[z].end; add++)
		{

			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < type_count; i++)
			{
				if (input_type[i].RegAdd == add)
				{
					type = input_type[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			const char *column_name = mv_history_name(add, sys_cfg->projectType);
			switch (type)
			{
			case TpyeLcShort:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "SMALLINT");
				break;
			case TpyeLcUnInt_H:break;
			case TpyeLcUnInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "INT UNSIGNED");
				break;
			case TpyeLcInt_H:break;
			case TpyeLcInt_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "INT");
				break;
			case TpyeLcFloat_H:break;
			case TpyeLcFloat_L:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "FLOAT");
				break;
			default:
				history_column_sql(sqlstrtemp, column_name, "Input", add, "SMALLINT UNSIGNED");
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	
}
/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static void mv_InsertSqlstr(void)
{
	int z;
	char sqlstrtemp[100] = {0};
	int zone, type;
	u16_conv RegVal;
	u32_conv fRegVal;
	sysPara *sys_cfg = SysConf_GetInfo();
	const TableAddressStruct *input_addr = NULL;
	const reg_type_st *input_type = NULL;
	int type_count;
	unsigned short offset = 0;
	if ((sys_cfg->projectType == MEASURE_FINLAND_KORK) || (sys_cfg->projectType == MEASURE_FINLAND_KAN))
	{
		input_addr = finlandAuxTableInputAddr;
		input_type = finlandAuxInputIsNotU16Regs;
		type_count = sizeof(finlandAuxInputIsNotU16Regs) / sizeof(reg_type_st);
		zone = sizeof(finlandAuxTableInputAddr) / sizeof(TableAddressStruct);
	}
	else if ((sys_cfg->projectType == MEASURE_UK_10MW)||(sys_cfg->projectType == MEASURE_UK_5_5MW))
	{
		input_addr = ukAuxTableInputAddr;
		input_type = ukAuxInputIsNotU16Regs;
		type_count = sizeof(ukAuxInputIsNotU16Regs) / sizeof(reg_type_st);
		zone = sizeof(ukAuxTableInputAddr) / sizeof(TableAddressStruct);
	}
	else if (is_netherlands_history_project(sys_cfg->projectType))
	{
		input_addr = netherlandsAuxTableInputAddr;
		input_type = netherlandsAuxInputIsNotU16Regs;
		type_count = sizeof(netherlandsAuxInputIsNotU16Regs) / sizeof(reg_type_st);
		zone = sizeof(netherlandsAuxTableInputAddr) / sizeof(TableAddressStruct);
	}
	else
	{
		input_addr = auxTableInputAddr;
		input_type = auxInputIsNotU16Regs;
		type_count = sizeof(auxInputIsNotU16Regs) / sizeof(reg_type_st);
		zone = sizeof(auxTableInputAddr) / sizeof(TableAddressStruct);
	}
	
	if( power_flag==1)
	{
		return;
	}	
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = input_addr[z].start; add <= input_addr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < type_count; i++)
			{
				if (input_type[i].RegAdd == add)
				{
					type = input_type[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_INPUT(add);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeLcUnInt_H:

				break;
			case TpyeLcUnInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%u\0", (unsigned int)fRegVal.D32);
				break;
			case TpyeLcFloat_H:

				break;
			case TpyeLcInt_H:

				break;
			case TpyeLcInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcFloat_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_INPUT(add);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	
}

/**
 * @brief aux_Table(插入数据库)
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Insert_mv_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;
	int num =0;
	uint16_t Index;
	static int faildnum = 0;
	int res1 = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	// 数据库更新操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "create table if not exists mv%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,Num SMALLINT UNSIGNED\0");
	mv_CreateSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("mv mysql_query creat failure!\n");
		if (!is_uk_history_project(sys_cfg->projectType) &&
			!is_finland_history_project(sys_cfg->projectType) &&
			!is_sweden_history_project(sys_cfg->projectType) &&
			!is_italy_history_project(sys_cfg->projectType) &&
			!is_netherlands_history_project(sys_cfg->projectType) && faildnum++ > 10)
		{
			faildnum = 0;
			bzero_all(sqlstr);
			sprintf(sqlstr, "drop table if exists mv%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
			mysql_query(pmysql, sqlstr);
		}
		return 1;
	}
	// sprintf(sqlstr, "START TRANSACTION;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("START TRANSACTION failed!\n");

	// }

	bzero_all(sqlstr);
	sprintf(sqlstr, "insert into mv%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d',%d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
			tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec,num);
	mv_InsertSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("mysql_query failure!\n");
		res1 = 2;
	}
	else
	{
#ifdef ISDEBUG_
		printf("sqlstr = %s\n", sqlstr);
		LOG_INFO("LC_DATA:Insert_aux_Table = %s\n", sqlstr);
#endif
		// printf("mysql_query!\n");
	}

	// bzero_all(sqlstr);
	// sprintf(sqlstr, "COMMIT;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("COMMIT failed!\n");
	// }
	// usleep(100 * 1000);
	return res1;
}


/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
static void system_CreateSqlstr(void)
{
	char sqlstrtemp[100] = {0};
	int zone, type;
	sysPara *sys_cfg = SysConf_GetInfo();
	zone = sizeof(emuTableInputAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = emuTableInputAddr[z].start; add <= emuTableInputAddr[z].end; add++)
		{

			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(emuInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (emuInputIsNotU16Regs[i].RegAdd == add)
				{
					type = emuInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				sprintf(sqlstrtemp, ",Input%d SMALLINT\0", add);
				break;
			case TpyeLcUnInt_H:break;
			case TpyeLcUnInt_L:
				sprintf(sqlstrtemp, ",Input%d INT UNSIGNED\0", add);
				break;
			case TpyeLcInt_H: break;
			case TpyeLcInt_L:
				sprintf(sqlstrtemp, ",Input%d INT\0", add);
				break;
			case TpyeLcFloat_H:break;
			case TpyeLcFloat_L:
				sprintf(sqlstrtemp, ",Input%d FLOAT\0", add);
				break;
			default:
				sprintf(sqlstrtemp, ",Input%d SMALLINT UNSIGNED\0", add);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	zone = sizeof(emuTableHoldAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = emuTableHoldAddr[z].start; add <= emuTableHoldAddr[z].end; add++)
		{
			sprintf(sqlstrtemp, ",Hold%d SMALLINT UNSIGNED\0", add);
			strcat(sqlstr, sqlstrtemp);
		}
	}
}
/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static void system_InsertSqlstr(void)
{
	int z;
	char sqlstrtemp[100] = {0};
	int zone, type;
	u16_conv RegVal;
	u32_conv fRegVal;
	sysPara *sys_cfg = SysConf_GetInfo();
	unsigned short offset = 0;
	zone = sizeof(emuTableInputAddr) / sizeof(TableAddressStruct);
		if( power_flag==1)
		{
			return;
		}
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = emuTableInputAddr[z].start; add <= emuTableInputAddr[z].end; add++)
		{
			type = TpyeLcUnShort;
			for (unsigned short i = 0; i < sizeof(emuInputIsNotU16Regs) / sizeof(reg_type_st); i++)
			{
				if (emuInputIsNotU16Regs[i].RegAdd == add)
				{
					type = emuInputIsNotU16Regs[i].Type;
					break;
				}
			}
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_INPUT(add);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			case TpyeLcUnInt_H:

				break;
			case TpyeLcUnInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.D32);
				break;
			case TpyeLcInt_H:

				break;
			case TpyeLcInt_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%d\0", fRegVal.DS32);
				break;
			case TpyeLcFloat_H:

				break;
			case TpyeLcFloat_L:
				fRegVal.D16[0] = GET_INPUT(add + offset);
				fRegVal.D16[1] = GET_INPUT(add - 1 + offset);
				sprintf(sqlstrtemp, ",%f\0", fRegVal.F32);
				break;
			default:
				RegVal.D16 = GET_INPUT(add);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	zone = sizeof(emuTableHoldAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		for (unsigned short add = emuTableHoldAddr[z].start; add <= emuTableHoldAddr[z].end; add++)
		{
			RegVal.D16 = GET_HOLD(add);
			sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
			strcat(sqlstr, sqlstrtemp);
		}
	}
}

/**
 * @brief emu_Table(插入数据库)
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Insert_system_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;
	uint16_t Index;
	static int faildnum = 0;
	int res1 = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	// 数据库更新操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "create table if not exists system%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT\0");
	system_CreateSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("system mysql_query creat failure!\n");
		if (faildnum++ > 10)
		{
			faildnum = 0;
			bzero_all(sqlstr);
			sprintf(sqlstr, "drop table if exists system%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
			mysql_query(pmysql, sqlstr);
		}
		return 1;
	}
	// sprintf(sqlstr, "START TRANSACTION;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("START TRANSACTION failed!\n");

	// }

	bzero_all(sqlstr);
	sprintf(sqlstr, "insert into system%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d'\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
			tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec);
	system_InsertSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("mysql_query failure!\n");
		printf("mysql failure: %s\n",mysql_error(pmysql));
		res1 = 2;
	}
	else
	{
#ifdef ISDEBUG_
		printf("sqlstr = %s\n", sqlstr);
		LOG_INFO("LC_DATA:Insert_emu_Table = %s\n", sqlstr);
#endif
		// printf("mysql_query!\n");
	}

	// bzero_all(sqlstr);
	// sprintf(sqlstr, "COMMIT;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("COMMIT failed!\n");
	// }
	// usleep(100 * 1000);
	return res1;
}




/**
 * @brief 数据库创建指令
 * @param[in] 无
 * @return 无
 */
static void fault_CreateSqlstr(void)
{
	char sqlstrtemp[100] = {0};
	int zone, type, offset;
	sysPara *sys_cfg = SysConf_GetInfo();
	zone = sizeof(faultTableInputAddr) / sizeof(TableAddressStruct);
	for (int z = 0; z < zone; z++)
	{
		if(((sys_cfg->singlePcsMaster) == 1) && ((z >= 2) && (z <= 5)))
		{
			offset = 2400;
		}
		else
		{
			offset = 0;
		}
		for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
		{
			/* 单主机跳过PCS2和PCS4 */
			if (((sys_cfg->singlePcsMaster) == 1) && ((z == 3) || (z == 5)))
			{
				continue;
			}
			type = TpyeLcUnShort;

			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				sprintf(sqlstrtemp, ",Input%d SMALLINT\0", add + offset);
				break;
			case TpyeLcUnInt_H:break;
			case TpyeLcUnInt_L:
				sprintf(sqlstrtemp, ",Input%d INT UNSIGNED\0", add + offset);
				break;
			case TpyeLcInt_H:break;
			case TpyeLcInt_L:
				sprintf(sqlstrtemp, ",Input%d INT\0", add + offset);
				break;
			case TpyeLcFloat_H:break;
			case TpyeLcFloat_L:
				sprintf(sqlstrtemp, ",Input%d FLOAT\0", add + offset);
				break;
			default:
				sprintf(sqlstrtemp, ",Input%d SMALLINT UNSIGNED\0", add + offset);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
}

 		

uint16_t GetStatusWord(uint16_t add)
{
 	uint16_t Input218,Input219,Input220,Input228;
    uint16_t raw = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	if(218==add)
	{
		Input218 = GET_INPUT(add);
		Input228 = GET_INPUT(228);
		if ((sys_cfg->singlePcsMaster) == 1)
		{
			Input218 = (Input228|0xFFFC);
		}
		else
		{
			Input218 |= 0xFFF0;
		}
		return Input218;
	}
	else if (219==add)
	{
		Input219 = GET_INPUT(add);
		if (sys_cfg->projectType == MEASURE_NETHERLANDS)
        {
            Input219 |= 0xE0FF;
        }
        else
        {
            Input219 |= 0xF8FF;
        }
		return Input219;
	}
	else if (220==add)
	{
		Input220 = GET_INPUT(add);
		if ((sys_cfg->singlePcsMaster) == 1)
		{
			/* 双bus时，单主机模式仅记录 BMS1、2、5、6 */
			if (sys_cfg->bmsNum==8)
			{
                raw = (Input220 & 0x0003u) | ((Input220 & 0x0030u) >> 2);
                Input220 = raw|0xFFF0;
			}
			else if(sys_cfg->bmsNum==4)/* 单bus时，单主机模式仅记录 BMS1、3 */
			{
                raw = (Input220 & 0x0001u) | ((Input220 & 0x0004u) >> 1);
                Input220 = raw|0xFFFC;
			}
		}
        else
        {
            if (sys_cfg->bmsNum==8)
			{
				Input220 |= 0xFF00;
			}
			else if(sys_cfg->bmsNum==4)
			{
				Input220 |= 0xFFF0;
			}
            else if(sys_cfg->bmsNum==2)
			{
				Input220 |= 0xFFFC;
			}
        }
		return Input220;
	}
	return 0xFFFF;
}

/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static void fault_InsertSqlstr(void)
{
	int z, offset;
	char sqlstrtemp[100] = {0};
	int zone, type;
	u16_conv RegVal;
	u32_conv fRegVal;
	sysPara *sys_cfg = SysConf_GetInfo();
	zone = sizeof(faultTableInputAddr) / sizeof(TableAddressStruct);
	if( power_flag==1)
	{
		return;
	}
	z = 0;
	offset=0;
	for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
	{
			bzero_all(sqlstrtemp);
			RegVal.D16 =  GET_INPUT(add + offset);
			sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
			strcat(sqlstr, sqlstrtemp);
	}
	z = 1;
	offset=0;
	for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
	{
			bzero_all(sqlstrtemp);
			RegVal.D16 =  GetStatusWord(add + offset);
			sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
			strcat(sqlstr, sqlstrtemp);
	}
	for (int z = 2; z < zone-8; z++)
	{
		if(((sys_cfg->singlePcsMaster) == 1) && ((z >= 2) && (z <= 5)))
		{
			offset = 2400;
		}
		else
		{
			offset = 0;
		}
		for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
		{
			/* 单主机跳过PCS2和PCS4 */
			if (((sys_cfg->singlePcsMaster) == 1) && ((z == 3) || (z == 5)))
			{
				continue;
			}
			type = TpyeLcUnShort;
			bzero_all(sqlstrtemp);
			switch (type)
			{
			case TpyeLcShort:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.DS16);
				break;
			
			default:
				RegVal.D16 = GET_INPUT(add + offset);
				sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
				break;
			}
			strcat(sqlstr, sqlstrtemp);
		}
	}
	int itemp = 0;
	for (int i = 0; i < 8; i++)
	{
		if ((sys_cfg->singlePcsMaster) == 1)
		{
			/* 双bus时，单主机模式仅记录 BMS1、2、5、6 */
			if (sys_cfg->bmsNum==8)
			{
				if(i == 2 || i == 3 || i == 6 || i == 7)
				{
					continue;
				}
			}
			else if(sys_cfg->bmsNum==4)/* 单bus时，单主机模式仅记录 BMS1、3 */
			{
				if(i == 1 || i == 3)
				{
					continue;
				}
			}
		}
		for (unsigned short add = faultTableInputAddr[zone-8+i].start; add <= faultTableInputAddr[zone-8+i].end; add++)
		{
			bzero_all(sqlstrtemp);
			RegVal.D16 = GET_INPUT(add);
			sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
			strcat(sqlstr, sqlstrtemp);
		}
		itemp++;
	}
	for (int i = 0; (i < 8-itemp)&&(i < 8); i++)
	{
		bzero_all(sqlstrtemp);
		RegVal.D16 = 0;
		sprintf(sqlstrtemp, ",%d\0", RegVal.D16);
		strcat(sqlstr, sqlstrtemp);
	}
}

/**
 * @brief 数据库插入指令
 * @param[in] 无
 * @return 无
 */
static int fault_InsertSqlstrAll(void)
{
	int z, res, offset;
	unsigned short i;
	char sqlstrtemp[100] = {0};
	int zone, type;
	unsigned short faultVal[10];
	static unsigned short faultValOld[10];
	u16_conv RegVal;
	unsigned char flag;
	sysPara *sys_cfg = SysConf_GetInfo();
	zone = sizeof(faultTableInputAddr) / sizeof(TableAddressStruct);
	bzero_all(faultVal);
	z = 0;
	flag = 0;
	uint8_t pcsmodel_flag=0;
	uint8_t pcsgroup_flag=0;
	uint8_t system_flag=0;
	uint8_t MV_flag=0;
	uint8_t BMS_flag=0;

	static uint16_t Prev_Input_Val[65535] = {0};
	//system故障总
	if( power_flag==1)
		{
			return 0;
		}
	for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
	{
		RegVal.D16 = GET_INPUT(add);
					       
        if (RegVal.D16 != Prev_Input_Val[add]) /* 判断是否发生变化 */
        {
            system_flag = 1;                    // 变化标志
            Prev_Input_Val[add] = RegVal.D16; // 更新历史值
        }
		if (RegVal.D16 != 0)
		{
			flag = 1;
			//break;
		}
	}
	//通信状态类
	z=1;
	for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
	{
		RegVal.D16 = GetStatusWord(add);       
        if (RegVal.D16 != Prev_Input_Val[add]) /* 判断是否发生变化 */
        {
            system_flag = 1;                    // 变化标志
            Prev_Input_Val[add] = RegVal.D16; // 更新历史值
        }
		if (RegVal.D16 != 0xffff)
		{
			flag = 1;
			//break;
		}
	}
	WriteBit(faultVal[0], 0, flag);
	bzero_all(sqlstrtemp);
	sprintf(sqlstrtemp, ",%d\0", faultVal[0]);
	strcat(sqlstr, sqlstrtemp);
	//pcsmodel故障总
	for (z = 2, i = 0; z < 6; z++)
	{
		flag = 0;
		if(sys_cfg->singlePcsMaster == 1)
		{
			offset = 2400;
		}
		else
		{
			offset = 0;
		}
		/* 单主机跳过PCS2和PCS4 */
		if (((sys_cfg->singlePcsMaster) == 1) && ((z == 3) || (z == 5)))
		{
			continue;
		}
		for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
		{
			RegVal.D16 = GET_INPUT(add + offset);
			        /* 判断是否发生变化 */
        if (RegVal.D16 != Prev_Input_Val[add + offset])
        {
            pcsmodel_flag = 1;                    // 变化标志
            Prev_Input_Val[add + offset] = RegVal.D16; // 更新历史值
        }

			if (RegVal.D16 != 0)
			{
				flag = 1;
			}
		}
		WriteBit(faultVal[1], i, flag);
		i++;
	}
	bzero_all(sqlstrtemp);
	sprintf(sqlstrtemp, ",%d\0", faultVal[1]);
	strcat(sqlstr, sqlstrtemp);
   //pcsgroup故障总
	for (z = 6, i = 0; z < 8; z++, i++)
	{
		flag = 0;
		for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
		{
			RegVal.D16 = GET_INPUT(add);
						       
			if (RegVal.D16 != Prev_Input_Val[add]) /* 判断是否发生变化 */
			{
				pcsgroup_flag = 1;                    // 变化标志
				Prev_Input_Val[add] = RegVal.D16; // 更新历史值
			}
			if (RegVal.D16 != 0)
			{
				flag = 1;
				
			}
		}
		WriteBit(faultVal[2], i, flag);
	}
	bzero_all(sqlstrtemp);
	sprintf(sqlstrtemp, ",%d\0", faultVal[2]);
	strcat(sqlstr, sqlstrtemp);
//MV辅助系统故障总
	int bms_start = zone - 8;
	for (z = 8; z < bms_start; z++)
	{
		for (int add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
		{
			RegVal.D16 = GET_INPUT(add);
			if (RegVal.D16 != Prev_Input_Val[add]) /* 判断是否发生变化 */
			{
				MV_flag = 1;                    // 变化标志
				Prev_Input_Val[add] = RegVal.D16; // 更新历史值
			}
			if (RegVal.D16 != 0)
			{
				faultVal[3] = 1;
				// break;
			}
		}
		// if (faultVal[3] != 0)
		// {
		// 	break;
		// }
	}
	bzero_all(sqlstrtemp);
	sprintf(sqlstrtemp, ",%d\0", faultVal[3]);
	strcat(sqlstr, sqlstrtemp);
//8个BMS故障总
	// z = 14;
	for (i = 0, z = bms_start; i < 8; i++, z++)
	{
		flag = 0;
		for (unsigned short add = faultTableInputAddr[z].start; add <= faultTableInputAddr[z].end; add++)
		{
			RegVal.D16 = GET_INPUT(add);
		   if (RegVal.D16 != Prev_Input_Val[add]) /* 判断是否发生变化 */
			{
				BMS_flag = 1;                    // 变化标志
				Prev_Input_Val[add] = RegVal.D16; // 更新历史值
			}
			if (RegVal.D16 != 0)
			{
				flag = 1;
				//break;
			}
		}
		int itemp = i;
		if ((sys_cfg->singlePcsMaster) == 1)
		{
			/* 双bus时，单主机模式仅记录 BMS1、2、5、6 */
			if (sys_cfg->bmsNum==8)
			{
				if(i == 2 || i == 3 || i == 6 || i == 7)
				{
					continue;
				}
				else if(i == 4 || i == 5)
				{
					itemp = i - 2;
				}
			}
			else if(sys_cfg->bmsNum==4)/* 单bus时，单主机模式仅记录 BMS1、3 */
			{
				if(i == 1 || i == 3)
				{
					continue;
				}
				else if(i == 2)
				{
					itemp = 1;
				}
			}
		}
		WriteBit(faultVal[4], itemp, flag);
	}
	bzero_all(sqlstrtemp);
	sprintf(sqlstrtemp, ",%d\0", faultVal[4]);
	strcat(sqlstr, sqlstrtemp);

	// 比较两个数组
	if ((pcsmodel_flag == 1)||(pcsgroup_flag==1)||(system_flag==1)||(MV_flag==1)||(BMS_flag==1))
	{

		// 数组内容存在差异
		res = 1;
	 	pcsmodel_flag=0;
		pcsgroup_flag=0;
		system_flag=0;
		MV_flag=0;
		BMS_flag=0;
		
	}
	else
	{
		// 数组内容完全相同
		res = 0;
	}
	memcpy(faultValOld, faultVal, sizeof(faultVal));
	return res;
}

/**
 * @brief fault_Table(插入数据库)
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static int Insert_fault_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;
	uint16_t Index;
	static int faildnum = 0;
	int res1 = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	// 数据库更新操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "create table if not exists fault%04d%02d%02d (\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
	strcat(sqlstr, "id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,Time TEXT,system SMALLINT UNSIGNED,pcsmodel SMALLINT UNSIGNED,pcsgroup SMALLINT UNSIGNED,mv SMALLINT UNSIGNED,bms SMALLINT UNSIGNED\0");
	fault_CreateSqlstr();
	strcat(sqlstr, ");\0");
	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("fault mysql_query creat failure!\n");
		if (faildnum++ > 10)
		{
			faildnum = 0;
			bzero_all(sqlstr);
			sprintf(sqlstr, "drop table if exists fault%04d%02d%02d\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday);
			mysql_query(pmysql, sqlstr);
		}
		return 1;
	}
	// sprintf(sqlstr, "START TRANSACTION;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("START TRANSACTION failed!\n");

	// }

	bzero_all(sqlstr);
	sprintf(sqlstr, "insert into fault%04d%02d%02d values(null,'%04d-%02d-%02dT%02d:%02d:%02d'\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday,
			tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec);
	res = fault_InsertSqlstrAll();
	fault_InsertSqlstr();
	strcat(sqlstr, ");\0");
	if (1 == res)
	{
	
		if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
		{
			printf("sqlstr = %s\n", sqlstr);
			printf("mysql_query failure!\n");
			res1 = 2;
		}
		else
		{
#ifdef ISDEBUG_
			printf("sqlstr = %s\n", sqlstr);
			LOG_INFO("LC_DATA:Insert_fault_Table = %s\n", sqlstr);
#endif
			// printf("mysql_query!\n");
		}
	}
	// bzero_all(sqlstr);
	// sprintf(sqlstr, "COMMIT;");
	// if (mysql_query(pmysql, sqlstr)) {
	// 	printf("COMMIT failed!\n");
	// }
	// usleep(100 * 1000);
	return res1;
}

/**
 * @brief 删除过期表
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static void Del_Expire_Table(MYSQL *pmysql)
{
	MYSQL_RES *my_res;
	MYSQL_ROW my_row;
	MYSQL_FIELD *my_field;
	sysPara *sys_cfg = SysConf_GetInfo();
	char sqlstrtemp[100] = {0};
	int res, i;
	int rows;
	int cols;

	long long del_time;
	static char is_done = 0;
	// if((tm_m.tm_hour%10==1)&&(tm_m.tm_min%57==0)&&(is_done ==0))
	if (tm_m.tm_min % 20 == 0)
	{
		is_done = 1;

		bzero_all(sqlstrtemp);
		bzero_all(sqlstr);
		sprintf(sqlstr, "SELECT TABLE_NAME FROM information_schema.TABLES WHERE TABLE_SCHEMA = 'log_db' AND CREATE_TIME < DATE_SUB('%04d-%02d-%02d', INTERVAL %d DAY);\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, sys_cfg->dbHoldDays);

		// sprintf(sqlstr, "select * from Name_Table where DATE_SUB('%04d-%02d-%02d', INTERVAL %d DAY) > date(Time);\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, sys_cfg->dbHoldDays);
		printf("sqlstr = %s\n", sqlstr);
		res = mysql_query(pmysql, sqlstr);
		if (res != 0) {
    		return;   // 查询失败：不取结果集，直接返回
		}
		my_res = mysql_store_result(pmysql);
		if (my_res == NULL) {
			// 查询失败或无结果集：不能调用 num_rows / fetch_row / free_result
			printf("Del_Expire_Table: store_result NULL\n");
			return;
		}
		// cols = mysql_num_fields(my_res);
		rows = mysql_num_rows(my_res);
		// my_field = mysql_fetch_fields(my_res);
		printf("rows == %d\t", rows);
		if (rows > 0)
		{
			// for (i = 0; i < cols; i++)
			// {
			// 	printf("%s\t", my_field[i].name);
			// }
			printf("\n-------------------------------------\n");
			while (1) // 查看数据表所有信息
			{
				my_row = mysql_fetch_row(my_res);
				if (NULL == my_row)
					break;
				if (my_row[0] == NULL)
					printf("NULL\t");
				else
				{
					printf("%s\t", (char *)my_row[0]);
					bzero_all(sqlstr);
					sprintf(sqlstr, "drop table if exists %s\0", (char *)my_row[0]);
					// mysql_query(pmysql, sqlstr);
					if (mysql_query(pmysql, sqlstr))
					{
						fprintf(stderr, "Failed to delete %s: %s\n",
								my_row[0], mysql_error(pmysql));
						// 可选：记录失败表名到日志文件
					}
					printf("sqlstr = %s\n", sqlstr);
					usleep(100 * 1000);
				}
				printf("\n");
			}
			mysql_free_result(my_res);
			// usleep(300 * 1000);
			// bzero_all(sqlstr);
			// sprintf(sqlstr, "delete from Name_Table where DATE_SUB('%04d-%02d-%02d', INTERVAL %d DAY) > date(Time);\0", tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, sys_cfg->dbHoldDays);
			// res = mysql_query(pmysql, sqlstr);
		}
		else
		{
			mysql_free_result(my_res);
		}
		usleep(10 * 1000);
	}
	// else
	// {
	// 	is_done = 0;
	// }
}
/**
 * @brief 建库
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
static void Creat_Database(MYSQL *pmysql)
{
	char sqlstrtemp[100] = {0};
	int res, i;
	int res1 = 0;

	// 数据库新增操作
	bzero_all(sqlstr);
	sprintf(sqlstr, "CREATE DATABASE IF NOT EXISTS log_db;\0");

	if (mysql_query(pmysql, sqlstr) != 0) // 插入一条信息
	{
		printf("sqlstr = %s\n", sqlstr);
		printf("log_db mysql_query creat failure!\n");

		return;
	}
	else
	{
		// printf("mysql_query creat!\n");
	}
}

/**
 * @brief 处理数据存储到数据库
 * @param[in] 无
 * @return 返回结果 0 为 正常
 */
int Deal_database(void)
{
	int result;
	char *errmsg = NULL;
	int size = 0;
	MYSQL mysql;
	int res, i, len, Ram_id;
	int res1 = 1;
	char isBreak = 0;
	int64_t key, key2;
	int64_t keyfirst = 0;
	static int64_t key1 = 0;
	uint8_t bms_num = 0;
	static char flagread = 0;
	static unsigned int waittime = 0;
	sysPara *sys_cfg = SysConf_GetInfo();
	const int intime = 1000 * sys_cfg->dbSaveTime;
	if (mysql_init(&mysql) == NULL) // 初始化句柄mysql
	{
		printf("mysql_init failure!\n");
		return 1;
	}
	printf("mysql_init!\n");
	if (mysql_library_init(0, NULL, NULL) != 0) // 初始化mysql数据库
	{
		printf("mysql_library_init failure!\n");
		mysql_close(&mysql);                       // 补：释放连接句柄
		return 1;
	}
	else
	{
		printf("mysql_library_init!\n");
	}

	if (NULL == mysql_real_connect(&mysql,
								   "127.0.0.1",
								   "root",
								   "qwer1234",
								   NULL,
								   3306,
								   NULL,
								   0)) // 与mysql服务器建立连接
	{
		printf("mysql_real_connect failure!\n");
		mysql_close(&mysql);                       // 补：释放连接句柄
		mysql_library_end();
		return 1;
	}
	Creat_Database(&mysql);
	mysql_select_db(&mysql, "log_db");
	printf("mysql_real_connect!\n");
	printf("connect success!\n");
	if (mysql_set_character_set(&mysql, "utf8") != 0) // 设置中文字符集
	{
		printf("mysql_set_character_set failure!\n");
		mysql_close(&mysql);
		mysql_library_end();
		return 1;
	}
	printf("mysql_set_character_set!\n");
	while (1)
	{
		key = GetMSecsSinceEpoch();
		if (keyfirst == 0)
		{
			keyfirst = key;
		}
		else
		{
			keyfirst += intime;
			if (keyfirst < key)
			{
				flagread = 0;
			}
			else
			{
				flagread = 1;
			}
		}

		tm_m.tm_year = ttvalue[0];
		tm_m.tm_mon = ttvalue[1];
		tm_m.tm_mday = ttvalue[2];
		tm_m.tm_hour = ttvalue[3];
		tm_m.tm_min = ttvalue[4];
		tm_m.tm_sec = ttvalue[5];
		isBreak = 1;
		//////////////////////数据库读写///////////////////////////
		res1 = 1;
		bzero_all(sqlstr);
		strcat(sqlstr, "START TRANSACTION;\0");
		if (mysql_query(&mysql, sqlstr))
		{
			printf("START TRANSACTION failed!\n");
		}
		if (0 == Insert_system_Table(&mysql))
		{
			res1 = 0;
		}
		if (0 == Insert_pcsModel_Table(&mysql))
		{
			res1 = 0;
		}
		if (0 == Insert_pcsGroup_Table(&mysql))
		{
			res1 = 0;
		}
		if (0 == Insert_meter_Table(&mysql))
		{
			res1 = 0;
		}
		// if (0 == Insert_sydy_Table(&mysql))
		// {
		// 	res1 = 0;
		// }
		if (0 == Insert_mv_Table(&mysql))
		{
			res1 = 0;
		}
		if (0 == Insert_fault_Table(&mysql))
		{
			res1 = 0;
		}
		if (0 == Insert_bms_Table(&mysql))
		{
			res1 = 0;
		}
		bzero_all(sqlstr);
		sprintf(sqlstr, "COMMIT;");
		if (mysql_query(&mysql, sqlstr)) {
			printf("COMMIT failed!\n");
		}
		// if (0 == Insert_rack_Table(&mysql))
		// {
		// 	res1 = 0;
		// }
		// if (0 == Insert_cell_temp_Table(&mysql))
		// {
		// 	res1 = 0;
		// }
		// if (0 == Insert_cell_vol_Table(&mysql))
		// {
		// 	res1 = 0;
		// }
		// if (0 == Insert_cell_pole_Table(&mysql))
		// {
		// 	res1 = 0;
		// }

		Del_Expire_Table(&mysql);
		if (res1 == 1)
		{
			isBreak = 1;
			break;
		}
		else
		{
			isBreak = 0;
		}
		usleep(10 * 1000);
		waittime = 0;
		while (++waittime < (50 * sys_cfg->dbSaveTime))
		{
			usleep(20 * 1000);
			int64_t key2 = GetMSecsSinceEpoch() - key;
			int intimetmp = (flagread == 0 ? (intime - 1) : intime);
			if (key2 >= intimetmp)
			{
				break;
			}
		}
	}
	mysql_close(&mysql);
	mysql_library_end();
	printf("mysql_library_end()!\n");
	return 1;
}
#endif

void *power_monitor(void *arg)
{
    int current_state;

    int fd,ret,size=2048;
    char online,buf[2048] = {0}; 
    //创建一个netlink socket，协议类型为NETLINK_KOBJECT_UEVENT
    int s = socket(PF_NETLINK, SOCK_DGRAM, NETLINK_KOBJECT_UEVENT);
    if(s < 0)
        return NULL;
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, & size, sizeof(size));  //设置接收缓冲区大小
    struct sockaddr_nl  sockaddr; 
    sockaddr.nl_family = AF_NETLINK;   //必须设置为 AF_NETLINK 或者 PF_NETLINK
    sockaddr.nl_pid = getpid();           //唯一标识符，类似于网络编程中的端口号
    sockaddr.nl_groups = 1;             //组播掩码
    ret = bind(s, (struct sockaddr *)& sockaddr, sizeof(struct sockaddr_nl));  //绑定socket地址
    if(ret < 0)
    {
        close(s);
        return NULL;
    }
    fd = open(DEVPATH,O_RDONLY);  //打开供电状态文件
    if(fd < 0)    
    {
        close(s);
        LOG_INFO("供电检测文件打开失败");
        return NULL;
    }
    while (1)
    {
        recv(s, &buf, sizeof(buf), 0);        //接收uevent消息，实际应用中一般开一个线程用select或者poll、epoll监测可读事件
        if(!strcmp(buf, MSG))          //判断是否供电状态变化事件
        {
            lseek(fd, 0, SEEK_SET);
            read(fd,&online,1);       //读取供电状态文件
            LOG_INFO("power change,%c\n",online);
            if(online == '1')
			{
				LOG_INFO("power on\n"); //供电正常
				power_flag=0;
			}

            else if(online == '0')
            {
                LOG_INFO("power off\n"); //系统掉电
				power_flag=1;	
               // sync();           //同步缓冲区数据到磁盘
            }
        }


        usleep(500);
    }
    close(fd);
    close(s);
    return NULL;
}
/**
 * @brief 数据库操作任务任务
 * @param[in] void *arg
 * @return 返回结果 无
 */
void *db_task(void *arg)
{

	while (1)
	{
		// 延时等堆簇数据更新
		// sleep(30);
		sleep(1);
#ifdef USE_DB
	if( power_flag==1)
		{
			return NULL;
		}
		Deal_database();
#endif
	}
	return NULL;
}
