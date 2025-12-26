// #include "swarm_node.h"
// // mc_control_instance* mc_control_instance::instance = nullptr;


// static bool g_cruise_reached_target = false;
// Swarm_Node::Swarm_Node() :
// 	ModuleParams(nullptr),
// 	ScheduledWorkItem(MODULE_NAME, px4::wq_configurations::swarm_node)
// {
// }

// Swarm_Node::~Swarm_Node()
// {
// 	perf_free(_loop_perf);
// 	perf_free(_loop_interval_perf);
// }

// bool Swarm_Node::init()
// {
// 	// execute Run() on every sensor_accel publication
// 	//if (!_sensor_accel_sub.registerCallback()) {
// 	//	PX4_ERR("callback registration failed");
// 	//	return false;
// 	//}

// 	// alternatively, Run on fixed interval
// 	ScheduleOnInterval(20000_us); // 2000 us interval, 200 Hz rate

// 	return true;
// }

// bool Swarm_Node::takeoff()
// {
//     // 保持您代码中的高度 -40
// 	control_instance::getInstance()->Control_posxyz(begin_x, begin_y, begin_z - 40);
// 	return false;
// }

// bool Swarm_Node::arm_offboard()
// {
// 	return false;
// }

// bool Swarm_Node::swarm_node_init()
// {
// 	_vehicle_local_position_sub.copy(&_vehicle_local_position);

// 	_a01_sub.copy(&_target);
// 	_a02_sub.copy(&_start_flag);

// 	//        _target.lat= 47.3978161;
// 	//        _target.lon=8.5460368;
// 	//   PX4_INFO("_start_flag.start_swarm=%d",_start_flag.start_swarm);

// 	if ((_vehicle_local_position.xy_valid) && _start_flag.start_swarm)
// 	{
// 		vehicle_status_s _vehicle_status;
// 		if (_vehicle_status_sub.copy(&_vehicle_status))
// 		{
// 			vehicle_id = _vehicle_status.system_id;
// 			if (vehicle_id > 1)
// 			{
// 				_global_local_proj_ref.initReference(_vehicle_local_position.ref_lat, _vehicle_local_position.ref_lon, hrt_absolute_time());
// 				_global_local_proj_ref.project(_target.lat, _target.lon, target_x, target_y);
// 				float dist = sqrtf((_vehicle_local_position.x - target_x) * (_vehicle_local_position.x - target_x) + (_vehicle_local_position.y - target_y) * (_vehicle_local_position.y - target_y));

// 				//  mavlink_log_info(&_mavlink_log_pub, "与目标的距离:%f",_a02_dist_to_target.dist_to_target);
// 				if (dist < 200)
// 				{
// 					//   mavlink_log_info(&_mavlink_log_pub, "与目标的距离:%f",_a02_dist_to_target.dist_to_target);
// 					_vehicle_local_position_sub.copy(&_vehicle_local_position);
// 					begin_x = _vehicle_local_position.x;
// 					begin_y = _vehicle_local_position.y;
// 					begin_z = _vehicle_local_position.z;
// 					_global_local_proj_ref.initReference(_vehicle_local_position.ref_lat, _vehicle_local_position.ref_lon, hrt_absolute_time());

// 					return true;
// 				}
// 				else
// 				{
// 					return false;
// 				}
// 			}
// 			else if (vehicle_id == 1)
// 			{
// 				_vehicle_local_position_sub.copy(&_vehicle_local_position);
// 				begin_x = _vehicle_local_position.x;
// 				begin_y = _vehicle_local_position.y;
// 				begin_z = _vehicle_local_position.z;
// 				_global_local_proj_ref.initReference(_vehicle_local_position.ref_lat, _vehicle_local_position.ref_lon, hrt_absolute_time());
// 				time_tick = hrt_absolute_time();
// 				return true;
// 			}
// 		}

// 	}
// 	else
// 	{
// 		return false;
// 	}
// 	return false;
// }

