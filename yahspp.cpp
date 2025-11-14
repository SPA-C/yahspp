#include <iostream>
#include <cstdlib>
#include <string>
#include "telo.h"
#include "graph.h"


int main (int argc, char *argv[]) {

    std::string input_file_name;
    std::string fa_file_name;
    std::string agp_file_name;
    uint64_t min_len  = 100000;
    double min_wt     = 0.1;
    double min_diff_h = 0.7;
    double min_diff_l = 0.1;

    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " -i input_file.gfa\n";
        std::cerr << "Optional parameters:\n";
        std::cerr << "  -o string: ouput FASTA file\n";
        std::cerr << "  -O string: ouput AGP file\n";
        std::cerr << "  -m int:    min contig length (default: " << min_len    << ")\n";
        std::cerr << "  -w float:  min weight        (default: " << min_wt     << ")\n";
        std::cerr << "  -h float:  min diff h        (default: " << min_diff_h << ")\n";
        std::cerr << "  -l float:  min diff l        (default: " << min_diff_l << ")\n";
        exit(EXIT_FAILURE);
    }

    for (int i = 1; i < argc; ++i) {
        std::string s(argv[i]);
        if (s == "-i") {
            input_file_name = argv[++i];
        }
        else if (s == "-o") {
            fa_file_name = argv[++i];
        }
        else if (s == "-O") {
            agp_file_name = argv[++i];
        }
        else if (s == "-m") {
            min_len = std::stoi(argv[++i]);
        }
        else if (s == "-w") {
            min_wt = std::stod(argv[++i]);
        }
        else if (s == "-h") {
            min_diff_h = std::stod(argv[++i]);
        }
        else if (s == "-l") {
            min_diff_l = std::stod(argv[++i]);
        }
    }
    if (input_file_name.empty()) {
        std::cerr << "Missing input file.\n";
        exit(EXIT_FAILURE);
    }

    std::vector < std::pair < bool, bool > > is_telomere;
    uint64_t min_size = 1000;
    find_telos(input_file_name, min_size, is_telomere);
    Graph graph(input_file_name);
    graph.add_telos(is_telomere);
    graph.trim(min_len, min_wt, min_diff_h, min_diff_l);
    graph.scaffold();
    if (! fa_file_name.empty()) graph.output_fa(fa_file_name);
    if (! agp_file_name.empty()) graph.output_agp(agp_file_name);
}
