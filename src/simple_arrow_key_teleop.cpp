// Copyright 2016 Open Source Robotics Foundation, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "geometry_msgs/msg/twist_stamped.hpp"

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <signal.h>
#include <termios.h>
#include <stdio.h>
#include <memory.h>
#include <unistd.h>
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <sys/select.h>

using namespace std::chrono_literals;


#define KEYCODE_R 0x43 
#define KEYCODE_L 0x44
#define KEYCODE_U 0x41
#define KEYCODE_D 0x42
#define KEYCODE_Q 0x71
#define KEYCODE_S 's'
#define KEYCODE_H 'h'

int kfd = 0;
struct termios cooked, raw;

void quit(int sig)
{
  (void)sig;
  tcsetattr(kfd, TCSANOW, &cooked);
  rclcpp::shutdown();
  exit(0);
}


class SimpleArrowKeyTeleop
{
public:
  SimpleArrowKeyTeleop(std::shared_ptr<rclcpp::Node> nh, double def_v, double def_w, bool use_stamped);
  void keyLoop();
  void send_cmd_vel(double v, double w);
  void send_cmd_vel_h(double vx, double vy);

private:
  
  std::shared_ptr<rclcpp::Node> nh_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_pub_;
  rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr cmd_pub_stamped_;
  double linear_x, linear_y, angular, l_scale = 1.0, a_scale = 1.0;

  double default_v, default_w;
  bool use_stamped_vel;

  bool holonomic_mode = false;
};

SimpleArrowKeyTeleop::SimpleArrowKeyTeleop(std::shared_ptr<rclcpp::Node> nh, double def_v, double def_w, bool use_stamped)
{
  nh_ = nh;
  default_v = def_v;
  default_w = def_w;
  use_stamped_vel = use_stamped;

  if (use_stamped_vel) {
    cmd_pub_stamped_ =
      nh_->create_publisher<geometry_msgs::msg::TwistStamped>(
        "/cmd_vel_teleop", 1);
  } else {
    cmd_pub_ =
      nh_->create_publisher<geometry_msgs::msg::Twist>(
        "/cmd_vel_teleop", 1);
  }

  RCLCPP_INFO(nh_->get_logger(), "\ndefault_v=%.3f\ndefault_w=%.3f\nuse_stamped_vel=%s", default_v, default_w, use_stamped_vel ? "true" : "false");

}


void SimpleArrowKeyTeleop::send_cmd_vel(double v, double w){
  if (use_stamped_vel) {
    geometry_msgs::msg::TwistStamped msg;
    msg.header.stamp = nh_->get_clock()->now();
    msg.header.frame_id = "odom";
    msg.twist.linear.x = v;
    msg.twist.linear.y = 0.0;
    msg.twist.angular.z = w;
    cmd_pub_stamped_->publish(msg);
  } else {
    geometry_msgs::msg::Twist msg;
    msg.linear.x = v;
    msg.linear.y = 0.0;
    msg.angular.z = w;
    cmd_pub_->publish(msg);
  }
}

void SimpleArrowKeyTeleop::send_cmd_vel_h(double vx, double vy){
  if (use_stamped_vel) {
    geometry_msgs::msg::TwistStamped msg;
    msg.header.stamp = nh_->get_clock()->now();
    msg.header.frame_id = "odom";
    msg.twist.linear.x = vx;
    msg.twist.linear.y = vy;
    msg.twist.angular.z = 0.0;
    cmd_pub_stamped_->publish(msg);
  } else {
    geometry_msgs::msg::Twist msg;
    msg.linear.x = vx;
    msg.linear.y = vy;
    msg.angular.z = 0.0;
    cmd_pub_->publish(msg);
  }
}

