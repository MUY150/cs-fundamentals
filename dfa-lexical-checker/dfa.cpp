#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

class State {
private:
    std::unordered_map<char, State*> transitions;
    bool is_final;

public:
    State() : is_final(false) {}

    void add_transition(char character, State* state) {
        transitions[character] = state;
    }

    void set_final() {
        is_final = true;
    }

    bool is_final_state() const {
        return is_final;
    }

    State* get_transition(char character) {
        auto it = transitions.find(character);
        if (it != transitions.end()) {
            return it->second;
        }
        return nullptr;
    }
};

class DFA {
private:
    State* start_state;
    std::vector<State*> states;

public:
    DFA() : start_state(new State()) {
        states.push_back(start_state);
    }

    ~DFA() {
        for (auto state : states) {
            delete state;
        }
    }

    void add_word(const std::string& word) {
        State* current_state = start_state;
        for (char character : word) {
            State* next_state = current_state->get_transition(character);
            if (next_state == nullptr) {
                next_state = new State();
                current_state->add_transition(character, next_state);
                states.push_back(next_state);
            }
            current_state = next_state;
        }
        current_state->set_final();
    }

    bool is_word_in_dfa(const std::string& word) {
        State* current_state = start_state;
        for (char character : word) {
            current_state = current_state->get_transition(character);
            if (current_state == nullptr) {
                return false;
            }
        }
        return current_state->is_final_state();
    }

    std::vector<std::string> detect_errors(const std::string& text) {
        std::istringstream iss(text);
        std::vector<std::string> words;
        std::string word;
        while (iss >> word) {
            words.push_back(word);
        }

2
std::vector<std::string> errors;
        for (const auto& word : words) {
            if (!is_word_in_dfa(word)) {
                errors.push_back(word);
            }
        }
        return errors;
    }
};

int main() {
    // 创建DFA实例
    DFA dfa;
    // 添加单词到DFA
    std::ifstream file("../word6000.csv");
    std::string word;
    while (std::getline(file, word)) {
        dfa.add_word(word);
    }

    // 检测文本中的单词错误
    std::string text = "I am lovely the";
    std::vector<std::string> errors = dfa.detect_errors(text);
    std::cout << "Errors found:" << std::endl;
    for (const auto& error : errors) {
        std::cout << error << std::endl;
    }
    return 0;
}