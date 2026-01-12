# simple_arrow_key_teleop

control your robot with arrow keys. adapted for the turtlesim teleop_key source code

## Drive your robot with teleop

NOTE that the package publishes to the /cmd_vel topic. It requires you to set the linear velocity (v) and angular velocity (w), you want your robot to move at, as argument to run the package. Below is an example of how to run the package to drive your robot.

  ```shell
  ros2 run asimple_arrow_key_teleop simple_arrow_key_teleop <v in m/s> <w in rad/sec> <use_stamped_vel - true|false>
  ```
- sample publish stamped velocity (geomatry_msg/msg/TwistStamped)
  
  ```shell
  ros2 run simple_arrow_key_teleop simple_arrow_key_teleop 0.2 0.5 true
  ```
  OR (with remapping)
  ```shell
  ros2 run simple_arrow_key_teleop simple_arrow_key_teleop 0.2 0.5 true --ros-args -r /cmd_vel_teleop:=/cmd_vel
  ```
- sample publish unstamped velocity (geomatry_msg/msg/Twist)
  ```shell
  ros2 run simple_arrow_key_teleop simple_arrow_key_teleop 0.2 0.5 false
  ```
  OR (with remapping)
  ```shell
  ros2 run simple_arrow_key_teleop simple_arrow_key_teleop 0.2 0.5 false --ros-args -r /cmd_vel_teleop:=/cmd_vel
  ```
drive the robot easily using the arrow keys

```
Reading from keyboard
Use arrow keys to move your ROBOT
Press s or any other key to stop
Press h to toggle holonomic mode
```


## Possible Future Improvements
- using ros2 params
- adding speed control (increment and decrement)
- adding speed ramping
- etc.