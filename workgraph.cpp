/* workgraph.cpp */

//
// Implementation of WorkGraph class. Each vertex in the work graph takes 
// a random amount of time, so there's no predictable pattern to the
// overall workload.
//

#include "workgraph.h"
#include <random>
#include <thread>
#include <chrono>
#include <unordered_map>
#include <algorithm>

// Internal data for the graph
static int _numVertices = 1000;
static int _startVertex;
static std::unordered_map<int, std::vector<int>> _adjacencyList;
static std::mt19937 _rng;
static bool _initialized = false;

// Initialize the graph with random structure
static void initGraph() {
    if (_initialized) return;
    
    std::random_device rd;
    _rng.seed(rd());
    
    std::uniform_int_distribution<int> vertexDist(1, 1000000);
    std::uniform_int_distribution<int> neighborCountDist(1, 5);
    
    // Generate random vertex IDs
    std::vector<int> vertices;
    while (vertices.size() < static_cast<size_t>(_numVertices)) {
        int v = vertexDist(_rng);
        if (_adjacencyList.find(v) == _adjacencyList.end()) {
            vertices.push_back(v);
            _adjacencyList[v] = std::vector<int>();
        }
    }
    
    _startVertex = vertices[0];
    
    // Create edges to ensure connectivity
    for (size_t i = 1; i < vertices.size(); i++) {
        // Connect to at least one previous vertex
        std::uniform_int_distribution<int> prevDist(0, static_cast<int>(i) - 1);
        int prevIdx = prevDist(_rng);
        _adjacencyList[vertices[prevIdx]].push_back(vertices[i]);
        
        // Add some additional random edges
        int numNeighbors = neighborCountDist(_rng);
        for (int j = 0; j < numNeighbors && i + j + 1 < vertices.size(); j++) {
            _adjacencyList[vertices[i]].push_back(vertices[i + j + 1]);
        }
    }
    
    _initialized = true;
}

// Constructor
WorkGraph::WorkGraph() {
    initGraph();
}

// Copy constructor
WorkGraph::WorkGraph(const WorkGraph& other) {
    (void)other;  // Graph is shared via static data
}

// Destructor
WorkGraph::~WorkGraph() {
    
}

// Number of vertices
int WorkGraph::num_vertices() {
    return _numVertices;
}

// Start vertex
int WorkGraph::start_vertex() {
    return _startVertex;
}

// Do work on a vertex and return its neighbors
std::vector<int> WorkGraph::do_work(int vertex) {
    // Simulate random work (10-100 ms)
    std::uniform_int_distribution<int> workDist(10, 100);
    int workTime = workDist(_rng);
    std::this_thread::sleep_for(std::chrono::milliseconds(workTime));
    
    // Return neighbors
    if (_adjacencyList.find(vertex) != _adjacencyList.end()) {
        return _adjacencyList[vertex];
    }
    return std::vector<int>();
}