// void Swarm_Node::start_swarm_node()
// {
// 	// =========================================================
// 	// 2-6号机逻辑：保持双三角队形跟随 (保持原样)
// 	// =========================================================
// 	if (vehicle_id > 1)
// 	{
// 		a02_s _a02{};
// 		_a02_sub.copy(&_a02);
// 		if (_a02.stop_swarm)
// 		{
// 			STATE = state::LAND;
// 		}
// 		else
// 		{
// 			_vehicle_local_position_sub.copy(&_vehicle_local_position);
// 			_a01_sub.copy(&_target);

// 			// 计算基准点
// 			_global_local_proj_ref.project(_target.lat, _target.lon, target_x, target_y);

// 			float offset_x = 0.0f;
// 			float offset_y = 0.0f;
// 			const float G1_H = 4.33f; const float G1_W_HALF = 2.5f;
// 			const float G2_H = 8.66f; const float G2_W_HALF = 5.0f;
// 			const float GROUP_DIST = 20.0f;

// 			switch(vehicle_id)
// 			{
// 				case 2: offset_x = -G1_H;       offset_y = -G1_W_HALF; break;
// 				case 3: offset_x = -G1_H;       offset_y = G1_W_HALF;  break;
// 				case 4: offset_x = GROUP_DIST;  offset_y = 0.0f;       break;
// 				case 5: offset_x = GROUP_DIST - G2_H; offset_y = -G2_W_HALF; break;
// 				case 6: offset_x = GROUP_DIST - G2_H; offset_y = G2_W_HALF;  break;
// 				default: offset_x = -10.0f; offset_y = 0.0f; break;
// 			}
// 			control_instance::getInstance()->Control_posxyz(target_x + offset_x, target_y + offset_y, begin_z - 40);
// 		}
// 	}

// 	// =========================================================
// 	// 1号机逻辑：全局变量控制往返
// 	// =========================================================
// 	if (vehicle_id == 1)
// 	{
// 		// 1. 定义目标点 (X轴 +60米)
// 		float dest_x = begin_x + 60.0f;
// 		float dest_y = begin_y;

// 		// 2. 判定半径 (3米)
// 		float acceptance_radius_sq = 3.0f * 3.0f; // 使用距离平方比较，效率更高

// 		// 获取当前位置
// 		float current_x = _vehicle_local_position.x;
// 		float current_y = _vehicle_local_position.y;

// 		// 计算距离平方
// 		float dist_sq_to_dest = (dest_x - current_x)*(dest_x - current_x) + (dest_y - current_y)*(dest_y - current_y);
// 		float dist_sq_to_home = (begin_x - current_x)*(begin_x - current_x) + (begin_y - current_y)*(begin_y - current_y);

// 		// --- 状态机逻辑 ---

// 		// [阶段一：去程] 全局变量为 false
// 		if (!g_cruise_reached_target)
// 		{
// 			// 飞向目标点
// 			control_instance::getInstance()->Control_posxyz(dest_x, dest_y, begin_z - 40);

// 			// 判定是否到达
// 			if (dist_sq_to_dest < acceptance_radius_sq)
// 			{
// 				PX4_INFO("Target Reached! Global Flag Set to TRUE.");
// 				g_cruise_reached_target = true; // 修改全局变量
// 			}
// 		}
// 		// [阶段二：返程] 全局变量为 true
// 		else
// 		{
// 			// 飞回起飞点
// 			control_instance::getInstance()->Control_posxyz(begin_x, begin_y, begin_z - 40);

// 			// 判定是否回到原点
// 			if (dist_sq_to_home < acceptance_radius_sq)
// 			{
// 				PX4_INFO("Home Reached! Landing.");

// 				// [阶段三：触发降落]
// 				STATE = state::LAND;

// 				// 广播停止指令
// 				a02_s _a02;
// 				_a02.stop_swarm = true;
// 				_a02_pub.publish(_a02);
// 			}
// 		}
// 	}
// }

// void Swarm_Node::Run()
// {
// 	if (should_exit()) {
// 		ScheduleClear();
// 		exit_and_cleanup();
// 		return;
// 	}

// 	perf_begin(_loop_perf);
// 	perf_count(_loop_interval_perf);

