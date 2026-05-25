#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <locale>
#include <codecvt>
#include <sstream>
using namespace std;

unordered_map<wstring, int> loadDictionary(const string& filename) {
    unordered_map<wstring, int> dictionary;
    wifstream file(filename, ios::in);
    file.imbue(locale(locale::empty(), new codecvt_utf8<wchar_t>));
    wstring line, word;
    int freq;
    while (getline(file, line)) {
        wistringstream iss(line);
        iss >> word >> freq;
        dictionary[word] = freq;
    }
    file.close();
    return dictionary;
}

vector<wstring> forwardMaxMatch(const wstring& sentence, const unordered_map<wstring, int>& dictionary) {
    vector<wstring> segmentList;
    size_t len = sentence.length();
    wstring word = L"";
    size_t i = 0;

    while (i < len) {
        word = L"";
        // 尝试匹配最长的词
        for (size_t j = i; j < len; ++j) {
            word += sentence[j];
            if (dictionary.find(word) != dictionary.end()) {
                i = j + 1; // 如果找到匹配的词，更新i的位置
                segmentList.push_back(word);
                break; // 跳出内层循环，开始匹配下一个词
            }
        }
        // 如果没有找到匹配的词，将单个字符作为词添加到结果中
        if (word.empty() || dictionary.find(word) == dictionary.end()) {
            word = sentence[i];
            segmentList.push_back(word);
            i++;
        }
    }

    return segmentList;
}

vector<wstring> backwardMaxMatch(const wstring& sentence, const unordered_map<wstring, int>& dictionary) {
    vector<wstring> segmentList;
    size_t len = sentence.length();
    wstring word = L"";
    size_t i = len;

    while (i > 0) {
        word = L"";
        // 尝试匹配最长的词
        for (size_t j = i; j > 0; --j) {
            word = sentence.substr(j - 1, i - j + 1);
            if (dictionary.find(word) != dictionary.end()) {
                i = j - 1; // 如果找到匹配的词，更新i的位置
                segmentList.insert(segmentList.begin(), word);
                break; // 跳出内层循环，开始匹配上一个词
            }
        }
        // 如果没有找到匹配的词，将单个字符作为词添加到结果中
        if (word.empty() || dictionary.find(word) == dictionary.end()) {
            word = sentence[i - 1];
            segmentList.insert(segmentList.begin(), word);
            i--;
        }
    }

    return segmentList;
}

wstring bidirectionalMaxMatch(const wstring& sentence, const unordered_map<wstring, int>& dictionary) {
    vector<wstring> fmmResult = forwardMaxMatch(sentence, dictionary);
    vector<wstring> bmmResult = backwardMaxMatch(sentence, dictionary);
    unordered_set<wstring> commonWords(fmmResult.begin(), fmmResult.end());
    commonWords.insert(bmmResult.begin(), bmmResult.end());

    wstring result;
    for (const auto& word : fmmResult) {
        if (commonWords.find(word) != commonWords.end() && dictionary.find(word) != dictionary.end()) {
            result += L"[" + word + L"] ";
        }
        else {
            result += word;
            result +=L" ";
        }
    }
    return result;
}

vector<wstring> splitIntoSentences(const wstring& text, const unordered_set<wstring>& sentenceDelimiters) {
    vector<wstring> sentences;
    size_t pos = 0;
    size_t length = text.length();

    while (pos < length) {
        size_t found = length;  // 初始化为字符串长度，表示未找到分隔符
        for (const auto& delim : sentenceDelimiters) {
            // 从当前位置pos开始寻找第一个分隔符
            size_t tempPos = text.find(delim, pos);
            // 如果找到了分隔符，并且它比之前找到的更近，更新found的位置
            if (tempPos != wstring::npos && tempPos < found) {
                found = tempPos;
            }
        }

        if (found != length) {
            // 如果找到了分隔符，提取句子并添加到结果列表中
            sentences.push_back(text.substr(pos, found - pos));
            // 跳过分隔符，继续处理后面的文本
            pos = found + sentenceDelimiters.begin()->length();
        }
        else {
            // 如果没有找到分隔符，将剩余的文本作为最后一个句子添加
            sentences.push_back(text.substr(pos));
            pos = length;
        }
    }

    return sentences;
}

int main() {
    locale loc(locale::empty(), new codecvt_utf8<wchar_t>);
    cout.imbue(loc);
    std::wcout.imbue(std::locale("chs"));

    auto dictionary = loadDictionary("../../wordfreq.txt");
    wifstream wfile("../../test.txt");
    wfile.imbue(loc);
    wstring line;
    wstring sentence = L"";
    while (getline(wfile, line)) {
        if (!line.empty()) {
            sentence += line + L"\n";
        }
    }
    wfile.close();

    unordered_set<wstring> sentenceDelimiters = { L"，", L"。", L"！"};
    vector<wstring> sentences = splitIntoSentences(sentence, sentenceDelimiters);

    for (const auto& s : sentences) {
        wstring result = bidirectionalMaxMatch(s, dictionary);
        wcout << result;
        wcout << endl;
    }

    return 0;
}