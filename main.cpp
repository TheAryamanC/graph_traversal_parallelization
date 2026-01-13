/* main.cpp */

//
// Parallelizes a generic "work graph" where work is
// randomly distributed across the vertices in the graph.
// 
// Usage:
//   work [-?] [-t NumThreads]
//

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <iostream>
#include <mutex>
#include <queue>
#include <random>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>
#include <omp.h>
#include "workgraph.h"
using namespace std;

//
// Globals:
//
static int _numThreads = 1;  // default to sequential execution

//
// Function prototypes:
//
static void ProcessCmdLineArgs(int argc, char* argv[]);

//
// Thread safe queue class - extended from queue class
//
class TSQueue
{
private:
	// underlying queue of vertices (vertices are integers)
	std::queue<int> queue;

	// mutex for preventing shared access to the queue
	std::mutex mutex;

	// condition variable for signaling when access to queue is available
	std::condition_variable cond;

public:
	// check if queue is empty - identical to queue.empty()
	bool empty() { return queue.empty(); }

	// push an element to the queue (only if it is safe to do so)
	void push(int vertex)
	{
		// create a lock guard to acquire the mutex
		std::unique_lock<std::mutex> lock(mutex);

		// push vertex to the queue
		queue.push(vertex);

		// notify one waiting thread that an vertex has been added to the queue
		cond.notify_one();
	}

	// get the first element from the queue (only if it is safe to do so)
	int pop()
	{
		// create a lock guard to acquire the mutex
		std::unique_lock<std::mutex> lock(mutex);

		// wait until queue is not empty
		cond.wait(lock, [this]() { return !queue.empty(); });

		// get vertex
		int vertex = queue.front();
		queue.pop();
		return vertex;
	}
};


//
// main:
//
int main(int argc, char *argv[])
{
	cout << "** Work Graph Application **" << endl;
	cout << endl;

	//
	// Set defaults, process environment & cmd-line args:
	//
	ProcessCmdLineArgs(argc, argv);

	WorkGraph wg;  // NOTE: wg MUST be created in sequential code

	cout << "Graph size:   " << wg.num_vertices() << " vertices" << endl;
	cout << "Start vertex: " << wg.start_vertex() << endl;
	cout << "# of threads: " << _numThreads << endl;
	cout << endl;

	cout << "working";
	cout.flush();

  	auto start = chrono::high_resolution_clock::now();

	//
	// Solve all the vertices in the graph
	//
	int start_vertex = wg.start_vertex();
	int num_vertices = wg.num_vertices();

	// sequential - no need to parallelize
	if (_numThreads == 1) {
		// create a set to keep track of visited vertices (unordered set for O(1) lookups)
		std::unordered_set<int> visited;
		visited.insert(start_vertex);

		// create stack for DFS
		std::vector<int> stack;
		stack.push_back(start_vertex);

		// keep track of number of vertices processed
		int num_processed = 0;

		// DFS to traverse each vertex exactly once
		while (!stack.empty())
		{
			// get the current vertex from the stack
			int vertex = stack.back();
			stack.pop_back();

			// get the neighbors of the current vertex
			vector<int> neighbors = wg.do_work(vertex);
			num_processed++;

			if (num_processed % 100 == 0)
			{
				cout << ".";
				cout.flush();
			}

			// process each neighbor
			for (int neighbor : neighbors)
			{
				if (visited.find(neighbor) == visited.end())
				{
					visited.insert(neighbor);
					stack.push_back(neighbor);
				}
			}
		}
	}
	// parallel - use threads to process vertices in parallel
	else {
		// create a set to keep track of visited vertices (unordered set for O(1) operations)
		std::unordered_set<int> visited;
		visited.insert(start_vertex);
		std::mutex visited_mutex;

		// create thread safe queue for parallelized processing of vertices
		TSQueue queue;
		queue.push(start_vertex);

		// keep track of number of vertices processed (thread safe)
		std::atomic<int> num_processed = 0;
		std::atomic<int> num_visited = 1; // start vertex is already visited
		std::condition_variable finish_cond;
		std::mutex finish_mutex;

		// create a vector of threads for parallel processing
		std::vector<std::thread> workers;
		// create threads to process the vertices in the queue (lambda expression)
		for (int i = 0; i < _numThreads; i++)
		{
			workers.emplace_back([&]() {
				// each thread will process vertices from the queue until all vertices are processed/queue is empty
				while (true)
				{
					// get vertex (all vertices are integers > 0, so -1 is a signal to exit)
					int vertex = queue.pop();
					if (vertex == -1) break;

					// do work on the vertex
					vector<int> neighbors = wg.do_work(vertex);
					num_processed++;

					// show progress
					if (num_processed % 100 == 0)
					{
						cout << ".";
						cout.flush();
					}

					// collect neighbors that need to be processed
					std::vector<int> neighbors_to_process;
					bool all_visited = false;
					{
						std::lock_guard<std::mutex> lock(visited_mutex);
						for (int neighbor : neighbors)
						{
							if (visited.find(neighbor) == visited.end())
							{
								visited.insert(neighbor);
								neighbors_to_process.push_back(neighbor);
								num_visited++;
							}
						}
						
						if (num_visited == num_vertices)
						{
							all_visited = true;
						}
					}
					
					// signal main thread if all vertices are visited
					if (all_visited)
					{
						std::lock_guard<std::mutex> finish_lock(finish_mutex);
						finish_cond.notify_one();
					}

					// push neighbors to the queue for processing
					for (int neighbor : neighbors_to_process)
					{
						queue.push(neighbor);
					}
				}
			});
		}

		// all vertices visited
		{
			std::unique_lock<std::mutex> lock(finish_mutex);
			finish_cond.wait(lock, [&]() { return num_visited == num_vertices; });
		}

		// if thread sees -1, it will exit, so add -1 to the queue for each thread
		for (int i = 0; i < _numThreads; i++) {
			queue.push(-1);
		}

		// all threads have finished processing
		for (auto& worker : workers) {
			worker.join();
		}
	}

	auto stop = chrono::high_resolution_clock::now();
	auto diff = stop - start;
	auto duration = chrono::duration_cast<chrono::milliseconds>(diff);

	cout << endl;
	cout << endl;

	cout << endl;
	cout << "** Done!  Time: " << duration.count() / 1000.0 << " secs" << endl;
	cout << "** Execution complete **" << endl;
  	cout << endl;

	return 0;
}


//
// processCmdLineArgs:
//
static void ProcessCmdLineArgs(int argc, char* argv[])
{
	for (int i = 1; i < argc; i++)
	{

		if (strcmp(argv[i], "-?") == 0)  // help:
		{
			cout << "**Usage: work [-?] [-t NumThreads]" << endl << endl;
			exit(0);
		}
		else if ((strcmp(argv[i], "-t") == 0) && (i+1 < argc))  // # of threads:
		{
			i++;
			_numThreads = atoi(argv[i]);
		}
		else  // error: unknown arg
		{
			cout << "**Unknown argument: '" << argv[i] << "'" << endl;
			cout << "**Usage: work [-?] [-t NumThreads]" << endl << endl;
			exit(0);
		}

	}
}