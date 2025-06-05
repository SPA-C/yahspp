/*********************************************************************************
 * MIT License                                                                   *
 *                                                                               *
 * Copyright (c) 2024 Chenxi Zhou <chnx.zhou@gmail.com>                          *
 *                                                                               *
 * Permission is hereby granted, free of charge, to any person obtaining a copy  *
 * of this software and associated documentation files (the "Software"), to deal *
 * in the Software without restriction, including without limitation the rights  *
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell     *
 * copies of the Software, and to permit persons to whom the Software is         *
 * furnished to do so, subject to the following conditions:                      *
 *                                                                               *
 * The above copyright notice and this permission notice shall be included in    *
 * all copies or substantial portions of the Software.                           *
 *                                                                               *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR    *
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,      *
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE   *
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER        *
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, *
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE *
 * SOFTWARE.                                                                     *
 *********************************************************************************/

/********************************** Revision History *****************************
 *                                                                               *
 * 11/09/24 - Chenxi Zhou: Created                                               *
 *                                                                               *
 *********************************************************************************/

/** 
 *  A telomere sequence finder adopted from seqtk https://github.com/lh3/seqtk 
 ***/

#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <cassert>
#include "telo.h"

const static std::vector < std::string > telo_motif_db = {
    "AAAATTGTCCGTCC",
    "AAACCACCCT",
    "AAACCC",
    "AAACCCC",
    "AAACCCT",
    "AAAGAACCT",
    "AAATGTGGAGG",
    "AACAGACCCG",
    "AACCATCCCT",
    "AACCC",
    "AACCCAGACCC",
    "AACCCAGACCT",
    "AACCCAGACGC",
    "AACCCCAACCT",
    "AACCCGAACCT",
    "AACCCT",
    "AACCCTG",
    "AACCCTGACGC",
    "AACCT",
    "AAGGAC",
    "ACCCAG",
    "ACCTG",
    "ACGGCAGCG"
};

const static unsigned char seq_nt6_table[256] = {
    0, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 1, 5, 2,  5, 5, 5, 3,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  4, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 1, 5, 2,  5, 5, 5, 3,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  4, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,

    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,
    5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5,  5, 5, 5, 5
};

const static int penalty   = 1;
const static int min_score = 300;
const static int max_drop  = 2000;

void telo_reader(std::vector < std::unordered_set < uint64_t > > &telos) {
    char c;
    telos.resize(telo_motif_db.size());
	for (size_t t = 0; t < telo_motif_db.size(); t++) {
		// make motif table
        const std::string &motif = telo_motif_db[t];
		for (size_t i = 0; i < motif.size(); ++i) {
	        uint64_t x = 0;
			for (size_t j = 0; j < motif.size(); ++j) {
				c = seq_nt6_table[static_cast< uint8_t > (motif[(i + j) % motif.size()])];
				assert(c >= 1 && c <= 4);
				x = x<<2 | (c-1);
			}
            telos[t].insert(x);
		}
    }
}

void telo_finder(const std::string &sequence, const std::vector < std::unordered_set < uint64_t > > &telo_sets, uint64_t min_size, std::vector < std::pair < bool, bool > > &is_telomere) {
	int c, hit;
	uint64_t mask;
	ssize_t max_i = -1;
	size_t st = 0;
    size_t l;
    size_t x;
	int64_t score, max_score;
    is_telomere.resize(telo_sets.size());
    for (auto &p: is_telomere) {
        p = { false, false };
    }

    for (size_t t = 0; t < telo_sets.size(); ++t) {
        const auto &telo_set = telo_sets[t];
        const auto &telo     = telo_motif_db[t];
        mask = (1ULL << (2 * telo.size())) - 1;
        score = 0;
        max_score = 0;
        max_i = -1;
        l = 0;
        x = 0;
        for (size_t i = 0; i < sequence.size(); ++i) { // 5'-end
            if (is_telomere[i].first) continue;
            hit = 0;
            c = seq_nt6_table[static_cast < uint8_t > (sequence[i])];
            if (c >= 1 && c <= 4) { // not N
                x = (x<<2 | (c-1)) & mask;
                ++l;
                if ((l >= telo.size()) && (telo_set.find(x) != telo_set.end())) { // x is at least mlen long and is a telomere motif
                    hit = 1;
                }
            }
            // N, ambiguous base
            else {
                l = 0;
                x = 0;
            }
            if (i >= telo.size()) score += hit? 1 : -penalty;
            if (score > max_score) {
                max_score = score;
                max_i = i;
            }
            else if (max_score - score > max_drop) break;
        }
        if (max_score >= min_score) {
            is_telomere[t].first = true;
            st = max_i + 1;
        }
        score = 0;
        max_score = 0;
        max_i = -1;
        l = 0;
        x = 0;
        for (size_t i = sequence.size() - 1; i >= st; --i) { // 3'-end; similar to the for loop above
            if (is_telomere[i].second) continue;
            hit = 0;
            c = seq_nt6_table[static_cast < uint8_t > (sequence[i])];
            if (c >= 1 && c <= 4) {
                x = (x<<2 | (4-c)) & mask;
                ++l;
                if ((l >= telo.size()) && (telo_set.find(x) != telo_set.end())) {
                    hit = 1;
                }
            }
            else {
                l = 0;
                x = 0;
            }
            if (sequence.size() - i >= telo.size()) score += hit? 1 : -penalty;
            if (score > max_score) {
                max_score = score;
                max_i = i;
            }
            else if (max_score - score > max_drop) break;
            if (i == 0) break; // if i is uint, i - 1 still is positive
        }
        if (max_score >= min_score)
            is_telomere[t].second = true;
    }
}


void find_telos (std::string &input_file_name, uint64_t min_size, std::vector < std::pair < bool, bool > > &is_telomere) {

    GfaParser4Telo gfaParser (input_file_name);
    std::vector < std::unordered_set < uint64_t > > telos;
    std::string sequence;
    size_t n_sequences = 0;
    while (true) {
        gfaParser.getNextSequence(sequence);
        if (sequence.empty()) {
            break;
        }
        telo_finder(sequence, telos, min_size, is_telomere);
        for (size_t i = 0; i < is_telomere.size(); ++i) {
            const auto &p = is_telomere[i];
            if (p.first) {
                std::cout << "Seen repeat " << i << " up to is_telomere " << p.first << " in sequence " << n_sequences << "\n";
            }
            if (p.second) {
                std::cout << "Seen repeat " << i << " down to is_telomere " << p.second << " in sequence " << n_sequences << "\n";
            }
        }
        ++n_sequences;
    }
    std::cout << "Seen " << n_sequences << " sequences\n";
}
