build:
	rm -f work
	g++ -std=c++17 -O2 -Wall main.cpp workgraph.cpp -fopenmp -lpthread -o work

valgrind:
	rm -f work
	g++ -std=c++17 -O2 -Wall main.cpp workgraph.cpp -fopenmp -lpthread -o work
	valgrind --tool=memcheck --leak-check=full --track-origins=yes work

clean:
	rm -f work