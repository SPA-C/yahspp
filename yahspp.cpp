#include <iostream>
#include <cstdlib>
#include "telo.h"
#include "graph.h"


int main (int argc, char *argv[]) {

    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " input_file.gfa ouput_file.fa\n";
        exit(EXIT_FAILURE);
    }

    std::string input_file_name = argv[1];
    std::string output_file_name = argv[2];

    std::vector < std::pair < bool, bool > > is_telomere;
    uint64_t min_size = 1000;
    find_telos(input_file_name, min_size, is_telomere);
    Graph graph(input_file_name);
    graph.add_telos(is_telomere);
    graph.trim(100000, 0.1, 0.7, 0.1);
    graph.scaffold(output_file_name);
}
