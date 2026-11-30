#include <functional>
#include <memory>

#include "rclcpp/rclcpp.hpp"

#include "ceto_fsm/ceto_state.hpp"
#include "ceto_fsm/states/state_on.hpp"
#include "ceto_fsm/states/state_standby.hpp"
#include "ceto_fsm/states/state_dive_decent.hpp"
#include "ceto_fsm/states/state_dive_accent.hpp"
#include "ceto_fsm/states/state_surface.hpp"

#include "ceto_interfaces/msg/llcs_heartbeat.hpp"
#include "ceto_interfaces/msg/fsm_state.hpp"


#define TICK_INTERVAL_MS 100 // 10 Hz

class CETOFSM : public rclcpp::Node
{
    public:
        CETOFSM() : Node("ceto_fsm")
        {
            
            _context = CETOContext();

            _context.clientLoadMission = this->create_client<ceto_interfaces::srv::LoadMission>(
                "load_mission"
            );

            _context.serviceFSMControl = this->create_service<ceto_interfaces::srv::FSMControl>(
                "fsm_control",
                [this](const std::shared_ptr<ceto_interfaces::srv::FSMControl::Request> request,
                       std::shared_ptr<ceto_interfaces::srv::FSMControl::Response> response) {
                    // Handle the FSM control request here
                    RCLCPP_INFO(this->get_logger(), "Received FSM control request: %s", request->command.c_str());
                    _current_state->on_control_command(_context, *request, *response);
                }
            );

            _context.clientLoadMission->wait_for_service(std::chrono::seconds(2));

            _subscriptionLLCSHeartbeat = this->create_subscription<ceto_interfaces::msg::LLCSHeartbeat>(
                "/heartbeat/llcs",
                10,
                std::bind(&CETOFSM::handle_llcs_heartbeat, this, std::placeholders::_1)
            );

            _publisherControlSetpoints = this->create_publisher<ceto_interfaces::msg::ControlSetpoints>(
                "/control/setpoints",
                10
            );

            _publisherFSMState = this->create_publisher<ceto_interfaces::msg::FSMState>(
                "/fsm/state",
                10
            );

            _tick_timer = this->create_wall_timer(
                std::chrono::milliseconds(TICK_INTERVAL_MS), // 10 Hz
                std::bind(&CETOFSM::tick, this));

            _current_state = std::make_unique<StateOn>();
            _publisherControlSetpoints->publish(_current_state->on_enter(_context));

        }
    
    private:
        rclcpp::TimerBase::SharedPtr _tick_timer;

        CETOContext _context;
        std::unique_ptr<CETOState> _current_state;

        rclcpp::Subscription<ceto_interfaces::msg::LLCSHeartbeat>::SharedPtr _subscriptionLLCSHeartbeat;

        rclcpp::Publisher<ceto_interfaces::msg::ControlSetpoints>::SharedPtr _publisherControlSetpoints;

        rclcpp::Publisher<ceto_interfaces::msg::FSMState>::SharedPtr _publisherFSMState;

        void tick()
        {
            
            // This function will be called at 10 Hz
            // Here you would typically call the execute method of the current state
            // and check for transitions to other states.

            const StateEnum next_state = _current_state->check_transitions(_context);
            if (next_state != _current_state->get_state_id())
            {
                auto next = create_state(next_state);
                if (next) {
                    _current_state->on_exit(_context);
                    _current_state = std::move(next);
                    _publisherControlSetpoints->publish(_current_state->on_enter(_context));
                } else {
                    RCLCPP_ERROR(
                        this->get_logger(),
                        "No implementation found for requested state: %d",
                        static_cast<int>(next_state));
                }
            }

        }

        void handle_llcs_heartbeat(const ceto_interfaces::msg::LLCSHeartbeat::SharedPtr msg)
        {
            _context.stm32_state = msg->state;
        }

        std::unique_ptr<CETOState> create_state(StateEnum state)
        {
            
            RCLCPP_INFO(this->get_logger(), "Transitioning to State: %d", static_cast<int>(state));

            ceto_interfaces::msg::FSMState fsm_state;
            fsm_state.current_state = static_cast<uint8_t>(state);
            _publisherFSMState->publish(fsm_state);

            switch (state) {
                case StateEnum::ON:
                    return std::make_unique<StateOn>();
                case StateEnum::STANDBY:
                    return std::make_unique<StateStandby>();
                case StateEnum::DIVE_DECENT:
                    return std::make_unique<StateDiveDecent>();
                case StateEnum::DIVE_ACCENT:
                    return std::make_unique<StateDiveAccent>();
                case StateEnum::SURFACE:
                    return std::make_unique<StateSurface>();
                default:
                    return nullptr;  // No implementation exists yet for this state.
            }
        }

};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<CETOFSM>());
    rclcpp::shutdown();
    return 0;
}