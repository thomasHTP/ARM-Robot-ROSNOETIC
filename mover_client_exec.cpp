#include "ros/ros.h"
#include "move_arm_joints/move_and_confirm.h"
#include "mover_client/grid_num.h"
#include "mover_client/grid_num_vector.h"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <tuple>
#include <map>
#include <cmath>

using namespace std;

struct poses{
    double arm_shoulder_pan;
    double arm_elbow_flex;
    double arm_wrist_flex;
    double arm_shoulder_lift;
    double gripper;
};

ros::ServiceClient arm_shoulder_pan_joint_client;
ros::ServiceClient arm_elbow_flex_joint_client;
ros::ServiceClient arm_wrist_flex_joint_client;
ros::ServiceClient arm_shoulder_lift_joint_client;
ros::ServiceClient gripper_joint_client;

map<tuple<int, int, int>, poses> posesMap;

bool callServoService(ros::ServiceClient &client, string prefix, double position);

bool createPoseMap(string csv);

void callBackFunc(const mover_client::grid_num_vector::ConstPtr &msg);

int main(int argc, char **argv) {
    ros::init(argc, argv, "mover_client_node");
    ros::NodeHandle n;

    arm_shoulder_pan_joint_client = n.serviceClient<move_arm_joints::move_and_confirm>("arm_shoulder_pan_joint_service");
    arm_elbow_flex_joint_client = n.serviceClient<move_arm_joints::move_and_confirm>("arm_elbow_flex_joint_service");
    arm_wrist_flex_joint_client = n.serviceClient<move_arm_joints::move_and_confirm>("arm_wrist_flex_joint_service");
    arm_shoulder_lift_joint_client = n.serviceClient<move_arm_joints::move_and_confirm>("arm_shoulder_lift_joint_service");
    gripper_joint_client = n.serviceClient<move_arm_joints::move_and_confirm>("gripper_joint_service");

    createPoseMap("/home/thomas/sudoku_bot_ws/src/mover_client/param.csv");

    ros::Subscriber sub = n.subscribe("num_grids_sol/vector", 10, callBackFunc);
    ROS_INFO("mover_client_node is READY");
    ros::spin();
    return 0;
}

bool createPoseMap(string csv) {
    ifstream file(csv);
    string line;
    getline(file, line);

    while(getline(file, line)) {
        stringstream csvStream(line);
        poses pose;
        int row;
        int col;
        int num;
        char ignore;

        csvStream >> row >> ignore >> col >> ignore >> num >> ignore;
        csvStream >> pose.arm_shoulder_pan >> ignore >> pose.arm_elbow_flex >> ignore >> pose.arm_wrist_flex >> ignore;
        csvStream >> pose.arm_shoulder_lift >> ignore >> pose.gripper;

        posesMap[make_tuple(row, col, num)] = pose;
    }

    return true;
}

bool callServoService(ros::ServiceClient &client, string prefix, double position) {
    move_arm_joints::move_and_confirm srvMsg;
    srvMsg.request.move = position;
    const double epsilon = 1e-5;

    ROS_INFO("READY to engage %s to position %.4f", prefix.c_str(), position);

    while (ros::ok()) {
        if (client.call(srvMsg)) {
            if (abs(srvMsg.response.confirm - srvMsg.request.move) < epsilon) {
                ROS_INFO("SUCCESS in moving %s to position %.4f", prefix.c_str(), position);
                return true;
            }
            else {
                ROS_INFO("FAILED in moving %s to position %.4f... Trying again...", prefix.c_str(), position);
            }
        }
        ros::Duration(0.5).sleep();
    }

    return true;
}

void callBackFunc(const mover_client::grid_num_vector::ConstPtr &msg) {
    for (auto &grid : msg->numbered_grids) {
        tuple<int, int, int> index = make_tuple(grid.row, grid.col, grid.num);
        if (posesMap.find(index) != posesMap.end()) {
            poses newPose = posesMap[index];

            callServoService(arm_shoulder_pan_joint_client, "arm_shoulder_pan", newPose.arm_shoulder_pan);
            callServoService(arm_elbow_flex_joint_client, "arm_elbow_flex", newPose.arm_elbow_flex);
            callServoService(arm_wrist_flex_joint_client, "arm_wrist_flex", newPose.arm_wrist_flex);
            callServoService(arm_shoulder_lift_joint_client, "arm_shoulder_lift", newPose.arm_shoulder_lift);
            callServoService(gripper_joint_client, "gripper", newPose.gripper);
        }
        else {
            ROS_ERROR("FAILED finding pose for row %d, col %d, num %d", grid.row, grid.col, grid.num);
        }
    }
}