// 	// Check if parameters have changed
// 	if (_parameter_update_sub.updated()) {
// 		// clear update
// 		parameter_update_s param_update;
// 		_parameter_update_sub.copy(&param_update);
// 		updateParams(); // update module parameters (in DEFINE_PARAMETERS)
// 	}
// 	switch (STATE)
// 	{
// 	case state::INIT:
// 		// recived_point=0;
// 		if (swarm_node_init())
// 		{
// 			STATE = state::ARM_OFFBOARD;
// 		}
// 		//PX4_INFO("INIT");
// 		break;
// 	case state::ARM_OFFBOARD:
// 		//PX4_INFO("ARM_OFFBOARD");
// 		if (control_instance::getInstance()->Change_offborad() && control_instance::getInstance()->Arm_vehicle())
// 		{
// 			STATE = state::TAKEOFF;
// 		}
// 		break;
// 	case state::TAKEOFF:
// 		//PX4_INFO("TAKEOFF");
// 		if (control_instance::getInstance()->Control_posxyz(begin_x, begin_y, begin_z - 40))
// 		{
// 			//		_sensor_gps_sub.copy(&_sensor_gps);
// 			// init_gps_time=_sensor_gps.time_utc_usec;
// 			//PX4_INFO("_sensor_gps.time_utc_usec=%lld",_sensor_gps.time_utc_usec);
// 			STATE = state::CONTROL;
// 			g_cruise_reached_target = false;
// 		}
// 		break;
// 	case state::CONTROL:
// 		//PX4_INFO("SWARM");
// 		//mc_control_instance::getInstance()->Control_lat_lon_alt(x,y,z);
// 		start_swarm_node();
// 		break;
// 	case state::LAND:
// 		//PX4_INFO("LAND");
// 		if (control_instance::getInstance()->Change_land())
// 		{
// 			STATE = state::EMERGENCY;
// 		}

// 		break;
// 	case state::EMERGENCY:
// 		//PX4_INFO("EMERGENCY");
// 		break;
// 	default:
// 		break;
// 	}


// 	perf_end(_loop_perf);
// }

// int Swarm_Node::task_spawn(int argc, char *argv[])
// {
// 	Swarm_Node *instance = new Swarm_Node();

// 	if (instance) {
// 		_object.store(instance);
// 		_task_id = task_id_is_work_queue;

// 		if (instance->init()) {
// 			return PX4_OK;
// 		}

// 	}
// 	else {
// 		PX4_ERR("alloc failed");
// 	}

// 	delete instance;
// 	_object.store(nullptr);
// 	_task_id = -1;

// 	return PX4_ERROR;
// }

// int Swarm_Node::print_status()
// {
// 	perf_print_counter(_loop_perf);
// 	perf_print_counter(_loop_interval_perf);
// 	return 0;
// }

// int Swarm_Node::custom_command(int argc, char *argv[])
// {
// 	return print_usage("unknown command");
// }

// int Swarm_Node::print_usage(const char *reason)
// {
// 	if (reason) {
// 		PX4_WARN("%s\n", reason);
// 	}

// 	PRINT_MODULE_DESCRIPTION(
// 		R"DESCR_STR(
// ### Description
// Example of a simple module running out of a work queue.

// )DESCR_STR");

// 	PRINT_MODULE_USAGE_NAME("work_item_example", "template");
// 	PRINT_MODULE_USAGE_COMMAND("start");
// 	PRINT_MODULE_USAGE_DEFAULT_COMMANDS();

// 	return 0;
// }

// extern "C" __EXPORT int swarm_node_main(int argc, char *argv[])
// {
// 	return Swarm_Node::main(argc, argv);
// }

#include "swarm_node.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// 全局变量
static bool g_cruise_reached_target = false;

Swarm_Node::Swarm_Node() :
	ModuleParams(nullptr),
	ScheduledWorkItem(MODULE_NAME, px4::wq_configurations::swarm_node)
{
}

Swarm_Node::~Swarm_Node()
{
	perf_free(_loop_perf);
	perf_free(_loop_interval_perf);
}

bool Swarm_Node::init()
{
	ScheduleOnInterval(20000_us);
	return true;
}

