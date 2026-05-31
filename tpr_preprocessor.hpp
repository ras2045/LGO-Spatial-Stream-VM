#ifndef TPR_PREPROCESSOR_HPP
#define TPR_PREPROCESSOR_HPP

#include <string>
#include <unordered_map>
#include <sstream>
#include <cctype>

namespace tpr {
    class Preprocessor {
    private:
        static bool isIdentifierChar(char c) {
            return std::isalnum(c) || c == '_';
        }

    public:
        static std::string process(const std::string& source) {
            std::unordered_map<std::string, std::string> macroRegistry;
            std::stringstream input(source);
            std::stringstream output;
            std::string line;

            while (std::getline(input, line)) {
                size_t firstCharPos = line.find_first_not_of(" \t");
                if (firstCharPos == std::string::npos) {
                    output << line << "\n";
                    continue;
                }

                if (line.compare(firstCharPos, 7, "%define") == 0) {
                    std::stringstream stream(line.substr(firstCharPos + 7));
                    std::string alias, value;
                    if (stream >> alias >> value) {
                        macroRegistry[alias] = value;
                    }
                    continue; 
                }

                std::string processedLine = "";
                size_t i = 0;
                while (i < line.length()) {
                    if (isIdentifierChar(line[i])) {
                        std::string token = "";
                        size_t j = i;
                        while (j < line.length() && isIdentifierChar(line[j])) {
                            token += line[j];
                            j++;
                        }
                        
                        if (macroRegistry.find(token) != macroRegistry.end()) {
                            processedLine += macroRegistry[token];
                        } else {
                            processedLine += token;
                        }
                        i = j;
                    } else {
                        processedLine += line[i];
                        i++;
                    }
                }
                output << processedLine << "\n";
            }
            return output.str();
        }
    };
}

#endif
