#include "ros/ros.h"
#include "mover_client/grid_num_vector.h"
#include "mover_client/grid_num.h"
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

using namespace std;

ros::Publisher pub;

void solveSudoku(const mover_client::grid_num_vector::ConstPtr &msg);
void parseResults();

void callBackFunc(const mover_client::grid_num_vector::ConstPtr &msg) {
    ROS_INFO("STARTING new sudoku puzzle...");

    solveSudoku(msg);
    parseResults();
}

int main(int argc, char **argv) {
    ros::init(argc, argv, "interface_node");
    ros::NodeHandle n;

    pub = n.advertise<mover_client::grid_num_vector>("num_grids_sol/vector", 5);
    ros::Subscriber sub = n.subscribe("num_grids/vector", 5, callBackFunc);

    ROS_INFO("interface node is READY");
    ros::spin();
    return 0;
}

void solveSudoku(const mover_client::grid_num_vector::ConstPtr &msg) {
    ROS_INFO("trying to encode facts");
    ofstream factFile("my_sudoku_facts.lp");
    for (auto fact : msg->numbered_grids) {
        factFile << "gridNum(" << fact.row << "," << fact.col << "," << fact.num << ")." << "\n";
    }

    factFile.close();
    ROS_INFO("facts file has been encoded");
    ROS_INFO("trying to solve sudoku");
    if (system("./clasp my_sudoku_facts.lp my_sudoku_ASP-program.lp > result.txt") == 0) {
        ROS_INFO("SUCCESS in solving sudoku");
    }
    else {
        ROS_INFO("FAILED to solve sudoku");
    }
}

void parseResults() {
    ifstream results("results.txt");
    string line;

    ROS_INFO("trying to parse results");
    mover_client::grid_num_vector solution_msg;

    while (getline(results, line)) {
        if (line.find("gridNumSol") != string::npos) {
            stringstream resultStream(line);
            string value;

            getline(resultStream, value, '(');

            getline(resultStream, value, ',');
            int row = stoi(value);
            getline(resultStream, value, ',');
            int col = stoi(value);
            getline(resultStream, value, ')');
            int num = stoi(value);

            mover_client::grid_num gridObj;
            gridObj.row = row;
            gridObj.col = col;
            gridObj.num = num;
            solution_msg.numbered_grids.push_back(gridObj);
        }
    }

    results.close();
    pub.publish(solution_msg);

    ROS_INFO("DONE parsing results");
}
