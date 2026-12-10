# FSM State

uint8 ON=0             # System bootup and calibration
uint8 STANDBY=1        # Waiting for input/time, reporting status, not in active mission plan
uint8 OFF=2            # Save data, sequential power down
uint8 DIVE_DECENT=3     # Active navigation to waypoint (diving)
uint8 DIVE_ACCENT=4     # Active navigation to waypoint (surfacing)
uint8 SURFACE=5        # Arrived at surface waypoint, waiting/reporting, still in active mission plan
uint8 EMERGENCY=6      # Hardware or software failure detected

uint8 current_state 0