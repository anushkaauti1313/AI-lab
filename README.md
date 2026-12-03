<<<<<<< HEAD
# AI Practical Programs in C++ (C++17)

## Project Overview
This collection provides **63 independent, self-contained C++17 programs** implementing all 62 numbered AI practical problem statements plus the 1 additional unnumbered warehouse A* problem statement (`06b_Warehouse_Robot_AStar.cpp`).

Every program:
- Uses standard C++17 (`g++ -std=c++17`) with zero external third-party dependencies.
- Has its own `main()` function and runs independently.
- Supports interactive input or built-in sample data defaults with input validation.
- Outputs problem title, algorithm name, configuration, step-by-step execution (OPEN/CLOSED lists for search, generation/iteration traces for GA/PSO/ACO, constraint setups for CSP, stack/causal traces for planning), and final results.
- Generates `.csv` fitness logs (for optimization problems) and `.pgm` image files (for image segmentation problems) where applicable.

## Folder Structure

```text
AI_Practical_Programs_CPP/
├── Uninformed_Search/                (3 programs: 03, 04, 05)
├── Informed_Search/                  (5 programs: 01, 06, 06b, 07, 08)
├── Adversarial_Search/               (2 programs: 02, 13)
├── Planning_Algorithms/              (4 programs: 09, 10, 11, 12)
├── Constraint_Satisfaction_Problems/ (9 programs: 14 - 22)
├── Genetic_Algorithm/                (12 programs: 23 - 34)
├── Particle_Swarm_Optimization/      (12 programs: 35 - 46)
├── Ant_Colony_Optimization/          (12 programs: 47 - 58)
├── Mixed_AI_Problems/                (4 programs: 59 - 62)
├── README.md
└── COMPILE_AND_RUN.txt
```

## Complete Problem Mapping (63 Programs)

