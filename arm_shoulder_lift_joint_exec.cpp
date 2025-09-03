#include "ros/ros.h"
#include "move_arm_joints/move_and_confirm.h"
#include <cstdlib>
#include <string>
#include <fstream>


using namespace std;

bool moveArm(move_arm_joints::move_and_confirm::Request &req,
             move_arm_joints::move_and_confirm::Response &res);

int main(int argc, char **argv) {
    ros::init(argc, argv, "arm_shoulder_lift_joint_node");
    ros::NodeHandle n;

    ros::ServiceServer service = n.advertiseService("arm_shoulder_lift_joint_service", moveArm);

    ROS_INFO("arm shoulder lift joint service READY");
    ros::spin();
}

bool moveArm(move_arm_joints::move_and_confirm::Request &req,
             move_arm_joints::move_and_confirm::Response &res) {
    double moveAmount = req.move;
    string moveString = "./arm_shoulder_lift_servo_confirm.log " + to_string(moveAmount);
    ifstream infile("arm_shoulder_lift_servo");

    system(moveString.c_str());

    string line;
    string servoLogLine;
    while (getline(infile, line)) {
        if (!line.empty()) {
            servoLogLine = line;
        }
    }

    double loggedAmount = stod(servoLogLine);
    res.confirm = loggedAmount;

    infile.close();
    ROS_INFO("requested to move %f and confirmed to move %f", moveAmount, loggedAmount);
    return true;
}