bool Swarm_Node::takeoff()
{
    // 所有飞机统一行为：保持当前位置，只改变高度
	control_instance::getInstance()->Control_posxyz_yaw(begin_x, begin_y, begin_z - 40.0f, 0.0f);
	return false;
}

bool Swarm_Node::arm_offboard()
{
	return false;
}

// =============================================================
// 【核心修改】：统一初始化逻辑，不分长机僚机，全部一样
// =============================================================
bool Swarm_Node::swarm_node_init()
{
	_vehicle_local_position_sub.copy(&_vehicle_local_position);
	_a01_sub.copy(&_target);
	_a02_sub.copy(&_start_flag);

    // 只要位置有效 且 收到开始指令，就开始初始化
	if ((_vehicle_local_position.xy_valid) && _start_flag.start_swarm)
	{
		vehicle_status_s _vehicle_status;
		if (_vehicle_status_sub.copy(&_vehicle_status))
		{
			vehicle_id = _vehicle_status.system_id;

            // ------------------------------------------------------
            // 无论 ID 是多少，执行完全相同的初始化动作
            // ------------------------------------------------------

            // 1. 初始化投影参考点
            _global_local_proj_ref.initReference(_vehicle_local_position.ref_lat, _vehicle_local_position.ref_lon, hrt_absolute_time());

            // 2. 计算目标点投影（虽然起飞不用，但为了后续逻辑先算好）
            _global_local_proj_ref.project(_target.lat, _target.lon, target_x, target_y);

            // 3. 锁定当前的起飞点 (Home Position)
            // 既然大家都是一样的，那就都把当前位置记为起飞点
            begin_x = _vehicle_local_position.x;
            begin_y = _vehicle_local_position.y;
            begin_z = _vehicle_local_position.z;

            // 4. 重置全局任务标志位 (防止 1 号机因为残留状态而不飞)
            // 这步至关重要！否则重启节点后，1号机会以为任务已完成。
            g_cruise_reached_target = false;

            // 5. 记录时间戳
            time_tick = hrt_absolute_time();

            return true;
		}
	}

	return false;
}

void Swarm_Node::start_swarm_node()
{
	// =========================================================
	// 编队逻辑部分：这里保留 ID 区分，因为飞机在空中的任务确实不一样
    // 2-6 号跟随，1 号往返
	// =========================================================
	if (vehicle_id > 1)
	{
		a02_s _a02{};
		_a02_sub.copy(&_a02);
		if (_a02.stop_swarm)
		{
			STATE = state::LAND;
		}
		else
		{
			_vehicle_local_position_sub.copy(&_vehicle_local_position);
			_a01_sub.copy(&_target);
			_global_local_proj_ref.project(_target.lat, _target.lon, target_x, target_y);

			float offset_x = 0.0f;
			float offset_y = 0.0f;
			const float G1_H = 4.33f; const float G1_W_HALF = 2.5f;
			const float G2_H = 8.66f; const float G2_W_HALF = 5.0f;
			const float GROUP_DIST = 20.0f;

			switch(vehicle_id)
			{
				case 2: offset_x = -G1_H;       offset_y = -G1_W_HALF; break;
				case 3: offset_x = -G1_H;       offset_y = G1_W_HALF;  break;
				case 4: offset_x = GROUP_DIST;  offset_y = 0.0f;       break;
				case 5: offset_x = GROUP_DIST - G2_H; offset_y = -G2_W_HALF; break;
				case 6: offset_x = GROUP_DIST - G2_H; offset_y = G2_W_HALF;  break;
				default: offset_x = -10.0f;     offset_y = 0.0f;       break;
			}

            // 僚机看向领机
			float dy = target_y - _vehicle_local_position.y;
			float dx = target_x - _vehicle_local_position.x;
			float target_yaw = atan2f(dy, dx);

			control_instance::getInstance()->Control_posxyz_yaw(target_x + offset_x, target_y + offset_y, begin_z - 40, target_yaw);
		}
	}

	// 1号机逻辑：往返
	if (vehicle_id == 1)
	{
		float dest_x = begin_x + 60.0f;
		float dest_y = begin_y;
		float acceptance_radius_sq = 3.0f * 3.0f;

		float current_x = _vehicle_local_position.x;
		float current_y = _vehicle_local_position.y;
		float dist_sq_to_dest = (dest_x - current_x)*(dest_x - current_x) + (dest_y - current_y)*(dest_y - current_y);
		float dist_sq_to_home = (begin_x - current_x)*(begin_x - current_x) + (begin_y - current_y)*(begin_y - current_y);

		if (!g_cruise_reached_target)
		{
            // 去程：Yaw = 0
			control_instance::getInstance()->Control_posxyz_yaw(dest_x, dest_y, begin_z - 40, 0.0f);
			if (dist_sq_to_dest < acceptance_radius_sq)
			{
				g_cruise_reached_target = true;
			}
		}
		else
		{
            // 返程：Yaw = PI
			control_instance::getInstance()->Control_posxyz_yaw(begin_x, begin_y, begin_z - 40, (float)M_PI);
			if (dist_sq_to_home < acceptance_radius_sq)
			{
				STATE = state::LAND;
				a02_s _a02;
				_a02.stop_swarm = true;
				_a02_pub.publish(_a02);
			}
		}
	}
}

