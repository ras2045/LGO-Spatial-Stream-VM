#ifndef TPR_ASM_HPP
#define TPR_ASM_HPP

#include <vector>
#include <string>
#include <sstream>
#include <unordered_map>
#include <algorithm>
#include <stdexcept>
#include "tpr_vm_engine.hpp"

namespace tpr {
    class Assembler {
    private:
        static std::string trimAndClean(const std::string& str) {
            std::string cleaned = str;
            size_t commentPos = cleaned.find(';');
            if (commentPos != std::string::npos) cleaned = cleaned.substr(0, commentPos);
            cleaned.erase(cleaned.begin(), std::find_if(cleaned.begin(), cleaned.end(), [](unsigned char ch) {
                return !std::isspace(ch);
            }));
            cleaned.erase(std::find_if(cleaned.rbegin(), cleaned.rend(), [](unsigned char ch) {
                return !std::isspace(ch);
            }).base(), cleaned.end());
            return cleaned;
        }

        static uint8_t parseRegister(std::string regStr) {
            // Strip trailing or leading commas/delimiters
            regStr.erase(std::remove(regStr.begin(), regStr.end(), ','), regStr.end());
            if (regStr == "tA") return REG_TA;
            if (regStr == "tB") return REG_TB;
            if (regStr == "tC") return REG_TC;
            if (regStr == "tX") return REG_TX;
            if (regStr == "tTMP") return REG_TMP;
            throw std::runtime_error("INVALID TOKENS: Unknown register designation '" + regStr + "'");
        }

        static uint64_t parseImmediate(std::string immStr) {
            immStr.erase(std::remove(immStr.begin(), immStr.end(), ','), immStr.end());
            if (immStr.rfind("0x", 0) == 0 || immStr.rfind("0X", 0) == 0) {
                return std::stoull(immStr, nullptr, 16);
            }
            return std::stoull(immStr, nullptr, 10);
        }

    public:
        static std::vector<BytecodeInstruction> compile(const std::string& sourceText) {
            std::vector<BytecodeInstruction> program;
            std::unordered_map<std::string, size_t> labelRegistry;
            std::vector<std::string> rawLines;
            
            std::stringstream ss(sourceText);
            std::string line;
            while (std::getline(ss, line)) {
                std::string processed = trimAndClean(line);
                if (!processed.empty()) rawLines.push_back(processed);
            }

            // PASS ONE: Register Code Label Absolute Boundaries
            size_t instructionIndex = 0;
            for (const auto& l : rawLines) {
                if (l.back() == ':') {
                    std::string labelName = l.substr(0, l.length() - 1);
                    labelRegistry[labelName] = instructionIndex;
                } else {
                    instructionIndex++;
                }
            }

            // PASS TWO: Map Tokens and Generate Hardware Bytecode Chunks
            for (const auto& l : rawLines) {
                if (l.back() == ':') continue;

                std::stringstream lineStream(l);
                std::string opStr, arg1, arg2;
                lineStream >> opStr >> arg1 >> arg2;

                BytecodeInstruction inst{OP_LOAD_IMM, 0, 0, 0};

                if (opStr == "LOAD_IMM") {
                    inst.op = OP_LOAD_IMM;
                    inst.regDest = parseRegister(arg1);
                    inst.immediate = parseImmediate(arg2);
                } 
                else if (opStr == "ADD")     { inst.op = OP_ADD;     inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "SUB")     { inst.op = OP_SUB;     inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "MUL")     { inst.op = OP_MUL;     inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "DIV")     { inst.op = OP_DIV;     inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "AND")     { inst.op = OP_AND;     inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "OR")      { inst.op = OP_OR;      inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "XOR")     { inst.op = OP_XOR;     inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "NOT")     { inst.op = OP_NOT;     inst.regDest = parseRegister(arg1); }
                else if (opStr == "MOV")     { inst.op = OP_MOV;     inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "PUSH")    { inst.op = OP_PUSH;    inst.regDest = parseRegister(arg1); }
                else if (opStr == "POP")     { inst.op = OP_POP;     inst.regDest = parseRegister(arg1); }
                else if (opStr == "LOAD")    { inst.op = OP_LOAD;    inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "STORE")   { inst.op = OP_STORE;   inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "REFLECT") { inst.op = OP_REFLECT; inst.regDest = parseRegister(arg1); }
                else if (opStr == "DCI")     { inst.op = OP_DCI;     inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "FOLD")    { inst.op = OP_FOLD;    inst.regDest = parseRegister(arg1); inst.regSrc = parseRegister(arg2); }
                else if (opStr == "JZ" || opStr == "JNZ" || opStr == "JMP") {
                    if (opStr == "JZ") inst.op = OP_JZ;
                    else if (opStr == "JNZ") inst.op = OP_JNZ;
                    else if (opStr == "JMP") inst.op = OP_JMP;

                    if (opStr == "JMP") {
                        arg1.erase(std::remove(arg1.begin(), arg1.end(), ','), arg1.end());
                        if (labelRegistry.find(arg1) == labelRegistry.end()) throw std::runtime_error("COMPILATION FAULT: Unresolved jump label destination: " + arg1);
                        inst.immediate = labelRegistry[arg1];
                    } else {
                        inst.regDest = parseRegister(arg1);
                        arg2.erase(std::remove(arg2.begin(), arg2.end(), ','), arg2.end());
                        if (labelRegistry.find(arg2) == labelRegistry.end()) throw std::runtime_error("COMPILATION FAULT: Unresolved jump label destination: " + arg2);
                        inst.immediate = labelRegistry[arg2];
                    }
                } else {
                    throw std::runtime_error("SYNTAX ERROR: Unknown execution mnemonic instruction token: " + opStr);
                }
                program.push_back(inst);
            }
            return program;
        }
    };
}

#endif
