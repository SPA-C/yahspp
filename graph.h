#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cinttypes>
#include <cassert>
#include <cmath>

using ordered_nodes_t = std::vector < std::vector < std::pair < uint64_t, bool > > >;

static const unsigned int FILLER_SIZE { 100 };

static const uint8_t FORWARD { 0 };
static const uint8_t REVERSE { 1 };

static const uint8_t ORIGIN      { 0 };
static const uint8_t DESTINATION { 1 };

static const uint8_t N_ENDS { 2 };
static const uint8_t LEFT   { 0 };
static const uint8_t RIGHT  { 1 };


uint8_t get_other_end_id (uint8_t i) {
    return 1 - i;
}

uint8_t get_other_edge_id (uint8_t i) {
      return 1 - i;
}


char reverse_complement (char c) {
    switch (c) {
        case 'A': return 'T';
        case 'C': return 'G';
        case 'G': return 'C';
        case 'T': return 'A';
    }
    return 'N';
}

std::string reverse_complement (std::string &s) {
    std::string o;
    for (ssize_t i = s.size(); i >= 0; --i) {
        o.push_back(reverse_complement(s[i]));
    }
    return o;
}


struct EndId {
    uint32_t node_id;
    uint8_t  end_id;

    bool operator== (const EndId &e) {
        return ((node_id == e.node_id) && (end_id == e.end_id));
    }

    EndId get_other_end () {
      return { node_id, get_other_end_id(end_id) } ;
    }
};



class Edge {
    private:
        EndId  ids[N_ENDS];
        double weight;
        bool   removed;
    public:
        Edge (uint32_t i1, uint8_t e1, uint32_t i2, uint8_t e2, double w): ids { {i1, e1}, {i2, e2} } , weight(w), removed(false) {}
        Edge (EndId id1, uint32_t i, uint8_t e, double w): ids { id1, { i, e } } , weight(w), removed(false) {}
        Edge (EndId id1, EndId id2, double w): ids { id1, id2 } , weight(w), removed(false) {}

        uint32_t get_source_node_id () {
            return ids[ORIGIN].node_id;
        }
        uint8_t get_source_node_end () {
            return ids[ORIGIN].end_id;
        }
        uint32_t get_other_node_id () {
            return ids[DESTINATION].node_id;
        }
        uint8_t get_other_node_end () {
            return ids[DESTINATION].end_id;
        }
        EndId &get_id (uint8_t e) {
            return ids[e];
        }
        double get_weight () {
            return weight;
        }
        void reset_weight (double w) {
            weight = w;
        }
        bool is_removed () {
            return removed;
        }
        void remove () {
            removed = true;
        }
        bool is_same_end (uint32_t o, uint32_t e) {
            return ((ids[DESTINATION].node_id == o) && (ids[DESTINATION].end_id == e));
        }
        bool is_same_end (Edge &e) {
            return (ids[DESTINATION] == e.ids[DESTINATION]);
        }
        void set_max_weight (Edge &e) {
            weight = std::max(weight, e.weight);
        }
};


class NodeEnd {
    private:
        EndId id;
        size_t n_edges;
        std::vector < Edge > edges;
        
    public:
        NodeEnd (uint32_t n, uint8_t e): id {n, e}, n_edges(0) {}

        EndId get_id () {
            return id;
        }

        void check () {
            size_t n = 0;
            for (Edge &edge: edges) {
                if (! edge.is_removed()) {
                    ++n;
                }
            }
            assert(n == n_edges);
        }

        std::vector < Edge > &get_edges () {
            return edges;
        }

        size_t get_n_edges () {
            return n_edges;
        }

        bool edge_exists (uint32_t n, uint8_t e) {
            for (Edge &edge: edges) {
                if (! edge.is_removed()) {
                    if (edge.is_same_end(n, e)) {
                        return true;
                    }
                }
            }
            return false;
        }

        Edge &get_first_edge () {
            assert(n_edges > 0);
            for (Edge &edge: edges) {
                if (! edge.is_removed()) {
                    return edge;
                }
            }
            assert(false);
        }

        Edge &get_second_edge () {
            assert(n_edges > 1);
            bool first_seen = false;
            for (Edge &edge: edges) {
                if (! edge.is_removed()) {
                    if (first_seen) {
                        return edge;
                    }
                    else {
                        first_seen = true;
                    }
                }
            }
            assert(false);
        }