void Swarm_Node::Run()
{
	if (should_exit()) {
		ScheduleClear();
		exit_and_cleanup();
		return;
	}

	perf_begin(_loop_perf);
	perf_count(_loop_interval_perf);

	if (_parameter_update_sub.updated()) {
		parameter_update_s param_update;
		_parameter_update_sub.copy(&param_update);
		updateParams();
	}

	switch (STATE)
	{
	case state::INIT:
		if (swarm_node_init())
		{
			STATE = state::ARM_OFFBOARD;
		}
		break;

	case state::ARM_OFFBOARD:
        // ===============================================================
        // 解决 "Not Ready" 的关键：所有飞机（无区别）都必须发送一个初始点
        // 否则 PX4 会拒绝切入 Offboard 模式。这不是代码逻辑问题，是飞控安全机制。
        // ===============================================================
        control_instance::getInstance()->Control_posxyz_yaw(begin_x, begin_y, begin_z - 40.0f, 0.0f);

		if (control_instance::getInstance()->Change_offborad() && control_instance::getInstance()->Arm_vehicle())
		{
			STATE = state::TAKEOFF;
		}
		break;

	case state::TAKEOFF:
		if (control_instance::getInstance()->Control_posxyz_yaw(begin_x, begin_y, begin_z - 40.0f, 0.0f))
		{
			STATE = state::CONTROL;
		}
		break;

	case state::CONTROL:
		start_swarm_node();
		break;

	case state::LAND:
		if (control_instance::getInstance()->Change_land())
		{
			STATE = state::EMERGENCY;
		}
		break;

	case state::EMERGENCY:
		break;

	default:
		break;
	}

	perf_end(_loop_perf);
}

int Swarm_Node::task_spawn(int argc, char *argv[])
{
	Swarm_Node *instance = new Swarm_Node();
	if (instance) {
		_object.store(instance);
		_task_id = task_id_is_work_queue;
		if (instance->init()) {
			return PX4_OK;
		}
	} else {
		PX4_ERR("alloc failed");
	}
	delete instance;
	_object.store(nullptr);
	_task_id = -1;
	return PX4_ERROR;
}

int Swarm_Node::print_status()
{
	perf_print_counter(_loop_perf);
	perf_print_counter(_loop_interval_perf);
	return 0;
}

int Swarm_Node::custom_command(int argc, char *argv[])
{
	return print_usage("unknown command");
}

int Swarm_Node::print_usage(const char *reason)
{
	if (reason) {
		PX4_WARN("%s\n", reason);
	}
	PRINT_MODULE_DESCRIPTION(R"DESCR_STR(### Description Swarm control node)DESCR_STR");
	PRINT_MODULE_USAGE_NAME("swarm_node", "template");
	PRINT_MODULE_USAGE_COMMAND("start");
	PRINT_MODULE_USAGE_DEFAULT_COMMANDS();
	return 0;
}

extern "C" __EXPORT int swarm_node_main(int argc, char *argv[])
{
	return Swarm_Node::main(argc, argv);
}