void SimpleArrowKeyTeleop::keyLoop()
{
  char c;
  bool dirty=false;


  // get the console in raw mode                                                              
  tcgetattr(kfd, &cooked);
  memcpy(&raw, &cooked, sizeof(struct termios));
  raw.c_lflag &=~ (ICANON | ECHO);

  // Setting a new line, then end of file                         
  raw.c_cc[VEOL] = 1;
  raw.c_cc[VEOF] = 2;
  tcsetattr(kfd, TCSANOW, &raw);

  puts("---------------------------");
  puts("Reading from keyboard");
  puts("Use arrow keys to move your ROBOT.");
  puts("Press s or any other key to stop.");
  puts("Press h to toggle holonomic mode.");
  puts("---------------------------");
  std::cout << "HOLONOMIC_MODE: " << holonomic_mode << std::endl;
  

  for(;;)
  {
    // get the next event from the keyboard  
    if(::read(kfd, &c, 1) < 0)
    {
      perror("read():");
      exit(-1);
    }

    linear_x=linear_y=angular=0.0;
    
    switch(c)
    {
      case KEYCODE_L:
        if (holonomic_mode) linear_y = default_v;
        else angular = default_w;
        dirty = true;
        // std::cout << "LEFT" << std::endl;
        break;
      case KEYCODE_R:
        if (holonomic_mode) linear_y = -default_v;
        else angular = -default_w;
        dirty = true;
        // std::cout << "RIGHT" << std::endl;
        break;
      case KEYCODE_U:
        linear_x = default_v;
        dirty = true;
        // std::cout << "UP" << std::endl;
        break;
      case KEYCODE_D:
        linear_x = -default_v;
        dirty = true;
        // std::cout << "DOWN" << std::endl;
        break;
      
      case KEYCODE_S:
        linear_x=linear_y=angular=0.0;
        dirty = true;
        // std::cout << "STOP" << std::endl;
        break;

      case KEYCODE_H:
        if (holonomic_mode) holonomic_mode = false;
        else holonomic_mode = true;
        std::cout << "HOLONOMIC_MODE: " << holonomic_mode << std::endl;
        break;
      
      default:
        linear_x=linear_y=angular=0.0;
        dirty = true;
        // std::cout << "STOP" << std::endl;
        break;
    }

    if(dirty==true)
    {
      if (holonomic_mode) send_cmd_vel_h(l_scale*linear_x, l_scale*linear_y);
      else send_cmd_vel(l_scale*linear_x, a_scale*angular);    
      dirty=false;
    }
  }

  return;
}

void exit_init(){
  puts("Expected arguments:");
  puts("<linear vel in (m/s)> <angular vel in (rad/sec)> <use_stamped - true/false>");
  puts("example arg -> 0.125 0.7 true");
  puts("example arg -> 0.125 0.7 false");
  rclcpp::shutdown();
  exit(0);
}


int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  /*--------------- PROCESS ARGUMENTS -------------*/
  if (argc != 4) {
    exit_init();
  }

  char *end = nullptr;
  errno = 0;

  double default_v = std::strtod(argv[1], &end);
  if (end == argv[1] || *end != '\0' || errno == ERANGE) {
    exit_init();
  }

  errno = 0;
  double default_w = std::strtod(argv[2], &end);
  if (end == argv[2] || *end != '\0' || errno == ERANGE) {
    exit_init();
  }

  std::string use_stamped_str(argv[3]);
  std::transform(use_stamped_str.begin(), use_stamped_str.end(),
                 use_stamped_str.begin(), ::tolower);

  bool use_stamped_vel;
  if (use_stamped_str == "true") {
    use_stamped_vel = true;
  } else if (use_stamped_str == "false") {
    use_stamped_vel = false;
  } else {
    exit_init();
  }
  /*--------------------------------------------------*/

  auto node = rclcpp::Node::make_shared("simple_arrow_key_teleop");
  SimpleArrowKeyTeleop arrow_key_teleop(node, default_v, default_w, use_stamped_vel);

  signal(SIGINT,quit);

  arrow_key_teleop.keyLoop();
  
  return(0);
}