        Edge &get_edge (uint32_t n, uint8_t e) {
            for (Edge &edge: edges) {
                if (! edge.is_removed()) {
                    if (edge.is_same_end(n, e)) {
                        return edge;
                    }
                }
            }
            assert(false);
        }

        Edge &get_edge (const EndId &e) {
            return get_edge(e.node_id, e.end_id);
        }

        bool has_max_weight (Edge &edge) {
            for (Edge &e: edges) {
                if (! e.is_removed()) {
                    if (! edge.is_same_end(e)) {
                        if (e.get_weight() > edge.get_weight()) {
                            return false;
                        }
                    }
                }
            }
            return true;
        }

        void add_edge (EndId e, double w) {
            edges.emplace_back(id, e, w);
            ++n_edges;
        }

        void add_edge (uint32_t n, uint8_t e, double w) {
            edges.emplace_back(id, n, e, w);
            ++n_edges;
        }

        void remove_edge (Edge &edge) {
            if (edge.is_removed()) return;
            assert(n_edges > 0);
            edge.remove();
            --n_edges;
        }

        void remove_edge (uint32_t n, uint8_t e) {
            for (Edge &edge: edges) {
                if (edge.is_same_end(n, e)) {
                    remove_edge(edge);
                    return;
                }
            }
            assert(false);
        }

        void remove_edge (EndId &e) {
            remove_edge(e.node_id, e.end_id);
        }

        void remove_edges () {
            for (Edge &e: edges) {
                remove_edge(e);
            }
        }

        void remove_multi_edges () {
            for (size_t i = 0; i < edges.size(); ++i) {
                Edge &edge1 = edges[i];
                if (! edge1.is_removed()) {
                    for (size_t j = i + 1; j < edges.size(); ++j) {
                        Edge &edge2 = edges[j];
                        if (! edge2.is_removed()) {
                            if (edge1.is_same_end(edge2)) {
                                edge1.set_max_weight(edge2);
                                remove_edge(edge2);
                            }
                        }
                    }
                }
            }
        }

        bool exist_strong_edge (double weight) {
            if (n_edges < 2) return false;
            for (Edge &e: edges) {
                if (! e.is_removed()) {
                    if (e.get_weight() > weight) {
                        return true;
                    }
                }
            }
            return false;
        }

};


class Node {
    public:
        uint32_t id;
        std::string name;
        uint64_t size;
        NodeEnd edges [N_ENDS];

        Node (uint32_t i, std::string &n, uint64_t s): id(i), name(n), size(s), edges { { i, LEFT }, { i, RIGHT } } {}

        uint64_t get_size() {
            return size;
        }

        std::string &get_name() {
            return name;
        }

        NodeEnd &get_end (uint8_t e) {
            return edges[e];
        }

        NodeEnd &get_other_end (uint8_t e) {
            return edges[1-e];
        }

        Edge &get_edge (uint8_t e, uint32_t n, uint8_t o) {
            return edges[e].get_edge(n, o);
        }

        void add_edge (uint8_t e, uint32_t i, uint8_t o, double w) {
            edges[e].add_edge(i, o, w);
        }

        void remove_edge (uint8_t e, uint32_t i, uint8_t o) {
            edges[e].remove_edge(i, o);
        }

        void remove_edges () {
            edges[LEFT].remove_edges();
            edges[RIGHT].remove_edges();
        }

        void remove_multi_edges () {
            edges[LEFT].remove_multi_edges();
            edges[RIGHT].remove_multi_edges();
        }
};


class Graph {
    private:
        std::string gfa_file_name;
        std::vector < Node > nodes;
        std::vector < std::string > sequence_names;
        std::vector < std::string > sequences;
        ordered_nodes_t ordered_nodes;

