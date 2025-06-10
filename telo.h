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
#ifndef TELO_H_
#define TELO_H_

#include <cstdint>
#include <vector>
#include <string>
#include <unordered_set>

#include <fstream>
#include <sstream>
#include <string>

class GfaParser4Telo {
    private:
        std::ifstream stream;

    public:
        GfaParser4Telo (std::string &fileName): stream(fileName) {}

        void getNextSequence (std::string &sequence) {
            std::string line, name;
            char type;
            sequence.clear();
            while (std::getline(stream, line)) {
                if (line.size() > 0) {
                    if (line[0] == 'S') {
                        std::istringstream iss(line);
                        iss >> type >> name >> sequence;
                        return;
                    }
                }
            }
        }

};

void find_telos (std::string &input_file_name, uint64_t min_size, std::vector < std::pair < bool, bool > > &is_telomere);

#endif /* TELO_H_ */
