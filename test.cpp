#include "ros/ros.h"
#include "mover_client/grid_num.h"
#include "mover_client/grid_num_vector.h"
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib> // Needed for the system() call

// Global publisher so it can be accessed by the callback function
ros::Publisher solution_publisher;

// --- Function Prototypes ---
void generateFactFile(const mover_client::grid_num_vector::ConstPtr& msg);
void callSolver();
void parseAndPublishSolution();

/**
 * @brief The main callback function, triggered when a puzzle is received.
 * This function orchestrates the process of solving and publishing. [cite: 46]
 */
void sudokuCallback(const mover_client::grid_num_vector::ConstPtr& msg) {
    ROS_INFO("Interface node received a new Sudoku puzzle.");

    // 1. Generate the facts file from the puzzle message. [cite: 47]
    generateFactFile(msg);

    // 2. Call the external ASP solver. [cite: 50]
    callSolver();

    // 3. Parse the result and publish it. [cite: 53, 56]
    parseAndPublishSolution();
}

int main(int argc, char **argv) {
    // Initialize the ROS node with the name "interface_node" [cite: 43]
    ros::init(argc, argv, "interface_node");
    ros::NodeHandle n;

    // The node publishes the solution to the "num_grids_sol/vector" topic. [cite: 45]
    solution_publisher = n.advertise<mover_client::grid_num_vector>("num_grids_sol/vector", 10);

    // The node subscribes to the "num_grids/vector" topic to receive puzzles. [cite: 44]
    ros::Subscriber sub = n.subscribe("num_grids/vector", 10, sudokuCallback);

    ROS_INFO("Interface node is ready.");
    ros::spin(); // Keep the node alive to listen for messages
    return 0;
}

/**
 * @brief Generates the my_sudoku_facts.lp file based on the incoming message.
 */
void generateFactFile(const mover_client::grid_num_vector::ConstPtr& msg) {
    ROS_INFO("Generating ASP facts file...");
    std::ofstream facts_file("my_sudoku_facts.lp");

    // Encode the given numbers into facts of the form "gridNum(<row>,<col>,<num>)." [cite: 47]
    for (const auto& grid : msg->numbered_grids) {
        facts_file << "gridNum(" << grid.row << "," << grid.col << "," << grid.num << ")." << std::endl;
    }

    facts_file.close();
    ROS_INFO("Facts file 'my_sudoku_facts.lp' has been generated.");
}

/**
 * @brief Calls the 'clasp' solver using the C++ system() call.
 */
void callSolver() {
    ROS_INFO("Calling the ASP solver...");
    // This command is an example from your assignment instructions. [cite: 51]
    // Note: The files 'clasp' and 'my_sudoku_ASP-program.lp' must be accessible from where the node is run.
    std::string command = "./clasp my_sudoku_facts.lp my_sudoku_ASP-program.lp > result.txt";
    int result = system(command.c_str());

    if (result == 0) {
        ROS_INFO("ASP solver finished.");
    } else {
        ROS_ERROR("Failed to run ASP solver. Please check that 'clasp' and your .lp files are present.");
    }
}

/**
 * @brief Reads the 'result.txt' file, parses the solution, and publishes it as a message.
 */
void parseAndPublishSolution() {
    ROS_INFO("Parsing solver output...");
    std::ifstream result_file("result.txt"); [cite: 53]
    std::string line;
    mover_client::grid_num_vector solution_msg;

    while (std::getline(result_file, line)) {
        // The solution is expected to be in the format "gridNumSol(<row>,<col>,<num>)". [cite: 55]
        if (line.find("gridNumSol") != std::string::npos) {
            std::stringstream ss(line);
            std::string part;
            int row, col, num;

            // Simple parser to extract numbers from "gridNumSol(r,c,n)"
            for (char &c : ss.str()) {
                if (c == '(' || c == ')' || c == ',') {
                    c = ' ';
                }
            }
            ss >> part >> row >> col >> num;

            mover_client::grid_num grid;
            grid.row = row;
            grid.col = col;
            grid.num = num;
            solution_msg.numbered_grids.push_back(grid);
        }
    }
    result_file.close();

    // Publish the final message containing the complete solution. [cite: 56]
    if (!solution_msg.numbered_grids.empty()) {
        solution_publisher.publish(solution_msg);
        ROS_INFO("Sudoku solution published.");
    } else {
        ROS_WARN("No solution was found in result.txt.");
    }
}