    public:
        void dump () {
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                std::cerr << "Node #" << n << " " << node.get_name() << " with size " << node.get_size() << "\n";
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end = node.get_end(e);
                    std::cerr << "\tEdge #" << static_cast<int>(e) << " with " << end.get_n_edges() << " (" << end.get_edges().size() << ") edges\n";
                    for (Edge &edge: end.get_edges()) {
                        if (! edge.is_removed()) {
                            std::cerr << "\t\t->" << nodes[edge.get_id(DESTINATION).node_id].get_name() << ", e: " << static_cast<int>(edge.get_id(DESTINATION).end_id) << ",  w = " << edge.get_weight() << "\n";
                        }
                    }
                }
            }
        }

        void add_node (uint32_t i, std::string &n, uint64_t s) {
            nodes.emplace_back(i, n, s);
        }

        NodeEnd &get_end (EndId &e) {
            return nodes[e.node_id].get_end(e.end_id);
        }

        NodeEnd &get_other_end (NodeEnd &e) {
            return nodes[e.get_id().node_id].get_end(get_other_end_id(e.get_id().end_id));
        }

        NodeEnd &get_destination_end (Edge &edge) {
            return get_end(edge.get_id(DESTINATION));
        }

        NodeEnd &get_source_end (Edge &edge) {
            return get_end(edge.get_id(ORIGIN));
        }

        Edge &get_reciprocal_edge (Edge &edge) {
            return get_destination_end(edge).get_edge(edge.get_id(ORIGIN));
        }

        void remove (Edge &edge) {
            get_end(edge.get_id(ORIGIN)).remove_edge(edge.get_id(DESTINATION));
        }

        void remove_both (Edge &edge) {
            std::cerr << "\tRemoving " << nodes[edge.get_id(ORIGIN).node_id].get_name() << " -> " << nodes[edge.get_id(DESTINATION).node_id].get_name() << " with weight " << edge.get_weight() << "\n";
            remove(edge);
            remove(get_reciprocal_edge(edge));
        }

        bool edge_exists (uint32_t n1, uint8_t e1, uint32_t n2, uint8_t e2) {
            return nodes[n1].get_end(e1).edge_exists(n2, e2);
        }

        bool edge_exists (EndId e1, EndId e2) {
            return nodes[e1.node_id].get_end(e1.end_id).edge_exists(e2.node_id, e2.end_id);
        }

        bool edge_exists (NodeEnd &e1, NodeEnd &e2) {
            return edge_exists(e1.get_id(), e2.get_id());
        }

        // s is true if "+"
        void add_edge (uint32_t n, bool s, uint32_t m, bool t, double w) {
            if ((s) && (t)) {
                nodes[n].add_edge(RIGHT, m, LEFT, w);
                nodes[m].add_edge(LEFT, n, RIGHT, w);
            }
            else if ((s) && (! t)) {
                nodes[n].add_edge(RIGHT, m, RIGHT, w);
                nodes[m].add_edge(RIGHT, n, RIGHT, w);
            }
            else if ((! s) && (t)) {
                nodes[n].add_edge(LEFT, m, LEFT, w);
                nodes[m].add_edge(LEFT, n, LEFT, w);
            }
            else {
                nodes[n].add_edge(LEFT, m, RIGHT, w);
                nodes[m].add_edge(RIGHT, n, LEFT, w);
            }
        }

        void remove_multi_edges () {
            for (Node &node: nodes) {
                node.remove_multi_edges();
            }
        }

        void check () {
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end = node.get_end(e);
                    end.check();
                    for (Edge &edge: end.get_edges()) {
                        if (! edge.is_removed()) {
                            assert(edge_exists(edge.get_id(DESTINATION), edge.get_id(ORIGIN)));
                        }
                    }
                }
            }
        }

        Graph (std::string &g): gfa_file_name(g) {
            std::unordered_map < std::string, size_t > map_names;
            std::string line, name, name1, name2, sequence, cigar, tags;
            char type, strand1, strand2;
            std::ifstream stream (gfa_file_name);
            double score;
            uint32_t node_id = 0;
            while (std::getline(stream, line)) {
                if (line.size() > 0) {
                    if (line[0] == 'S') {
                        std::istringstream iss(line);
                        iss >> type >> name >> sequence;
                        map_names[name] = map_names.size();
                        add_node(node_id, name, sequence.size());
                        ++node_id;
                    }
                    else if (line[0] == 'L') {
                        std::istringstream iss(line);
                        iss >> type >> name1 >> strand1 >> name2 >> strand2 >> cigar >> tags;
                        tags = tags.substr(tags.rfind(':') + 1);
                        std::stringstream ss(tags);
                        ss >> score;
                        // TODO: check that a score close to 0 means a link
                        //add_edge(map_names[name1], (strand1 == '+'), map_names[name2], (strand2 == '+'), 1 - score);
                        // It seems that a score of 1e-40 is the lowest possible
                        if (score > 0) {
                            add_edge(map_names[name1], (strand1 == '+'), map_names[name2], (strand2 == '+'), score);
                            // add_edge(map_names[name1], (strand1 == '+'), map_names[name2], (strand2 == '+'), ((std::log10(score) + 40) / 40));
                        }
                    }
                }
            }
            std::cerr << "Read graph with " << map_names.size() << " nodes.\n";
        }

        void add_telos (std::vector < std::pair < bool, bool > > is_telomere) {
            std::cerr << "Trimming telomere ends links...\n";
            assert(is_telomere.size() == nodes.size());
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                if (is_telomere[n].first) {
                    ++n_del;
                    NodeEnd &end = node.get_end(LEFT);
                    for (Edge &edge: end.get_edges()) {
                        if (! edge.is_removed()) {
                            remove_both(edge);
                        }
                    }
                }
                if (is_telomere[n].second) {
                    ++n_del;
                    NodeEnd &end = node.get_end(RIGHT);
                    for (Edge &edge: end.get_edges()) {
                        if (! edge.is_removed()) {
                            remove_both(edge);
                        }
                    }
                }
            }
            std::cerr << n_del << " telomeres detected.\n";
        }

        void trim_min_scaffold_length (uint64_t min_len) {
            std::cerr << "Trimming small scaffolds...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                if (node.get_size() < min_len) {
                    std::cerr << "\tRemoving node #" << n << " " << node.get_name() << " with size " << node.get_size() << "\n";
                    ++n_del;
                    for (uint8_t e = 0; e < N_ENDS; ++e) {
                        NodeEnd &end = node.get_end(e);
                        for (Edge &edge: end.get_edges()) {
                            if (! edge.is_removed()) {
                                remove_both(edge);
                            }
                        }
                    }
                }
            }
            std::cerr << n_del << " short scaffolds discarded.\n";
        }

        void trim_small_weights (double min_wt, double min_diff_h, double min_diff_l) {
            std::cerr << "Trimming weak links...\n";
            check();
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end = node.get_end(e);
                    double max_weight        = 0.0;
                    double second_max_weight = 0.0;
                    uint8_t n_max_weight     = 0;
                    for (Edge &edge: end.get_edges()) {
                        if (! edge.is_removed()) {
                            if (edge.get_weight() > max_weight) {
                                second_max_weight = max_weight;
                                max_weight        = edge.get_weight();
                                n_max_weight      = 1;
                            }
                            else if (edge.get_weight() == max_weight) {
                                ++n_max_weight;
                            }
                            else if (edge.get_weight() > second_max_weight) {
                                second_max_weight = edge.get_weight();
                            }
                        }
                    }
                    for (Edge &edge: end.get_edges()) {
                        if (! edge.is_removed()) {
                            if (((edge.get_weight() < min_wt) || (edge.get_weight() < max_weight * min_diff_h)) && ((edge.get_weight() >= min_wt) || (edge.get_weight() != max_weight) || (max_weight * min_diff_l < second_max_weight) || (n_max_weight != 1))) {
                                ++n_del;
                                remove_both(edge);
                            }
                        }
                    }
                }
            }
            std::cerr << n_del << " weak links discarded.\n";
        }

        void trim_tips () {
            std::cerr << "Trimming tips...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end1 = node.get_end(e);
                    NodeEnd &end2 = node.get_other_end(e);
                    if ((end1.get_n_edges() == 1) && (end2.get_n_edges() == 0)) {
                        Edge &edge         = end1.get_first_edge();
                        NodeEnd &other_end = get_destination_end(edge);
                        if (other_end.get_n_edges() > 1) {
                            Edge &other_edge = other_end.get_edge(n, e);
                            if (! other_end.has_max_weight(other_edge)) {
                                if (! other_edge.is_removed()) {
                                    ++n_del;
                                    remove_both(other_edge);
                                }
                            }
                        }

                    }
                }
            }
            std::cerr << n_del << " tips trimmed.\n";
        }

        void trim_blunts () {
            std::cerr << "Trimming blunts...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end1 = node.get_end(e);
                    NodeEnd &end2 = node.get_other_end(e);
                    if ((end1.get_n_edges() > 1) && (end2.get_n_edges() == 0)) {
                        bool remove = true;
                        for (Edge &edge: end1.get_edges()) {
                            if (! edge.is_removed()) {
                                if (get_other_end(get_destination_end(edge)).get_n_edges() == 0) {
                                    remove = false;
                                    break;
                                }
                            }
                        }
                        if (remove) {
                            ++n_del;
                            for (Edge &edge: end1.get_edges()) {
                                if (! edge.is_removed()) {
                                    remove_both(edge);
                                }
                            }
                        }
                    }
                }
            }
            std::cerr << n_del << " blunts trimmed.\n";
        }

        void trim_repeats () {
            std::cerr << "Trimming repeats...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                NodeEnd &end1 = node.get_end(LEFT);
                NodeEnd &end2 = node.get_end(RIGHT);
                if ((end1.get_n_edges() == 2) && (end2.get_n_edges() == 2)) {
                    Edge &edge11 = end1.get_first_edge();
                    Edge &edge12 = end1.get_second_edge();
                    Edge &edge21 = end2.get_first_edge();
                    Edge &edge22 = end2.get_second_edge();
                    if ((edge_exists(edge11.get_id(DESTINATION).get_other_end(), edge21.get_id(DESTINATION)) && (edge_exists(edge12.get_id(DESTINATION).get_other_end(), edge22.get_id(DESTINATION)))) ||
                        (edge_exists(edge11.get_id(DESTINATION).get_other_end(), edge22.get_id(DESTINATION)) && (edge_exists(edge12.get_id(DESTINATION).get_other_end(), edge21.get_id(DESTINATION))))) {
                        ++n_del;
                        remove_both(edge11);
                        remove_both(edge12);
                        remove_both(edge21);
                        remove_both(edge22);
                    }
                }
            }
            std::cerr << n_del << " repeats trimmed.\n";
        }

        void trim_self_loops () {
            std::cerr << "Trimming self-loops...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end = node.get_end(e);
                    if (end.get_n_edges() == 1) {
                        Edge &edge = end.get_first_edge();
                        if (edge_exists(n, get_other_end_id(e), edge.get_id(DESTINATION).node_id, get_other_end_id(edge.get_id(DESTINATION).end_id))) {
                            ++n_del;
                            remove_both(edge);
                        }
                    }
                }
            }
            std::cerr << n_del << " self-loops trimmed.\n";
        }

        void trim_transitive_edges () {
            std::cerr << "Trimming transitive edges...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end = node.get_end(e);
                    if (end.get_n_edges() >= 2) {
                        for (size_t e1 = 0; e1 < end.get_edges().size(); ++e1) {
                            for (size_t e2 = 0; e2 < end.get_edges().size(); ++e2) {
                                if (e1 != e2) {
                                    Edge &edge1 = end.get_edges()[e1];
                                    Edge &edge2 = end.get_edges()[e2];
                                    if ((! edge1.is_removed()) && (! edge2.is_removed())) {
                                        if (edge_exists(edge1.get_id(DESTINATION).get_other_end(), edge2.get_id(DESTINATION))) {
                                            ++n_del;
                                            remove_both(edge2);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            std::cerr << n_del << " transitive edges trimmed.\n";
        }

        void trim_pop_bubbles () {
            std::cerr << "Trimming bubbles...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end = node.get_end(e);
                    if (end.get_n_edges() == 2) {
                        Edge    &edge1 = end.get_first_edge();
                        Edge    &edge2 = end.get_second_edge();
                        NodeEnd &end1 = get_other_end(get_destination_end(edge1));
                        NodeEnd &end2 = get_other_end(get_destination_end(edge2));
                        if ((end1.get_n_edges() == 1) && (end2.get_n_edges() == 1)) {
                            Edge &edge11 = end1.get_first_edge();
                            Edge &edge12 = end2.get_first_edge();
                            if (edge11.is_same_end(edge12)) {
                                if (edge11.get_other_node_id() != n) {
                                    ++n_del;
                                    remove_both(edge1);
                                    remove_both(edge2);
                                    remove_both(edge11);
                                    remove_both(edge12);
                                }
                            }
                        }
                    }
                }
            }
            std::cerr << n_del << " bubbles trimmed.\n";
        }

        void trim_pop_undirected () {
            std::cerr << "Trimming undirected arcs...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end1 = node.get_end(e);
                    NodeEnd &end2 = node.get_other_end(e);
                    if (end1.get_n_edges() == 1) {
                        Edge    &edge     = end1.get_first_edge();
                        NodeEnd &otherEnd = get_destination_end(edge);
                        if ((edge_exists(end2, otherEnd)) && (end2.get_n_edges() > 1) && (get_other_end(otherEnd).get_n_edges() > 0)) {
                            ++n_del;
                            Edge &otherEdge = end2.get_edge(otherEnd.get_id());
                            remove_both(edge);
                            remove_both(otherEdge);
                        }
                    }
                }
            }
            std::cerr << n_del << " undirected arcs trimmed.\n";
        }

        void trim_weak_edges () {
            std::cerr << "Trimming weak edges...\n";
            size_t n_del = 0;
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end = node.get_end(e);
                    for (Edge &edge: end.get_edges()) {
                        if (! edge.is_removed()) {
                            NodeEnd &end1 = node.get_end(e);
                            NodeEnd &end2 = get_end(edge.get_id(DESTINATION));
                            if ((end1.exist_strong_edge(edge.get_weight())) && (end2.exist_strong_edge(edge.get_weight()))) {
                                ++n_del;
                                remove_both(edge);
                            }
                        }
                    }
                }
            }
            std::cerr << n_del << " weak edges trimmed.\n";
        }

        void trim_bifurcations () {
            std::cerr << "Trimming bifurcations...\n";
            std::vector < std::pair < uint32_t, uint8_t > > removed_ends; // if you remove them on the fly, the end count is wrong
            for (size_t n = 0; n < nodes.size(); ++n) {
                Node &node = nodes[n];
                for (uint8_t e = 0; e < N_ENDS; ++e) {
                    NodeEnd &end = node.get_end(e);
                    if (end.get_n_edges() > 1) {
                        removed_ends.emplace_back(n, e);
                    }
                }
            }
            for (auto &removed_end: removed_ends) {
                NodeEnd &end = nodes[removed_end.first].get_end(removed_end.second);
                for (Edge &edge: end.get_edges()) {
                    if (! edge.is_removed()) {
                        remove_both(edge);
                    }
                }
            }
            std::cerr << removed_ends.size() << " bifurcations trimmed.\n";
        }

        void trim (uint64_t min_len, double min_wt, double min_diff_h, double min_diff_l) {
            trim_min_scaffold_length(min_len);
            std::cerr << "Graph is now:\n";
            dump();
            trim_small_weights(min_wt, min_diff_h, min_diff_l);
            trim_tips();
            trim_blunts();
            trim_repeats();
            trim_transitive_edges();
            trim_pop_bubbles();
            trim_pop_undirected();
            trim_weak_edges();
            trim_self_loops();
            trim_bifurcations();
        }


        void scaffold () {
            size_t n_joins = 0;
            size_t first_index = 0;
            std::vector < bool > is_seen (nodes.size(), false);
            std::vector < std::vector < size_t > > components;
            std::vector < size_t > in_component;
            while (first_index < nodes.size()) {
                for (; first_index < nodes.size(); ++first_index) {
                    if (! is_seen[first_index]) {
                        in_component.push_back(first_index);
                        break;
                    }
                }
                if (first_index == nodes.size()) break;
                components.emplace_back();
                while (! in_component.empty()) {
                    size_t i = in_component.back();
                    in_component.pop_back();
                    components.back().push_back(i);
                    is_seen[i] = true;
                    for (uint8_t e = 0; e < N_ENDS; ++e) {
                        NodeEnd &end = nodes[i].get_end(e);
                        for (Edge &edge: end.get_edges()) {
                            if (! edge.is_removed()) {
                                size_t j = edge.get_other_node_id();
                                if (! is_seen[j]) {
                                    in_component.push_back(j);
                                }
                            }
                        }
                    }
                }
            }

            std::cerr << "Detecting " << components.size() << " scaffolds\n";
            for (auto &component: components) {
                ordered_nodes.emplace_back();
                size_t node_id = nodes.size();
                for (size_t i: component) {
                    if ((nodes[i].get_end(LEFT).get_n_edges() == 0) || (nodes[i].get_end(RIGHT).get_n_edges() == 0)) {
                        node_id = i;
                        break;
                    }
                }
                if (node_id == nodes.size()) { // The component is a loop?
                    std::cerr << "Warning, found a loop.\n";
                    node_id = component.front();
                }
                is_seen.assign(nodes.size(), false);
                uint8_t end = (nodes[node_id].get_end(LEFT).get_n_edges() == 0)? RIGHT: LEFT;
                bool is_forward = (end == RIGHT);
                while (! is_seen[node_id]) {
                    ordered_nodes.back().emplace_back(node_id, is_forward);
                    is_seen[node_id] = true;
                    if (nodes[node_id].get_end(end).get_n_edges() == 0) {
                        break;
                    }

                    Edge &edge = nodes[node_id].get_end(end).get_first_edge();
                    node_id = edge.get_other_node_id();
                    end = get_other_end_id(edge.get_other_node_end());

		    if ((edge.get_other_node_end() == RIGHT) == (is_forward)) {
                        is_forward = (! is_forward);
                    }
                    ++n_joins;
                }
            }
            std::cerr << n_joins << " join(s) found.\n";

            // If all the contigs are on the minus strand, flip them all
            for (auto &o: ordered_nodes) {
                bool all_reverse = true;
                for (auto &c: o) {
                    if (c.second) {
                        all_reverse = false;
                        break;
                    }
                }
                if (all_reverse) {
                    std::reverse(o.begin(), o.end());
                    for (auto &c: o) {
                        c.second = true;
                    }
                }
            }
        }


        void read_sequences () {
            std::string line, name, sequence;
            char type;
            std::ifstream istream (gfa_file_name);
            while (std::getline(istream, line)) {
                if (line.size() > 0) {
                    if (line[0] == 'S') {
                        std::istringstream iss(line);
                        iss >> type >> name >> sequence;
                        sequence_names.push_back(name);
                        sequences.push_back(sequence);
                    }
                }
            }
        }


        void output_fa (std::string &file_name) {
            if (sequences.empty()) read_sequences();
            std::string sequence;
            std::cerr << "Writing output FASTA file...\n";
            std::ofstream ostream (file_name);
            size_t cpt = 0;
            std::string filler(FILLER_SIZE, 'N');
            for (auto &o: ordered_nodes) {
                ++cpt;
                ostream << ">scaffold_" << cpt << ":";
                sequence.clear();
                for (auto &i: o) {
                    ostream << " " << sequence_names[i.first] << " (" << (i.second? '+': '-') << ")";
                    if (sequence.empty()) {
                        sequence += filler;
                    }
                    if (i.second) {
                        sequence += sequences[i.first];
                    }
                    else {
                        sequence += reverse_complement(sequences[i.first]);
                    }
                }
                for (size_t c = 0; c < sequence.size(); ++c) {
                    if ((c % 60) == 0) {
                        ostream << "\n";
                    }
                    ostream << sequence[c];
                }
                ostream << "\n";
            }
            std::cerr << "Done.\n";
        }

        void output_agp (std::string &file_name) {
            std::cerr << "Writing output AGP file...\n";
            std::ofstream ostream (file_name);
            size_t scaffold_id = 1;
            for (auto &o: ordered_nodes) {
                size_t contig_id = 1;
                size_t position  = 1;
                for (auto &i: o) {
                    ostream << scaffold_id << "\t"
                            << position << "\t"
                            << (position + nodes[i.first].get_size()) << "\t"
                            << contig_id << "\t"
                            << "W" << "\t"
                            << nodes[i.first].get_name() << "\t"
                            << "1" << "\t"
                            << nodes[i.first].get_size() << "\t"
                            << (i.second? "+": "-") << "\n";
                    position += nodes[i.first].get_size();
                    ++contig_id;
                 }
            }
            std::cerr << "Done.\n";
        }

};
