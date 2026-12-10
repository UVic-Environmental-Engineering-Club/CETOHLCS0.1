#include "ceto_fsm/states/state_surface.hpp"

#include <chrono>

#define SURFACE_PITCH_SETTING 0.0
#define SURFACE_ROLL_SETTING 0.0
#define SURFACE_BALLAST_SETTING 10.0

ceto_interfaces::msg::ControlSetpoints StateSurface::on_enter(CETOContext& context) {
    this->_start_time = std::chrono::system_clock::now();

    ceto_interfaces::msg::ControlSetpoints setpoints;

    setpoints.pid_mode = ceto_interfaces::msg::ControlSetpoints::MODE_ACTIVE;

    setpoints.depth_control_phase = 1; 
    setpoints.pitch_control_phase = 1;
    setpoints.roll_control_phase = 1;

    setpoints.target_ballast_setting = SURFACE_BALLAST_SETTING;
    setpoints.target_pitch_setting = SURFACE_PITCH_SETTING;
    setpoints.target_roll_setting = SURFACE_ROLL_SETTING;

    return setpoints;
}

StateEnum StateSurface::check_transitions(CETOContext& context) {
    // Implementation for checking transitions from the SURFACE state
    // Return the next state based on conditions

    if (context.current_waypoint_index >= context.waypoints.size()) {
        context.current_waypoint_index = 0; // Reset index for next mission
        return StateEnum::STANDBY; // No more waypoints, transition to STANDBY
    }

    auto elapsed_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now() - _start_time).count();
    
    if (elapsed_time >= context.waypoints[context.current_waypoint_index].surface_time) {
        return StateEnum::DIVE_DECENT; // Transition to DIVE_DECENT after standby time
    }

    return StateEnum::SURFACE; // Stay in SURFACE state
}

void StateSurface::on_exit(CETOContext& context) {
    // Implementation for exiting the SURFACE state
}

void StateSurface::on_control_command(
    CETOContext&,
    const ceto_interfaces::srv::FSMControl::Request&,
    ceto_interfaces::srv::FSMControl::Response& response) {
    response.success = true;
}

StateEnum StateSurface::get_state_id() const {
    return StateEnum::SURFACE;
}
