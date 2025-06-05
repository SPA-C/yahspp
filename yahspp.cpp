#include <iostream>
#include <cstdlib>
#include "telo.h"


int main (int argc, char *argv[]) {

    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " input_file.gfa\n";
        exit(EXIT_FAILURE);
    }

    std::string input_file_name = argv[1];

    std::vector < std::pair < bool, bool > > is_telomere;
    uint64_t min_size = 1000;
    find_telos(input_file_name, min_size, is_telomere);
}