| # | Problem Statement Summary | Folder | C++ Filename | Algorithm Used |
|---|---|---|---|---|
| 1 | Emergency ambulance dispatch on weighted city GPS graph | `Informed_Search/` | `01_Ambulance_Dispatch_AStar.cpp` | A* Search |
| 2 | Connect-3 deterministic two-player game on 4x4 vertical grid | `Adversarial_Search/` | `02_Connect_3_Minimax.cpp` | Minimax + Alpha-Beta Pruning |
| 3 | University campus fire evacuation route comparison | `Uninformed_Search/` | `03_Campus_Evacuation_BFS_DFS.cpp` | BFS & DFS |
| 4 | Hospital medicine delivery robot navigation | `Uninformed_Search/` | `04_Hospital_Robot_BFS_DFS.cpp` | BFS & DFS |
| 5 | Municipal water supply network connectivity & unreachable nodes | `Uninformed_Search/` | `05_Water_Network_Connectivity.cpp` | DFS & BFS |
| 6 | Smart city optimal route navigation | `Informed_Search/` | `06_Smart_City_Navigation_AStar.cpp` | A* Search |
| 6b | Unnumbered: Autonomous warehouse robot collision-free path | `Informed_Search/` | `06b_Warehouse_Robot_AStar.cpp` | A* Search (Grid) |
| 7 | Tourist route recommendation from hotel to destination | `Informed_Search/` | `07_Tourist_Route_AStar.cpp` | A* Search |
| 8 | Tourist route recommendation using heuristic only | `Informed_Search/` | `08_Tourist_Route_Greedy_Best_First.cpp` | Greedy Best-First Search |
| 9 | Warehouse robot package collection and vehicle loading | `Planning_Algorithms/` | `09_Warehouse_Robot_Goal_Stack_Planning.cpp` | Goal Stack Planning |
| 10 | Smart home resident arrival preparation | `Planning_Algorithms/` | `10_Smart_Home_Goal_Stack_Planning.cpp` | Goal Stack Planning |
| 11 | Hospital patient admission activity sequence | `Planning_Algorithms/` | `11_Hospital_Admission_Goal_Stack_Planning.cpp` | Goal Stack Planning |
| 12 | University technical symposium task planning | `Planning_Algorithms/` | `12_Symposium_Partial_Order_Planning.cpp` | Partial Order Planning (POP) |
| 13 | Intelligent Tic-Tac-Toe (Human vs AI) | `Adversarial_Search/` | `13_Tic_Tac_Toe_Minimax.cpp` | Minimax |
| 14 | University 5-subject exam timetable (3 days x 4 slots) | `Constraint_Satisfaction_Problems/` | `14_Exam_Timetable_CSP.cpp` | CSP Backtracking |
| 15 | Classroom allocation (5 classrooms, 6 simultaneous courses) | `Constraint_Satisfaction_Problems/` | `15_Classroom_Allocation_CSP.cpp` | CSP Backtracking |
| 16 | Hospital employee shift scheduling | `Constraint_Satisfaction_Problems/` | `16_Hospital_Employee_Scheduling_CSP.cpp` | CSP Backtracking + Forward Check |
| 17 | Seven-state map coloring using 4 colors | `Constraint_Satisfaction_Problems/` | `17_Map_Coloring_CSP.cpp` | CSP Backtracking |
| 18 | Airline pilot & cabin crew flight assignment | `Constraint_Satisfaction_Problems/` | `18_Airline_Crew_Assignment_CSP.cpp` | CSP Backtracking + Domain Filtering |
| 19 | Manufacturing job shop operation scheduling | `Constraint_Satisfaction_Problems/` | `19_Job_Scheduling_CSP.cpp` | CSP Backtracking |
| 20 | Logistics 5-vehicle 10-location delivery assignment | `Constraint_Satisfaction_Problems/` | `20_Delivery_Assignment_CSP.cpp` | CSP Backtracking |
| 21 | Student project group allocation by skills | `Constraint_Satisfaction_Problems/` | `21_Student_Project_Allocation_CSP.cpp` | CSP Backtracking |
| 22 | N-Queens chessboard placement | `Constraint_Satisfaction_Problems/` | `22_N_Queens_CSP.cpp` | CSP Backtracking |
| 23 | 10-customer TSP package delivery route | `Genetic_Algorithm/` | `23_TSP_Delivery_Route_GA.cpp` | Genetic Algorithm (OX) |
| 24 | IT 8-employee 8-task productivity assignment | `Genetic_Algorithm/` | `24_Employee_Task_Assignment_GA.cpp` | Genetic Algorithm |
| 25 | 10-subject exam timetable conflict minimization | `Genetic_Algorithm/` | `25_Exam_Timetable_GA.cpp` | Genetic Algorithm |
| 26 | 10-EV 30-customer energy-efficient routing | `Genetic_Algorithm/` | `26_Electric_Vehicle_Routing_GA.cpp` | Genetic Algorithm |
| 27 | 5-product 3-machine makespan minimization | `Genetic_Algorithm/` | `27_Production_Scheduling_GA.cpp` | Genetic Algorithm (POX) |
| 28 | Cloud 10-VM 20-task resource allocation | `Genetic_Algorithm/` | `28_Cloud_Task_Allocation_GA.cpp` | Genetic Algorithm |
| 29 | 4-intersection traffic signal green-time optimization | `Genetic_Algorithm/` | `29_Traffic_Signal_Timing_GA.cpp` | Real-Coded Genetic Algorithm |
| 30 | 5-generator economic load dispatch | `Genetic_Algorithm/` | `30_Economic_Load_Dispatch_GA.cpp` | Real-Coded Genetic Algorithm |
| 31 | 10-router network minimum-cost path | `Genetic_Algorithm/` | `31_Network_Routing_GA.cpp` | Genetic Algorithm |
| 32 | 20-feature ML feature subset selection | `Genetic_Algorithm/` | `32_Feature_Selection_GA.cpp` | Binary Genetic Algorithm |
| 33 | Neural network hyperparameter optimization | `Genetic_Algorithm/` | `33_Neural_Network_Hyperparameter_GA.cpp` | Genetic Algorithm + MLP |
| 34 | Wireless sensor network placement & coverage | `Genetic_Algorithm/` | `34_Wireless_Sensor_Placement_GA.cpp` | Genetic Algorithm |
| 35 | 4-signal traffic timing optimization | `Particle_Swarm_Optimization/` | `35_Traffic_Signal_Timing_PSO.cpp` | PSO |
| 36 | 10-EV 30-customer energy minimization | `Particle_Swarm_Optimization/` | `36_Electric_Vehicle_Delivery_PSO.cpp` | Random-Key PSO |
| 37 | Cloud 10-VM 20-task load balancing | `Particle_Swarm_Optimization/` | `37_Cloud_VM_Allocation_PSO.cpp` | PSO |
| 38 | Wireless sensor placement for max area coverage | `Particle_Swarm_Optimization/` | `38_Wireless_Sensor_Placement_PSO.cpp` | PSO |
| 39 | 5-generator economic load dispatch | `Particle_Swarm_Optimization/` | `39_Economic_Load_Dispatch_PSO.cpp` | PSO |
| 40 | Multi-product machine production allocation | `Particle_Swarm_Optimization/` | `40_Production_Scheduling_PSO.cpp` | PSO |
| 41 | Municipal 5-area water pumping energy minimization | `Particle_Swarm_Optimization/` | `41_Water_Distribution_PSO.cpp` | PSO |
| 42 | Solar panel tilt angle optimization | `Particle_Swarm_Optimization/` | `42_Solar_Panel_Tilt_Angle_PSO.cpp` | PSO |
| 43 | Neural network hyperparameter optimization | `Particle_Swarm_Optimization/` | `43_Neural_Network_Hyperparameter_PSO.cpp` | PSO + MLP |
| 44 | 20-feature ML feature selection | `Particle_Swarm_Optimization/` | `44_Feature_Selection_Binary_PSO.cpp` | Binary PSO (Sigmoid) |
| 45 | 10-router network cost & delay routing | `Particle_Swarm_Optimization/` | `45_Network_Routing_PSO.cpp` | PSO |
| 46 | Medical image multi-threshold segmentation | `Particle_Swarm_Optimization/` | `46_Medical_Image_Segmentation_PSO.cpp` | PSO (Otsu Variance) |
| 47 | Warehouse + 10-customer TSP delivery route | `Ant_Colony_Optimization/` | `47_TSP_Delivery_Route_ACO.cpp` | ACO |
| 48 | Ambulance minimum-time city routing | `Ant_Colony_Optimization/` | `48_Ambulance_Routing_ACO.cpp` | ACO |
| 49 | 10-router communication network routing | `Ant_Colony_Optimization/` | `49_Network_Routing_ACO.cpp` | ACO |
| 50 | 8-attraction tourist itinerary from hotel | `Ant_Colony_Optimization/` | `50_Tourist_Route_ACO.cpp` | ACO |
| 51 | 10-job 5-machine dependency scheduling | `Ant_Colony_Optimization/` | `51_Job_Scheduling_ACO.cpp` | ACO |
| 52 | Warehouse 2D grid obstacle-avoiding pathfinding | `Ant_Colony_Optimization/` | `52_Warehouse_Robot_Pathfinding_ACO.cpp` | ACO (Grid) |
| 53 | Electric vehicle routing with charging stations | `Ant_Colony_Optimization/` | `53_Electric_Vehicle_Routing_ACO.cpp` | ACO |
| 54 | Municipal water pipeline spanning network | `Ant_Colony_Optimization/` | `54_Water_Network_Design_ACO.cpp` | ACO (Spanning Tree) |
| 55 | 20-feature ML feature selection | `Ant_Colony_Optimization/` | `55_Feature_Selection_ACO.cpp` | ACO |
| 56 | Medical image intensity threshold segmentation | `Ant_Colony_Optimization/` | `56_Medical_Image_Segmentation_ACO.cpp` | ACO (Otsu Variance) |
| 57 | Telecom tower placement (coverage vs cost) | `Ant_Colony_Optimization/` | `57_Telecom_Tower_Placement_ACO.cpp` | ACO |
| 58 | Examination timetable conflict minimization | `Ant_Colony_Optimization/` | `58_Exam_Timetable_ACO.cpp` | ACO |
| 59 | 6x6 warehouse robot navigation (0/1/S/G) | `Mixed_AI_Problems/` | `59_Warehouse_6x6_AStar.cpp` | A* Search |
| 60 | 6x6 warehouse robot navigation (0/1/S/G) | `Mixed_AI_Problems/` | `60_Warehouse_6x6_Best_First_Search.cpp` | Best-First Search |
| 61 | College 5-course timetable (4 slots, 3 rooms) | `Mixed_AI_Problems/` | `61_College_Timetable_Search.cpp` | BFS State-Space Search |
| 62 | College 5-course timetable (4 slots, 3 rooms) | `Mixed_AI_Problems/` | `62_College_Timetable_CSP.cpp` | CSP Backtracking + FC |

## Compiling & Running (Windows PowerShell)

Navigate to any subfolder and compile with `g++`:

```powershell
cd "$HOME\OneDrive\Desktop\AI_Practical_Programs_CPP\Informed_Search"
g++ -std=c++17 -Wall -Wextra 01_Ambulance_Dispatch_AStar.cpp -o ambulance.exe
.\ambulance.exe
```

See `COMPILE_AND_RUN.txt` for copy-paste PowerShell commands for all 63 programs.
=======
# AI-lab
>>>>>>> 474bd724407537b6241fcac89e2a4b65ee8542fa
